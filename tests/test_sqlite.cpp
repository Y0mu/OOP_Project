#include <QtTest/QtTest>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>

#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "domain/Lesson.h"
#include "domain/Student.h"
#include "domain/Subject.h"
#include "domain/Teacher.h"
#include "storage/SqliteDataStorage.h"

#include <memory>
#include <string>

using namespace attendance;

namespace {

QString qs(const std::string& value) {
    return QString::fromStdString(value);
}

} // namespace

class TestSqlite : public QObject {
    Q_OBJECT

private slots:
    void init();

    void emptyDatabase();
    void roundTripThroughManager();
    void transactionRollback();
    void schemaConstraintsAndCascade();
};

void TestSqlite::init() {
    DatabaseManager::getInstance().clear();
}

void TestSqlite::emptyDatabase() {
    QVERIFY_EXCEPTION_THROWN(SqliteDataStorage("   "), ValidationException);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = QDir(dir.path()).filePath(QStringLiteral("attendance.db"));
    const std::string path = filePath.toStdString();

    SqliteDataStorage storage(path);
    QVERIFY(!storage.exists());
    QCOMPARE(qs(storage.getPath()), filePath);

    const DatabaseSnapshot snapshot = storage.load();
    QVERIFY(snapshot.students.empty());
    QVERIFY(snapshot.teachers.empty());
    QVERIFY(snapshot.subjects.empty());
    QVERIFY(snapshot.lessons.empty());
    QVERIFY(snapshot.attendance.empty());
    QVERIFY(storage.exists());

    // Loading an existing empty database works too.
    const DatabaseSnapshot second = storage.load();
    QVERIFY(second.students.empty());
}

void TestSqlite::roundTripThroughManager() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = QDir(dir.path()).filePath(QStringLiteral("attendance.db"));
    const std::string path = filePath.toStdString();

    auto& database = DatabaseManager::getInstance();
    database.setStorage(std::make_unique<SqliteDataStorage>(path));

    const auto teacher = database.addTeacher(
        "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор");
    const auto subject = database.addSubject("Операционные системы");
    const auto first = database.addStudent("Абрамова Мария Сергеевна", "25943");
    const auto second = database.addStudent("Яковлев Антон Ильич", "25943");
    const auto lecture = database.addLesson(
        "2026-12-01", subject->getName(), "Введение",
        LessonType::Lecture, "25943", teacher->getId());
    const auto lab = database.addLesson(
        "2026-12-03", subject->getName(), "",
        LessonType::Laboratory, "25943", teacher->getId());

    database.markAttendance(first->getId(), lecture->getId(),
                            AttendanceStatus::Present);
    database.markAttendance(second->getId(), lecture->getId(),
                            AttendanceStatus::AbsentExcused);
    database.markAttendance(first->getId(), lab->getId(),
                            AttendanceStatus::AbsentUnexcused);
    // The second mark for the lab is missing on purpose.

    database.save();
    QVERIFY(QFile::exists(filePath));

    database.clear();
    // A new storage object reads the saved file from disk.
    database.setStorage(std::make_unique<SqliteDataStorage>(path));
    database.load();

    QCOMPARE(static_cast<int>(database.studentCount()), 2);
    QCOMPARE(static_cast<int>(database.teacherCount()), 1);
    QCOMPARE(static_cast<int>(database.subjectCount()), 1);
    QCOMPARE(static_cast<int>(database.lessonCount()), 2);
    QCOMPARE(static_cast<int>(database.attendanceCount()), 3);

    QCOMPARE(qs(database.findStudent(1)->getFullName()),
             QStringLiteral("Абрамова Мария Сергеевна"));
    QCOMPARE(qs(database.findStudent(2)->getFullName()),
             QStringLiteral("Яковлев Антон Ильич"));
    QCOMPARE(qs(database.findStudent(1)->getGroupNumber()), QStringLiteral("25943"));
    QCOMPARE(qs(database.findTeacher(1)->getFullName()),
             QStringLiteral("Иртегов Дмитрий Валентинович"));
    QCOMPARE(qs(database.findTeacher(1)->getDepartment()),
             QStringLiteral("Кафедра систем"));
    QCOMPARE(qs(database.findTeacher(1)->getPosition()), QStringLiteral("профессор"));
    QCOMPARE(qs(database.findSubject(1)->getName()),
             QStringLiteral("Операционные системы"));
    QCOMPARE(qs(database.findLesson(1)->getDate()), QStringLiteral("2026-12-01"));
    QCOMPARE(qs(database.findLesson(1)->getTopic()), QStringLiteral("Введение"));
    QVERIFY(database.findLesson(1)->getType() == LessonType::Lecture);
    QCOMPARE(qs(database.findLesson(2)->getTopic()), QString());
    QVERIFY(database.findLesson(2)->getType() == LessonType::Laboratory);
    QCOMPARE(database.findLesson(2)->getTeacherId(), 1);

    QVERIFY(database.getAttendanceStatus(1, 1) == AttendanceStatus::Present);
    QVERIFY(database.getAttendanceStatus(2, 1) == AttendanceStatus::AbsentExcused);
    QVERIFY(database.getAttendanceStatus(1, 2) == AttendanceStatus::AbsentUnexcused);
    QVERIFY(!database.hasAttendance(2, 2));

    // Saving again removes rows that are gone from the manager.
    database.removeAttendance(1, 1);
    database.removeStudent(2);
    database.save();

    database.clear();
    database.setStorage(std::make_unique<SqliteDataStorage>(path));
    database.load();

    QCOMPARE(static_cast<int>(database.studentCount()), 1);
    QCOMPARE(static_cast<int>(database.attendanceCount()), 1);
    QVERIFY(!database.hasStudent(2));
    QVERIFY(!database.hasAttendance(1, 1));
    QVERIFY(database.getAttendanceStatus(1, 2) == AttendanceStatus::AbsentUnexcused);
}

