#include <QtTest/QtTest>

#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "domain/Lesson.h"
#include "domain/Student.h"
#include "domain/Subject.h"
#include "domain/Teacher.h"
#include "storage/CsvDataStorage.h"

#include <filesystem>
#include <memory>

using namespace attendance;

namespace {

QString qs(const std::string& value) {
    return QString::fromStdString(value);
}

std::filesystem::path nativePath(const QString& path) {
#ifdef Q_OS_WIN
    return std::filesystem::path(path.toStdWString());
#else
    return std::filesystem::path(path.toStdString());
#endif
}

bool hasDataFile(const QTemporaryDir& dir, const QString& name) {
    return QFile::exists(QDir(dir.path()).filePath(name));
}

QByteArray readFile(const QTemporaryDir& dir, const QString& name) {
    QFile file(QDir(dir.path()).filePath(name));
    if (!file.open(QIODevice::ReadOnly)) {
        return QByteArray();
    }
    return file.readAll();
}

bool writeFile(const QTemporaryDir& dir, const QString& name, const QByteArray& data) {
    QFile file(QDir(dir.path()).filePath(name));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    return file.write(data) == data.size();
}

DatabaseSnapshot fullSnapshot() {
    DatabaseSnapshot snapshot;
    snapshot.teachers.push_back(TeacherData{
        1, "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор"});
    snapshot.students.push_back(StudentData{1, "Иванов Иван Иванович", "25943"});
    snapshot.subjects.push_back(SubjectData{1, "Операционные системы"});
    snapshot.lessons.push_back(LessonData{
        1, "2026-12-07", "Операционные системы", "Лекция",
        LessonType::Lecture, "25943", 1});
    snapshot.attendance.push_back(
        AttendanceData{1, 1, AttendanceStatus::Present});
    return snapshot;
}

} // namespace

class TestCsv : public QObject {
    Q_OBJECT

private slots:
    void init();

    void emptyDirectory();
    void constructorAndNestedDirectory();
    void roundTrip();
    void optionalSubjectsAndUtf8Bom();
    void writeFailureWhenDirectoryBlocked();
    void writeFailuresWhenTargetIsBlocked();
    void rejectsIncompleteSet();
    void rejectsBrokenRow();
    void rejectsBadCsvSyntax();
    void rejectsBadTypeAndStatus();
};

void TestCsv::init() {
    DatabaseManager::getInstance().clear();
}

void TestCsv::emptyDirectory() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const CsvDataStorage storage(nativePath(dir.path()));
    QVERIFY(!storage.exists());

    const DatabaseSnapshot snapshot = storage.load();
    QVERIFY(snapshot.students.empty());
    QVERIFY(snapshot.teachers.empty());
    QVERIFY(snapshot.subjects.empty());
    QVERIFY(snapshot.lessons.empty());
    QVERIFY(snapshot.attendance.empty());
}

void TestCsv::constructorAndNestedDirectory() {
    QVERIFY_EXCEPTION_THROWN(CsvDataStorage(std::filesystem::path()),
                             ValidationException);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const std::filesystem::path nested =
        nativePath(dir.path()) / "nested" / "data";
    CsvDataStorage storage(nested);

    QVERIFY(storage.getDirectory() == nested);
    QVERIFY(!storage.exists());

    // An empty snapshot still creates all files with headers.
    DatabaseSnapshot empty;
    storage.save(empty);
    QVERIFY(storage.exists());
    QVERIFY(std::filesystem::exists(nested / "students.csv"));
    QVERIFY(std::filesystem::exists(nested / "attendance.csv"));

    const DatabaseSnapshot loaded = storage.load();
    QVERIFY(loaded.students.empty());
    QVERIFY(loaded.teachers.empty());
    QVERIFY(loaded.subjects.empty());
    QVERIFY(loaded.lessons.empty());
    QVERIFY(loaded.attendance.empty());
}

