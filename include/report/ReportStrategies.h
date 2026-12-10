#pragma once

#include "report/ReportStrategy.h"

#include <string>

namespace attendance {

// Report for one student.
class StudentReportStrategy final : public IReportStrategy {
public:
    StudentReportStrategy(int studentId,
                          std::string fromDate = "",
                          std::string toDate = "");

    std::string getName() const override;
    std::string generate(const DatabaseManager& database) const override;

private:
    int studentId_;
    std::string fromDate_;
    std::string toDate_;
};

// Report for a group and period.
class GroupReportStrategy final : public IReportStrategy {
public:
    GroupReportStrategy(std::string groupNumber,
                        std::string fromDate = "",
                        std::string toDate = "");

    std::string getName() const override;
    std::string generate(const DatabaseManager& database) const override;

private:
    std::string groupNumber_;
    std::string fromDate_;
    std::string toDate_;
};

// Report for one lesson.
class LessonReportStrategy final : public IReportStrategy {
public:
    explicit LessonReportStrategy(int lessonId);

    std::string getName() const override;
    std::string generate(const DatabaseManager& database) const override;

private:
    int lessonId_;
};

} // namespace attendance
