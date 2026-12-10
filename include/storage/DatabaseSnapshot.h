#pragma once

#include "domain/Enums.h"

#include <string>
#include <vector>

namespace attendance {

// Simple structs for one data snapshot.
// Storage does not depend on domain classes.
struct StudentData {
    int id = 0;
    std::string fullName;
    std::string groupNumber;
};

struct TeacherData {
    int id = 0;
    std::string fullName;
    std::string department;
    std::string position;
};

struct SubjectData {
    int id = 0;
    std::string name;
};

struct LessonData {
    int id = 0;
    std::string date;
    std::string discipline;
    std::string topic;
    LessonType type = LessonType::Lecture;
    std::string groupNumber;
    int teacherId = 0;
};

struct AttendanceData {
    int studentId = 0;
    int lessonId = 0;
    AttendanceStatus status = AttendanceStatus::Present;
};

struct DatabaseSnapshot {
    std::vector<StudentData> students;
    std::vector<TeacherData> teachers;
    std::vector<SubjectData> subjects;
    std::vector<LessonData> lessons;
    std::vector<AttendanceData> attendance;
};

} // namespace attendance
