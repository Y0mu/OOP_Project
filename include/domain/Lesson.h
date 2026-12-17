#pragma once

#include "domain/Enums.h"

#include <iosfwd>
#include <string>

namespace attendance {

/// @brief One lesson: date, discipline, topic, type, group and teacher.
class Lesson {
public:
    /// @brief Creates a lesson with checked fields.
    /// @param id Positive unique ID.
    /// @param date Lesson date in YYYY-MM-DD format.
    /// @param discipline Subject name.
    /// @param topic Lesson topic. May be empty.
    /// @param type Lecture, seminar or laboratory.
    /// @param groupNumber Group the lesson is for.
    /// @param teacherId ID of the teacher.
    /// @throws ValidationException When a field is not valid.
    Lesson(int id,
           std::string date,
           std::string discipline,
           std::string topic,
           LessonType type,
           std::string groupNumber,
           int teacherId);

    /// @return Unique ID.
    int getId() const noexcept;
    /// @return Date in YYYY-MM-DD format.
    const std::string& getDate() const noexcept;
    /// @return Subject name.
    const std::string& getDiscipline() const noexcept;
    /// @return Lesson topic or an empty string.
    const std::string& getTopic() const noexcept;
    /// @return Lesson type.
    LessonType getType() const noexcept;
    /// @return Group number.
    const std::string& getGroupNumber() const noexcept;
    /// @return ID of the teacher.
    int getTeacherId() const noexcept;

    /// @brief Changes the date after validation.
    /// @param date New date in YYYY-MM-DD format.
    /// @throws ValidationException When the date is not valid.
    void setDate(const std::string& date);
    /// @brief Changes the subject name after validation.
    /// @param discipline New subject name.
    /// @throws ValidationException When the name is not valid.
    void setDiscipline(const std::string& discipline);
    /// @brief Changes the topic. An empty topic is allowed.
    /// @param topic New topic.
    /// @throws ValidationException When the topic is too long.
    void setTopic(const std::string& topic);
    /// @brief Changes the lesson type after validation.
    /// @param type New lesson type.
    /// @throws ValidationException When the type is unknown.
    void setType(LessonType type);
    /// @brief Changes the group number after validation.
    /// @param groupNumber New group number.
    /// @throws ValidationException When the group number is not valid.
    void setGroupNumber(const std::string& groupNumber);
    /// @brief Changes the teacher ID after validation.
    /// @param teacherId New positive teacher ID.
    /// @throws ValidationException When the ID is not positive.
    void setTeacherId(int teacherId);

    /// @brief Prints all lesson fields.
    /// @param out Output stream.
    void printInfo(std::ostream& out) const;
    /// @return Text form of the lesson.
    std::string info() const;

private:
    int id_;             ///< Fixed ID.
    std::string date_;   ///< Date in YYYY-MM-DD format.
    std::string discipline_;
    std::string topic_;
    std::string groupNumber_;
    LessonType type_;
    int teacherId_;
};

/// @brief Prints a lesson through printInfo().
std::ostream& operator<<(std::ostream& out, const Lesson& lesson);

} // namespace attendance