void TestCsv::optionalSubjectsAndUtf8Bom() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const std::filesystem::path path = nativePath(dir.path());
    const CsvDataStorage storage(path);
    storage.save(fullSnapshot());

    // Old data sets may have no subjects.csv.
    QVERIFY(QFile::remove(QDir(dir.path()).filePath(QStringLiteral("subjects.csv"))));
    DatabaseSnapshot withoutSubjects = storage.load();
    QVERIFY(withoutSubjects.subjects.empty());
    QCOMPARE(static_cast<int>(withoutSubjects.students.size()), 1);
    QCOMPARE(static_cast<int>(withoutSubjects.lessons.size()), 1);
    QCOMPARE(static_cast<int>(withoutSubjects.attendance.size()), 1);

    // UTF-8 BOM and blank lines are allowed in CSV files.
    storage.save(fullSnapshot());
    QByteArray students = readFile(dir, QStringLiteral("students.csv"));
    QVERIFY(!students.isEmpty());
    students.prepend(QByteArray("\xEF\xBB\xBF", 3));
    students.append("\n\n");
    QVERIFY(writeFile(dir, QStringLiteral("students.csv"), students));

    const DatabaseSnapshot loaded = storage.load();
    QCOMPARE(static_cast<int>(loaded.students.size()), 1);
    QCOMPARE(qs(loaded.students[0].fullName), QStringLiteral("Иванов Иван Иванович"));
    QCOMPARE(static_cast<int>(loaded.subjects.size()), 1);
    QCOMPARE(static_cast<int>(loaded.attendance.size()), 1);
}

void TestCsv::writeFailureWhenDirectoryBlocked() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    // A regular file in the path blocks creating the data directory.
    QVERIFY(writeFile(dir, QStringLiteral("blocker"), QByteArrayLiteral("x")));
    const std::filesystem::path blocked =
        nativePath(dir.path()) / "blocker" / "data";
    const CsvDataStorage storage(blocked);

    DatabaseSnapshot snapshot;
    snapshot.students.push_back(StudentData{1, "Иванов Иван", "25943"});
    QVERIFY_EXCEPTION_THROWN(storage.save(snapshot), StorageException);
}

void TestCsv::writeFailuresWhenTargetIsBlocked() {
    DatabaseSnapshot snapshot;
    snapshot.students.push_back(StudentData{1, "Иванов Иван", "25943"});

    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        // The temporary file name is taken by a directory.
        QVERIFY(QDir(dir.path()).mkdir(QStringLiteral("students.csv.tmp")));
        const CsvDataStorage storage(nativePath(dir.path()));
        QVERIFY_EXCEPTION_THROWN(storage.save(snapshot), StorageException);
    }

    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        // The target name is a non-empty directory, so it cannot be replaced.
        QVERIFY(QDir(dir.path()).mkdir(QStringLiteral("students.csv")));
        QVERIFY(writeFile(dir, QStringLiteral("students.csv/inside.txt"),
                          QByteArrayLiteral("x")));
        const CsvDataStorage storage(nativePath(dir.path()));
        QVERIFY_EXCEPTION_THROWN(storage.save(snapshot), StorageException);
    }
}

void TestCsv::roundTrip() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    auto& database = DatabaseManager::getInstance();
    database.setStorage(std::make_unique<CsvDataStorage>(nativePath(dir.path())));

    const auto teacher = database.addTeacher(
        "Иртегов Дмитрий Валентинович", "Кафедра; информатики", "профессор");
    const auto subject = database.addSubject("Теория баз данных SQL; часть \"1\"");
    const auto first = database.addStudent("Абрамова Мария Сергеевна", "25943");
    const auto second = database.addStudent("Яковлев Антон Ильич", "25943");
    const auto lesson = database.addLesson(
        "2026-12-08", subject->getName(), "Семинар \"SQL\"; практика",
        LessonType::Seminar, "25943", teacher->getId());

    database.markAttendance(first->getId(), lesson->getId(),
                            AttendanceStatus::Present);
    database.markAttendance(second->getId(), lesson->getId(),
                            AttendanceStatus::AbsentExcused);

    database.save();
    QVERIFY(hasDataFile(dir, QStringLiteral("students.csv")));
    QVERIFY(hasDataFile(dir, QStringLiteral("teachers.csv")));
    QVERIFY(hasDataFile(dir, QStringLiteral("subjects.csv")));
    QVERIFY(hasDataFile(dir, QStringLiteral("lessons.csv")));
    QVERIFY(hasDataFile(dir, QStringLiteral("attendance.csv")));

    database.clear();
    database.load();

    QCOMPARE(static_cast<int>(database.studentCount()), 2);
    QCOMPARE(static_cast<int>(database.teacherCount()), 1);
    QCOMPARE(static_cast<int>(database.subjectCount()), 1);
    QCOMPARE(static_cast<int>(database.lessonCount()), 1);
    QCOMPARE(static_cast<int>(database.attendanceCount()), 2);

    QCOMPARE(qs(database.findStudent(1)->getFullName()),
             QStringLiteral("Абрамова Мария Сергеевна"));
    QCOMPARE(qs(database.findStudent(2)->getFullName()),
             QStringLiteral("Яковлев Антон Ильич"));
    QCOMPARE(qs(database.findStudent(1)->getGroupNumber()), QStringLiteral("25943"));
    QCOMPARE(qs(database.findTeacher(1)->getDepartment()),
             QStringLiteral("Кафедра; информатики"));
    QCOMPARE(qs(database.findSubject(1)->getName()),
             QStringLiteral("Теория баз данных SQL; часть \"1\""));
    QCOMPARE(qs(database.findLesson(1)->getDiscipline()),
             QStringLiteral("Теория баз данных SQL; часть \"1\""));
    QCOMPARE(qs(database.findLesson(1)->getTopic()),
             QStringLiteral("Семинар \"SQL\"; практика"));
    QVERIFY(database.findLesson(1)->getType() == LessonType::Seminar);
    QVERIFY(database.getAttendanceStatus(1, 1) == AttendanceStatus::Present);
    QVERIFY(database.getAttendanceStatus(2, 1) == AttendanceStatus::AbsentExcused);

    // Saving again replaces old rows instead of adding duplicates.
    database.removeStudent(second->getId());
    database.save();
    database.clear();
    database.load();

    QCOMPARE(static_cast<int>(database.studentCount()), 1);
    QCOMPARE(static_cast<int>(database.subjectCount()), 1);
    QCOMPARE(static_cast<int>(database.attendanceCount()), 1);
    QVERIFY(!database.hasStudent(2));
    QVERIFY(database.getAttendanceStatus(1, 1) == AttendanceStatus::Present);
}