void TestSqlite::transactionRollback() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const std::string path =
        QDir(dir.path()).filePath(QStringLiteral("rollback.db")).toStdString();

    DatabaseSnapshot good;
    good.teachers.push_back(TeacherData{
        1, "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор"});
    good.students.push_back(StudentData{1, "Абрамова Мария Сергеевна", "25943"});
    good.subjects.push_back(SubjectData{1, "Операционные системы"});
    good.lessons.push_back(LessonData{
        1, "2026-12-01", "Операционные системы", "Введение",
        LessonType::Lecture, "25943", 1});
    good.attendance.push_back(AttendanceData{1, 1, AttendanceStatus::Present});

    SqliteDataStorage storage(path);
    storage.save(good);

    DatabaseSnapshot bad = good;
    // There is no student with id 99, so the foreign key fails in the middle.
    bad.attendance.push_back(AttendanceData{99, 1, AttendanceStatus::Present});

    QVERIFY_EXCEPTION_THROWN(storage.save(bad), StorageException);

    // The transaction is rolled back, the old rows are still in place.
    const DatabaseSnapshot after = storage.load();
    QCOMPARE(static_cast<int>(after.teachers.size()), 1);
    QCOMPARE(static_cast<int>(after.students.size()), 1);
    QCOMPARE(static_cast<int>(after.subjects.size()), 1);
    QCOMPARE(static_cast<int>(after.lessons.size()), 1);
    QCOMPARE(static_cast<int>(after.attendance.size()), 1);
    QCOMPARE(after.attendance[0].studentId, 1);
    QCOMPARE(after.attendance[0].lessonId, 1);
    QVERIFY(after.attendance[0].status == AttendanceStatus::Present);
}

void TestSqlite::schemaConstraintsAndCascade() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = QDir(dir.path()).filePath(QStringLiteral("schema.db"));
    const std::string path = filePath.toStdString();

    DatabaseSnapshot snapshot;
    snapshot.teachers.push_back(TeacherData{
        1, "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор"});
    snapshot.students.push_back(StudentData{1, "Абрамова Мария Сергеевна", "25943"});
    snapshot.students.push_back(StudentData{2, "Яковлев Антон Ильич", "25943"});
    snapshot.subjects.push_back(SubjectData{1, "Операционные системы"});
    snapshot.lessons.push_back(LessonData{
        1, "2026-12-01", "Операционные системы", "Введение",
        LessonType::Lecture, "25943", 1});
    snapshot.lessons.push_back(LessonData{
        2, "2026-12-03", "Операционные системы", "Процессы",
        LessonType::Laboratory, "25943", 1});
    snapshot.attendance.push_back(AttendanceData{1, 1, AttendanceStatus::Present});
    snapshot.attendance.push_back(AttendanceData{1, 2, AttendanceStatus::AbsentExcused});

    SqliteDataStorage storage(path);
    storage.save(snapshot);

    const QString connectionName = QStringLiteral("sqlite_test_check");
    {
        QSqlDatabase check = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                       connectionName);
        check.setDatabaseName(filePath);
        QVERIFY(check.open());
        {
            QSqlQuery query(check);
            QVERIFY(query.exec(QStringLiteral("PRAGMA foreign_keys = ON")));

            // The primary key blocks a second mark for the same pair.
            QVERIFY(!query.exec(QStringLiteral(
                "INSERT INTO attendance (student_id, lesson_id, status) "
                "VALUES (1, 1, 'present')")));

            // Only the three known statuses are allowed.
            QVERIFY(!query.exec(QStringLiteral(
                "INSERT INTO attendance (student_id, lesson_id, status) "
                "VALUES (2, 1, 'late')")));

            // Only the three known lesson types are allowed.
            QVERIFY(!query.exec(QStringLiteral(
                "INSERT INTO lessons (id, date, discipline, topic, type, "
                "group_number, teacher_id) "
                "VALUES (3, '2026-12-08', 'ОС', '', 'exam', '25943', 1)")));

            // A lesson cannot point to a missing teacher.
            QVERIFY(!query.exec(QStringLiteral(
                "INSERT INTO lessons (id, date, discipline, topic, type, "
                "group_number, teacher_id) "
                "VALUES (3, '2026-12-08', 'ОС', '', 'lecture', '25943', 99)")));

            // Deleting a lesson deletes its marks (ON DELETE CASCADE).
            QVERIFY(query.exec(QStringLiteral("DELETE FROM lessons WHERE id = 1")));
            QVERIFY(query.exec(QStringLiteral(
                "SELECT COUNT(*) FROM attendance WHERE lesson_id = 1")));
            QVERIFY(query.next());
            QCOMPARE(query.value(0).toInt(), 0);
        }
        check.close();
    }
    QSqlDatabase::removeDatabase(connectionName);

    const DatabaseSnapshot after = storage.load();
    QCOMPARE(static_cast<int>(after.lessons.size()), 1);
    QCOMPARE(after.lessons[0].id, 2);
    QCOMPARE(static_cast<int>(after.attendance.size()), 1);
    QCOMPARE(after.attendance[0].studentId, 1);
    QCOMPARE(after.attendance[0].lessonId, 2);
    QVERIFY(after.attendance[0].status == AttendanceStatus::AbsentExcused);
}

QTEST_GUILESS_MAIN(TestSqlite)
#include "test_sqlite.moc"
