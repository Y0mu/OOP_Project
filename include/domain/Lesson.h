#pragma once

#include "domain/Enums.h"

#include <iosfwd>
#include <string>

namespace attendance {

/// @brief Одно занятие: дата, предмет, тема, тип, группа и преподаватель.
class Lesson {
public:
    /// @brief Создаёт занятие с проверенными полями.
    /// @param id Положительный уникальный ID.
    /// @param date Дата занятия в формате YYYY-MM-DD.
    /// @param discipline Название предмета.
    /// @param topic Тема занятия. Может быть пустой.
    /// @param type Лекция, семинар или лабораторная.
    /// @param groupNumber Группа, для которой проводится занятие.
    /// @param teacherId ID преподавателя.
    /// @throws ValidationException Если какое-либо поле некорректно.
    Lesson(int id,
           std::string date,
           std::string discipline,
           std::string topic,
           LessonType type,
           std::string groupNumber,
           int teacherId);

    /// @return Уникальный ID.
    int getId() const noexcept;
    /// @return Дата в формате YYYY-MM-DD.
    const std::string& getDate() const noexcept;
    /// @return Название предмета.
    const std::string& getDiscipline() const noexcept;
    /// @return Тема занятия или пустая строка.
    const std::string& getTopic() const noexcept;
    /// @return Тип занятия.
    LessonType getType() const noexcept;
    /// @return Номер группы.
    const std::string& getGroupNumber() const noexcept;
    /// @return ID преподавателя.
    int getTeacherId() const noexcept;

    /// @brief Меняет дату после проверки.
    /// @param date Новая дата в формате YYYY-MM-DD.
    /// @throws ValidationException Если дата некорректна.
    void setDate(const std::string& date);
    /// @brief Меняет название предмета после проверки.
    /// @param discipline Новое название предмета.
    /// @throws ValidationException Если название некорректно.
    void setDiscipline(const std::string& discipline);
    /// @brief Меняет тему. Пустая тема допустима.
    /// @param topic Новая тема.
    /// @throws ValidationException Если тема слишком длинная.
    void setTopic(const std::string& topic);
    /// @brief Меняет тип занятия после проверки.
    /// @param type Новый тип занятия.
    /// @throws ValidationException Если тип неизвестен.
    void setType(LessonType type);
    /// @brief Меняет номер группы после проверки.
    /// @param groupNumber Новый номер группы.
    /// @throws ValidationException Если номер группы некорректен.
    void setGroupNumber(const std::string& groupNumber);
    /// @brief Меняет ID преподавателя после проверки.
    /// @param teacherId Новый положительный ID преподавателя.
    /// @throws ValidationException Если ID не положительный.
    void setTeacherId(int teacherId);

    /// @brief Печатает все поля занятия.
    /// @param out Поток вывода.
    void printInfo(std::ostream& out) const;
    /// @return Текстовая форма занятия.
    std::string info() const;

private:
    int id_;             ///< Фиксированный ID.
    std::string date_;   ///< Дата в формате YYYY-MM-DD.
    std::string discipline_;
    std::string topic_;
    std::string groupNumber_;
    LessonType type_;
    int teacherId_;
};

/// @brief Печатает занятие через printInfo().
std::ostream& operator<<(std::ostream& out, const Lesson& lesson);

} // namespace attendance
