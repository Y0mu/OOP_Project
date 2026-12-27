#include "database/Database.h"

#include <gtest/gtest.h>
#include <QCoreApplication>
#include <QDate>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>

using namespace attendance;

// Фикстура: каждый тест работает со своей временной базой данных.
class DatabaseTest : public ::testing::Test {
protected:
    void SetUp() override {
        ASSERT_TRUE(dir_.isValid());
        ASSERT_TRUE(Database::instance().open(dir_.filePath(QStringLiteral("test.db"))));
    }

    QTemporaryDir dir_;
};

TEST_F(DatabaseTest, ValidatesInput) {
    Database& db = Database::instance();

    // Пустые ФИО и группа не принимаются.
    EXPECT_FALSE(db.addStudent(QStringLiteral("  "), QStringLiteral("101")));
    EXPECT_FALSE(db.lastError().isEmpty());
    EXPECT_FALSE(db.addStudent(QStringLiteral("Иванов"), QStringLiteral("")));

    // Пустое название предмета тоже не принимается.
    EXPECT_FALSE(db.addSubject(QString()));

    // Дата не в формате ДД.ММ.ГГГГ, пустые предмет и группа не принимаются.
    EXPECT_FALSE(db.addLesson(QStringLiteral("10/01/2024"), QStringLiteral("Математика"),
                              LessonType::Lecture, QStringLiteral("101")));
    EXPECT_FALSE(db.addLesson(QStringLiteral("10.01.2024"), QString(),
                              LessonType::Lecture, QStringLiteral("101")));
    EXPECT_FALSE(db.addLesson(QStringLiteral("10.01.2024"), QStringLiteral("Математика"),
                              LessonType::Lecture, QString()));
}

