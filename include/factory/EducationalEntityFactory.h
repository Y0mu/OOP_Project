#pragma once

#include "factory/IEntityFactory.h"

namespace attendance {

/// @brief Реальная фабрика студентов, преподавателей, предметов и занятий.
///
/// Каждый метод create* скрывает создание объекта и проверку полей.
class EducationalEntityFactory final : public IEntityFactory {
public:
    /// @copydoc IEntityFactory::createStudent
    std::shared_ptr<Student> createStudent(
        int id,
        const std::string& fullName,
        const std::string& groupNumber) const override;

    /// @copydoc IEntityFactory::createTeacher
    std::shared_ptr<Teacher> createTeacher(
        int id,
        const std::string& fullName,
        const std::string& department,
        const std::string& position) const override;

    /// @copydoc IEntityFactory::createLesson
    std::shared_ptr<Lesson> createLesson(
        int id,
        const std::string& date,
        const std::string& discipline,
        const std::string& topic,
        LessonType type,
        const std::string& groupNumber,
        int teacherId) const override;

    /// @copydoc IEntityFactory::createSubject
    std::shared_ptr<Subject> createSubject(
        int id,
        const std::string& name) const override;
};

} // namespace attendance
