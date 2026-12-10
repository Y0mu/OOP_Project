#pragma once

#include "domain/Enums.h"

#include <iosfwd>
#include <string>

namespace attendance {

// One lesson: date, discipline, topic, type,
// group and teacher id.
class Lesson {
public:
    Lesson(int id,
           std::string date,
           std::string discipline,
           std::string topic,
           LessonType type,
           std::string groupNumber,
           int teacherId);

    int getId() const noexcept;
    const std::string& getDate() const noexcept;
    const std::string& getDiscipline() const noexcept;
    const std::string& getTopic() const noexcept;
    LessonType getType() const noexcept;
    const std::string& getGroupNumber() const noexcept;
    int getTeacherId() const noexcept;

    void setDate(const std::string& date);
    void setDiscipline(const std::string& discipline);
    void setTopic(const std::string& topic);
    void setType(LessonType type);
    void setGroupNumber(const std::string& groupNumber);
    void setTeacherId(int teacherId);

    void printInfo(std::ostream& out) const;
    std::string info() const;

private:
    int id_;             // fixed id
    std::string date_;   // YYYY-MM-DD
    std::string discipline_;
    std::string topic_;
    std::string groupNumber_;
    LessonType type_;
    int teacherId_;
};

std::ostream& operator<<(std::ostream& out, const Lesson& lesson);

} // namespace attendance
