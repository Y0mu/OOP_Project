#include <QtTest/QtTest>

#include "core/Exceptions.h"
#include "core/TextUtils.h"
#include "database/DatabaseManager.h"
#include "domain/Lesson.h"
#include "domain/Student.h"
#include "domain/Teacher.h"
#include "report/ReportStrategies.h"
#include "report/ReportUtils.h"

#include <memory>
#include <vector>

using namespace attendance;

namespace {

QString qs(const std::string& value) {
    return QString::fromStdString(value);
}

} // namespace

class TestReports : public QObject {
    Q_OBJECT

private slots:
    void init();

    void statisticsAndPercent();
    void subjectStatisticsSkipExcused();
    void groupQueriesAndSorting();
    void sameDateLessonsSortedById();
    void periodText();
    void groupStrategy();
    void emptyPeriods();
    void studentStrategy();
    void lessonStrategy();
    void lessonWithoutStudents();
    void lessonWithExcusedAndEmptyTopic();
    void strategyValidation();

private:
    std::shared_ptr<Teacher> teacher_;
    std::shared_ptr<Student> abramova_;
    std::shared_ptr<Student> yakovlev_;
    std::shared_ptr<Student> borisov_;
    std::shared_ptr<Lesson> osLecture_;
    std::shared_ptr<Lesson> osLab_;
    std::shared_ptr<Lesson> dbSeminar_;
    std::shared_ptr<Lesson> otherGroup_;
};

void TestReports::init() {
    auto& database = DatabaseManager::getInstance();
    database.clear();

    teacher_ = database.addTeacher(
        "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор");
    database.addSubject("Операционные системы");
    database.addSubject("Теория баз данных SQL");

    abramova_ = database.addStudent("Абрамова Мария Сергеевна", "25943");
    yakovlev_ = database.addStudent("Яковлев Антон Ильич", "25943");
    borisov_ = database.addStudent("Борисов Иван Петрович", "25942");

    osLecture_ = database.addLesson(
        "2026-12-01", "Операционные системы", "Введение",
        LessonType::Lecture, "25943", teacher_->getId());
    osLab_ = database.addLesson(
        "2026-12-03", "Операционные системы", "Процессы",
        LessonType::Laboratory, "25943", teacher_->getId());
    dbSeminar_ = database.addLesson(
        "2026-12-08", "Теория баз данных SQL", "SQL-запросы",
        LessonType::Seminar, "25943", teacher_->getId());
    otherGroup_ = database.addLesson(
        "2026-12-02", "Операционные системы", "Введение",
        LessonType::Lecture, "25942", teacher_->getId());

    database.markAttendance(abramova_->getId(), osLecture_->getId(),
                            AttendanceStatus::Present);
    database.markAttendance(abramova_->getId(), osLab_->getId(),
                            AttendanceStatus::AbsentExcused);
    // The seminar has no mark for Abramova on purpose.

    database.markAttendance(yakovlev_->getId(), osLecture_->getId(),
                            AttendanceStatus::Present);
    database.markAttendance(yakovlev_->getId(), osLab_->getId(),
                            AttendanceStatus::Present);
    database.markAttendance(yakovlev_->getId(), dbSeminar_->getId(),
                            AttendanceStatus::AbsentUnexcused);
}

void TestReports::statisticsAndPercent() {
    auto& database = DatabaseManager::getInstance();
    const auto lessons = lessonsOfGroup(database, "25943", "", "");
    QCOMPARE(static_cast<int>(lessons.size()), 3);

    const AttendanceStats abramova =
        collectStatistics(database, *abramova_, lessons);
    QCOMPARE(abramova.totalLessons, 3);
    QCOMPARE(abramova.present, 1);
    QCOMPARE(abramova.excused, 1);
    // A lesson without a mark counts as an unexcused absence.
    QCOMPARE(abramova.unexcused, 1);
    QVERIFY(!database.hasAttendance(abramova_->getId(), dbSeminar_->getId()));
    QCOMPARE(qs(text::formatDouble(abramova.attendancePercent())),
             QStringLiteral("33.33"));

    const AttendanceStats yakovlev =
        collectStatistics(database, *yakovlev_, lessons);
    QCOMPARE(yakovlev.totalLessons, 3);
    QCOMPARE(yakovlev.present, 2);
    QCOMPARE(yakovlev.excused, 0);
    QCOMPARE(yakovlev.unexcused, 1);
    QCOMPARE(qs(text::formatDouble(yakovlev.attendancePercent())),
             QStringLiteral("66.67"));

    const AttendanceStats empty;
    QVERIFY(empty.attendancePercent() == 0.0);
}

