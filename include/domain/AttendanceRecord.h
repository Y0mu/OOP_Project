#pragma once

#include "domain/Enums.h"

#include <iosfwd>

namespace attendance {

/// @brief One mark: a student on a lesson.
///
/// The pair (studentId, lessonId) is unique and used as the map key.
class AttendanceRecord {
public:
    /// @brief Creates a mark with checked fields.
    /// @param studentId Positive student ID.
    /// @param lessonId Positive lesson ID.
    /// @param status Attendance status.
    /// @throws ValidationException When an ID or the status is not valid.
    AttendanceRecord(int studentId, int lessonId, AttendanceStatus status);

    /// @return Student ID.
    int getStudentId() const noexcept;
    /// @return Lesson ID.
    int getLessonId() const noexcept;
    /// @return Attendance status.
    AttendanceStatus getStatus() const noexcept;

    /// @brief Changes the status after validation.
    /// @param status New attendance status.
    /// @throws ValidationException When the status is unknown.
    void setStatus(AttendanceStatus status);
    /// @brief Prints the mark.
    /// @param out Output stream.
    void printInfo(std::ostream& out) const;

private:
    int studentId_;
    int lessonId_;
    AttendanceStatus status_;
};

} // namespace attendance
