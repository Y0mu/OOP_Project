#pragma once

#include <QString>

namespace attendance {

// Тип учебного занятия: лекция, семинар или лабораторная работа.
enum class LessonType { Lecture, Seminar, Laboratory };

// Статус студента на занятии.
enum class AttendanceStatus { Present, AbsentExcused, AbsentUnexcused };

// Строка для хранения типа занятия в базе данных.
QString toString(LessonType type);
// Разбор строки из базы. Если строка непонятная, бросает std::invalid_argument.
LessonType lessonTypeFromString(const QString& value);
// Русское название типа занятия для интерфейса.
QString toRussian(LessonType type);

// Строка для хранения статуса посещаемости в базе данных.
QString toString(AttendanceStatus status);
// Разбор строки из базы. Если строка непонятная, бросает std::invalid_argument.
AttendanceStatus attendanceStatusFromString(const QString& value);
// Русское название статуса для интерфейса.
QString toRussian(AttendanceStatus status);

// Общие поля человека: у студента и преподавателя они одинаковые.
struct Person {
    int id = 0;
    QString fullName;
};

// Студент — это человек плюс номер группы.
struct Student : Person {
    QString group;
};

// Преподаватель — это человек плюс кафедра и должность.
struct Teacher : Person {
    QString department;
    QString position;
};

// Учебный предмет.
struct Subject {
    int id = 0;
    QString name;
};

// Одно занятие группы.
struct Lesson {
    int id = 0;
    QString date;        // Дата в формате YYYY-MM-DD.
    QString discipline;  // Название предмета.
    QString topic;       // Тема занятия.
    LessonType type = LessonType::Lecture;
    QString group;
    int teacherId = 0;
};

} // namespace attendance