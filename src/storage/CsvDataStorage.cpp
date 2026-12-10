#include "storage/CsvDataStorage.h"

#include "core/Exceptions.h"
#include "core/TextUtils.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace attendance {
namespace {

constexpr char kDelimiter = ';';

const std::vector<std::string> kStudentsHeader = {
    "id", "full_name", "group_number"};
const std::vector<std::string> kTeachersHeader = {
    "id", "full_name", "department", "position"};
const std::vector<std::string> kSubjectsHeader = {"id", "name"};
const std::vector<std::string> kLessonsHeader = {
    "id", "date", "discipline", "topic", "type", "group_number", "teacher_id"};
const std::vector<std::string> kAttendanceHeader = {
    "student_id", "lesson_id", "status"};

void stripUtf8Bom(std::string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEFu &&
        static_cast<unsigned char>(line[1]) == 0xBBu &&
        static_cast<unsigned char>(line[2]) == 0xBFu) {
        line.erase(0, 3);
    }
}

std::string escapeCsvField(const std::string& value) {
    const bool needsQuotes =
        value.find_first_of(";\"\r\n") != std::string::npos;
    if (!needsQuotes) {
        return value;
    }

    std::string result;
    result.reserve(value.size() + 2);
    result.push_back('"');
    for (char ch : value) {
        if (ch == '"') {
            result.push_back('"');
        }
        result.push_back(ch);
    }
    result.push_back('"');
    return result;
}

// Parse one CSV line with quotes.
std::vector<std::string> parseCsvLine(const std::string& line,
                                      const std::string& context) {
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;
    bool fieldStarted = false;
    bool closedQuote = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];

        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                    closedQuote = true;
                }
            } else {
                field.push_back(ch);
            }
            continue;
        }

        if (ch == '"') {
            if (fieldStarted) {
                throw StorageException(
                    context + ": кавычка внутри незакавыченного поля.");
            }
            inQuotes = true;
            fieldStarted = true;
            continue;
        }

        if (ch == kDelimiter) {
            fields.push_back(field);
            field.clear();
            fieldStarted = false;
            closedQuote = false;
            continue;
        }

        if (closedQuote) {
            throw StorageException(
                context + ": недопустимые символы после закрывающей кавычки.");
        }

        field.push_back(ch);
        fieldStarted = true;
    }

    if (inQuotes) {
        throw StorageException(context + ": незакрытая кавычка.");
    }

    fields.push_back(field);
    return fields;
}

int parseInteger(const std::string& value, const std::string& context) {
    const std::string normalized = text::trim(value);
    if (normalized.empty()) {
        throw StorageException(context + ": пустое числовое поле.");
    }

    try {
        std::size_t position = 0;
        const long long parsed = std::stoll(normalized, &position);
        if (position != normalized.size()) {
            throw std::invalid_argument("trailing characters");
        }
        if (parsed < std::numeric_limits<int>::min() ||
            parsed > std::numeric_limits<int>::max()) {
            throw std::out_of_range("int overflow");
        }
        return static_cast<int>(parsed);
    } catch (const std::exception&) {
        throw StorageException(
            context + ": ожидается целое число, получено «" + normalized + "».");
    }
}

std::vector<std::vector<std::string>> readCsv(
    const std::filesystem::path& path,
    const std::vector<std::string>& expectedHeader) {
    if (!std::filesystem::exists(path)) {
        throw StorageException("Не найден файл данных: «" + path.string() + "».");
    }

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw StorageException("Не удалось открыть файл: «" + path.string() + "».");
    }

    std::string line;
    if (!std::getline(input, line)) {
        throw StorageException("Файл данных пуст: «" + path.string() + "».");
    }
    stripUtf8Bom(line);

    const std::vector<std::string> header =
        parseCsvLine(line, path.string() + ", строка 1");
    if (header != expectedHeader) {
        throw StorageException(
            "Некорректная шапка CSV-файла «" + path.string() + "».");
    }

    std::vector<std::vector<std::string>> rows;
    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (text::isBlank(line)) {
            continue;
        }

        std::vector<std::string> fields =
            parseCsvLine(line, path.string() + ", строка " +
                                   std::to_string(lineNumber));
        if (fields.size() != expectedHeader.size()) {
            throw StorageException(
                path.string() + ", строка " + std::to_string(lineNumber) +
                ": ожидается " + std::to_string(expectedHeader.size()) +
                " полей, получено " + std::to_string(fields.size()) + ".");
        }
        rows.push_back(std::move(fields));
    }

    if (input.bad()) {
        throw StorageException("Ошибка чтения файла: «" + path.string() + "».");
    }
    return rows;
}

