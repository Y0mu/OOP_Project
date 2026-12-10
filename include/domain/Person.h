#pragma once

#include <iosfwd>
#include <string>

namespace attendance {

// Base class for all people.
// Common fields and virtual interface.
class Person {
public:
    Person(int id, std::string fullName);
    virtual ~Person() = default;

    Person(const Person&) = default;
    Person& operator=(const Person&) = default;

    int getId() const noexcept;
    const std::string& getFullName() const noexcept;

    // Setter checks the value (may throw).
    void setFullName(const std::string& fullName);

    // English role id: "student" / "teacher".
    virtual std::string getRole() const = 0;

    // Russian role name for the UI.
    virtual std::string getRoleRu() const = 0;

    // Subclasses add their fields.
    virtual void printInfo(std::ostream& out) const;

    // Text form via printInfo().
    std::string info() const;

private:
    int id_;             // id never changes
    std::string fullName_;
};

std::ostream& operator<<(std::ostream& out, const Person& person);

} // namespace attendance
