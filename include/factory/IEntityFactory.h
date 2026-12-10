#pragma once

#include "domain/Enums.h"

#include <memory>
#include <string>

namespace attendance {

class Student;
class Teacher;
class Lesson;
class Subject;

// Entity factory (Factory Method).
// The real factory decides what to create.
// DatabaseManager does not depend on concrete classes.
class IEntityFactory {
public:
    virtual ~IEntityFactory() = default;

    virtual std::shared_ptr<Student> createStudent(
        int id,
        const std::string& fullName,
        const std::string& groupNumber) const = 0;

    virtual std::shared_ptr<Teacher> createTeacher(
        int id,
        const std::string& fullName,
        const std::string& department,
        const std::string& position) const = 0;

    virtual std::shared_ptr<Lesson> createLesson(
        int id,
        const std::string& date,
        const std::string& discipline,
        const std::string& topic,
        LessonType type,
        const std::string& groupNumber,
        int teacherId) const = 0;

    virtual std::shared_ptr<Subject> createSubject(
        int id,
        const std::string& name) const = 0;
};

} // namespace attendance
