#include "core/TextUtils.h"

#include <cctype>
#include <iomanip>
#include <sstream>

namespace attendance::text {

std::string trim(const std::string& value) {
    std::size_t begin = 0;
    std::size_t end = value.size();

    // isspace needs unsigned char (cyrillic safe).
    while (begin < end &&
           std::isspace(static_cast<unsigned char>(value[begin])) != 0) {
        ++begin;
    }
    while (end > begin &&
           std::isspace(static_cast<unsigned char>(value[end - 1])) != 0) {
        --end;
    }
    return value.substr(begin, end - begin);
}

bool isBlank(const std::string& value) {
    return trim(value).empty();
}

std::size_t utf8Length(const std::string& value) {
    std::size_t count = 0;
    for (unsigned char byte : value) {
        // 10xxxxxx bytes continue a multi-byte symbol.
        if ((byte & 0xC0u) != 0x80u) {
            ++count;
        }
    }
    return count;
}

std::string utf8Truncate(const std::string& value, std::size_t maxChars) {
    if (maxChars >= utf8Length(value)) {
        return value;
    }

    std::size_t chars = 0;
    std::size_t index = 0;
    while (index < value.size() && chars < maxChars) {
        ++index;
        while (index < value.size() &&
               (static_cast<unsigned char>(value[index]) & 0xC0u) == 0x80u) {
            ++index;
        }
        ++chars;
    }
    return value.substr(0, index);
}

std::string padRight(const std::string& value, std::size_t width) {
    const std::size_t length = utf8Length(value);
    if (length > width) {
        if (width <= 3) {
            return utf8Truncate(value, width);
        }
        return utf8Truncate(value, width - 3) + "...";
    }
    return value + std::string(width - length, ' ');
}

std::string padLeft(const std::string& value, std::size_t width) {
    const std::size_t length = utf8Length(value);
    if (length >= width) {
        return padRight(value, width);
    }
    return std::string(width - length, ' ') + value;
}

std::string formatDouble(double value, int precision) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(precision) << value;
    return stream.str();
}

} // namespace attendance::text
