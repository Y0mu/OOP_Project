#pragma once

#include <iosfwd>
#include <string>

namespace attendance {

// One subject from the schedule.
class Subject {
public:
    Subject(int id, std::string name);

    int getId() const noexcept;
    const std::string& getName() const noexcept;
    void setName(const std::string& name);

    void printInfo(std::ostream& out) const;

private:
    int id_;  // fixed id
    std::string name_;
};

} // namespace attendance