void TestReports::subjectStatisticsSkipExcused() {
    auto& database = DatabaseManager::getInstance();
    const std::vector<std::shared_ptr<Lesson>> osLessons{osLecture_, osLab_};

    // Just like the statement: only unexcused misses count as misses.
    const AttendanceStats abramova =
        collectStatistics(database, *abramova_, osLessons);
    QCOMPARE(abramova.totalLessons, 2);
    QCOMPARE(abramova.present, 1);
    QCOMPARE(abramova.excused, 1);
    QCOMPARE(abramova.unexcused, 0);
    QCOMPARE(qs(text::formatDouble(abramova.attendancePercent())),
             QStringLiteral("50.00"));

    const AttendanceStats yakovlev =
        collectStatistics(database, *yakovlev_, osLessons);
    QCOMPARE(yakovlev.totalLessons, 2);
    QCOMPARE(yakovlev.present, 2);
    QCOMPARE(yakovlev.unexcused, 0);
    QCOMPARE(qs(text::formatDouble(yakovlev.attendancePercent())),
             QStringLiteral("100.00"));

    const std::vector<std::shared_ptr<Lesson>> borisovLessons{otherGroup_};
    const AttendanceStats borisov =
        collectStatistics(database, *borisov_, borisovLessons);
    QCOMPARE(borisov.totalLessons, 1);
    QCOMPARE(borisov.unexcused, 1);
    QVERIFY(borisov.attendancePercent() == 0.0);
}

void TestReports::groupQueriesAndSorting() {
    auto& database = DatabaseManager::getInstance();

    const auto students = studentsOfGroup(database, "25943");
    QCOMPARE(static_cast<int>(students.size()), 2);
    QCOMPARE(qs(students[0]->getFullName()), QStringLiteral("Абрамова Мария Сергеевна"));
    QCOMPARE(qs(students[1]->getFullName()), QStringLiteral("Яковлев Антон Ильич"));
    QVERIFY(studentsOfGroup(database, "25999").empty());

    const auto all = lessonsOfGroup(database, "25943", "", "");
    QCOMPARE(static_cast<int>(all.size()), 3);
    QCOMPARE(qs(all[0]->getDate()), QStringLiteral("2026-12-01"));
    QCOMPARE(qs(all[1]->getDate()), QStringLiteral("2026-12-03"));
    QCOMPARE(qs(all[2]->getDate()), QStringLiteral("2026-12-08"));

    const auto period = lessonsOfGroup(database, "25943", "2026-12-02", "2026-12-08");
    QCOMPARE(static_cast<int>(period.size()), 2);
    QCOMPARE(qs(period[0]->getDate()), QStringLiteral("2026-12-03"));
    QCOMPARE(qs(period[1]->getDate()), QStringLiteral("2026-12-08"));

    QCOMPARE(static_cast<int>(lessonsOfGroup(database, "25943", "2026-12-03", "").size()), 2);
    QCOMPARE(static_cast<int>(lessonsOfGroup(database, "25943", "", "2026-12-03").size()), 2);
    QVERIFY(lessonsOfGroup(database, "25943", "2026-12-09", "").empty());
    QVERIFY(lessonsOfGroup(database, "25999", "", "").empty());
}

void TestReports::sameDateLessonsSortedById() {
    auto& database = DatabaseManager::getInstance();
    const auto first = database.addLesson(
        "2026-12-10", "Операционные системы", "Первая",
        LessonType::Lecture, "25998", teacher_->getId());
    const auto second = database.addLesson(
        "2026-12-10", "Операционные системы", "Вторая",
        LessonType::Seminar, "25998", teacher_->getId());
    QVERIFY(first->getId() < second->getId());

    const auto lessons = lessonsOfGroup(database, "25998", "", "");
    QCOMPARE(static_cast<int>(lessons.size()), 2);
    QCOMPARE(lessons[0]->getId(), first->getId());
    QCOMPARE(lessons[1]->getId(), second->getId());
}

void TestReports::periodText() {
    QCOMPARE(qs(formatPeriod("", "")), QStringLiteral("весь период"));
    QCOMPARE(qs(formatPeriod("2026-12-01", "2026-12-10")),
             QStringLiteral("с 2026-12-01 по 2026-12-10"));
    QCOMPARE(qs(formatPeriod("2026-12-01", "")), QStringLiteral("с 2026-12-01"));
    QCOMPARE(qs(formatPeriod("", "2026-12-10")), QStringLiteral("по 2026-12-10"));
}

