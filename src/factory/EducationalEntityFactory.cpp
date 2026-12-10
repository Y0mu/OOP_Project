#include "factory/EducationalEntityFactory.h"

#include "domain/Lesson.h"
#include "domain/Student.h"
#include "domain/Subject.h"
#include "domain/Teacher.h"

namespace attendance {

std::shared_ptr<Student> EducationalEntityFactory::createStudent(
    int id,
    const std::string& fullName,
    const std::string& groupNumber) const {
    return std::make_shared<Student>(id, fullName, groupNumber);
}

std::shared_ptr<Teacher> EducationalEntityFactory::createTeacher(
    int id,
    const std::string& fullName,
    const std::string& department,
    const std::string& position) const {
    return std::make_shared<Teacher>(id, fullName, department, position);
}

std::shared_ptr<Lesson> EducationalEntityFactory::createLesson(
    int id,
    const std::string& date,
    const std::string& discipline,
    const std::string& topic,
    LessonType type,
    const std::string& groupNumber,
    int teacherId) const {
    return std::make_shared<Lesson>(
        id, date, discipline, topic, type, groupNumber, teacherId);
}

std::shared_ptr<Subject> EducationalEntityFactory::createSubject(
    int id,
    const std::string& name) const {
    return std::make_shared<Subject>(id, name);
}

} // namespace attendance
