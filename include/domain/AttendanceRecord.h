#pragma once

#include "domain/Enums.h"

#include <iosfwd>

namespace attendance {

// One mark: student + lesson.
// (studentId, lessonId) is unique and used as key.
class AttendanceRecord {
public:
    AttendanceRecord(int studentId, int lessonId, AttendanceStatus status);

    int getStudentId() const noexcept;
    int getLessonId() const noexcept;
    AttendanceStatus getStatus() const noexcept;

    void setStatus(AttendanceStatus status);
    void printInfo(std::ostream& out) const;

private:
    int studentId_;
    int lessonId_;
    AttendanceStatus status_;
};

} // namespace attendance
