#include "storage/SqliteDataStorage.h"

#include "core/Exceptions.h"
#include "core/TextUtils.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <atomic>
#include <filesystem>

namespace attendance {
namespace {

const char* kCreateTeachers = R"sql(
CREATE TABLE IF NOT EXISTS teachers (
    id          INTEGER PRIMARY KEY,
    full_name   TEXT NOT NULL,
    department  TEXT NOT NULL,
    position    TEXT NOT NULL
))sql";

const char* kCreateStudents = R"sql(
CREATE TABLE IF NOT EXISTS students (
    id           INTEGER PRIMARY KEY,
    full_name    TEXT NOT NULL,
    group_number TEXT NOT NULL,
    CHECK (length(trim(full_name)) > 0),
    CHECK (length(trim(group_number)) > 0)
))sql";

const char* kCreateSubjects = R"sql(
CREATE TABLE IF NOT EXISTS subjects (
    id   INTEGER PRIMARY KEY,
    name TEXT NOT NULL,
    CHECK (length(trim(name)) > 0)
))sql";

const char* kCreateLessons = R"sql(
CREATE TABLE IF NOT EXISTS lessons (
    id           INTEGER PRIMARY KEY,
    date         TEXT NOT NULL,
    discipline   TEXT NOT NULL,
    topic        TEXT NOT NULL,
    type         TEXT NOT NULL
                 CHECK (type IN ('lecture', 'seminar', 'laboratory')),
    group_number TEXT NOT NULL,
    teacher_id   INTEGER NOT NULL REFERENCES teachers(id)
))sql";

// Primary key blocks double marks; cascade delete cleans marks too.
const char* kCreateAttendance = R"sql(
CREATE TABLE IF NOT EXISTS attendance (
    student_id INTEGER NOT NULL REFERENCES students(id) ON DELETE CASCADE,
    lesson_id  INTEGER NOT NULL REFERENCES lessons(id) ON DELETE CASCADE,
    status     TEXT NOT NULL
               CHECK (status IN ('present', 'absent_excused', 'absent_unexcused')),
    PRIMARY KEY (student_id, lesson_id)
))sql";

const char* kCreateStudentGroupIndex =
    "CREATE INDEX IF NOT EXISTS idx_students_group ON students(group_number)";

const char* kCreateLessonGroupIndex =
    "CREATE INDEX IF NOT EXISTS idx_lessons_group ON lessons(group_number, date)";

const char* kCreateLessonTeacherIndex =
    "CREATE INDEX IF NOT EXISTS idx_lessons_teacher ON lessons(teacher_id)";

const char* kCreateAttendanceLessonIndex =
    "CREATE INDEX IF NOT EXISTS idx_attendance_lesson "
    "ON attendance(lesson_id)";

const char* kCreateSubjectNameIndex =
    "CREATE UNIQUE INDEX IF NOT EXISTS idx_subjects_name ON subjects(name)";

std::string nextConnectionName() {
    static std::atomic<int> counter{0};
    return "attendance_sqlite_" + std::to_string(++counter);
}

void throwQueryError(const std::string& action, const QSqlQuery& query) {
    throw StorageException(action + ": " + query.lastError().text().toStdString());
}

QString toQString(const std::string& value) {
    return QString::fromStdString(value);
}

} // namespace

SqliteDataStorage::SqliteDataStorage(std::string databasePath)
    : connectionName_(nextConnectionName()), path_(std::move(databasePath)) {
    if (text::isBlank(path_)) {
        throw ValidationException("Путь к файлу базы данных не задан.");
    }
}

SqliteDataStorage::~SqliteDataStorage() {
    // Do not remove a connection while QSqlQuery objects use it,
    // close it only after all queries are done.
    const QString name = toQString(connectionName_);
    if (QSqlDatabase::contains(name)) {
        {
            QSqlDatabase database = QSqlDatabase::database(name, false);
            if (database.isOpen()) {
                database.close();
            }
        }
        QSqlDatabase::removeDatabase(name);
    }
}

const std::string& SqliteDataStorage::getPath() const noexcept {
    return path_;
}

