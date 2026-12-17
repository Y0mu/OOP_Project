#pragma once

#include "domain/Enums.h"

#include <memory>
#include <string>

namespace attendance {

class Student;
class Teacher;
class Lesson;
class Subject;

/// @brief Интерфейс фабрики объектов предметной области (паттерн Factory Method).
///
/// Реальная фабрика решает, какой объект создать, и проверяет поля.
/// DatabaseManager не зависит от конкретных классов.
class IEntityFactory {
public:
    virtual ~IEntityFactory() = default;

    /// @brief Создаёт студента.
    /// @param id Уникальный ID.
    /// @param fullName ФИО.
    /// @param groupNumber Номер группы.
    /// @return Новый объект студента.
    /// @throws ValidationException Если какое-либо поле некорректно.
    virtual std::shared_ptr<Student> createStudent(
        int id,
        const std::string& fullName,
        const std::string& groupNumber) const = 0;

    /// @brief Создаёт преподавателя.
    /// @param id Уникальный ID.
    /// @param fullName ФИО.
    /// @param department Название кафедры.
    /// @param position Должность.
    /// @return Новый объект преподавателя.
    /// @throws ValidationException Если какое-либо поле некорректно.
    virtual std::shared_ptr<Teacher> createTeacher(
        int id,
        const std::string& fullName,
        const std::string& department,
        const std::string& position) const = 0;

    /// @brief Создаёт занятие.
    /// @param id Уникальный ID.
    /// @param date Дата в формате YYYY-MM-DD.
    /// @param discipline Название предмета.
    /// @param topic Тема занятия или пустая строка.
    /// @param type Тип занятия.
    /// @param groupNumber Номер группы.
    /// @param teacherId ID преподавателя.
    /// @return Новый объект занятия.
    /// @throws ValidationException Если какое-либо поле некорректно.
    virtual std::shared_ptr<Lesson> createLesson(
        int id,
        const std::string& date,
        const std::string& discipline,
        const std::string& topic,
        LessonType type,
        const std::string& groupNumber,
        int teacherId) const = 0;

    /// @brief Создаёт предмет.
    /// @param id Уникальный ID.
    /// @param name Название предмета.
    /// @return Новый объект предмета.
    /// @throws ValidationException Если какое-либо поле некорректно.
    virtual std::shared_ptr<Subject> createSubject(
        int id,
        const std::string& name) const = 0;
};

} // namespace attendance
