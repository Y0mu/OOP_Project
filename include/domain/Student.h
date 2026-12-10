#pragma once

#include "domain/Person.h"

#include <string>

namespace attendance {

// Student: Person + group number.
class Student final : public Person {
public:
    Student(int id, std::string fullName, std::string groupNumber);

    const std::string& getGroupNumber() const noexcept;
    void setGroupNumber(const std::string& groupNumber);

    std::string getRole() const override;
    std::string getRoleRu() const override;
    void printInfo(std::ostream& out) const override;

private:
    std::string groupNumber_;
};

} // namespace attendance