QSqlDatabase SqliteDataStorage::connection() const {
    const QString name = toQString(connectionName_);

    if (!QSqlDatabase::contains(name)) {
        const std::filesystem::path filePath(path_);
        if (filePath.has_parent_path()) {
            std::error_code error;
            std::filesystem::create_directories(filePath.parent_path(), error);
            if (error) {
                throw StorageException(
                    "Не удалось создать каталог для базы данных «" +
                    filePath.parent_path().string() + "»: " + error.message());
            }
        }

        QSqlDatabase created = QSqlDatabase::addDatabase("QSQLITE", name);
        created.setDatabaseName(toQString(path_));
    }

    QSqlDatabase database = QSqlDatabase::database(name, false);
    if (!database.isValid()) {
        throw StorageException(
            "Драйвер QSQLITE недоступен. Проверьте модуль Qt SQL.");
    }

    if (!database.isOpen() && !database.open()) {
        throw StorageException("Не удалось открыть базу данных «" + path_ +
                               "»: " + database.lastError().text().toStdString());
    }

    ensureSchema(database);
    return database;
}

void SqliteDataStorage::ensureSchema(QSqlDatabase& database) const {
    const char* statements[] = {kCreateTeachers, kCreateStudents,
                                kCreateSubjects, kCreateLessons,
                                kCreateAttendance};

    QSqlQuery query(database);
    if (!query.exec("PRAGMA foreign_keys = ON")) {
        throwQueryError("Не удалось включить проверку внешних ключей", query);
    }

    for (const char* statement : statements) {
        if (!query.exec(QString::fromUtf8(statement))) {
            throwQueryError("Не удалось создать таблицу", query);
        }
    }

    // QSQLITE runs one statement per call,
    // so indexes are created one by one.
    const char* indexStatements[] = {kCreateStudentGroupIndex,
                                     kCreateLessonGroupIndex,
                                     kCreateLessonTeacherIndex,
                                     kCreateAttendanceLessonIndex,
                                     kCreateSubjectNameIndex};

    for (const char* statement : indexStatements) {
        if (!query.exec(QString::fromUtf8(statement))) {
            throwQueryError("Не удалось создать индексы", query);
        }
    }
}

bool SqliteDataStorage::exists() const {
    return std::filesystem::exists(std::filesystem::path(path_));
}

DatabaseSnapshot SqliteDataStorage::load() const {
    QSqlDatabase database = connection();
    DatabaseSnapshot snapshot;

    {
        QSqlQuery query(database);
        if (!query.exec("SELECT id, full_name, group_number "
                        "FROM students ORDER BY id")) {
            throwQueryError("Не удалось прочитать студентов", query);
        }
        while (query.next()) {
            snapshot.students.push_back(StudentData{
                query.value(0).toInt(),
                query.value(1).toString().toStdString(),
                query.value(2).toString().toStdString()});
        }
    }

    {
        QSqlQuery query(database);
        if (!query.exec("SELECT id, full_name, department, position "
                        "FROM teachers ORDER BY id")) {
            throwQueryError("Не удалось прочитать преподавателей", query);
        }
        while (query.next()) {
            snapshot.teachers.push_back(TeacherData{
                query.value(0).toInt(),
                query.value(1).toString().toStdString(),
                query.value(2).toString().toStdString(),
                query.value(3).toString().toStdString()});
        }
    }

    {
        QSqlQuery query(database);
        if (!query.exec("SELECT id, name FROM subjects ORDER BY id")) {
            throwQueryError("Не удалось прочитать предметы", query);
        }
        while (query.next()) {
            snapshot.subjects.push_back(SubjectData{
                query.value(0).toInt(),
                query.value(1).toString().toStdString()});
        }
    }

    {
        QSqlQuery query(database);
        if (!query.exec("SELECT id, date, discipline, topic, type, "
                        "group_number, teacher_id FROM lessons ORDER BY id")) {
            throwQueryError("Не удалось прочитать занятия", query);
        }
        while (query.next()) {
            LessonData data;
            data.id = query.value(0).toInt();
            data.date = query.value(1).toString().toStdString();
            data.discipline = query.value(2).toString().toStdString();
            data.topic = query.value(3).toString().toStdString();
            data.groupNumber = query.value(5).toString().toStdString();
            data.teacherId = query.value(6).toInt();

            try {
                data.type =
                    lessonTypeFromString(query.value(4).toString().toStdString());
            } catch (const ValidationException& error) {
                throw StorageException(
                    "Занятие ID=" + std::to_string(data.id) +
                    " содержит некорректный тип: " + error.what());
            }

            snapshot.lessons.push_back(std::move(data));
        }
    }

    {
        QSqlQuery query(database);
        if (!query.exec("SELECT student_id, lesson_id, status "
                        "FROM attendance ORDER BY student_id, lesson_id")) {
            throwQueryError("Не удалось прочитать отметки посещаемости", query);
        }
        while (query.next()) {
            AttendanceData data;
            data.studentId = query.value(0).toInt();
            data.lessonId = query.value(1).toInt();

            try {
                data.status = attendanceStatusFromString(
                    query.value(2).toString().toStdString());
            } catch (const ValidationException& error) {
                throw StorageException(
                    "Отметка студента ID=" + std::to_string(data.studentId) +
                    " содержит некорректный статус: " + error.what());
            }

            snapshot.attendance.push_back(data);
        }
    }

    return snapshot;
}

