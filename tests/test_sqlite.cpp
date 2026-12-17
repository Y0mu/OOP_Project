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

DatabaseSnapshot sampleSnapshot() {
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

bool writeFileForTest(const QTemporaryDir& dir,
                      const QString& name,
                      const QByteArray& data) {
    QFile file(QDir(dir.path()).filePath(name));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    return file.write(data) == data.size();
}

bool runSql(const QString& filePath,
            const QString& connectionName,
            const QStringList& statements) {
    bool ok = true;
    {
        QSqlDatabase check = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                       connectionName);
        check.setDatabaseName(filePath);
        if (!check.open()) {
            return false;
        }
        {
            QSqlQuery query(check);
            for (const QString& statement : statements) {
                if (!query.exec(statement)) {
                    ok = false;
                    break;
                }
            }
        }
        check.close();
    }
    QSqlDatabase::removeDatabase(connectionName);
    return ok;
}

} // namespace

class TestSqlite : public QObject {
    Q_OBJECT

private slots:
    void init();

    void emptyDatabase();
    void nestedDirectory();
    void invalidPathAndCorruptFile();
    void roundTripThroughManager();
    void transactionRollback();
    void saveFailuresKeepOldData();
    void saveDeleteFailuresRollBack();
    void schemaConstraintsAndCascade();
    void loadRejectsInvalidStoredValues();
    void schemaErrorThrows();
    void loadFailsOnBrokenTables();
    void loadQueryErrorThrows();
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

void TestSqlite::nestedDirectory() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath =
        QDir(dir.path()).filePath(QStringLiteral("nested/deep/attendance.db"));
    const std::string path = filePath.toStdString();

    SqliteDataStorage storage(path);
    QVERIFY(!storage.exists());
    storage.save(sampleSnapshot());
    QVERIFY(storage.exists());
    QVERIFY(QFile::exists(filePath));

    const DatabaseSnapshot loaded = storage.load();
    QCOMPARE(static_cast<int>(loaded.students.size()), 1);
    QCOMPARE(static_cast<int>(loaded.attendance.size()), 1);
}

void TestSqlite::invalidPathAndCorruptFile() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    // A directory cannot be used as a database file.
    SqliteDataStorage directoryStorage(dir.path().toStdString());
    QVERIFY_EXCEPTION_THROWN(directoryStorage.load(), StorageException);

    // A file with garbage is not a SQLite database.
    const QString corruptPath = QDir(dir.path()).filePath(QStringLiteral("corrupt.db"));
    QFile file(corruptPath);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write("this is not a sqlite database, just random text bytes");
    file.close();

    SqliteDataStorage corruptStorage(corruptPath.toStdString());
    QVERIFY_EXCEPTION_THROWN(corruptStorage.load(), StorageException);

    // A regular file in the path blocks creating the database directory.
    QVERIFY(writeFileForTest(dir, QStringLiteral("blocker"), QByteArrayLiteral("x")));
    const QString blockedPath =
        QDir(dir.path()).filePath(QStringLiteral("blocker/sub/attendance.db"));
    SqliteDataStorage blockedStorage(blockedPath.toStdString());
    QVERIFY_EXCEPTION_THROWN(blockedStorage.load(), StorageException);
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

void TestSqlite::saveFailuresKeepOldData() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const std::string path =
        QDir(dir.path()).filePath(QStringLiteral("failures.db")).toStdString();

    SqliteDataStorage storage(path);
    const DatabaseSnapshot good = sampleSnapshot();
    storage.save(good);

    const auto expectRollback = [&storage, &good](const DatabaseSnapshot& bad) {
        QVERIFY_EXCEPTION_THROWN(storage.save(bad), StorageException);
        const DatabaseSnapshot after = storage.load();
        QCOMPARE(static_cast<int>(after.teachers.size()),
                 static_cast<int>(good.teachers.size()));
        QCOMPARE(static_cast<int>(after.students.size()),
                 static_cast<int>(good.students.size()));
        QCOMPARE(static_cast<int>(after.subjects.size()),
                 static_cast<int>(good.subjects.size()));
        QCOMPARE(static_cast<int>(after.lessons.size()),
                 static_cast<int>(good.lessons.size()));
        QCOMPARE(static_cast<int>(after.attendance.size()),
                 static_cast<int>(good.attendance.size()));
        QCOMPARE(qs(after.students[0].fullName),
                 QStringLiteral("Иванов Иван Иванович"));
    };

    DatabaseSnapshot bad = good;
    bad.teachers.push_back(TeacherData{
        1, "Петров Пётр Петрович", "Кафедра ИТ", "доцент"});
    expectRollback(bad);

    bad = good;
    bad.subjects.push_back(SubjectData{1, "Базы данных"});
    expectRollback(bad);

    bad = good;
    bad.subjects.push_back(SubjectData{2, "Операционные системы"});
    expectRollback(bad);

    bad = good;
    bad.students.push_back(StudentData{2, "   ", "25943"});
    expectRollback(bad);

    bad = good;
    bad.lessons.push_back(LessonData{
        2, "2026-12-08", "Операционные системы", "Лекция",
        LessonType::Lecture, "25943", 99});
    expectRollback(bad);

    bad = good;
    bad.attendance.push_back(AttendanceData{1, 1, AttendanceStatus::Present});
    expectRollback(bad);
}

