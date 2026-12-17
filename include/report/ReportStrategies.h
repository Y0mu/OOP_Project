#pragma once

#include "report/ReportStrategy.h"

#include <string>

namespace attendance {

/// @brief Text report for one student: totals for the period.
class StudentReportStrategy final : public IReportStrategy {
public:
    /// @brief Creates a student report.
    /// @param studentId Positive student ID.
    /// @param fromDate First day or empty for no limit.
    /// @param toDate Last day or empty for no limit.
    /// @throws ValidationException When the ID or the period is not valid.
    StudentReportStrategy(int studentId,
                          std::string fromDate = "",
                          std::string toDate = "");

    /// @return "Сводка по студенту".
    std::string getName() const override;
    /// @brief Builds a summary and a list of the student's lessons.
    /// @throws NotFoundException When the student does not exist.
    std::string generate(const DatabaseManager& database) const override;

private:
    int studentId_;
    std::string fromDate_;
    std::string toDate_;
};

/// @brief Text report for a group and period: one line per student.
class GroupReportStrategy final : public IReportStrategy {
public:
    /// @brief Creates a group report.
    /// @param groupNumber Group number.
    /// @param fromDate First day or empty for no limit.
    /// @param toDate Last day or empty for no limit.
    /// @throws ValidationException When the group or the period is not valid.
    GroupReportStrategy(std::string groupNumber,
                        std::string fromDate = "",
                        std::string toDate = "");

    /// @return "Сводка по группе".
    std::string getName() const override;
    /// @brief Builds a table for every student and totals for the group.
    std::string generate(const DatabaseManager& database) const override;

private:
    std::string groupNumber_;
    std::string fromDate_;
    std::string toDate_;
};

/// @brief Text report for one lesson: who was present and who was not.
class LessonReportStrategy final : public IReportStrategy {
public:
    /// @brief Creates a lesson report.
    /// @param lessonId Positive lesson ID.
    /// @throws ValidationException When the ID is not positive.
    explicit LessonReportStrategy(int lessonId);

    /// @return "Сводка по занятию".
    std::string getName() const override;
    /// @brief Builds the lesson info, totals and a list of students.
    /// @throws NotFoundException When the lesson does not exist.
    std::string generate(const DatabaseManager& database) const override;

private:
    int lessonId_;
};

} // namespace attendance