TEST_F(DatabaseTest, CrudAndPersistence) {
    Database& db = Database::instance();
    const QString path = dir_.filePath(QStringLiteral("test.db"));

    // Добавляем данные всех видов.
    ASSERT_TRUE(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
    ASSERT_TRUE(db.addStudent(QStringLiteral("Петров Пётр"), QStringLiteral("102")));
    EXPECT_EQ(db.groups(), (QStringList{QStringLiteral("101"), QStringLiteral("102")}));
    ASSERT_TRUE(db.addSubject(QStringLiteral("Математика")));
    // Предмет с таким же названием в другом регистре добавить нельзя.
    EXPECT_FALSE(db.addSubject(QStringLiteral("математика")));
    ASSERT_TRUE(db.addLesson(QStringLiteral("10.01.2024"), QStringLiteral("Математика"),
                             LessonType::Seminar, QStringLiteral("101")));

    // Изменяем записи.
    EXPECT_TRUE(db.updateStudent(1, QStringLiteral("Иванов И.И."), QStringLiteral("101")));
    EXPECT_TRUE(db.updateSubject(1, QStringLiteral("Алгебра")));

    // После переименования предмета обновилось и название в занятии.
    EXPECT_EQ(db.lessons()[0].discipline, QStringLiteral("Алгебра"));
    EXPECT_TRUE(db.lessons()[0].type == LessonType::Seminar);

    // Открываем файл заново: все данные должны сохраниться.
    ASSERT_TRUE(db.open(path));
    EXPECT_EQ(db.students().size(), 2);
    EXPECT_EQ(db.subjects().size(), 1);
    EXPECT_EQ(db.lessons().size(), 1);
    EXPECT_EQ(db.students()[0].fullName, QStringLiteral("Иванов И.И."));
    EXPECT_EQ(db.lessons()[0].discipline, QStringLiteral("Алгебра"));
    // В базе дата хранится в формате ГГГГ-ММ-ДД.
    EXPECT_EQ(db.lessons()[0].date, QStringLiteral("2024-01-10"));
}

TEST_F(DatabaseTest, AttendanceRules) {
    Database& db = Database::instance();
    ASSERT_TRUE(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
    ASSERT_TRUE(db.addStudent(QStringLiteral("Петров Пётр"), QStringLiteral("102")));
    ASSERT_TRUE(db.addLesson(QStringLiteral("10.01.2024"), QStringLiteral("Математика"),
                             LessonType::Lecture, QStringLiteral("101")));

    // Студенту другой группы отметку поставить нельзя.
    EXPECT_FALSE(db.setAttendance(2, 1, AttendanceStatus::Present));
    EXPECT_FALSE(db.hasAttendance(2, 1));

    // Своему студенту отметка ставится, меняется и удаляется.
    ASSERT_TRUE(db.setAttendance(1, 1, AttendanceStatus::Present));
    EXPECT_TRUE(db.hasAttendance(1, 1));
    EXPECT_TRUE(db.attendanceStatus(1, 1) == AttendanceStatus::Present);

    ASSERT_TRUE(db.setAttendance(1, 1, AttendanceStatus::AbsentUnexcused));
    EXPECT_TRUE(db.attendanceStatus(1, 1) == AttendanceStatus::AbsentUnexcused);

    EXPECT_TRUE(db.removeAttendance(1, 1));
    EXPECT_FALSE(db.hasAttendance(1, 1));

    // Несуществующему студенту отметку не поставить.
    EXPECT_FALSE(db.setAttendance(99, 1, AttendanceStatus::Present));
}

TEST_F(DatabaseTest, CascadeDelete) {
    Database& db = Database::instance();
    ASSERT_TRUE(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
    ASSERT_TRUE(db.addSubject(QStringLiteral("Математика")));
    ASSERT_TRUE(db.addSubject(QStringLiteral("Физика")));
    ASSERT_TRUE(db.addLesson(QStringLiteral("10.01.2024"), QStringLiteral("Математика"),
                             LessonType::Lecture, QStringLiteral("101")));
    ASSERT_TRUE(db.setAttendance(1, 1, AttendanceStatus::Present));

    // Предмет используется в занятии, поэтому удалить его нельзя.
    // Неиспользуемый предмет удалить можно.
    EXPECT_FALSE(db.removeSubject(1));
    EXPECT_TRUE(db.removeSubject(2));

    // Вместе со студентом удаляется его отметка.
    EXPECT_TRUE(db.removeStudent(1));
    EXPECT_FALSE(db.hasAttendance(1, 1));
}

TEST_F(DatabaseTest, RejectsFutureLessonDate) {
    Database& db = Database::instance();
    ASSERT_TRUE(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));

    const QString today = QDate::currentDate().toString(QStringLiteral("dd.MM.yyyy"));
    const QString tomorrow =
        QDate::currentDate().addDays(1).toString(QStringLiteral("dd.MM.yyyy"));

    // Занятие на сегодня создать можно, на будущую дату — нельзя.
    ASSERT_TRUE(db.addLesson(today, QStringLiteral("Математика"), LessonType::Lecture,
                             QStringLiteral("101")));
    EXPECT_FALSE(db.addLesson(tomorrow, QStringLiteral("Математика"), LessonType::Lecture,
                              QStringLiteral("101")));
    EXPECT_FALSE(db.lastError().isEmpty());
    EXPECT_EQ(db.lessons().size(), 1);
}

TEST(DatabaseMigrationTest, RebuildsOldLessonsTable) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("old.db"));

    // Создаём базу со старой схемой: у занятия были тема и преподаватель.
    {
        QSqlDatabase old = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                      QStringLiteral("old"));
        old.setDatabaseName(path);
        ASSERT_TRUE(old.open());
        QSqlQuery query(old);
        ASSERT_TRUE(query.exec(QStringLiteral(
            "CREATE TABLE teachers (id INTEGER PRIMARY KEY, full_name TEXT NOT NULL,"
            " department TEXT NOT NULL, position TEXT NOT NULL)")));
        ASSERT_TRUE(query.exec(QStringLiteral(
            "CREATE TABLE students (id INTEGER PRIMARY KEY, full_name TEXT NOT NULL,"
            " group_number TEXT NOT NULL)")));
        ASSERT_TRUE(query.exec(QStringLiteral(
            "CREATE TABLE subjects (id INTEGER PRIMARY KEY, name TEXT NOT NULL)")));
        ASSERT_TRUE(query.exec(QStringLiteral(
            "CREATE TABLE lessons (id INTEGER PRIMARY KEY, date TEXT NOT NULL,"
            " discipline TEXT NOT NULL, topic TEXT NOT NULL, type TEXT NOT NULL,"
            " group_number TEXT NOT NULL, teacher_id INTEGER)")));
        ASSERT_TRUE(query.exec(QStringLiteral(
            "CREATE TABLE attendance (student_id INTEGER NOT NULL, lesson_id INTEGER NOT NULL,"
            " status TEXT NOT NULL, PRIMARY KEY (student_id, lesson_id))")));
        ASSERT_TRUE(query.exec(QStringLiteral(
            "INSERT INTO teachers (id, full_name, department, position)"
            " VALUES (1, 'Иванов', 'Кафедра', 'Доцент')")));
        ASSERT_TRUE(query.exec(QStringLiteral(
            "INSERT INTO students (id, full_name, group_number) VALUES (1, 'Петров', '101')")));
        ASSERT_TRUE(query.exec(QStringLiteral(
            "INSERT INTO subjects (id, name) VALUES (1, 'Математика')")));
        ASSERT_TRUE(query.exec(QStringLiteral(
            "INSERT INTO lessons (id, date, discipline, topic, type, group_number, teacher_id)"
            " VALUES (1, '2024-01-10', 'Математика', 'Тема', 'lecture', '101', 1)")));
        ASSERT_TRUE(query.exec(QStringLiteral(
            "INSERT INTO attendance (student_id, lesson_id, status) VALUES (1, 1, 'present')")));
    }
    QSqlDatabase::removeDatabase(QStringLiteral("old"));

    Database& db = Database::instance();
    ASSERT_TRUE(db.open(path));
    ASSERT_EQ(db.lessons().size(), 1);
    EXPECT_EQ(db.lessons()[0].discipline, QStringLiteral("Математика"));
    EXPECT_EQ(db.lessons()[0].group, QStringLiteral("101"));
    EXPECT_TRUE(db.lessons()[0].type == LessonType::Lecture);
    EXPECT_TRUE(db.hasAttendance(1, 1));

    // После миграции занятие сохраняется уже без столбцов topic и teacher_id.
    EXPECT_TRUE(db.addLesson(QStringLiteral("11.01.2024"), QStringLiteral("Математика"),
                             LessonType::Seminar, QStringLiteral("101")));

    // Таблицы преподавателей в базе больше нет.
    {
        QSqlDatabase verify = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                        QStringLiteral("verify"));
        verify.setDatabaseName(path);
        ASSERT_TRUE(verify.open());
        QSqlQuery query(verify);
        ASSERT_TRUE(query.exec(QStringLiteral(
            "SELECT count(*) FROM sqlite_master WHERE type='table' AND name='teachers'")));
        ASSERT_TRUE(query.next());
        EXPECT_EQ(query.value(0).toInt(), 0);
    }
    QSqlDatabase::removeDatabase(QStringLiteral("verify"));
}

int main(int argc, char** argv) {
    QCoreApplication application(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}