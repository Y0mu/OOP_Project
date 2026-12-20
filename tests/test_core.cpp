#include "database/Database.h"
#include "report/GroupReport.h"

#include <gtest/gtest.h>
#include <QCoreApplication>
#include <QTemporaryDir>

using namespace attendance;

// Фикстура: перед каждым тестом открываем новую временную базу,
// чтобы тесты не мешали друг другу.
class CoreTest : public ::testing::Test {
protected:
    void SetUp() override {
        ASSERT_TRUE(dir_.isValid());
        ASSERT_TRUE(Database::instance().open(dir_.filePath(QStringLiteral("report.db"))));
    }

    QTemporaryDir dir_;
};

TEST(EnumTest, RoundTrip) {
    // В строку и обратно — тип занятия.
    EXPECT_TRUE(lessonTypeFromString(toString(LessonType::Lecture)) == LessonType::Lecture);
    EXPECT_TRUE(lessonTypeFromString(toString(LessonType::Seminar)) == LessonType::Seminar);
    EXPECT_TRUE(lessonTypeFromString(toString(LessonType::Laboratory)) == LessonType::Laboratory);
    // Пробелы и регистр не важны.
    EXPECT_TRUE(lessonTypeFromString(QStringLiteral(" LECTURE ")) == LessonType::Lecture);
    EXPECT_EQ(toRussian(LessonType::Laboratory), QStringLiteral("Лабораторная"));

    // В строку и обратно — статус посещаемости.
    EXPECT_TRUE(attendanceStatusFromString(toString(AttendanceStatus::Present)) ==
                AttendanceStatus::Present);
    EXPECT_TRUE(attendanceStatusFromString(toString(AttendanceStatus::AbsentExcused)) ==
                AttendanceStatus::AbsentExcused);
    EXPECT_TRUE(attendanceStatusFromString(toString(AttendanceStatus::AbsentUnexcused)) ==
                AttendanceStatus::AbsentUnexcused);
    EXPECT_TRUE(attendanceStatusFromString(QStringLiteral("excused")) ==
                AttendanceStatus::AbsentExcused);
}

TEST(EnumTest, RejectsUnknown) {
    // Неизвестные значения должны вызывать исключение.
    EXPECT_THROW(lessonTypeFromString(QStringLiteral("exam")), std::invalid_argument);
    EXPECT_THROW(attendanceStatusFromString(QStringLiteral("late")), std::invalid_argument);
}

TEST_F(CoreTest, EmptyGroupReport) {
    // В пустой базе отчёт по группе пустой, процент равен нулю.
    const GroupReport report = buildGroupReport(Database::instance(), QStringLiteral("101"));
    EXPECT_TRUE(report.lessons.isEmpty());
    EXPECT_TRUE(report.rows.isEmpty());
    EXPECT_DOUBLE_EQ(report.total.percent(), 0.0);
}

TEST_F(CoreTest, ReportCountsAttendance) {
    Database& db = Database::instance();
    ASSERT_TRUE(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
    ASSERT_TRUE(db.addStudent(QStringLiteral("Петров Пётр"), QStringLiteral("101")));
    ASSERT_TRUE(db.addStudent(QStringLiteral("Сидоров Сидор"), QStringLiteral("102")));
    ASSERT_TRUE(db.addTeacher(QStringLiteral("Смирнов А.А."), QStringLiteral("Кафедра"),
                              QStringLiteral("Доцент")));

    const int ivanov = db.students()[0].id;
    const int petrov = db.students()[1].id;

    ASSERT_TRUE(db.addLesson(QStringLiteral("2024-01-10"), QStringLiteral("Математика"), QString(),
                             LessonType::Lecture, QStringLiteral("101"), 1));
    ASSERT_TRUE(db.addLesson(QStringLiteral("2024-01-12"), QStringLiteral("Математика"), QString(),
                             LessonType::Seminar, QStringLiteral("101"), 1));
    ASSERT_TRUE(db.addLesson(QStringLiteral("2024-01-15"), QStringLiteral("Математика"), QString(),
                             LessonType::Lecture, QStringLiteral("102"), 1));

    ASSERT_TRUE(db.setAttendance(ivanov, 1, AttendanceStatus::Present));
    ASSERT_TRUE(db.setAttendance(ivanov, 2, AttendanceStatus::AbsentExcused));
    ASSERT_TRUE(db.setAttendance(petrov, 1, AttendanceStatus::AbsentUnexcused));

    const GroupReport report = buildGroupReport(db, QStringLiteral("101"));
    ASSERT_EQ(report.lessons.size(), 2);
    ASSERT_EQ(report.rows.size(), 2);

    // Иванов: одно присутствие и один уважительный пропуск — 50%.
    EXPECT_EQ(report.rows[0].student.fullName, QStringLiteral("Иванов Иван"));
    EXPECT_EQ(report.rows[0].stats.lessons, 2);
    EXPECT_EQ(report.rows[0].stats.present, 1);
    EXPECT_EQ(report.rows[0].stats.excused, 1);
    EXPECT_EQ(report.rows[0].stats.unexcused, 0);
    EXPECT_DOUBLE_EQ(report.rows[0].stats.percent(), 50.0);

    // Петров: одно занятие без отметки считается неуважительным пропуском.
    EXPECT_EQ(report.rows[1].student.fullName, QStringLiteral("Петров Пётр"));
    EXPECT_EQ(report.rows[1].stats.present, 0);
    EXPECT_EQ(report.rows[1].stats.unexcused, 2);
    EXPECT_DOUBLE_EQ(report.rows[1].stats.percent(), 0.0);

    // Общий итог по группе.
    EXPECT_EQ(report.total.lessons, 4);
    EXPECT_EQ(report.total.present, 1);
    EXPECT_EQ(report.total.excused, 1);
    EXPECT_EQ(report.total.unexcused, 2);
    EXPECT_DOUBLE_EQ(report.total.percent(), 25.0);
}

int main(int argc, char** argv) {
    QCoreApplication application(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}