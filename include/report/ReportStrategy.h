#pragma once

#include <string>

namespace attendance {

class DatabaseManager;

/// @brief Report strategy interface (Strategy pattern).
///
/// Each strategy has its own query and output format.
/// DatabaseManager only calls generate().
class IReportStrategy {
public:
    virtual ~IReportStrategy() = default;

    /// @return Human-readable report name.
    virtual std::string getName() const = 0;
    /// @brief Builds the report text.
    /// @param database Data source.
    /// @return Report text.
    virtual std::string generate(const DatabaseManager& database) const = 0;
};

} // namespace attendance
