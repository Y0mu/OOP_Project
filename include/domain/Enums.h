#pragma once

#include <string>

namespace attendance {

// Lesson type.
enum class LessonType {
    Lecture,
    Seminar,
    Laboratory
};

// Attendance status.
enum class AttendanceStatus {
    Present,
    AbsentExcused,
    AbsentUnexcused
};

// Stable strings for CSV files.
std::string toString(LessonType type);
LessonType lessonTypeFromString(const std::string& value);

// Text for the user.
std::string toRussian(LessonType type);

std::string toString(AttendanceStatus status);
AttendanceStatus attendanceStatusFromString(const std::string& value);
std::string toRussian(AttendanceStatus status);

} // namespace attendance
