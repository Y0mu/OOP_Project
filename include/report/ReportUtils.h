#pragma once

#include <memory>
#include <string>
#include <vector>

namespace attendance {

class DatabaseManager;
class Student;
class Lesson;

/// @brief Итоги посещаемости для одного студента или группы.
struct AttendanceStats {
    int totalLessons = 0;  ///< Занятий за период.
    int present = 0;       ///< Посещено занятий.
    int excused = 0;       ///< Пропусков по уважительной причине.
    int unexcused = 0;     ///< Пропусков по неуважительной причине или без отметки.

    /// @brief Процент = присутствия / всего занятий.
    /// @return Значение от 0 до 100; ноль, если занятий нет.
    double attendancePercent() const noexcept;
};

/// @brief Находит студентов группы.
/// @param database Источник данных.
/// @param groupNumber Номер группы.
/// @return Студенты, отсортированные по ФИО.
std::vector<std::shared_ptr<Student>> studentsOfGroup(
    const DatabaseManager& database,
    const std::string& groupNumber);

/// @brief Находит занятия группы за период.
/// @param database Источник данных.
/// @param groupNumber Номер группы.
/// @param fromDate Первый день или пустая строка без ограничения.
/// @param toDate Последний день или пустая строка без ограничения.
/// @return Занятия, отсортированные по дате, затем по ID.
std::vector<std::shared_ptr<Lesson>> lessonsOfGroup(
    const DatabaseManager& database,
    const std::string& groupNumber,
    const std::string& fromDate,
    const std::string& toDate);

/// @brief Считает посещаемость одного студента на заданных занятиях.
///
/// Занятие без отметки считается пропуском по неуважительной причине.
/// @param database Источник данных.
/// @param student Проверяемый студент.
/// @param lessons Проверяемые занятия.
/// @return Итоги студента.
AttendanceStats collectStatistics(
    const DatabaseManager& database,
    const Student& student,
    const std::vector<std::shared_ptr<Lesson>>& lessons);

/// @brief Форматирует период для текстовых отчётов.
/// @param fromDate Первый день или пустая строка.
/// @param toDate Последний день или пустая строка.
/// @return "весь период", "с X по Y", "с X" или "по Y".
std::string formatPeriod(const std::string& fromDate,
                         const std::string& toDate);

} // namespace attendance
