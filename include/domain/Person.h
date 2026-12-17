#pragma once

#include <iosfwd>
#include <string>

namespace attendance {

/// @brief Базовый класс всех людей в системе.
///
/// Хранит общие поля (id и ФИО) и виртуальный интерфейс.
/// Student и Teacher добавляют свои поля и переопределяют роли.
class Person {
public:
    /// @brief Создаёт человека с проверенными полями.
    /// @param id Положительный уникальный ID.
    /// @param fullName ФИО человека.
    /// @throws ValidationException Если ID или ФИО некорректны.
    Person(int id, std::string fullName);
    virtual ~Person() = default;

    Person(const Person&) = default;
    Person& operator=(const Person&) = default;

    /// @return Уникальный ID.
    int getId() const noexcept;
    /// @return ФИО.
    const std::string& getFullName() const noexcept;

    /// @brief Меняет ФИО после проверки.
    /// @param fullName Новое ФИО.
    /// @throws ValidationException Если ФИО некорректно.
    void setFullName(const std::string& fullName);

    /// @brief Роль на английском: "student" или "teacher".
    virtual std::string getRole() const = 0;

    /// @brief Роль на русском для интерфейса.
    virtual std::string getRoleRu() const = 0;

    /// @brief Печатает общие поля. Наследники добавляют свои.
    /// @param out Поток вывода.
    virtual void printInfo(std::ostream& out) const;

    /// @return Текст, полученный через printInfo().
    std::string info() const;

private:
    int id_;             ///< ID не меняется после создания.
    std::string fullName_;
};

/// @brief Печатает человека через виртуальный printInfo().
std::ostream& operator<<(std::ostream& out, const Person& person);

} // namespace attendance
