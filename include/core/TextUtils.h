#pragma once

#include <cstddef>
#include <string>

namespace attendance::text {

// Trim spaces at both ends.
std::string trim(const std::string& value);

// True if the string is empty or only spaces.
bool isBlank(const std::string& value);

// UTF-8 length in chars (not bytes).
// Needed for Russian names and table alignment.
std::size_t utf8Length(const std::string& value);

// Cut to maxChars UTF-8 chars.
std::string utf8Truncate(const std::string& value, std::size_t maxChars);

// Pad on the right to the given width.
// Too long strings are cut and get "...".
std::string padRight(const std::string& value, std::size_t width);

// Right align.
std::string padLeft(const std::string& value, std::size_t width);

// Format a number.
std::string formatDouble(double value, int precision = 2);

} // namespace attendance::text
