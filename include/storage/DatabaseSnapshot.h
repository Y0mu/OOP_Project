#pragma once

#include "domain/Enums.h"

#include <string>
#include <vector>

namespace attendance {

/// @brief Simple structs for one data snapshot.
///
/// Storage does not depend on domain classes: it saves and loads plain data.

/// @brief Stored student data.
struct StudentData {
    int id = 0;               ///< Student ID.
    std::string fullName;     ///< Full name.
    std::string groupNumber;  ///< Group number.
};

/// @brief Stored teacher data.
struct TeacherData {
    int id = 0;               ///< Teacher ID.
    std::string fullName;     ///< Full name.
    std::string department;   ///< Department name.
    std::string position;     ///< Position name.
};

/// @brief Stored subject data.
struct SubjectData {
    int id = 0;       ///< Subject ID.
    std::string name; ///< Subject name.
};

/// @brief Stored lesson data.
struct LessonData {
    int id = 0;                                ///< Lesson ID.
    std::string date;                          ///< Date in YYYY-MM-DD format.
    std::string discipline;                    ///< Subject name.
    std::string topic;                         ///< Topic or empty string.
    LessonType type = LessonType::Lecture;     ///< Lesson type.
    std::string groupNumber;                   ///< Group number.
    int teacherId = 0;                         ///< Teacher ID.
};

/// @brief Stored attendance mark.
struct AttendanceData {
    int studentId = 0;                                         ///< Student ID.
    int lessonId = 0;                                          ///< Lesson ID.
    AttendanceStatus status = AttendanceStatus::Present;       ///< Status.
};

/// @brief All data of the application in one object.
struct DatabaseSnapshot {
    std::vector<StudentData> students;       ///< Students.
    std::vector<TeacherData> teachers;       ///< Teachers.
    std::vector<SubjectData> subjects;       ///< Subjects.
    std::vector<LessonData> lessons;         ///< Lessons.
    std::vector<AttendanceData> attendance;  ///< Attendance marks.
};

} // namespace attendance
