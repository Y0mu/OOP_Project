#include "database/Database.h"

#include <QCoreApplication>
#include <QDate>
#include <QTemporaryDir>

#include <cstdio>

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
    {
        QTemporaryDir dir;
        CHECK(dir.isValid());
        Database& db = Database::instance();
        CHECK(db.open(dir.filePath(QStringLiteral("test.db"))));
        CHECK(!db.addStudent(QStringLiteral("  "), QStringLiteral("101")));
        CHECK(!db.lastError().isEmpty());
        CHECK(!db.addStudent(QStringLiteral("Иванов"), QStringLiteral("")));
        CHECK(!db.addTeacher(QStringLiteral(""), QStringLiteral("Кафедра"),
                             QStringLiteral("Доцент")));
        CHECK(!db.addSubject(QString()));
        CHECK(!db.addLesson(QStringLiteral("10.01.2024"), QStringLiteral("Математика"), QString(),
                            LessonType::Lecture, QStringLiteral("101"), 1));
        CHECK(!db.addLesson(QStringLiteral("2024-01-10"), QStringLiteral("Математика"), QString(),
                            LessonType::Lecture, QStringLiteral("101"), 1));
    }

    {
        QTemporaryDir dir;
        CHECK(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("test.db"));
        Database& db = Database::instance();
        CHECK(db.open(path));
        CHECK(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
        CHECK(db.addStudent(QStringLiteral("Петров Пётр"), QStringLiteral("102")));
        CHECK(db.groups() == (QStringList{QStringLiteral("101"), QStringLiteral("102")}));
        CHECK(db.addTeacher(QStringLiteral("Смирнов А.А."), QStringLiteral("Кафедра"),
                            QStringLiteral("Доцент")));
        CHECK(db.addSubject(QStringLiteral("Математика")));
        CHECK(!db.addSubject(QStringLiteral("математика")));
        CHECK(db.addLesson(QStringLiteral("2024-01-10"), QStringLiteral("Математика"),
                           QStringLiteral("Пределы"), LessonType::Lecture,
                           QStringLiteral("101"), 1));
        CHECK(db.updateLesson(1, QStringLiteral("2024-01-11"), QStringLiteral("Математика"),
                              QStringLiteral("Пределы"), LessonType::Seminar,
                              QStringLiteral("101"), 1));
        CHECK(db.updateStudent(1, QStringLiteral("Иванов И.И."), QStringLiteral("101")));
        CHECK(db.updateTeacher(1, QStringLiteral("Смирнов Алексей"), QStringLiteral("Кафедра"),
                               QStringLiteral("Профессор")));
        CHECK(db.updateSubject(1, QStringLiteral("Алгебра")));
        CHECK(db.lessons()[0].discipline == QStringLiteral("Алгебра"));
        CHECK(db.lessons()[0].type == LessonType::Seminar);
        // Reopen the same file: data must survive.
        CHECK(db.open(path));
        CHECK(db.students().size() == 2);
        CHECK(db.teachers().size() == 1);
        CHECK(db.subjects().size() == 1);
        CHECK(db.lessons().size() == 1);
        CHECK(db.students()[0].fullName == QStringLiteral("Иванов И.И."));
        CHECK(db.lessons()[0].discipline == QStringLiteral("Алгебра"));
    }

    {
        QTemporaryDir dir;
        CHECK(dir.isValid());
        Database& db = Database::instance();
        CHECK(db.open(dir.filePath(QStringLiteral("test.db"))));
        CHECK(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
        CHECK(db.addStudent(QStringLiteral("Петров Пётр"), QStringLiteral("102")));
        CHECK(db.addTeacher(QStringLiteral("Смирнов"), QStringLiteral("Кафедра"),
                            QStringLiteral("Доцент")));
        CHECK(db.addLesson(QStringLiteral("2024-01-10"), QStringLiteral("Математика"), QString(),
                           LessonType::Lecture, QStringLiteral("101"), 1));
        // A student from another group cannot be marked.
        CHECK(!db.setAttendance(2, 1, AttendanceStatus::Present));
        CHECK(!db.hasAttendance(2, 1));
        CHECK(db.setAttendance(1, 1, AttendanceStatus::Present));
        CHECK(db.hasAttendance(1, 1));
        CHECK(db.attendanceStatus(1, 1) == AttendanceStatus::Present);
        CHECK(db.setAttendance(1, 1, AttendanceStatus::AbsentUnexcused));
        CHECK(db.attendanceStatus(1, 1) == AttendanceStatus::AbsentUnexcused);
        CHECK(db.removeAttendance(1, 1));
        CHECK(!db.hasAttendance(1, 1));
        CHECK(!db.setAttendance(99, 1, AttendanceStatus::Present));
    }

    {
        QTemporaryDir dir;
        CHECK(dir.isValid());
        Database& db = Database::instance();
        CHECK(db.open(dir.filePath(QStringLiteral("test.db"))));
        CHECK(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
        CHECK(db.addTeacher(QStringLiteral("Смирнов"), QStringLiteral("Кафедра"),
                            QStringLiteral("Доцент")));
        CHECK(db.addSubject(QStringLiteral("Математика")));
        CHECK(db.addLesson(QStringLiteral("2024-01-10"), QStringLiteral("Математика"), QString(),
                           LessonType::Lecture, QStringLiteral("101"), 1));
        CHECK(db.setAttendance(1, 1, AttendanceStatus::Present));
        CHECK(!db.removeSubject(1));
        // The only lesson is in the past, so the teacher can be deleted;
        // the lesson stays with no teacher.
        CHECK(db.removeTeacher(1));
        CHECK(db.teachers().isEmpty());
        CHECK(db.lessons()[0].teacherId == 0);
        CHECK(db.removeStudent(1));
        CHECK(!db.hasAttendance(1, 1));
        CHECK(db.removeLesson(1));
        CHECK(db.removeSubject(1));
        CHECK(!db.removeLesson(1));
    }

    {
        QTemporaryDir dir;
        CHECK(dir.isValid());
        Database& db = Database::instance();
        CHECK(db.open(dir.filePath(QStringLiteral("test.db"))));
        CHECK(db.addStudent(QStringLiteral("Иванов Иван"), QStringLiteral("101")));
        CHECK(db.addTeacher(QStringLiteral("Смирнов"), QStringLiteral("Кафедра"),
                            QStringLiteral("Доцент")));
        const QString today = QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"));
        CHECK(db.addLesson(today, QStringLiteral("Математика"), QString(), LessonType::Lecture,
                           QStringLiteral("101"), 1));
        // A lesson today or in the future blocks teacher removal.
        CHECK(!db.removeTeacher(1));
        CHECK(db.teachers().size() == 1);
    }

    if (failures == 0) std::printf("test_database: OK\n");
    return failures == 0 ? 0 : 1;
}
