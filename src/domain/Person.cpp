#include "domain/Person.h"

#include "core/Validators.h"

#include <ostream>
#include <sstream>
#include <utility>

namespace attendance {

Person::Person(int id, std::string fullName)
    : id_(validators::requirePositiveId(id, "ID")),
      fullName_(validators::requireFullName(fullName)) {}

int Person::getId() const noexcept {
    return id_;
}

const std::string& Person::getFullName() const noexcept {
    return fullName_;
}

void Person::setFullName(const std::string& fullName) {
    fullName_ = validators::requireFullName(fullName);
}

void Person::printInfo(std::ostream& out) const {
    out << '[' << getRoleRu() << "] ID=" << id_
        << ", ФИО: " << fullName_;
}

std::string Person::info() const {
    std::ostringstream stream;
    printInfo(stream);
    return stream.str();
}

std::ostream& operator<<(std::ostream& out, const Person& person) {
    // Virtual call through a base class reference (polymorphism).
    person.printInfo(out);
    return out;
}

} // namespace attendance
