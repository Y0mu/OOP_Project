#pragma once

#include "domain/Person.h"

#include <string>

namespace attendance {

// Teacher: Person + department and position.
class Teacher final : public Person {
public:
    Teacher(int id,
            std::string fullName,
            std::string department,
            std::string position);

    const std::string& getDepartment() const noexcept;
    const std::string& getPosition() const noexcept;

    void setDepartment(const std::string& department);
    void setPosition(const std::string& position);

    std::string getRole() const override;
    std::string getRoleRu() const override;
    void printInfo(std::ostream& out) const override;

private:
    std::string department_;
    std::string position_;
};

} // namespace attendance
