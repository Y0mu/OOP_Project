#pragma once

#include <string>

namespace attendance {

/// @brief Тип учебного занятия.
enum class LessonType {
    Lecture,     ///< Лекция.
    Seminar,     ///< Семинар.
    Laboratory   ///< Лабораторная работа.
};

/// @brief Статус посещаемости студента на занятии.
enum class AttendanceStatus {
    Present,          ///< Студент присутствовал.
    AbsentExcused,    ///< Отсутствовал по уважительной причине.
    AbsentUnexcused   ///< Отсутствовал по неуважительной причине.
};

/// @brief Переводит тип занятия в строку для файлов.
/// @param type Тип занятия.
/// @return "lecture", "seminar" или "laboratory".
/// @throws ValidationException Если тип неизвестен.
std::string toString(LessonType type);

/// @brief Читает тип занятия из строки файла.
///
/// Регистр и пробелы не важны; "lab" тоже принимается.
/// @param value Текст из файла.
/// @return Тип занятия.
/// @throws ValidationException Если текст не является известным типом.
LessonType lessonTypeFromString(const std::string& value);

/// @brief Переводит тип занятия в русский текст для пользователя.
/// @param type Тип занятия.
/// @return Название на русском или "Неизвестно".
std::string toRussian(LessonType type);

/// @brief Переводит статус посещаемости в строку для файлов.
/// @param status Статус посещаемости.
/// @return "present", "absent_excused" или "absent_unexcused".
/// @throws ValidationException Если статус неизвестен.
std::string toString(AttendanceStatus status);

/// @brief Читает статус посещаемости из строки файла.
///
/// Регистр и пробелы не важны; "excused" и "unexcused" тоже принимаются.
/// @param value Текст из файла.
/// @return Статус посещаемости.
/// @throws ValidationException Если текст не является известным статусом.
AttendanceStatus attendanceStatusFromString(const std::string& value);

/// @brief Переводит статус посещаемости в русский текст для пользователя.
/// @param status Статус посещаемости.
/// @return Название на русском или "Неизвестно".
std::string toRussian(AttendanceStatus status);

} // namespace attendance
