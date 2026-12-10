#include "domain/Lesson.h"

#include "core/Exceptions.h"
#include "core/Validators.h"

#include <ostream>
#include <sstream>
#include <utility>

namespace attendance {

Lesson::Lesson(int id,
               std::string date,
               std::string discipline,
               std::string topic,
               LessonType type,
               std::string groupNumber,
               int teacherId)
    : id_(validators::requirePositiveId(id, "ID занятия")),
      date_(validators::requireIsoDate(date)),
      discipline_(validators::requireText(discipline, "Предмет", 2, 100)),
      topic_(validators::optionalText(topic, "Тема занятия", 200)),
      groupNumber_(validators::requireGroupNumber(groupNumber)),
      type_(type),
      teacherId_(validators::requirePositiveId(teacherId, "ID преподавателя")) {
    setType(type);
}

int Lesson::getId() const noexcept {
    return id_;
}

const std::string& Lesson::getDate() const noexcept {
    return date_;
}

const std::string& Lesson::getDiscipline() const noexcept {
    return discipline_;
}

const std::string& Lesson::getTopic() const noexcept {
    return topic_;
}

LessonType Lesson::getType() const noexcept {
    return type_;
}

const std::string& Lesson::getGroupNumber() const noexcept {
    return groupNumber_;
}

int Lesson::getTeacherId() const noexcept {
    return teacherId_;
}

void Lesson::setDate(const std::string& date) {
    date_ = validators::requireIsoDate(date);
}

void Lesson::setDiscipline(const std::string& discipline) {
    discipline_ = validators::requireText(discipline, "Предмет", 2, 100);
}

void Lesson::setTopic(const std::string& topic) {
    topic_ = validators::optionalText(topic, "Тема занятия", 200);
}

void Lesson::setType(LessonType type) {
    switch (type) {
    case LessonType::Lecture:
    case LessonType::Seminar:
    case LessonType::Laboratory:
        type_ = type;
        return;
    }
    throw ValidationException("Недопустимый тип учебного занятия.");
}

void Lesson::setGroupNumber(const std::string& groupNumber) {
    groupNumber_ = validators::requireGroupNumber(groupNumber);
}

void Lesson::setTeacherId(int teacherId) {
    teacherId_ = validators::requirePositiveId(teacherId, "ID преподавателя");
}

void Lesson::printInfo(std::ostream& out) const {
    out << "[Занятие] ID=" << id_
        << ", дата: " << date_
        << ", предмет: " << discipline_
        << ", тема: " << topic_
        << ", тип: " << toRussian(type_)
        << ", группа: " << groupNumber_
        << ", преподаватель ID=" << teacherId_;
}

std::string Lesson::info() const {
    std::ostringstream stream;
    printInfo(stream);
    return stream.str();
}

std::ostream& operator<<(std::ostream& out, const Lesson& lesson) {
    lesson.printInfo(out);
    return out;
}

} // namespace attendance