void TestSqlite::saveDeleteFailuresRollBack() {
    // A trigger blocks deleting rows in one table at a time.
    const QStringList tables{QStringLiteral("attendance"), QStringLiteral("lessons"),
                             QStringLiteral("students"), QStringLiteral("teachers"),
                             QStringLiteral("subjects")};
    const DatabaseSnapshot good = sampleSnapshot();

    for (const QString& table : tables) {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString filePath = QDir(dir.path()).filePath(QStringLiteral("delete_fail.db"));
        const std::string path = filePath.toStdString();

        SqliteDataStorage storage(path);
        storage.save(good);

        QVERIFY(runSql(filePath, QStringLiteral("sqlite_delete_trigger"),
                       {QStringLiteral("CREATE TRIGGER fail_delete BEFORE DELETE ON %1 "
                                       "BEGIN SELECT RAISE(ABORT, 'delete blocked'); END")
                            .arg(table)}));

        QVERIFY_EXCEPTION_THROWN(storage.save(good), StorageException);

        const DatabaseSnapshot after = storage.load();
        QCOMPARE(static_cast<int>(after.teachers.size()), 1);
        QCOMPARE(static_cast<int>(after.students.size()), 1);
        QCOMPARE(static_cast<int>(after.subjects.size()), 1);
        QCOMPARE(static_cast<int>(after.lessons.size()), 1);
        QCOMPARE(static_cast<int>(after.attendance.size()), 1);
        QCOMPARE(qs(after.students[0].fullName), QStringLiteral("Иванов Иван Иванович"));
    }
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

void TestSqlite::loadRejectsInvalidStoredValues() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = QDir(dir.path()).filePath(QStringLiteral("invalid.db"));
    const std::string path = filePath.toStdString();

    SqliteDataStorage storage(path);
    storage.save(sampleSnapshot());

    QVERIFY(runSql(filePath, QStringLiteral("sqlite_invalid_status"),
                   {QStringLiteral("PRAGMA ignore_check_constraints = ON"),
                    QStringLiteral("UPDATE attendance SET status = 'late'")}));
    QVERIFY_EXCEPTION_THROWN(storage.load(), StorageException);

    storage.save(sampleSnapshot());
    QVERIFY(runSql(filePath, QStringLiteral("sqlite_invalid_type"),
                   {QStringLiteral("PRAGMA ignore_check_constraints = ON"),
                    QStringLiteral("UPDATE lessons SET type = 'exam'")}));
    QVERIFY_EXCEPTION_THROWN(storage.load(), StorageException);
}

void TestSqlite::schemaErrorThrows() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = QDir(dir.path()).filePath(QStringLiteral("bad_index.db"));
    const std::string path = filePath.toStdString();

    SqliteDataStorage storage(path);
    storage.save(sampleSnapshot());

    // The students table has no group_number column for the index.
    QVERIFY(runSql(filePath, QStringLiteral("sqlite_bad_index"),
                   {QStringLiteral("PRAGMA foreign_keys = OFF"),
                    QStringLiteral("DROP TABLE students"),
                    QStringLiteral("CREATE TABLE students (id INTEGER PRIMARY KEY)")}));
    QVERIFY_EXCEPTION_THROWN(storage.load(), StorageException);
}

void TestSqlite::loadFailsOnBrokenTables() {
    struct Case {
        QString name;
        QStringList statements;
    };
    const Case cases[] = {
        {QStringLiteral("bad_students.db"),
         {QStringLiteral("PRAGMA foreign_keys = OFF"),
          QStringLiteral("DROP TABLE students"),
          QStringLiteral("CREATE TABLE students (id INTEGER PRIMARY KEY, group_number TEXT)")}},
        {QStringLiteral("bad_teachers.db"),
         {QStringLiteral("DROP TABLE teachers"),
          QStringLiteral("CREATE TABLE teachers (id INTEGER PRIMARY KEY, full_name TEXT)")}},
        {QStringLiteral("bad_lessons.db"),
         {QStringLiteral("PRAGMA foreign_keys = OFF"),
          QStringLiteral("DROP TABLE lessons"),
          QStringLiteral("CREATE TABLE lessons (id INTEGER PRIMARY KEY, date TEXT, "
                         "discipline TEXT, topic TEXT, group_number TEXT, teacher_id INTEGER)")}}
    };

    for (const Case& item : cases) {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString filePath = QDir(dir.path()).filePath(item.name);
        const std::string path = filePath.toStdString();

        SqliteDataStorage storage(path);
        storage.save(sampleSnapshot());
        QVERIFY(runSql(filePath, QStringLiteral("sqlite_broken_table"), item.statements));
        QVERIFY_EXCEPTION_THROWN(storage.load(), StorageException);
    }
}

void TestSqlite::loadQueryErrorThrows() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString filePath = QDir(dir.path()).filePath(QStringLiteral("bad_schema.db"));
    const std::string path = filePath.toStdString();

    SqliteDataStorage storage(path);
    storage.save(sampleSnapshot());

    // The attendance table exists but has no status column.
    QVERIFY(runSql(filePath, QStringLiteral("sqlite_bad_schema"),
                   {QStringLiteral("DROP TABLE attendance"),
                    QStringLiteral("CREATE TABLE attendance ("
                                   "student_id INTEGER NOT NULL, "
                                   "lesson_id INTEGER NOT NULL)")}));
    QVERIFY_EXCEPTION_THROWN(storage.load(), StorageException);
}

QTEST_GUILESS_MAIN(TestSqlite)
#include "test_sqlite.moc"
