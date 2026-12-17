#pragma once

#include <iosfwd>
#include <string>

namespace attendance {

/// @brief Один предмет из расписания.
class Subject {
public:
    /// @brief Создаёт предмет с проверенными полями.
    /// @param id Положительный уникальный ID.
    /// @param name Название предмета.
    /// @throws ValidationException Если ID или название некорректны.
    Subject(int id, std::string name);

    /// @return Уникальный ID.
    int getId() const noexcept;
    /// @return Название предмета.
    const std::string& getName() const noexcept;
    /// @brief Меняет название предмета после проверки.
    /// @param name Новое название предмета.
    /// @throws ValidationException Если название некорректно.
    void setName(const std::string& name);

    /// @brief Печатает ID и название предмета.
    /// @param out Поток вывода.
    void printInfo(std::ostream& out) const;

private:
    int id_;  ///< Фиксированный ID.
    std::string name_;
};

} // namespace attendance
