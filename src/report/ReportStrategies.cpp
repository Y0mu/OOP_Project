#include "report/ReportStrategies.h"

#include "core/TextUtils.h"
#include "core/Validators.h"
#include "database/DatabaseManager.h"
#include "domain/Lesson.h"
#include "domain/Student.h"
#include "domain/Teacher.h"
#include "report/ReportUtils.h"

#include <sstream>
#include <utility>

namespace attendance {
namespace {

std::string separator(std::size_t width) {
    return std::string(width, '-');
}

std::string statusText(const DatabaseManager& database,
                       int studentId,
                       int lessonId) {
    if (!database.hasAttendance(studentId, lessonId)) {
        return "Не отмечен";
    }
    return toRussian(database.getAttendanceStatus(studentId, lessonId));
}

} // namespace

// Student report

StudentReportStrategy::StudentReportStrategy(int studentId,
                                             std::string fromDate,
                                             std::string toDate)
    : studentId_(validators::requirePositiveId(studentId, "ID студента")),
      fromDate_(fromDate.empty() ? "" : validators::requireIsoDate(fromDate)),
      toDate_(toDate.empty() ? "" : validators::requireIsoDate(toDate)) {
    validators::requirePeriod(fromDate_, toDate_);
}

std::string StudentReportStrategy::getName() const {
    return "Сводка по студенту";
}

std::string StudentReportStrategy::generate(
    const DatabaseManager& database) const {
    const auto student = database.findStudent(studentId_);
    const auto lessons = lessonsOfGroup(
        database, student->getGroupNumber(), fromDate_, toDate_);
    const AttendanceStats stats =
        collectStatistics(database, *student, lessons);

    std::ostringstream out;
    out << "=== " << getName() << " ===\n";
    out << "Студент: " << student->getFullName()
        << " (ID=" << student->getId()
        << ", группа: " << student->getGroupNumber() << ")\n";
    out << "Период: " << formatPeriod(fromDate_, toDate_) << "\n";
    out << separator(112) << "\n";

    if (lessons.empty()) {
        out << "За выбранный период занятий для группы «"
            << student->getGroupNumber() << "» не найдено.\n";
        return out.str();
    }

    out << "Всего занятий: " << stats.totalLessons << "\n";
    out << "Присутствовал: " << stats.present << "\n";
    out << "Отсутствовал (уважительная причина): " << stats.excused << "\n";
    out << "Отсутствовал (неуважительная причина): " << stats.unexcused << "\n";
    out << "Не отмечено: " << stats.notMarked << "\n";
    out << "Посещаемость: " << text::formatDouble(stats.attendancePercent())
        << " %\n\n";

    out << text::padRight("Дата", 12) << "  "
        << text::padRight("Предмет", 30) << "  "
        << text::padRight("Тема", 34) << "  "
        << text::padRight("Тип", 16) << "  "
        << "Статус\n";
    out << separator(120) << "\n";

    for (const auto& lesson : lessons) {
        const std::string topic =
            lesson->getTopic().empty() ? std::string("—") : lesson->getTopic();
        out << text::padRight(lesson->getDate(), 12) << "  "
            << text::padRight(lesson->getDiscipline(), 30) << "  "
            << text::padRight(topic, 34) << "  "
            << text::padRight(toRussian(lesson->getType()), 16) << "  "
            << statusText(database, student->getId(), lesson->getId()) << "\n";
    }

    return out.str();
}

// Group report

GroupReportStrategy::GroupReportStrategy(std::string groupNumber,
                                         std::string fromDate,
                                         std::string toDate)
    : groupNumber_(validators::requireGroupNumber(groupNumber)),
      fromDate_(fromDate.empty() ? "" : validators::requireIsoDate(fromDate)),
      toDate_(toDate.empty() ? "" : validators::requireIsoDate(toDate)) {
    validators::requirePeriod(fromDate_, toDate_);
}

std::string GroupReportStrategy::getName() const {
    return "Сводка по группе";
}

std::string GroupReportStrategy::generate(
    const DatabaseManager& database) const {
    const auto students = studentsOfGroup(database, groupNumber_);
    const auto lessons = lessonsOfGroup(
        database, groupNumber_, fromDate_, toDate_);

    std::ostringstream out;
    out << "=== " << getName() << " ===\n";
    out << "Группа: " << groupNumber_ << "\n";
    out << "Период: " << formatPeriod(fromDate_, toDate_) << "\n";
    out << "Занятий за период: " << lessons.size() << "\n";
    out << "Студентов в группе: " << students.size() << "\n";
    out << separator(104) << "\n";

    if (students.empty()) {
        out << "В группе «" << groupNumber_ << "» нет студентов.\n";
        return out.str();
    }
    if (lessons.empty()) {
        out << "За выбранный период занятий для группы не найдено.\n";
        return out.str();
    }

    out << text::padLeft("ID", 5) << "  "
        << text::padRight("ФИО", 32) << "  "
        << text::padLeft("Присут.", 9) << "  "
        << text::padLeft("Уваж.", 7) << "  "
        << text::padLeft("Неуваж.", 9) << "  "
        << text::padLeft("Не отм.", 9) << "  "
        << text::padLeft("Посещ., %", 11) << "\n";
    out << separator(112) << "\n";

    AttendanceStats groupTotal;
    for (const auto& student : students) {
        const AttendanceStats stats =
            collectStatistics(database, *student, lessons);

        groupTotal.totalLessons += stats.totalLessons;
        groupTotal.present += stats.present;
        groupTotal.excused += stats.excused;
        groupTotal.unexcused += stats.unexcused;
        groupTotal.notMarked += stats.notMarked;

        out << text::padLeft(std::to_string(student->getId()), 5) << "  "
            << text::padRight(student->getFullName(), 32) << "  "
            << text::padLeft(std::to_string(stats.present), 9) << "  "
            << text::padLeft(std::to_string(stats.excused), 7) << "  "
            << text::padLeft(std::to_string(stats.unexcused), 9) << "  "
            << text::padLeft(std::to_string(stats.notMarked), 9) << "  "
            << text::padLeft(
                   text::formatDouble(stats.attendancePercent()) + " %", 11)
            << "\n";
    }

    out << separator(112) << "\n";
    out << "Итого по группе:\n";
    out << "  присутствий: " << groupTotal.present << "\n";
    out << "  отсутствий по уважительной причине: " << groupTotal.excused
        << "\n";
    out << "  отсутствий по неуважительной причине: " << groupTotal.unexcused
        << "\n";
    out << "  не отмечено: " << groupTotal.notMarked << "\n";
    out << "  посещаемость: "
        << text::formatDouble(groupTotal.attendancePercent()) << " % ("
        << groupTotal.present << " из " << groupTotal.totalLessons
        << " возможных посещений)\n";

    return out.str();
}

// Lesson report

LessonReportStrategy::LessonReportStrategy(int lessonId)
    : lessonId_(validators::requirePositiveId(lessonId, "ID занятия")) {}

std::string LessonReportStrategy::getName() const {
    return "Сводка по занятию";
}

std::string LessonReportStrategy::generate(
    const DatabaseManager& database) const {
    const auto lesson = database.findLesson(lessonId_);
    const auto teacher = database.findTeacher(lesson->getTeacherId());
    const auto students = studentsOfGroup(database, lesson->getGroupNumber());

    std::ostringstream out;
    out << "=== " << getName() << " ===\n";
    out << "Занятие ID=" << lesson->getId()
        << ", дата: " << lesson->getDate() << "\n";
    out << "Предмет: " << lesson->getDiscipline() << "\n";
    out << "Тема: "
        << (lesson->getTopic().empty() ? "—" : lesson->getTopic()) << "\n";
    out << "Тип: " << toRussian(lesson->getType()) << "\n";
    out << "Группа: " << lesson->getGroupNumber() << "\n";
    out << "Преподаватель: " << teacher->getFullName()
        << " (ID=" << teacher->getId() << ")\n";
    out << separator(84) << "\n";

    if (students.empty()) {
        out << "В группе «" << lesson->getGroupNumber() << "» нет студентов.\n";
        return out.str();
    }

    int present = 0;
    int excused = 0;
    int unexcused = 0;
    int notMarked = 0;

    std::ostringstream table;
    table << text::padRight("ФИО", 36) << "  " << "Статус\n";
    table << separator(84) << "\n";

    for (const auto& student : students) {
        const std::string status =
            statusText(database, student->getId(), lesson->getId());

        if (!database.hasAttendance(student->getId(), lesson->getId())) {
            ++notMarked;
        } else {
            switch (database.getAttendanceStatus(student->getId(),
                                                 lesson->getId())) {
            case AttendanceStatus::Present:
                ++present;
                break;
            case AttendanceStatus::AbsentExcused:
                ++excused;
                break;
            case AttendanceStatus::AbsentUnexcused:
                ++unexcused;
                break;
            }
        }

        table << text::padRight(student->getFullName(), 36) << "  "
              << status << "\n";
    }

    out << "Всего студентов: " << students.size() << "\n";
    out << "Присутствовали: " << present << "\n";
    out << "Отсутствовали (уважительная причина): " << excused << "\n";
    out << "Отсутствовали (неуважительная причина): " << unexcused << "\n";
    out << "Не отмечено: " << notMarked << "\n\n";
    out << table.str();

    return out.str();
}

} // namespace attendance
