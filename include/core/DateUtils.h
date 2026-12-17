#pragma once

#include <string>

namespace attendance::dates {

/// @brief Checks a date in YYYY-MM-DD format.
///
/// Leap years and the number of days in a month are taken into account.
/// @param value Date text.
/// @return True if the date is real and inside 1900..2200.
bool isValidIsoDate(const std::string& value);

/// @brief Returns today's date as YYYY-MM-DD.
std::string todayIso();

/// @brief Checks that the date is inside the period.
///
/// An empty @p from or @p to means that side has no limit.
/// Dates are compared as ISO strings.
/// @param date Date to check.
/// @param from First allowed day or empty.
/// @param to Last allowed day or empty.
/// @return True when the date is inside the period.
bool isInPeriod(const std::string& date,
                const std::string& from,
                const std::string& to);

} // namespace attendance::dates
