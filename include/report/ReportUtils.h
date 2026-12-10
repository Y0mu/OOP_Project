#pragma once

#include <memory>
#include <string>
#include <vector>

namespace attendance {

class DatabaseManager;
class Student;
class Lesson;

// Attendance totals for one student or group.
struct AttendanceStats {
    int totalLessons = 0;
    int present = 0;
    int excused = 0;
    int unexcused = 0;
    int notMarked = 0;

    // Percent = present / total lessons.
    double attendancePercent() const noexcept;
};

std::vector<std::shared_ptr<Student>> studentsOfGroup(
    const DatabaseManager& database,
    const std::string& groupNumber);

std::vector<std::shared_ptr<Lesson>> lessonsOfGroup(
    const DatabaseManager& database,
    const std::string& groupNumber,
    const std::string& fromDate,
    const std::string& toDate);

AttendanceStats collectStatistics(
    const DatabaseManager& database,
    const Student& student,
    const std::vector<std::shared_ptr<Lesson>>& lessons);

std::string formatPeriod(const std::string& fromDate,
                         const std::string& toDate);

} // namespace attendance
