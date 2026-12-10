#include "domain/Student.h"

#include "core/Validators.h"

#include <ostream>
#include <utility>

namespace attendance {

Student::Student(int id, std::string fullName, std::string groupNumber)
    : Person(id, std::move(fullName)),
      groupNumber_(validators::requireGroupNumber(groupNumber)) {}

const std::string& Student::getGroupNumber() const noexcept {
    return groupNumber_;
}

void Student::setGroupNumber(const std::string& groupNumber) {
    groupNumber_ = validators::requireGroupNumber(groupNumber);
}

std::string Student::getRole() const {
    return "student";
}

std::string Student::getRoleRu() const {
    return "Студент";
}

void Student::printInfo(std::ostream& out) const {
    Person::printInfo(out);
    out << ", группа: " << groupNumber_;
}

} // namespace attendance
