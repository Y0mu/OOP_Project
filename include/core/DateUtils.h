#pragma once

#include <string>

namespace attendance::dates {

// Check YYYY-MM-DD date,
// including leap years.
bool isValidIsoDate(const std::string& value);

// Today as YYYY-MM-DD.
std::string todayIso();

// Is the date inside the period?
// Empty from/to means no limit.
bool isInPeriod(const std::string& date,
                const std::string& from,
                const std::string& to);

} // namespace attendance::dates
