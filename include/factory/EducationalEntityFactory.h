#pragma once

#include "factory/IEntityFactory.h"

namespace attendance {

// Real factory for students, teachers and lessons.
// Each create* method hides creation and validation.
class EducationalEntityFactory final : public IEntityFactory {
public:
    std::shared_ptr<Student> createStudent(
        int id,
        const std::string& fullName,
        const std::string& groupNumber) const override;

    std::shared_ptr<Teacher> createTeacher(
        int id,
        const std::string& fullName,
        const std::string& department,
        const std::string& position) const override;

    std::shared_ptr<Lesson> createLesson(
        int id,
        const std::string& date,
        const std::string& discipline,
        const std::string& topic,
        LessonType type,
        const std::string& groupNumber,
        int teacherId) const override;

    std::shared_ptr<Subject> createSubject(
        int id,
        const std::string& name) const override;
};

} // namespace attendance