void writeCsv(const std::filesystem::path& path,
              const std::vector<std::string>& header,
              const std::vector<std::vector<std::string>>& rows) {
    std::filesystem::path temporary = path;
    temporary += ".tmp";

    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) {
            throw StorageException(
                "Не удалось открыть файл для записи: «" + temporary.string() + "».");
        }

        const auto writeRow = [&output](const std::vector<std::string>& fields) {
            for (std::size_t i = 0; i < fields.size(); ++i) {
                if (i != 0) {
                    output << kDelimiter;
                }
                output << escapeCsvField(fields[i]);
            }
            output << '\n';
        };

        writeRow(header);
        for (const auto& row : rows) {
            if (row.size() != header.size()) {
                throw StorageException(
                    "Внутренняя ошибка: число полей строки не совпадает с шапкой.");
            }
            writeRow(row);
        }

        output.flush();
        if (!output) {
            throw StorageException(
                "Ошибка записи файла: «" + temporary.string() + "».");
        }
    }

    // Write to a temp file, then replace the old one.
    // So a crash will not leave a half-written CSV.
    std::error_code error;
    std::filesystem::remove(path, error);
    error.clear();
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::error_code cleanupError;
        std::filesystem::remove(temporary, cleanupError);
        throw StorageException(
            "Не удалось заменить файл «" + path.string() + "»: " +
            error.message());
    }
}

} // namespace

CsvDataStorage::CsvDataStorage(std::filesystem::path directory)
    : directory_(std::move(directory)) {
    if (directory_.empty()) {
        throw ValidationException("Каталог данных не задан.");
    }
}

std::filesystem::path CsvDataStorage::studentsPath() const {
    return directory_ / "students.csv";
}

std::filesystem::path CsvDataStorage::teachersPath() const {
    return directory_ / "teachers.csv";
}

std::filesystem::path CsvDataStorage::subjectsPath() const {
    return directory_ / "subjects.csv";
}

std::filesystem::path CsvDataStorage::lessonsPath() const {
    return directory_ / "lessons.csv";
}

std::filesystem::path CsvDataStorage::attendancePath() const {
    return directory_ / "attendance.csv";
}

bool CsvDataStorage::exists() const {
    // Any file is enough; a partial set fails in load().
    return std::filesystem::exists(studentsPath()) ||
           std::filesystem::exists(teachersPath()) ||
           std::filesystem::exists(subjectsPath()) ||
           std::filesystem::exists(lessonsPath()) ||
           std::filesystem::exists(attendancePath());
}

