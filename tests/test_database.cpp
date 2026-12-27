#include "database/Database.h"

#include <gtest/gtest.h>
#include <QCoreApplication>
#include <QDate>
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

int main(int argc, char** argv) {
    QCoreApplication application(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}