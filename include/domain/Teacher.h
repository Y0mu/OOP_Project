#pragma once

#include "domain/Person.h"

#include <string>

namespace attendance {

/// @brief Преподаватель: Person с кафедрой и должностью.
class Teacher final : public Person {
public:
    /// @brief Создаёт преподавателя с проверенными полями.
    /// @param id Положительный уникальный ID.
    /// @param fullName ФИО преподавателя.
    /// @param department Название кафедры.
    /// @param position Должность, например "доцент".
    /// @throws ValidationException Если какое-либо поле некорректно.
    Teacher(int id,
            std::string fullName,
            std::string department,
            std::string position);

    /// @return Название кафедры.
    const std::string& getDepartment() const noexcept;
    /// @return Название должности.
    const std::string& getPosition() const noexcept;

    /// @brief Меняет кафедру после проверки.
    /// @param department Новое название кафедры.
    /// @throws ValidationException Если значение некорректно.
    void setDepartment(const std::string& department);
    /// @brief Меняет должность после проверки.
    /// @param position Новая должность.
    /// @throws ValidationException Если значение некорректно.
    void setPosition(const std::string& position);

    /// @return Всегда "teacher".
    std::string getRole() const override;
    /// @return Всегда "Преподаватель".
    std::string getRoleRu() const override;
    /// @brief Печатает поля Person, кафедру и должность.
    void printInfo(std::ostream& out) const override;

private:
    std::string department_;
    std::string position_;
};

} // namespace attendance
