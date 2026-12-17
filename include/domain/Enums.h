#pragma once

#include <string>

namespace attendance {

/// @brief Type of a lesson.
enum class LessonType {
    Lecture,     ///< Lecture.
    Seminar,     ///< Seminar.
    Laboratory   ///< Laboratory work.
};

/// @brief Attendance status of a student on a lesson.
enum class AttendanceStatus {
    Present,          ///< The student was present.
    AbsentExcused,    ///< Absent for a good reason.
    AbsentUnexcused   ///< Absent without a good reason.
};

/// @brief Converts a lesson type to a stable string for files.
/// @param type Lesson type.
/// @return "lecture", "seminar" or "laboratory".
/// @throws ValidationException When the type is unknown.
std::string toString(LessonType type);

/// @brief Reads a lesson type from a stable string.
///
/// Case and spaces are ignored; "lab" is also accepted.
/// @param value Text from a file.
/// @return Lesson type.
/// @throws ValidationException When the text is not a known type.
LessonType lessonTypeFromString(const std::string& value);

/// @brief Converts a lesson type to Russian text for the user.
/// @param type Lesson type.
/// @return Russian name or "Неизвестно".
std::string toRussian(LessonType type);

/// @brief Converts an attendance status to a stable string for files.
/// @param status Attendance status.
/// @return "present", "absent_excused" or "absent_unexcused".
/// @throws ValidationException When the status is unknown.
std::string toString(AttendanceStatus status);

/// @brief Reads an attendance status from a stable string.
///
/// Case and spaces are ignored; "excused" and "unexcused" are accepted too.
/// @param value Text from a file.
/// @return Attendance status.
/// @throws ValidationException When the text is not a known status.
AttendanceStatus attendanceStatusFromString(const std::string& value);

/// @brief Converts an attendance status to Russian text for the user.
/// @param status Attendance status.
/// @return Russian name or "Неизвестно".
std::string toRussian(AttendanceStatus status);

} // namespace attendance
