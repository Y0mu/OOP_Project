#pragma once

#include "report/ReportStrategy.h"

#include <string>

namespace attendance {

/// @brief Текстовый отчёт по одному студенту: итоги за период.
class StudentReportStrategy final : public IReportStrategy {
public:
    /// @brief Создаёт отчёт по студенту.
    /// @param studentId Положительный ID студента.
    /// @param fromDate Первый день или пустая строка без ограничения.
    /// @param toDate Последний день или пустая строка без ограничения.
    /// @throws ValidationException Если ID или период некорректны.
    StudentReportStrategy(int studentId,
                          std::string fromDate = "",
                          std::string toDate = "");

    /// @return "Сводка по студенту".
    std::string getName() const override;
    /// @brief Строит сводку и список занятий студента.
    /// @throws NotFoundException Если студент не найден.
    std::string generate(const DatabaseManager& database) const override;

private:
    int studentId_;
    std::string fromDate_;
    std::string toDate_;
};

/// @brief Текстовый отчёт по группе за период: строка на каждого студента.
class GroupReportStrategy final : public IReportStrategy {
public:
    /// @brief Создаёт отчёт по группе.
    /// @param groupNumber Номер группы.
    /// @param fromDate Первый день или пустая строка без ограничения.
    /// @param toDate Последний день или пустая строка без ограничения.
    /// @throws ValidationException Если группа или период некорректны.
    GroupReportStrategy(std::string groupNumber,
                        std::string fromDate = "",
                        std::string toDate = "");

    /// @return "Сводка по группе".
    std::string getName() const override;
    /// @brief Строит таблицу по студентам и итоги по группе.
    std::string generate(const DatabaseManager& database) const override;

private:
    std::string groupNumber_;
    std::string fromDate_;
    std::string toDate_;
};

/// @brief Текстовый отчёт по занятию: кто пришёл, а кто нет.
class LessonReportStrategy final : public IReportStrategy {
public:
    /// @brief Создаёт отчёт по занятию.
    /// @param lessonId Положительный ID занятия.
    /// @throws ValidationException Если ID не положительный.
    explicit LessonReportStrategy(int lessonId);

    /// @return "Сводка по занятию".
    std::string getName() const override;
    /// @brief Строит сведения о занятии, итоги и список студентов.
    /// @throws NotFoundException Если занятие не найдено.
    std::string generate(const DatabaseManager& database) const override;

private:
    int lessonId_;
};

} // namespace attendance
