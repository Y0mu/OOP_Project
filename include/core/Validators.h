#pragma once

#include <cstddef>
#include <string>

namespace attendance::validators {

/// @brief Проверяет обязательное текстовое поле и обрезает пробелы.
///
/// Проверяет длину в символах и запрещает управляющие символы.
/// @param value Текст от пользователя.
/// @param fieldName Имя поля для текста ошибки.
/// @param minLength Минимальное число символов.
/// @param maxLength Максимальное число символов.
/// @return Текст без пробелов по краям.
/// @throws ValidationException Если текст пустой, слишком короткий,
/// слишком длинный или содержит управляющие символы.
std::string requireText(const std::string& value,
                        const std::string& fieldName,
                        std::size_t minLength,
                        std::size_t maxLength);

/// @brief Проверяет ФИО.
///
/// От 3 до 100 символов: буквы, пробел, дефис, апостроф и точка.
/// @param value ФИО от пользователя.
/// @return ФИО без пробелов по краям.
/// @throws ValidationException Если ФИО некорректно.
std::string requireFullName(const std::string& value);

/// @brief Проверяет номер группы.
///
/// От 2 до 20 символов: буквы, цифры, дефис и слэш.
/// @param value Номер группы от пользователя.
/// @return Номер группы без пробелов по краям.
/// @throws ValidationException Если номер группы некорректен.
std::string requireGroupNumber(const std::string& value);

/// @brief Проверяет дату в формате YYYY-MM-DD.
/// @param value Дата от пользователя.
/// @return Дата без пробелов по краям.
/// @throws ValidationException Если дата некорректна.
std::string requireIsoDate(const std::string& value);

/// @brief Проверяет, что ID больше нуля.
/// @param value Проверяемый ID.
/// @param fieldName Имя поля для текста ошибки.
/// @return Тот же ID.
/// @throws ValidationException Если ID равен нулю или отрицательный.
int requirePositiveId(int value, const std::string& fieldName);

/// @brief Проверяет необязательное текстовое поле.
///
/// Пустая строка допустима. Непустое значение проверяется так же,
/// как в requireText().
/// @param value Текст от пользователя.
/// @param fieldName Имя поля для текста ошибки.
/// @param maxLength Максимальное число символов.
/// @return Текст без пробелов по краям или пустая строка.
/// @throws ValidationException Если текст слишком длинный или содержит
/// управляющие символы.
std::string optionalText(const std::string& value,
                         const std::string& fieldName,
                         std::size_t maxLength);

/// @brief Проверяет необязательный период.
///
/// Пустые даты допустимы. Если заданы обе даты, начало не может быть
/// позже конца.
/// @param from Первый день или пустая строка.
/// @param to Последний день или пустая строка.
/// @throws ValidationException Если дата некорректна или период перевёрнут.
void requirePeriod(const std::string& from, const std::string& to);

} // namespace attendance::validators
