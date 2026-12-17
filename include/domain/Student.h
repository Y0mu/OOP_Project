#pragma once

#include "domain/Person.h"

#include <string>

namespace attendance {

/// @brief Студент: Person с номером группы.
class Student final : public Person {
public:
    /// @brief Создаёт студента с проверенными полями.
    /// @param id Положительный уникальный ID.
    /// @param fullName ФИО студента.
    /// @param groupNumber Номер группы, например "25943".
    /// @throws ValidationException Если какое-либо поле некорректно.
    Student(int id, std::string fullName, std::string groupNumber);

    /// @return Номер группы.
    const std::string& getGroupNumber() const noexcept;
    /// @brief Меняет номер группы после проверки.
    /// @param groupNumber Новый номер группы.
    /// @throws ValidationException Если номер группы некорректен.
    void setGroupNumber(const std::string& groupNumber);

    /// @return Всегда "student".
    std::string getRole() const override;
    /// @return Всегда "Студент".
    std::string getRoleRu() const override;
    /// @brief Печатает поля Person и номер группы.
    void printInfo(std::ostream& out) const override;

private:
    std::string groupNumber_;
};

} // namespace attendance
