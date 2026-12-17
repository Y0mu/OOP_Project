#pragma once

#include <iosfwd>
#include <string>

namespace attendance {

/// @brief Base class for all people in the system.
///
/// Keeps the common fields (id and full name) and the virtual interface.
/// Student and Teacher add their own fields and override the role methods.
class Person {
public:
    /// @brief Creates a person with checked fields.
    /// @param id Positive unique ID.
    /// @param fullName Full name of the person.
    /// @throws ValidationException When the ID or the name is not valid.
    Person(int id, std::string fullName);
    virtual ~Person() = default;

    Person(const Person&) = default;
    Person& operator=(const Person&) = default;

    /// @return Unique ID.
    int getId() const noexcept;
    /// @return Full name.
    const std::string& getFullName() const noexcept;

    /// @brief Changes the full name after validation.
    /// @param fullName New full name.
    /// @throws ValidationException When the name is not valid.
    void setFullName(const std::string& fullName);

    /// @brief English role id: "student" or "teacher".
    virtual std::string getRole() const = 0;

    /// @brief Russian role name for the UI.
    virtual std::string getRoleRu() const = 0;

    /// @brief Prints common fields. Subclasses add their own fields.
    /// @param out Output stream.
    virtual void printInfo(std::ostream& out) const;

    /// @return Text form built through printInfo().
    std::string info() const;

private:
    int id_;             ///< ID never changes after creation.
    std::string fullName_;
};

/// @brief Prints a person through the virtual printInfo().
std::ostream& operator<<(std::ostream& out, const Person& person);

} // namespace attendance