void SqliteDataStorage::save(const DatabaseSnapshot& snapshot) const {
    QSqlDatabase database = connection();

    if (!database.transaction()) {
        throw StorageException("Не удалось начать транзакцию: " +
                               database.lastError().text().toStdString());
    }

    // Any error inside the transaction rolls everything back,
    // so the DB is never half updated.
    const auto fail = [&database](const std::string& message) {
        database.rollback();
        throw StorageException(message);
    };

    QSqlQuery query(database);

    if (!query.exec("DELETE FROM attendance")) {
        fail("Не удалось очистить таблицу attendance: " +
             query.lastError().text().toStdString());
    }
    if (!query.exec("DELETE FROM lessons")) {
        fail("Не удалось очистить таблицу lessons: " +
             query.lastError().text().toStdString());
    }
    if (!query.exec("DELETE FROM students")) {
        fail("Не удалось очистить таблицу students: " +
             query.lastError().text().toStdString());
    }
    if (!query.exec("DELETE FROM teachers")) {
        fail("Не удалось очистить таблицу teachers: " +
             query.lastError().text().toStdString());
    }
    if (!query.exec("DELETE FROM subjects")) {
        fail("Не удалось очистить таблицу subjects: " +
             query.lastError().text().toStdString());
    }

    query.prepare("INSERT INTO subjects (id, name) VALUES (?, ?)");
    for (const auto& subject : snapshot.subjects) {
        query.addBindValue(subject.id);
        query.addBindValue(toQString(subject.name));
        if (!query.exec()) {
            fail("Не удалось сохранить предмет ID=" +
                 std::to_string(subject.id) + ": " +
                 query.lastError().text().toStdString());
        }
        query.finish();
    }

    query.prepare("INSERT INTO teachers (id, full_name, department, position) "
                  "VALUES (?, ?, ?, ?)");
    for (const auto& teacher : snapshot.teachers) {
        query.addBindValue(teacher.id);
        query.addBindValue(toQString(teacher.fullName));
        query.addBindValue(toQString(teacher.department));
        query.addBindValue(toQString(teacher.position));
        if (!query.exec()) {
            fail("Не удалось сохранить преподавателя ID=" +
                 std::to_string(teacher.id) + ": " +
                 query.lastError().text().toStdString());
        }
        query.finish();
    }

    query.prepare("INSERT INTO students (id, full_name, group_number) "
                  "VALUES (?, ?, ?)");
    for (const auto& student : snapshot.students) {
        query.addBindValue(student.id);
        query.addBindValue(toQString(student.fullName));
        query.addBindValue(toQString(student.groupNumber));
        if (!query.exec()) {
            fail("Не удалось сохранить студента ID=" +
                 std::to_string(student.id) + ": " +
                 query.lastError().text().toStdString());
        }
        query.finish();
    }

    query.prepare("INSERT INTO lessons (id, date, discipline, topic, type, "
                  "group_number, teacher_id) VALUES (?, ?, ?, ?, ?, ?, ?)");
    for (const auto& lesson : snapshot.lessons) {
        query.addBindValue(lesson.id);
        query.addBindValue(toQString(lesson.date));
        query.addBindValue(toQString(lesson.discipline));
        query.addBindValue(toQString(lesson.topic));
        query.addBindValue(toQString(toString(lesson.type)));
        query.addBindValue(toQString(lesson.groupNumber));
        query.addBindValue(lesson.teacherId);
        if (!query.exec()) {
            fail("Не удалось сохранить занятие ID=" +
                 std::to_string(lesson.id) + ": " +
                 query.lastError().text().toStdString());
        }
        query.finish();
    }

    query.prepare("INSERT INTO attendance (student_id, lesson_id, status) "
                  "VALUES (?, ?, ?)");
    for (const auto& record : snapshot.attendance) {
        query.addBindValue(record.studentId);
        query.addBindValue(record.lessonId);
        query.addBindValue(toQString(toString(record.status)));
        if (!query.exec()) {
            fail("Не удалось сохранить отметку: " +
                 query.lastError().text().toStdString());
        }
        query.finish();
    }

    if (!database.commit()) {
        const QString error = database.lastError().text();
        database.rollback();
        throw StorageException("Не удалось завершить транзакцию: " +
                               error.toStdString());
    }
}

} // namespace attendance
