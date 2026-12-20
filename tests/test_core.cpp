#include "database/Database.h"
#include "report/GroupReport.h"

#include <QCoreApplication>
#include <QTemporaryDir>

#include <cstdio>
#include <stdexcept>

using namespace attendance;

static int failures = 0;
#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            ++failures;                                                      \
        }                                                                    \
    } while (false)

int main(int argc, char* argv[]) {
    QCoreApplication application(argc, argv);
    CHECK(lessonTypeFromString(toString(LessonType::Lecture)) == LessonType::Lecture);
    CHECK(lessonTypeFromString(toString(LessonType::Seminar)) == LessonType::Seminar);
    CHECK(lessonTypeFromString(toString(LessonType::Laboratory)) == LessonType::Laboratory);
    CHECK(lessonTypeFromString(QStringLiteral(" LECTURE ")) == LessonType::Lecture);
    CHECK(toRussian(LessonType::Laboratory) == QStringLiteral("Лабораторная"));
    CHECK(attendanceStatusFromString(toString(AttendanceStatus::Present)) ==
          AttendanceStatus::Present);
    CHECK(attendanceStatusFromString(toString(AttendanceStatus::AbsentExcused)) ==
          AttendanceStatus::AbsentExcused);
    CHECK(attendanceStatusFromString(toString(AttendanceStatus::AbsentUnexcused)) ==
          AttendanceStatus::AbsentUnexcused);
    CHECK(attendanceStatusFromString(QStringLiteral("excused")) ==
          AttendanceStatus::AbsentExcused);

    bool thrown = false;
    try {
        lessonTypeFromString(QStringLiteral("exam"));
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
    thrown = false;
    try {
        attendanceStatusFromString(QStringLiteral("late"));
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);

    {
        QTemporaryDir dir;
        CHECK(dir.isValid());
        Database& db = Database::instance();
        CHECK(db.open(dir.filePath(QStringLiteral("report.db"))));
        const GroupReport report = buildGroupReport(db, QStringLiteral("101"));
        CHECK(report.lessons.isEmpty());
        CHECK(report.rows.isEmpty());
        CHECK(report.total.percent() == 0.0);
    }

    {
        QTemporaryDir dir;
        CHECK(dir.isValid());
        Database& db = Database::instance();
        CHECK(db.open(dir.filePath(QStringLiteral("report.db"))));
        CHECK(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
        CHECK(db.addStudent(QStringLiteral("Петров Пётр"), QStringLiteral("101")));
        CHECK(db.addStudent(QStringLiteral("Сидоров Сидор"), QStringLiteral("102")));
        CHECK(db.addTeacher(QStringLiteral("Смирнов А.А."), QStringLiteral("Кафедра"),
                            QStringLiteral("Доцент")));
        const int ivanov = db.students()[0].id;
        const int petrov = db.students()[1].id;
        CHECK(db.addLesson(QStringLiteral("2024-01-10"), QStringLiteral("Математика"), QString(),
                           LessonType::Lecture, QStringLiteral("101"), 1));
        CHECK(db.addLesson(QStringLiteral("2024-01-12"), QStringLiteral("Математика"), QString(),
                           LessonType::Seminar, QStringLiteral("101"), 1));
        CHECK(db.addLesson(QStringLiteral("2024-01-15"), QStringLiteral("Математика"), QString(),
                           LessonType::Lecture, QStringLiteral("102"), 1));
        CHECK(db.setAttendance(ivanov, 1, AttendanceStatus::Present));
        CHECK(db.setAttendance(ivanov, 2, AttendanceStatus::AbsentExcused));
        CHECK(db.setAttendance(petrov, 1, AttendanceStatus::AbsentUnexcused));

        const GroupReport report = buildGroupReport(db, QStringLiteral("101"));
        CHECK(report.lessons.size() == 2);
        CHECK(report.rows.size() == 2);
        CHECK(report.rows[0].student.fullName == QStringLiteral("Иванов Иван"));
        CHECK(report.rows[0].stats.lessons == 2);
        CHECK(report.rows[0].stats.present == 1);
        CHECK(report.rows[0].stats.excused == 1);
        CHECK(report.rows[0].stats.unexcused == 0);
        CHECK(report.rows[0].stats.percent() == 50.0);
        // No mark on the second lesson counts as an unexcused absence.
        CHECK(report.rows[1].student.fullName == QStringLiteral("Петров Пётр"));
        CHECK(report.rows[1].stats.present == 0);
        CHECK(report.rows[1].stats.unexcused == 2);
        CHECK(report.rows[1].stats.percent() == 0.0);
        CHECK(report.total.lessons == 4);
        CHECK(report.total.present == 1);
        CHECK(report.total.excused == 1);
        CHECK(report.total.unexcused == 2);
        CHECK(report.total.percent() == 25.0);
    }

    if (failures == 0) std::printf("test_core: OK\n");
    return failures == 0 ? 0 : 1;
}
