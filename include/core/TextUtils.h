#pragma once

#include <cstddef>
#include <string>

namespace attendance::text {

/// @brief Removes spaces at both ends.
/// @param value Text to clean.
/// @return Trimmed copy.
std::string trim(const std::string& value);

/// @brief Checks that the string is empty or contains only spaces.
/// @param value Text to check.
/// @return True when there is nothing but whitespace.
bool isBlank(const std::string& value);

/// @brief Counts symbols in a UTF-8 string (not bytes).
///
/// Needed for Russian names and table alignment.
/// @param value UTF-8 text.
/// @return Number of symbols.
std::size_t utf8Length(const std::string& value);

/// @brief Cuts the string to the given number of UTF-8 symbols.
/// @param value Text to cut.
/// @param maxChars How many symbols to keep.
/// @return Cut copy without a broken multi-byte symbol.
std::string utf8Truncate(const std::string& value, std::size_t maxChars);

/// @brief Pads text on the right to the given width.
///
/// Too long strings are cut and end with "...".
/// @param value Text to align.
/// @param width Width in UTF-8 symbols.
/// @return Aligned text.
std::string padRight(const std::string& value, std::size_t width);

/// @brief Pads text on the left to the given width.
/// @param value Text to align.
/// @param width Width in UTF-8 symbols.
/// @return Aligned text.
std::string padLeft(const std::string& value, std::size_t width);

/// @brief Formats a number with a fixed number of digits after the point.
/// @param value Number to format.
/// @param precision Digits after the point.
/// @return Text like "66.67".
std::string formatDouble(double value, int precision = 2);

} // namespace attendance::text