DatabaseSnapshot CsvDataStorage::load() const {
    const std::array<std::filesystem::path, 4> files = {
        studentsPath(), teachersPath(), lessonsPath(), attendancePath()};

    bool anyExists = false;
    bool allExist = true;
    for (const auto& file : files) {
        const bool present = std::filesystem::exists(file);
        anyExists = anyExists || present;
        allExist = allExist && present;
    }

    if (!anyExists) {
        return DatabaseSnapshot{};
    }
    if (!allExist) {
        throw StorageException(
            "Набор файлов данных неполный. Ожидаются students.csv, "
            "teachers.csv, lessons.csv и attendance.csv в каталоге «" +
            directory_.string() + "».");
    }

    DatabaseSnapshot snapshot;

    const auto studentRows = readCsv(studentsPath(), kStudentsHeader);
    const auto teacherRows = readCsv(teachersPath(), kTeachersHeader);
    const auto lessonRows = readCsv(lessonsPath(), kLessonsHeader);
    const auto attendanceRows = readCsv(attendancePath(), kAttendanceHeader);

    for (std::size_t i = 0; i < studentRows.size(); ++i) {
        const auto& row = studentRows[i];
        const std::string context =
            studentsPath().string() + ", строка " + std::to_string(i + 2);
        snapshot.students.push_back(
            StudentData{parseInteger(row[0], context), row[1], row[2]});
    }

    for (std::size_t i = 0; i < teacherRows.size(); ++i) {
        const auto& row = teacherRows[i];
        const std::string context =
            teachersPath().string() + ", строка " + std::to_string(i + 2);
        snapshot.teachers.push_back(TeacherData{
            parseInteger(row[0], context), row[1], row[2], row[3]});
    }

    // subjects.csv is optional, so old CSV sets still load.
    if (std::filesystem::exists(subjectsPath())) {
        const auto subjectRows = readCsv(subjectsPath(), kSubjectsHeader);
        for (std::size_t i = 0; i < subjectRows.size(); ++i) {
            const auto& row = subjectRows[i];
            const std::string context =
                subjectsPath().string() + ", строка " + std::to_string(i + 2);
            snapshot.subjects.push_back(
                SubjectData{parseInteger(row[0], context), row[1]});
        }
    }

    for (std::size_t i = 0; i < lessonRows.size(); ++i) {
        const auto& row = lessonRows[i];
        const std::string context =
            lessonsPath().string() + ", строка " + std::to_string(i + 2);

        LessonType type = LessonType::Lecture;
        try {
            type = lessonTypeFromString(row[4]);
        } catch (const ValidationException& error) {
            throw StorageException(context + ": " + error.what());
        }

        snapshot.lessons.push_back(LessonData{
            parseInteger(row[0], context),
            row[1],
            row[2],
            row[3],
            type,
            row[5],
            parseInteger(row[6], context)});
    }

    for (std::size_t i = 0; i < attendanceRows.size(); ++i) {
        const auto& row = attendanceRows[i];
        const std::string context =
            attendancePath().string() + ", строка " + std::to_string(i + 2);

        AttendanceStatus status = AttendanceStatus::Present;
        try {
            status = attendanceStatusFromString(row[2]);
        } catch (const ValidationException& error) {
            throw StorageException(context + ": " + error.what());
        }

        snapshot.attendance.push_back(AttendanceData{
            parseInteger(row[0], context),
            parseInteger(row[1], context),
            status});
    }

    return snapshot;
}

void CsvDataStorage::save(const DatabaseSnapshot& snapshot) const {
    std::error_code error;
    std::filesystem::create_directories(directory_, error);
    if (error && !std::filesystem::is_directory(directory_)) {
        throw StorageException(
            "Не удалось создать каталог данных «" + directory_.string() +
            "»: " + error.message());
    }

    std::vector<std::vector<std::string>> studentRows;
    studentRows.reserve(snapshot.students.size());
    for (const auto& student : snapshot.students) {
        studentRows.push_back({std::to_string(student.id),
                               student.fullName,
                               student.groupNumber});
    }

    std::vector<std::vector<std::string>> teacherRows;
    teacherRows.reserve(snapshot.teachers.size());
    for (const auto& teacher : snapshot.teachers) {
        teacherRows.push_back({std::to_string(teacher.id),
                               teacher.fullName,
                               teacher.department,
                               teacher.position});
    }

    std::vector<std::vector<std::string>> subjectRows;
    subjectRows.reserve(snapshot.subjects.size());
    for (const auto& subject : snapshot.subjects) {
        subjectRows.push_back(
            {std::to_string(subject.id), subject.name});
    }

    std::vector<std::vector<std::string>> lessonRows;
    lessonRows.reserve(snapshot.lessons.size());
    for (const auto& lesson : snapshot.lessons) {
        lessonRows.push_back({std::to_string(lesson.id),
                              lesson.date,
                              lesson.discipline,
                              lesson.topic,
                              toString(lesson.type),
                              lesson.groupNumber,
                              std::to_string(lesson.teacherId)});
    }

    std::vector<std::vector<std::string>> attendanceRows;
    attendanceRows.reserve(snapshot.attendance.size());
    for (const auto& record : snapshot.attendance) {
        attendanceRows.push_back({std::to_string(record.studentId),
                                  std::to_string(record.lessonId),
                                  toString(record.status)});
    }

    writeCsv(studentsPath(), kStudentsHeader, studentRows);
    writeCsv(teachersPath(), kTeachersHeader, teacherRows);
    writeCsv(subjectsPath(), kSubjectsHeader, subjectRows);
    writeCsv(lessonsPath(), kLessonsHeader, lessonRows);
    writeCsv(attendancePath(), kAttendanceHeader, attendanceRows);
}

const std::filesystem::path& CsvDataStorage::getDirectory() const noexcept {
    return directory_;
}

} // namespace attendance
