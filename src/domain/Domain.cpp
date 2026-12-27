#include "domain/Domain.h"

#include <stdexcept>

namespace attendance {

QString toString(LessonType type) {
    if (type == LessonType::Lecture) return QStringLiteral("lecture");
    if (type == LessonType::Seminar) return QStringLiteral("seminar");
    return QStringLiteral("laboratory");
}

LessonType lessonTypeFromString(const QString& value) {
    const QString text = value.trimmed().toLower();
    if (text == QStringLiteral("lecture")) return LessonType::Lecture;
    if (text == QStringLiteral("seminar")) return LessonType::Seminar;
    if (text == QStringLiteral("laboratory")) return LessonType::Laboratory;
    throw std::invalid_argument("Неизвестный тип занятия.");
}

QString toRussian(LessonType type) {
    if (type == LessonType::Lecture) return QStringLiteral("Лекция");
    if (type == LessonType::Seminar) return QStringLiteral("Семинар");
    return QStringLiteral("Лабораторная");
}

QString toString(AttendanceStatus status) {
    if (status == AttendanceStatus::Present) return QStringLiteral("present");
    if (status == AttendanceStatus::AbsentExcused) return QStringLiteral("absent_excused");
    return QStringLiteral("absent_unexcused");
}

AttendanceStatus attendanceStatusFromString(const QString& value) {
    const QString text = value.trimmed().toLower();
    if (text == QStringLiteral("present")) return AttendanceStatus::Present;
    if (text == QStringLiteral("absent_excused")) return AttendanceStatus::AbsentExcused;
    if (text == QStringLiteral("absent_unexcused")) return AttendanceStatus::AbsentUnexcused;
    throw std::invalid_argument("Неизвестный статус посещаемости.");
}

QString toRussian(AttendanceStatus status) {
    if (status == AttendanceStatus::Present) return QStringLiteral("Присутствовал");
    if (status == AttendanceStatus::AbsentExcused)
        return QStringLiteral("Отсутствовал (уважительная причина)");
    return QStringLiteral("Отсутствовал (неуважительная причина)");
}

} // namespace attendance