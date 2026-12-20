#include "domain/Domain.h"

#include <stdexcept>

namespace attendance {

QString toString(LessonType type) {
    return type == LessonType::Lecture ? QStringLiteral("lecture")
         : type == LessonType::Seminar ? QStringLiteral("seminar")
                                       : QStringLiteral("laboratory");
}

LessonType lessonTypeFromString(const QString& value) {
    const QString text = value.trimmed().toLower();
    if (text == QStringLiteral("lecture")) return LessonType::Lecture;
    if (text == QStringLiteral("seminar")) return LessonType::Seminar;
    if (text == QStringLiteral("laboratory") || text == QStringLiteral("lab"))
        return LessonType::Laboratory;
    throw std::invalid_argument("Неизвестный тип занятия.");
}

QString toRussian(LessonType type) {
    return type == LessonType::Lecture ? QStringLiteral("Лекция")
         : type == LessonType::Seminar ? QStringLiteral("Семинар")
                                       : QStringLiteral("Лабораторная");
}

QString toString(AttendanceStatus status) {
    return status == AttendanceStatus::Present ? QStringLiteral("present")
         : status == AttendanceStatus::AbsentExcused ? QStringLiteral("absent_excused")
                                                     : QStringLiteral("absent_unexcused");
}

AttendanceStatus attendanceStatusFromString(const QString& value) {
    const QString text = value.trimmed().toLower();
    if (text == QStringLiteral("present")) return AttendanceStatus::Present;
    if (text == QStringLiteral("absent_excused") || text == QStringLiteral("excused"))
        return AttendanceStatus::AbsentExcused;
    if (text == QStringLiteral("absent_unexcused") || text == QStringLiteral("unexcused"))
        return AttendanceStatus::AbsentUnexcused;
    throw std::invalid_argument("Неизвестный статус посещаемости.");
}

QString toRussian(AttendanceStatus status) {
    return status == AttendanceStatus::Present ? QStringLiteral("Присутствовал")
         : status == AttendanceStatus::AbsentExcused
               ? QStringLiteral("Отсутствовал (уважительная причина)")
               : QStringLiteral("Отсутствовал (неуважительная причина)");
}

} // namespace attendance