void TestCsv::rejectsIncompleteSet() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    QFile file(QDir(dir.path()).filePath(QStringLiteral("students.csv")));
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write("id;full_name;group_number\n");
    file.close();

    const CsvDataStorage storage(nativePath(dir.path()));
    QVERIFY(storage.exists());
    QVERIFY_EXCEPTION_THROWN(storage.load(), StorageException);
}

void TestCsv::rejectsBrokenRow() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const CsvDataStorage storage(nativePath(dir.path()));
    DatabaseSnapshot snapshot;
    snapshot.students.push_back(StudentData{1, "Иванов Иван", "25943"});
    storage.save(snapshot);

    QFile file(QDir(dir.path()).filePath(QStringLiteral("students.csv")));
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    // The row has two fields instead of three.
    file.write("id;full_name;group_number\n1;Иванов Иван\n");
    file.close();

    QVERIFY_EXCEPTION_THROWN(storage.load(), StorageException);
}

void TestCsv::rejectsBadCsvSyntax() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const CsvDataStorage storage(nativePath(dir.path()));
    DatabaseSnapshot snapshot;
    snapshot.students.push_back(StudentData{1, "Иванов Иван", "25943"});
    storage.save(snapshot);

    const QByteArray badFiles[] = {
        "id;full_name;group_number\n1;Ива\"нов;25943\n",
        "id;full_name;group_number\n1;\"Иванов\" лишнее;25943\n",
        "id;full_name;group_number\n1;\"Иванов Иван;25943\n",
        "id;full_name;group_number\n;Иванов Иван;25943\n",
        "id;full_name;group_number\n1abc;Иванов Иван;25943\n",
        "id;full_name;group_number\n3000000000;Иванов Иван;25943\n",
        "",
        "wrong;header;here\n1;Иванов Иван;25943\n"
    };

    for (const QByteArray& content : badFiles) {
        QVERIFY(writeFile(dir, QStringLiteral("students.csv"), content));
        QVERIFY_EXCEPTION_THROWN(storage.load(), StorageException);
    }
}

void TestCsv::rejectsBadTypeAndStatus() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const CsvDataStorage storage(nativePath(dir.path()));
    storage.save(fullSnapshot());

    QByteArray lessons = readFile(dir, QStringLiteral("lessons.csv"));
    QVERIFY(lessons.contains(";lecture;"));
    lessons.replace(";lecture;", ";exam;");
    QVERIFY(writeFile(dir, QStringLiteral("lessons.csv"), lessons));
    QVERIFY_EXCEPTION_THROWN(storage.load(), StorageException);

    storage.save(fullSnapshot());
    QByteArray attendance = readFile(dir, QStringLiteral("attendance.csv"));
    QVERIFY(attendance.contains(";present"));
    attendance.replace(";present", ";late");
    QVERIFY(writeFile(dir, QStringLiteral("attendance.csv"), attendance));
    QVERIFY_EXCEPTION_THROWN(storage.load(), StorageException);
}

QTEST_GUILESS_MAIN(TestCsv)
#include "test_csv.moc"
