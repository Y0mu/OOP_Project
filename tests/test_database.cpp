#include "database/Database.h"

#include <gtest/gtest.h>
#include <QCoreApplication>
#include <QDate>
#include <QTemporaryDir>

using namespace attendance;

// Фикстура: каждый тест работает с новой временной базой данных.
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
    EXPECT_FALSE(db.addStudent(QStringLiteral("  "), QStringLiteral("101")));
    EXPECT_FALSE(db.lastError().isEmpty());
    EXPECT_FALSE(db.addStudent(QStringLiteral("Иванов"), QStringLiteral("")));
    EXPECT_FALSE(db.addTeacher(QStringLiteral(""), QStringLiteral("Кафедра"),
                               QStringLiteral("Доцент")));
    EXPECT_FALSE(db.addSubject(QString()));
    EXPECT_FALSE(db.addLesson(QStringLiteral("10.01.2024"), QStringLiteral("Математика"),
                              QString(), LessonType::Lecture, QStringLiteral("101"), 1));
    EXPECT_FALSE(db.addLesson(QStringLiteral("2024-01-10"), QStringLiteral("Математика"),
                              QString(), LessonType::Lecture, QStringLiteral("101"), 1));
}

TEST_F(DatabaseTest, CrudAndPersistence) {
    Database& db = Database::instance();
    const QString path = dir_.filePath(QStringLiteral("test.db"));
    ASSERT_TRUE(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
    ASSERT_TRUE(db.addStudent(QStringLiteral("Петров Пётр"), QStringLiteral("102")));
    EXPECT_EQ(db.groups(), (QStringList{QStringLiteral("101"), QStringLiteral("102")}));
    ASSERT_TRUE(db.addTeacher(QStringLiteral("Смирнов А.А."), QStringLiteral("Кафедра"),
                              QStringLiteral("Доцент")));
    ASSERT_TRUE(db.addSubject(QStringLiteral("Математика")));
    EXPECT_FALSE(db.addSubject(QStringLiteral("математика")));
    ASSERT_TRUE(db.addLesson(QStringLiteral("2024-01-10"), QStringLiteral("Математика"),
                             QStringLiteral("Пределы"), LessonType::Lecture,
                             QStringLiteral("101"), 1));
    EXPECT_TRUE(db.updateLesson(1, QStringLiteral("2024-01-11"), QStringLiteral("Математика"),
                                QStringLiteral("Пределы"), LessonType::Seminar,
                                QStringLiteral("101"), 1));
    EXPECT_TRUE(db.updateStudent(1, QStringLiteral("Иванов И.И."), QStringLiteral("101")));
    EXPECT_TRUE(db.updateTeacher(1, QStringLiteral("Смирнов Алексей"),
                                 QStringLiteral("Кафедра"), QStringLiteral("Профессор")));
    EXPECT_TRUE(db.updateSubject(1, QStringLiteral("Алгебра")));
    EXPECT_EQ(db.lessons()[0].discipline, QStringLiteral("Алгебра"));
    EXPECT_TRUE(db.lessons()[0].type == LessonType::Seminar);

    // Повторное открытие файла: данные должны сохраниться.
    ASSERT_TRUE(db.open(path));
    EXPECT_EQ(db.students().size(), 2);
    EXPECT_EQ(db.teachers().size(), 1);
    EXPECT_EQ(db.subjects().size(), 1);
    EXPECT_EQ(db.lessons().size(), 1);
    EXPECT_EQ(db.students()[0].fullName, QStringLiteral("Иванов И.И."));
    EXPECT_EQ(db.lessons()[0].discipline, QStringLiteral("Алгебра"));
}

TEST_F(DatabaseTest, AttendanceRules) {
    Database& db = Database::instance();
    ASSERT_TRUE(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
    ASSERT_TRUE(db.addStudent(QStringLiteral("Петров Пётр"), QStringLiteral("102")));
    ASSERT_TRUE(db.addTeacher(QStringLiteral("Смирнов"), QStringLiteral("Кафедра"),
                              QStringLiteral("Доцент")));
    ASSERT_TRUE(db.addLesson(QStringLiteral("2024-01-10"), QStringLiteral("Математика"),
                             QString(), LessonType::Lecture, QStringLiteral("101"), 1));
    // Студенту другой группы отметку поставить нельзя.
    EXPECT_FALSE(db.setAttendance(2, 1, AttendanceStatus::Present));
    EXPECT_FALSE(db.hasAttendance(2, 1));
    ASSERT_TRUE(db.setAttendance(1, 1, AttendanceStatus::Present));
    EXPECT_TRUE(db.hasAttendance(1, 1));
    EXPECT_TRUE(db.attendanceStatus(1, 1) == AttendanceStatus::Present);
    ASSERT_TRUE(db.setAttendance(1, 1, AttendanceStatus::AbsentUnexcused));
    EXPECT_TRUE(db.attendanceStatus(1, 1) == AttendanceStatus::AbsentUnexcused);
    EXPECT_TRUE(db.removeAttendance(1, 1));
    EXPECT_FALSE(db.hasAttendance(1, 1));
    EXPECT_FALSE(db.setAttendance(99, 1, AttendanceStatus::Present));
}

TEST_F(DatabaseTest, CascadeDelete) {
    Database& db = Database::instance();
    ASSERT_TRUE(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
    ASSERT_TRUE(db.addTeacher(QStringLiteral("Смирнов"), QStringLiteral("Кафедра"),
                              QStringLiteral("Доцент")));
    ASSERT_TRUE(db.addSubject(QStringLiteral("Математика")));
    ASSERT_TRUE(db.addLesson(QStringLiteral("2024-01-10"), QStringLiteral("Математика"),
                             QString(), LessonType::Lecture, QStringLiteral("101"), 1));
    ASSERT_TRUE(db.setAttendance(1, 1, AttendanceStatus::Present));
    EXPECT_FALSE(db.removeSubject(1));
    // Занятие в прошлом, поэтому преподавателя удалить можно;
    // занятие остаётся без преподавателя.
    EXPECT_TRUE(db.removeTeacher(1));
    EXPECT_TRUE(db.teachers().isEmpty());
    EXPECT_EQ(db.lessons()[0].teacherId, 0);
    EXPECT_TRUE(db.removeStudent(1));
    EXPECT_FALSE(db.hasAttendance(1, 1));
    EXPECT_TRUE(db.removeLesson(1));
    EXPECT_TRUE(db.removeSubject(1));
    EXPECT_FALSE(db.removeLesson(1));
}

TEST_F(DatabaseTest, TeacherWithPlannedLessonCannotBeRemoved) {
    Database& db = Database::instance();
    ASSERT_TRUE(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
    ASSERT_TRUE(db.addTeacher(QStringLiteral("Смирнов"), QStringLiteral("Кафедра"),
                              QStringLiteral("Доцент")));
    const QString today = QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"));
    ASSERT_TRUE(db.addLesson(today, QStringLiteral("Математика"), QString(),
                             LessonType::Lecture, QStringLiteral("101"), 1));
    // Занятие на текущую или будущую дату блокирует удаление преподавателя.
    EXPECT_FALSE(db.removeTeacher(1));
    EXPECT_EQ(db.teachers().size(), 1);
}

int main(int argc, char** argv) {
    QCoreApplication application(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
