#pragma once

#include <iosfwd>
#include <string>

namespace attendance {

/// @brief One subject from the schedule.
class Subject {
public:
    /// @brief Creates a subject with checked fields.
    /// @param id Positive unique ID.
    /// @param name Subject name.
    /// @throws ValidationException When the ID or the name is not valid.
    Subject(int id, std::string name);

    /// @return Unique ID.
    int getId() const noexcept;
    /// @return Subject name.
    const std::string& getName() const noexcept;
    /// @brief Changes the subject name after validation.
    /// @param name New subject name.
    /// @throws ValidationException When the name is not valid.
    void setName(const std::string& name);

    /// @brief Prints the subject ID and name.
    /// @param out Output stream.
    void printInfo(std::ostream& out) const;

private:
    int id_;  ///< Fixed ID.
    std::string name_;
};

} // namespace attendance
