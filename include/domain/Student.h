#pragma once

#include "domain/Person.h"

#include <string>

namespace attendance {

/// @brief Student: a Person with a group number.
class Student final : public Person {
public:
    /// @brief Creates a student with checked fields.
    /// @param id Positive unique ID.
    /// @param fullName Full name of the student.
    /// @param groupNumber Group number, for example "25943".
    /// @throws ValidationException When a field is not valid.
    Student(int id, std::string fullName, std::string groupNumber);

    /// @return Group number.
    const std::string& getGroupNumber() const noexcept;
    /// @brief Changes the group number after validation.
    /// @param groupNumber New group number.
    /// @throws ValidationException When the group number is not valid.
    void setGroupNumber(const std::string& groupNumber);

    /// @return Always "student".
    std::string getRole() const override;
    /// @return Always "Студент".
    std::string getRoleRu() const override;
    /// @brief Prints the person fields and the group number.
    void printInfo(std::ostream& out) const override;

private:
    std::string groupNumber_;
};

} // namespace attendance
