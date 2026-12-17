#pragma once

#include <string>

namespace attendance {

class DatabaseManager;

/// @brief Интерфейс стратегии отчёта (паттерн Strategy).
///
/// У каждой стратегии свой запрос и свой формат вывода.
/// DatabaseManager только вызывает generate().
class IReportStrategy {
public:
    virtual ~IReportStrategy() = default;

    /// @return Название отчёта для пользователя.
    virtual std::string getName() const = 0;
    /// @brief Строит текст отчёта.
    /// @param database Источник данных.
    /// @return Текст отчёта.
    virtual std::string generate(const DatabaseManager& database) const = 0;
};

} // namespace attendance
