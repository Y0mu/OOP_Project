#pragma once

#include <memory>
#include <string>
#include <vector>

namespace attendance {

class DatabaseManager;
class Student;
class Lesson;

/// @brief Attendance totals for one student or group.
struct AttendanceStats {
    int totalLessons = 0;  ///< Lessons in the period.
    int present = 0;       ///< Present lessons.
    int excused = 0;       ///< Absences for a good reason.
    int unexcused = 0;     ///< Absences without a good reason or unmarked.

    /// @brief Percent = present / total lessons.
    /// @return Value from 0 to 100; zero when there are no lessons.
    double attendancePercent() const noexcept;
};

/// @brief Finds the students of a group.
/// @param database Data source.
/// @param groupNumber Group number.
/// @return Students sorted by full name.
std::vector<std::shared_ptr<Student>> studentsOfGroup(
    const DatabaseManager& database,
    const std::string& groupNumber);

/// @brief Finds the lessons of a group inside a period.
/// @param database Data source.
/// @param groupNumber Group number.
/// @param fromDate First day or empty for no limit.
/// @param toDate Last day or empty for no limit.
/// @return Lessons sorted by date and then by ID.
std::vector<std::shared_ptr<Lesson>> lessonsOfGroup(
    const DatabaseManager& database,
    const std::string& groupNumber,
    const std::string& fromDate,
    const std::string& toDate);

/// @brief Counts attendance of one student on the given lessons.
///
/// A lesson without a mark counts as an unexcused absence.
/// @param database Data source.
/// @param student Student to check.
/// @param lessons Lessons to check.
/// @return Totals for the student.
AttendanceStats collectStatistics(
    const DatabaseManager& database,
    const Student& student,
    const std::vector<std::shared_ptr<Lesson>>& lessons);

/// @brief Formats a period for the console reports.
/// @param fromDate First day or empty.
/// @param toDate Last day or empty.
/// @return "весь период", "с X по Y", "с X" or "по Y".
std::string formatPeriod(const std::string& fromDate,
                         const std::string& toDate);

} // namespace attendance
