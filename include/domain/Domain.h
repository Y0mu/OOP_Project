/**
 * \file Domain.h
 * \brief Доменные модели и перечисления предметной области.
 *
 * Здесь описаны базовые типы: Person, Student, Teacher, Subject, Lesson,
 * а также перечисления LessonType и AttendanceStatus.
 */
#pragma once

#include <QString>

namespace attendance {

/// \brief Тип учебного занятия.
enum class LessonType { Lecture, Seminar, Laboratory };

/// \brief Статус посещаемости студента на занятии.
enum class AttendanceStatus { Present, AbsentExcused, AbsentUnexcused };

/// \brief Переводит тип занятия в строку для хранения в базе данных.
QString toString(LessonType type);
/// \brief Разбирает тип занятия из строки.
/// \throw std::invalid_argument Если строка неизвестна.
LessonType lessonTypeFromString(const QString& value);
/// \brief Переводит тип занятия в русское название для интерфейса.
QString toRussian(LessonType type);

/// \brief Переводит статус посещаемости в строку для хранения в базе данных.
QString toString(AttendanceStatus status);
/// \brief Разбирает статус посещаемости из строки.
/// \throw std::invalid_argument Если строка неизвестна.
AttendanceStatus attendanceStatusFromString(const QString& value);
/// \brief Переводит статус посещаемости в русский текст для интерфейса.
QString toRussian(AttendanceStatus status);

/// \brief Человек: общие поля студентов и преподавателей.
struct Person {
    int id = 0;
    QString fullName;
};

/// \brief Студент учебной группы (наследник Person).
struct Student : Person {
    QString group;
};

/// \brief Преподаватель (наследник Person).
struct Teacher : Person {
    QString department;
    QString position;
};

/// \brief Учебный предмет.
struct Subject {
    int id = 0;
    QString name;
};

/// \brief Учебное занятие.
struct Lesson {
    int id = 0;
    QString date;         ///< Дата в формате YYYY-MM-DD.
    QString discipline;   ///< Название предмета.
    QString topic;
    LessonType type = LessonType::Lecture;
    QString group;
    int teacherId = 0;
};

} // namespace attendance
