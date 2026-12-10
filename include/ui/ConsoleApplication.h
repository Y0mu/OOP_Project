#pragma once

#include "domain/Enums.h"

#include <string>

namespace attendance {

class DatabaseManager;

// Console UI. All data goes through DatabaseManager,
// so the UI does not depend on storage details.
class ConsoleApplication {
public:
    ConsoleApplication(DatabaseManager& database,
                       std::string dataDirectory);

    void run();

private:
    void printBanner() const;
    void printMainMenu() const;

    void studentsMenu();
    void teachersMenu();
    void lessonsMenu();
    void attendanceMenu();
    void reportsMenu();

    void showStudents() const;
    void showTeachers() const;
    void showLessons() const;
    void showLessonAttendance(int lessonId) const;

    std::string readLine(const std::string& prompt) const;
    int readInt(const std::string& prompt) const;
    std::string readRequiredDate(const std::string& prompt) const;
    std::string readOptionalDate(const std::string& prompt) const;
    LessonType readLessonType() const;
    AttendanceStatus readAttendanceStatus() const;
    bool confirm(const std::string& prompt) const;
    void pause() const;

    void saveData();
    void loadData();

    DatabaseManager& database_;
    std::string dataDirectory_;
    bool dirty_ = false;
};

} // namespace attendance
