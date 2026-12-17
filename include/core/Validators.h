#pragma once

#include <cstddef>
#include <string>

namespace attendance::validators {

/// @brief Checks a required text field and trims it.
///
/// Checks the length in symbols and rejects control characters.
/// @param value Text from the user.
/// @param fieldName Field name for the error message.
/// @param minLength Minimum number of symbols.
/// @param maxLength Maximum number of symbols.
/// @return Trimmed text.
/// @throws ValidationException When the text is empty, too short,
/// too long or contains control characters.
std::string requireText(const std::string& value,
                        const std::string& fieldName,
                        std::size_t minLength,
                        std::size_t maxLength);

/// @brief Checks a full name.
///
/// 3 to 100 symbols: letters, space, hyphen, apostrophe and dot.
/// @param value Full name from the user.
/// @return Trimmed full name.
/// @throws ValidationException When the name is not valid.
std::string requireFullName(const std::string& value);

/// @brief Checks a group number.
///
/// 2 to 20 symbols: letters, digits, hyphen and slash.
/// @param value Group number from the user.
/// @return Trimmed group number.
/// @throws ValidationException When the group number is not valid.
std::string requireGroupNumber(const std::string& value);

/// @brief Checks a date in YYYY-MM-DD format.
/// @param value Date from the user.
/// @return Trimmed date.
/// @throws ValidationException When the date is not valid.
std::string requireIsoDate(const std::string& value);

/// @brief Checks that the ID is greater than zero.
/// @param value ID to check.
/// @param fieldName Field name for the error message.
/// @return The same ID.
/// @throws ValidationException When the ID is zero or negative.
int requirePositiveId(int value, const std::string& fieldName);

/// @brief Checks an optional text field.
///
/// An empty string is allowed. A non-empty value gets the same checks
/// as in requireText().
/// @param value Text from the user.
/// @param fieldName Field name for the error message.
/// @param maxLength Maximum number of symbols.
/// @return Trimmed text or an empty string.
/// @throws ValidationException When the text is too long or has control chars.
std::string optionalText(const std::string& value,
                         const std::string& fieldName,
                         std::size_t maxLength);

/// @brief Checks an optional period.
///
/// Empty dates are allowed. When both dates are set, the start must not
/// be later than the end.
/// @param from First day or empty.
/// @param to Last day or empty.
/// @throws ValidationException When a date is invalid or the period is reversed.
void requirePeriod(const std::string& from, const std::string& to);

} // namespace attendance::validators