void TestReports::groupStrategy() {
    auto& database = DatabaseManager::getInstance();

    const GroupReportStrategy strategy("25943");
    QCOMPARE(qs(strategy.getName()), QStringLiteral("Сводка по группе"));

    const QString report = qs(database.buildReport(strategy));
    QVERIFY(report.contains(QStringLiteral("=== Сводка по группе ===")));
    QVERIFY(report.contains(QStringLiteral("Группа: 25943")));
    QVERIFY(report.contains(QStringLiteral("Период: весь период")));
    QVERIFY(report.contains(QStringLiteral("Занятий за период: 3")));
    QVERIFY(report.contains(QStringLiteral("Студентов в группе: 2")));
    QVERIFY(report.contains(QStringLiteral("Абрамова Мария Сергеевна")));
    QVERIFY(report.contains(QStringLiteral("Яковлев Антон Ильич")));
    QVERIFY(report.contains(QStringLiteral("33.33 %")));
    QVERIFY(report.contains(QStringLiteral("66.67 %")));
    QVERIFY(report.contains(QStringLiteral("Итого по группе:")));
    QVERIFY(report.contains(QStringLiteral("отсутствий по уважительной причине: 1")));
    QVERIFY(report.contains(QStringLiteral("отсутствий по неуважительной причине: 2")));
    QVERIFY(report.contains(
        QStringLiteral("посещаемость: 50.00 % (3 из 6 возможных посещений)")));

    const GroupReportStrategy limited("25943", "2026-12-02", "2026-12-08");
    const QString limitedReport = qs(limited.generate(database));
    QVERIFY(limitedReport.contains(QStringLiteral("Период: с 2026-12-02 по 2026-12-08")));
    QVERIFY(limitedReport.contains(QStringLiteral("Занятий за период: 2")));

    const GroupReportStrategy emptyGroup("25999");
    const QString emptyReport = qs(emptyGroup.generate(database));
    QVERIFY(emptyReport.contains(QStringLiteral("В группе «25999» нет студентов.")));
}

void TestReports::emptyPeriods() {
    auto& database = DatabaseManager::getInstance();

    const QString studentReport = qs(
        StudentReportStrategy(abramova_->getId(), "2027-01-01", "2027-01-31")
            .generate(database));
    QVERIFY(studentReport.contains(QStringLiteral("Студент: Абрамова Мария Сергеевна")));
    QVERIFY(studentReport.contains(QStringLiteral("не найдено")));

    const QString groupReport = qs(
        GroupReportStrategy("25943", "2027-01-01", "2027-01-31").generate(database));
    QVERIFY(groupReport.contains(QStringLiteral("Занятий за период: 0")));
    QVERIFY(groupReport.contains(
        QStringLiteral("За выбранный период занятий для группы не найдено.")));
}

void TestReports::studentStrategy() {
    auto& database = DatabaseManager::getInstance();

    const StudentReportStrategy abramovaStrategy(abramova_->getId());
    QCOMPARE(qs(abramovaStrategy.getName()), QStringLiteral("Сводка по студенту"));

    const QString report = qs(abramovaStrategy.generate(database));
    QVERIFY(report.contains(QStringLiteral("=== Сводка по студенту ===")));
    QVERIFY(report.contains(QStringLiteral("Студент: Абрамова Мария Сергеевна")));
    QVERIFY(report.contains(QStringLiteral("группа: 25943")));
    QVERIFY(report.contains(QStringLiteral("Всего занятий: 3")));
    QVERIFY(report.contains(QStringLiteral("Присутствовал: 1")));
    QVERIFY(report.contains(QStringLiteral("Отсутствовал (уважительная причина): 1")));
    QVERIFY(report.contains(QStringLiteral("Отсутствовал (неуважительная причина): 1")));
    QVERIFY(report.contains(QStringLiteral("Посещаемость: 33.33 %")));
    QVERIFY(report.contains(QStringLiteral("Лекция")));
    QVERIFY(report.contains(QStringLiteral("Лабораторная")));
    QVERIFY(report.contains(QStringLiteral("Семинар")));
    // Summary line plus the row of the lesson without a mark.
    QCOMPARE(report.count(QStringLiteral("Отсутствовал (неуважительная причина)")), 2);

    const StudentReportStrategy yakovlevStrategy(yakovlev_->getId());
    const QString yakovlevReport = qs(yakovlevStrategy.generate(database));
    QVERIFY(yakovlevReport.contains(QStringLiteral("Присутствовал: 2")));
    QVERIFY(yakovlevReport.contains(QStringLiteral("Посещаемость: 66.67 %")));
}

