#include "report/ReportUtils.h"

#include "core/DateUtils.h"
#include "database/DatabaseManager.h"
#include "domain/Lesson.h"
#include "domain/Student.h"

#include <algorithm>

namespace attendance {

double AttendanceStats::attendancePercent() const noexcept {
    if (totalLessons == 0) {
        return 0.0;
    }
    return 100.0 * static_cast<double>(present) /
           static_cast<double>(totalLessons);
}

std::vector<std::shared_ptr<Student>> studentsOfGroup(
    const DatabaseManager& database,
    const std::string& groupNumber) {
    std::vector<std::shared_ptr<Student>> result;

    for (const auto& entry : database.getStudents()) {
        if (entry.second->getGroupNumber() == groupNumber) {
            result.push_back(entry.second);
        }
    }

    std::sort(result.begin(),
              result.end(),
              [](const std::shared_ptr<Student>& left,
                 const std::shared_ptr<Student>& right) {
                  return left->getFullName() < right->getFullName();
              });
    return result;
}

std::vector<std::shared_ptr<Lesson>> lessonsOfGroup(
    const DatabaseManager& database,
    const std::string& groupNumber,
    const std::string& fromDate,
    const std::string& toDate) {
    std::vector<std::shared_ptr<Lesson>> result;

    for (const auto& entry : database.getLessons()) {
        const auto& lesson = entry.second;
        if (lesson->getGroupNumber() != groupNumber) {
            continue;
        }
        if (!dates::isInPeriod(lesson->getDate(), fromDate, toDate)) {
            continue;
        }
        result.push_back(lesson);
    }

    std::sort(result.begin(),
              result.end(),
              [](const std::shared_ptr<Lesson>& left,
                 const std::shared_ptr<Lesson>& right) {
                  if (left->getDate() != right->getDate()) {
                      return left->getDate() < right->getDate();
                  }
                  return left->getId() < right->getId();
              });
    return result;
}

AttendanceStats collectStatistics(
    const DatabaseManager& database,
    const Student& student,
    const std::vector<std::shared_ptr<Lesson>>& lessons) {
    AttendanceStats stats;

    for (const auto& lesson : lessons) {
        ++stats.totalLessons;

        if (!database.hasAttendance(student.getId(), lesson->getId())) {
            // A lesson without a mark counts as an unexcused absence.
            ++stats.unexcused;
            continue;
        }

        switch (database.getAttendanceStatus(student.getId(), lesson->getId())) {
        case AttendanceStatus::Present:
            ++stats.present;
            break;
        case AttendanceStatus::AbsentExcused:
            ++stats.excused;
            break;
        case AttendanceStatus::AbsentUnexcused:
            ++stats.unexcused;
            break;
        }
    }

    return stats;
}

std::string formatPeriod(const std::string& fromDate,
                         const std::string& toDate) {
    if (fromDate.empty() && toDate.empty()) {
        return "весь период";
    }
    if (!fromDate.empty() && !toDate.empty()) {
        return "с " + fromDate + " по " + toDate;
    }
    if (!fromDate.empty()) {
        return "с " + fromDate;
    }
    return "по " + toDate;
}

} // namespace attendance
