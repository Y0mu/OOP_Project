#pragma once

#include "domain/Person.h"

#include <string>

namespace attendance {

/// @brief Teacher: a Person with a department and a position.
class Teacher final : public Person {
public:
    /// @brief Creates a teacher with checked fields.
    /// @param id Positive unique ID.
    /// @param fullName Full name of the teacher.
    /// @param department Department name.
    /// @param position Position, for example "доцент".
    /// @throws ValidationException When a field is not valid.
    Teacher(int id,
            std::string fullName,
            std::string department,
            std::string position);

    /// @return Department name.
    const std::string& getDepartment() const noexcept;
    /// @return Position name.
    const std::string& getPosition() const noexcept;

    /// @brief Changes the department after validation.
    /// @param department New department name.
    /// @throws ValidationException When the value is not valid.
    void setDepartment(const std::string& department);
    /// @brief Changes the position after validation.
    /// @param position New position.
    /// @throws ValidationException When the value is not valid.
    void setPosition(const std::string& position);

    /// @return Always "teacher".
    std::string getRole() const override;
    /// @return Always "Преподаватель".
    std::string getRoleRu() const override;
    /// @brief Prints the person fields, department and position.
    void printInfo(std::ostream& out) const override;

private:
    std::string department_;
    std::string position_;
};

} // namespace attendance
