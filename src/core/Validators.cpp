#include "core/Validators.h"

#include "core/DateUtils.h"
#include "core/Exceptions.h"
#include "core/TextUtils.h"

#include <cctype>

namespace attendance::validators {

std::string requireText(const std::string& value,
                        const std::string& fieldName,
                        std::size_t minLength,
                        std::size_t maxLength) {
    const std::string result = text::trim(value);

    if (result.empty()) {
        throw ValidationException("Поле «" + fieldName + "» не может быть пустым.");
    }

    const std::size_t length = text::utf8Length(result);
    if (length < minLength || length > maxLength) {
        throw ValidationException(
            "Поле «" + fieldName + "» должно содержать от " +
            std::to_string(minLength) + " до " + std::to_string(maxLength) +
            " символов.");
    }

    for (unsigned char byte : result) {
        if (byte < 0x20u || byte == 0x7Fu) {
            throw ValidationException(
                "Поле «" + fieldName + "» содержит недопустимый управляющий символ.");
        }
    }
    return result;
}

std::string optionalText(const std::string& value,
                         const std::string& fieldName,
                         std::size_t maxLength) {
    const std::string result = text::trim(value);
    if (result.empty()) {
        return std::string();
    }

    if (text::utf8Length(result) > maxLength) {
        throw ValidationException(
            "Поле «" + fieldName + "» должно содержать не более " +
            std::to_string(maxLength) + " символов.");
    }

    for (unsigned char byte : result) {
        if (byte < 0x20u || byte == 0x7Fu) {
            throw ValidationException(
                "Поле «" + fieldName + "» содержит недопустимый управляющий символ.");
        }
    }
    return result;
}

std::string requireFullName(const std::string& value) {
    const std::string result = requireText(value, "ФИО", 3, 100);

    bool hasLetter = false;
    for (unsigned char byte : result) {
        if (byte >= 0x80u) {
            // Non-ASCII byte (cyrillic or other UTF-8).
            hasLetter = true;
            continue;
        }
        if (std::isalpha(byte) != 0) {
            hasLetter = true;
            continue;
        }
        if (byte == ' ' || byte == '-' || byte == '\'' || byte == '.') {
            continue;
        }
        throw ValidationException(
            "ФИО может содержать только буквы, пробел, дефис, апостроф и точку.");
    }

    if (!hasLetter) {
        throw ValidationException("ФИО должно содержать хотя бы одну букву.");
    }
    return result;
}

std::string requireGroupNumber(const std::string& value) {
    const std::string result = requireText(value, "Номер группы", 2, 20);

    bool hasAlphaNumeric = false;
    for (unsigned char byte : result) {
        if (byte >= 0x80u) {
            hasAlphaNumeric = true;
            continue;
        }
        if (std::isalnum(byte) != 0) {
            hasAlphaNumeric = true;
            continue;
        }
        if (byte == '-' || byte == '/') {
            continue;
        }
        throw ValidationException(
            "Номер группы может содержать только буквы, цифры, дефис и слэш.");
    }

    if (!hasAlphaNumeric) {
        throw ValidationException(
            "Номер группы должен содержать хотя бы одну букву или цифру.");
    }
    return result;
}

std::string requireIsoDate(const std::string& value) {    const std::string result = text::trim(value);
    if (!dates::isValidIsoDate(result)) {
        throw ValidationException(
            "Дата «" + result + "» некорректна. Ожидается формат YYYY-MM-DD.");
    }
    return result;
}

int requirePositiveId(int value, const std::string& fieldName) {
    if (value <= 0) {
        throw ValidationException(
            "Поле «" + fieldName + "» должно быть положительным числом.");
    }
    return value;
}

void requirePeriod(const std::string& from, const std::string& to) {
    const std::string fromDate = from.empty() ? "" : requireIsoDate(from);
    const std::string toDate = to.empty() ? "" : requireIsoDate(to);

    if (!fromDate.empty() && !toDate.empty() && fromDate > toDate) {
        throw ValidationException(
            "Начало периода не может быть позже окончания.");
    }
}

} // namespace attendance::validators
