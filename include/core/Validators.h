#pragma once

#include <cstddef>
#include <string>

namespace attendance::validators {

// Check a text field:
// trim, length and control chars.
std::string requireText(const std::string& value,
                        const std::string& fieldName,
                        std::size_t minLength,
                        std::size_t maxLength);

// Full name: 3+ chars (letters, space, -, ', .).
std::string requireFullName(const std::string& value);

// Group number: 2-20 chars (letters, digits, -, /).
std::string requireGroupNumber(const std::string& value);

// Date in YYYY-MM-DD format.
std::string requireIsoDate(const std::string& value);

// Positive ID.
int requirePositiveId(int value, const std::string& fieldName);

// Empty string is allowed; otherwise the same checks as requireText.
std::string optionalText(const std::string& value,
                         const std::string& fieldName,
                         std::size_t maxLength);

// Checks an optional period. Empty dates are allowed.
void requirePeriod(const std::string& from, const std::string& to);

} // namespace attendance::validators
