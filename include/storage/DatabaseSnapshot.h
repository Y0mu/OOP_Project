#pragma once

#include "domain/Enums.h"

#include <string>
#include <vector>

namespace attendance {

/// @brief Простые структуры для одного снимка данных.
///
/// Хранилище не зависит от доменных классов: оно сохраняет и загружает
/// обычные данные.

/// @brief Сохранённые данные студента.
struct StudentData {
    int id = 0;               ///< ID студента.
    std::string fullName;     ///< ФИО.
    std::string groupNumber;  ///< Номер группы.
};

/// @brief Сохранённые данные преподавателя.
struct TeacherData {
    int id = 0;               ///< ID преподавателя.
    std::string fullName;     ///< ФИО.
    std::string department;   ///< Название кафедры.
    std::string position;     ///< Должность.
};

/// @brief Сохранённые данные предмета.
struct SubjectData {
    int id = 0;       ///< ID предмета.
    std::string name; ///< Название предмета.
};

/// @brief Сохранённые данные занятия.
struct LessonData {
    int id = 0;                                ///< ID занятия.
    std::string date;                          ///< Дата в формате YYYY-MM-DD.
    std::string discipline;                    ///< Название предмета.
    std::string topic;                         ///< Тема или пустая строка.
    LessonType type = LessonType::Lecture;     ///< Тип занятия.
    std::string groupNumber;                   ///< Номер группы.
    int teacherId = 0;                         ///< ID преподавателя.
};

/// @brief Сохранённая отметка посещаемости.
struct AttendanceData {
    int studentId = 0;                                         ///< ID студента.
    int lessonId = 0;                                          ///< ID занятия.
    AttendanceStatus status = AttendanceStatus::Present;       ///< Статус.
};

/// @brief Все данные приложения в одном объекте.
struct DatabaseSnapshot {
    std::vector<StudentData> students;       ///< Студенты.
    std::vector<TeacherData> teachers;       ///< Преподаватели.
    std::vector<SubjectData> subjects;       ///< Предметы.
    std::vector<LessonData> lessons;         ///< Занятия.
    std::vector<AttendanceData> attendance;  ///< Отметки посещаемости.
};

} // namespace attendance
