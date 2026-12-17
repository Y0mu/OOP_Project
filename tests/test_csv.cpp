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

} // namespace

class TestCsv : public QObject {
    Q_OBJECT

private slots:
    void init();

    void emptyDirectory();
    void roundTrip();
    void rejectsIncompleteSet();
    void rejectsBrokenRow();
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

QTEST_GUILESS_MAIN(TestCsv)
#include "test_csv.moc"
