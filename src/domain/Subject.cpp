#include "domain/Subject.h"

#include "core/Validators.h"

#include <ostream>

namespace attendance {

Subject::Subject(int id, std::string name)
    : id_(validators::requirePositiveId(id, "ID предмета")),
      name_(validators::requireText(name, "Название предмета", 2, 100)) {}

int Subject::getId() const noexcept {
    return id_;
}

const std::string& Subject::getName() const noexcept {
    return name_;
}

void Subject::setName(const std::string& name) {
    name_ = validators::requireText(name, "Название предмета", 2, 100);
}

void Subject::printInfo(std::ostream& out) const {
    out << "[Предмет] ID=" << id_ << ", название: " << name_;
}

} // namespace attendance
