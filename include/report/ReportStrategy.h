#pragma once

#include <string>

namespace attendance {

class DatabaseManager;

// Report strategy interface (Strategy pattern).
// Each strategy has its own query and output format.
// DatabaseManager only calls generate().
class IReportStrategy {
public:
    virtual ~IReportStrategy() = default;

    virtual std::string getName() const = 0;
    virtual std::string generate(const DatabaseManager& database) const = 0;
};

} // namespace attendance
