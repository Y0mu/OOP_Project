#include "domain/Teacher.h"

#include "core/Validators.h"

#include <ostream>
#include <utility>

namespace attendance {

Teacher::Teacher(int id,
                 std::string fullName,
                 std::string department,
                 std::string position)
    : Person(id, std::move(fullName)),
      department_(validators::requireText(department, "Кафедра", 2, 100)),
      position_(validators::requireText(position, "Должность", 2, 100)) {}

const std::string& Teacher::getDepartment() const noexcept {
    return department_;
}

const std::string& Teacher::getPosition() const noexcept {
    return position_;
}

void Teacher::setDepartment(const std::string& department) {
    department_ = validators::requireText(department, "Кафедра", 2, 100);
}

void Teacher::setPosition(const std::string& position) {
    position_ = validators::requireText(position, "Должность", 2, 100);
}

std::string Teacher::getRole() const {
    return "teacher";
}

std::string Teacher::getRoleRu() const {
    return "Преподаватель";
}

void Teacher::printInfo(std::ostream& out) const {
    Person::printInfo(out);
    out << ", кафедра: " << department_
        << ", должность: " << position_;
}

} // namespace attendance
