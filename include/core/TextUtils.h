#pragma once

#include <cstddef>
#include <string>

namespace attendance::text {

/// @brief Удаляет пробелы с обоих концов строки.
/// @param value Текст для очистки.
/// @return Очищенная копия.
std::string trim(const std::string& value);

/// @brief Проверяет, что строка пустая или состоит только из пробелов.
/// @param value Текст для проверки.
/// @return true, если в строке нет ничего, кроме пробельных символов.
bool isBlank(const std::string& value);

/// @brief Считает символы в строке UTF-8 (не байты).
///
/// Нужно для русских имён и выравнивания таблиц.
/// @param value Текст в UTF-8.
/// @return Количество символов.
std::size_t utf8Length(const std::string& value);

/// @brief Обрезает строку до заданного числа символов UTF-8.
/// @param value Текст для обрезки.
/// @param maxChars Сколько символов оставить.
/// @return Обрезанная копия без разорванного многобайтового символа.
std::string utf8Truncate(const std::string& value, std::size_t maxChars);

/// @brief Дополняет текст справа до заданной ширины.
///
/// Слишком длинные строки обрезаются и заканчиваются на "...".
/// @param value Текст для выравнивания.
/// @param width Ширина в символах UTF-8.
/// @return Выровненный текст.
std::string padRight(const std::string& value, std::size_t width);

/// @brief Дополняет текст слева до заданной ширины.
/// @param value Текст для выравнивания.
/// @param width Ширина в символах UTF-8.
/// @return Выровненный текст.
std::string padLeft(const std::string& value, std::size_t width);

/// @brief Форматирует число с фиксированным числом знаков после точки.
/// @param value Число для форматирования.
/// @param precision Число знаков после точки.
/// @return Текст вида "66.67".
std::string formatDouble(double value, int precision = 2);

} // namespace attendance::text
