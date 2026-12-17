#pragma once

#include <string>

namespace attendance::dates {

/// @brief Проверяет дату в формате YYYY-MM-DD.
///
/// Учитываются високосные годы и число дней в месяце.
/// @param value Текст даты.
/// @return true, если дата существует и входит в диапазон 1900..2200.
bool isValidIsoDate(const std::string& value);

/// @brief Возвращает сегодняшнюю дату в формате YYYY-MM-DD.
std::string todayIso();

/// @brief Проверяет, входит ли дата в период.
///
/// Пустые @p from или @p to означают, что с этой стороны ограничения нет.
/// Даты сравниваются как строки ISO.
/// @param date Проверяемая дата.
/// @param from Первый допустимый день или пустая строка.
/// @param to Последний допустимый день или пустая строка.
/// @return true, если дата входит в период.
bool isInPeriod(const std::string& date,
                const std::string& from,
                const std::string& to);

} // namespace attendance::dates
