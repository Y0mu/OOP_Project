#pragma once

#include <QString>

namespace attendance {

/// @brief Тип учебного занятия.
enum class LessonType { Lecture, Seminar, Laboratory };

/// @brief Статус посещаемости студента на занятии.
enum class AttendanceStatus { Present, AbsentExcused, AbsentUnexcused };

QString toString(LessonType type);
LessonType lessonTypeFromString(const QString& value);  ///< @throws std::invalid_argument
QString toRussian(LessonType type);

QString toString(AttendanceStatus status);
AttendanceStatus attendanceStatusFromString(const QString& value);  ///< @throws std::invalid_argument
QString toRussian(AttendanceStatus status);

/// @brief Человек: общие поля студентов и преподавателей.
struct Person {
    int id = 0;
    QString fullName;
};

/// @brief Студент учебной группы.
struct Student : Person {
    QString group;
};

/// @brief Преподаватель.
struct Teacher : Person {
    QString department;
    QString position;
};

/// @brief Учебный предмет.
struct Subject {
    int id = 0;
    QString name;
};

/// @brief Учебное занятие.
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
