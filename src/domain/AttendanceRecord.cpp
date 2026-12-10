#include "domain/AttendanceRecord.h"

#include "core/Exceptions.h"
#include "core/Validators.h"

#include <ostream>

namespace attendance {
namespace {

void validateStatus(AttendanceStatus status) {
    switch (status) {
    case AttendanceStatus::Present:
    case AttendanceStatus::AbsentExcused:
    case AttendanceStatus::AbsentUnexcused:
        return;
    }
    throw ValidationException("Недопустимый статус посещаемости.");
}

} // namespace

AttendanceRecord::AttendanceRecord(int studentId,
                                   int lessonId,
                                   AttendanceStatus status)
    : studentId_(validators::requirePositiveId(studentId, "ID студента")),
      lessonId_(validators::requirePositiveId(lessonId, "ID занятия")),
      status_(status) {
    validateStatus(status);
}

int AttendanceRecord::getStudentId() const noexcept {
    return studentId_;
}

int AttendanceRecord::getLessonId() const noexcept {
    return lessonId_;
}

AttendanceStatus AttendanceRecord::getStatus() const noexcept {
    return status_;
}

void AttendanceRecord::setStatus(AttendanceStatus status) {
    validateStatus(status);
    status_ = status;
}

void AttendanceRecord::printInfo(std::ostream& out) const {
    out << "[Посещаемость] студент ID=" << studentId_
        << ", занятие ID=" << lessonId_
        << ", статус: " << toRussian(status_);
}

} // namespace attendance
