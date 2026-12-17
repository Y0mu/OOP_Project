#pragma once

#include "domain/Enums.h"

#include <memory>
#include <string>

namespace attendance {

class Student;
class Teacher;
class Lesson;
class Subject;

/// @brief Factory interface for domain objects (Factory Method pattern).
///
/// The real factory decides what to create and checks the fields.
/// DatabaseManager does not depend on concrete classes.
class IEntityFactory {
public:
    virtual ~IEntityFactory() = default;

    /// @brief Creates a student.
    /// @param id Unique ID.
    /// @param fullName Full name.
    /// @param groupNumber Group number.
    /// @return New student object.
    /// @throws ValidationException When a field is not valid.
    virtual std::shared_ptr<Student> createStudent(
        int id,
        const std::string& fullName,
        const std::string& groupNumber) const = 0;

    /// @brief Creates a teacher.
    /// @param id Unique ID.
    /// @param fullName Full name.
    /// @param department Department name.
    /// @param position Position name.
    /// @return New teacher object.
    /// @throws ValidationException When a field is not valid.
    virtual std::shared_ptr<Teacher> createTeacher(
        int id,
        const std::string& fullName,
        const std::string& department,
        const std::string& position) const = 0;

    /// @brief Creates a lesson.
    /// @param id Unique ID.
    /// @param date Date in YYYY-MM-DD format.
    /// @param discipline Subject name.
    /// @param topic Lesson topic or an empty string.
    /// @param type Lesson type.
    /// @param groupNumber Group number.
    /// @param teacherId Teacher ID.
    /// @return New lesson object.
    /// @throws ValidationException When a field is not valid.
    virtual std::shared_ptr<Lesson> createLesson(
        int id,
        const std::string& date,
        const std::string& discipline,
        const std::string& topic,
        LessonType type,
        const std::string& groupNumber,
        int teacherId) const = 0;

    /// @brief Creates a subject.
    /// @param id Unique ID.
    /// @param name Subject name.
    /// @return New subject object.
    /// @throws ValidationException When a field is not valid.
    virtual std::shared_ptr<Subject> createSubject(
        int id,
        const std::string& name) const = 0;
};

} // namespace attendance
