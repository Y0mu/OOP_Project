#include "domain/Enums.h"

#include "core/Exceptions.h"
#include "core/TextUtils.h"

namespace attendance {
namespace {

std::string toLowerAscii(const std::string& value) {
    std::string result = value;
    for (char& ch : result) {
        if (ch >= 'A' && ch <= 'Z') {
            ch = static_cast<char>(ch - 'A' + 'a');
        }
    }
    return result;
}

} // namespace

std::string toString(LessonType type) {
    switch (type) {
    case LessonType::Lecture:
        return "lecture";
    case LessonType::Seminar:
        return "seminar";
    case LessonType::Laboratory:
        return "laboratory";
    }
    throw ValidationException("Неизвестный тип занятия.");
}

LessonType lessonTypeFromString(const std::string& value) {
    const std::string normalized = toLowerAscii(text::trim(value));
    if (normalized == "lecture") {
        return LessonType::Lecture;
    }
    if (normalized == "seminar") {
        return LessonType::Seminar;
    }
    if (normalized == "laboratory" || normalized == "lab") {
        return LessonType::Laboratory;
    }
    throw ValidationException("Неизвестный тип занятия: «" + value + "».");
}

std::string toRussian(LessonType type) {
    switch (type) {
    case LessonType::Lecture:
        return "Лекция";
    case LessonType::Seminar:
        return "Семинар";
    case LessonType::Laboratory:
        return "Лабораторная";
    }
    return "Неизвестно";
}

std::string toString(AttendanceStatus status) {
    switch (status) {
    case AttendanceStatus::Present:
        return "present";
    case AttendanceStatus::AbsentExcused:
        return "absent_excused";
    case AttendanceStatus::AbsentUnexcused:
        return "absent_unexcused";
    }
    throw ValidationException("Неизвестный статус посещаемости.");
}

AttendanceStatus attendanceStatusFromString(const std::string& value) {
    const std::string normalized = toLowerAscii(text::trim(value));
    if (normalized == "present") {
        return AttendanceStatus::Present;
    }
    if (normalized == "absent_excused" || normalized == "excused") {
        return AttendanceStatus::AbsentExcused;
    }
    if (normalized == "absent_unexcused" || normalized == "unexcused") {
        return AttendanceStatus::AbsentUnexcused;
    }
    throw ValidationException("Неизвестный статус посещаемости: «" + value + "».");
}

std::string toRussian(AttendanceStatus status) {
    switch (status) {
    case AttendanceStatus::Present:
        return "Присутствовал";
    case AttendanceStatus::AbsentExcused:
        return "Отсутствовал (уважительная причина)";
    case AttendanceStatus::AbsentUnexcused:
        return "Отсутствовал (неуважительная причина)";
    }
    return "Неизвестно";
}

} // namespace attendance
