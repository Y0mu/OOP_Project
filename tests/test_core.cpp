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
    // В пустой базе строк отчёта нет.
    const QVector<GroupReportRow> rows = buildGroupReport(Database::instance(),
                                                          QStringLiteral("101"),
                                                          QStringLiteral("Математика"));
    EXPECT_TRUE(rows.isEmpty());
}

TEST_F(CoreTest, ReportCountsAttendance) {
    Database& db = Database::instance();
    ASSERT_TRUE(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
    ASSERT_TRUE(db.addStudent(QStringLiteral("Петров Пётр"), QStringLiteral("101")));
    ASSERT_TRUE(db.addStudent(QStringLiteral("Сидоров Сидор"), QStringLiteral("102")));

    const int ivanov = db.students()[0].id;
    const int petrov = db.students()[1].id;

    ASSERT_TRUE(db.addLesson(QStringLiteral("10.01.2024"), QStringLiteral("Математика"),
                             LessonType::Lecture, QStringLiteral("101")));
    ASSERT_TRUE(db.addLesson(QStringLiteral("12.01.2024"), QStringLiteral("Математика"),
                             LessonType::Seminar, QStringLiteral("101")));
    ASSERT_TRUE(db.addLesson(QStringLiteral("15.01.2024"), QStringLiteral("Математика"),
                             LessonType::Lecture, QStringLiteral("102")));
    // Занятие по другому предмету в отчёт по математике не попадает.
    ASSERT_TRUE(db.addLesson(QStringLiteral("16.01.2024"), QStringLiteral("Физика"),
                             LessonType::Lecture, QStringLiteral("101")));

    ASSERT_TRUE(db.setAttendance(ivanov, 1, AttendanceStatus::Present));
    ASSERT_TRUE(db.setAttendance(ivanov, 2, AttendanceStatus::AbsentExcused));
    ASSERT_TRUE(db.setAttendance(petrov, 1, AttendanceStatus::AbsentUnexcused));

    const QVector<GroupReportRow> rows = buildGroupReport(db, QStringLiteral("101"),
                                                          QStringLiteral("Математика"));
    ASSERT_EQ(rows.size(), 2);

    // Иванов: одно присутствие и один уважительный пропуск — 50%.
    EXPECT_EQ(rows[0].student.fullName, QStringLiteral("Иванов Иван"));
    EXPECT_EQ(rows[0].stats.lessons, 2);
    EXPECT_EQ(rows[0].stats.present, 1);
    EXPECT_EQ(rows[0].stats.excused, 1);
    EXPECT_EQ(rows[0].stats.unexcused, 0);
    EXPECT_DOUBLE_EQ(rows[0].stats.percent(), 50.0);

    // Петров: одно занятие без отметки считается неуважительным пропуском.
    EXPECT_EQ(rows[1].student.fullName, QStringLiteral("Петров Пётр"));
    EXPECT_EQ(rows[1].stats.lessons, 2);
    EXPECT_EQ(rows[1].stats.present, 0);
    EXPECT_EQ(rows[1].stats.unexcused, 2);
    EXPECT_DOUBLE_EQ(rows[1].stats.percent(), 0.0);
}

int main(int argc, char** argv) {
    QCoreApplication application(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}