void TestReports::lessonStrategy() {
    auto& database = DatabaseManager::getInstance();

    const LessonReportStrategy seminarStrategy(dbSeminar_->getId());
    QCOMPARE(qs(seminarStrategy.getName()), QStringLiteral("Сводка по занятию"));

    const QString report = qs(seminarStrategy.generate(database));
    QVERIFY(report.contains(QStringLiteral("=== Сводка по занятию ===")));
    QVERIFY(report.contains(QStringLiteral("дата: 2026-12-08")));
    QVERIFY(report.contains(QStringLiteral("Предмет: Теория баз данных SQL")));
    QVERIFY(report.contains(QStringLiteral("Тема: SQL-запросы")));
    QVERIFY(report.contains(QStringLiteral("Тип: Семинар")));
    QVERIFY(report.contains(QStringLiteral("Группа: 25943")));
    QVERIFY(report.contains(QStringLiteral("Преподаватель: Иртегов Дмитрий Валентинович")));
    QVERIFY(report.contains(QStringLiteral("Всего студентов: 2")));
    QVERIFY(report.contains(QStringLiteral("Присутствовали: 0")));
    QVERIFY(report.contains(QStringLiteral("Отсутствовали (уважительная причина): 0")));
    QVERIFY(report.contains(QStringLiteral("Отсутствовали (неуважительная причина): 2")));
    // One row is unmarked, one row has an explicit unexcused absence.
    QCOMPARE(report.count(QStringLiteral("Отсутствовал (неуважительная причина)")), 2);

    const QString lectureReport = qs(LessonReportStrategy(osLecture_->getId()).generate(database));
    QVERIFY(lectureReport.contains(QStringLiteral("Присутствовали: 2")));
    QVERIFY(lectureReport.contains(QStringLiteral("Отсутствовали (неуважительная причина): 0")));
}

void TestReports::lessonWithoutStudents() {
    auto& database = DatabaseManager::getInstance();
    const auto lesson = database.addLesson(
        "2026-12-10", "Операционные системы", "",
        LessonType::Lecture, "25999", teacher_->getId());

    const QString report = qs(LessonReportStrategy(lesson->getId()).generate(database));
    QVERIFY(report.contains(QStringLiteral("Тема: —")));
    QVERIFY(report.contains(QStringLiteral("В группе «25999» нет студентов.")));
}

void TestReports::lessonWithExcusedAndEmptyTopic() {
    auto& database = DatabaseManager::getInstance();
    const auto lesson = database.addLesson(
        "2026-12-10", "Операционные системы", "",
        LessonType::Lecture, "25943", teacher_->getId());
    database.markAttendance(abramova_->getId(), lesson->getId(),
                            AttendanceStatus::AbsentExcused);
    database.markAttendance(yakovlev_->getId(), lesson->getId(),
                            AttendanceStatus::Present);

    const QString lessonReport = qs(LessonReportStrategy(lesson->getId()).generate(database));
    QVERIFY(lessonReport.contains(QStringLiteral("Тема: —")));
    QVERIFY(lessonReport.contains(QStringLiteral("Всего студентов: 2")));
    QVERIFY(lessonReport.contains(QStringLiteral("Присутствовали: 1")));
    QVERIFY(lessonReport.contains(
        QStringLiteral("Отсутствовали (уважительная причина): 1")));
    QVERIFY(lessonReport.contains(
        QStringLiteral("Отсутствовали (неуважительная причина): 0")));
    QVERIFY(lessonReport.contains(QStringLiteral("Отсутствовал (уважительная причина)")));

    const QString studentReport = qs(
        StudentReportStrategy(abramova_->getId(), "2026-12-10", "2026-12-10")
            .generate(database));
    QVERIFY(studentReport.contains(QStringLiteral("Всего занятий: 1")));
    QVERIFY(studentReport.contains(
        QStringLiteral("Отсутствовал (уважительная причина): 1")));
    QVERIFY(studentReport.contains(QStringLiteral("—")));
}

void TestReports::strategyValidation() {
    auto& database = DatabaseManager::getInstance();

    QVERIFY_EXCEPTION_THROWN(GroupReportStrategy(""), ValidationException);
    QVERIFY_EXCEPTION_THROWN(GroupReportStrategy("25943", "bad", ""), ValidationException);
    QVERIFY_EXCEPTION_THROWN(
        GroupReportStrategy("25943", "2026-12-10", "2026-12-01"),
        ValidationException);
    QVERIFY_EXCEPTION_THROWN(StudentReportStrategy(0), ValidationException);
    QVERIFY_EXCEPTION_THROWN(LessonReportStrategy(-1), ValidationException);

    const StudentReportStrategy missingStudent(999);
    QVERIFY_EXCEPTION_THROWN(missingStudent.generate(database), NotFoundException);
    const LessonReportStrategy missingLesson(999);
    QVERIFY_EXCEPTION_THROWN(missingLesson.generate(database), NotFoundException);
}

QTEST_GUILESS_MAIN(TestReports)
#include "test_reports.moc"
