#pragma once

#include "storage/DatabaseSnapshot.h"

namespace attendance {

/// @brief Интерфейс хранилища (CSV, SQLite или другой формат).
///
/// DatabaseManager работает только с этим интерфейсом, поэтому хранилище
/// можно заменить, не меняя бизнес-логику.
class IDataStorage {
public:
    virtual ~IDataStorage() = default;

    /// @brief Проверяет, есть ли сохранённые данные на диске.
    /// @return true, если есть файл или база данных для загрузки.
    virtual bool exists() const = 0;

    /// @brief Загружает все данные одним снимком.
    /// @return Пустой снимок, если ещё ничего не сохранено.
    /// @throws StorageException Если данные не удаётся прочитать.
    virtual DatabaseSnapshot load() const = 0;

    /// @brief Сохраняет весь снимок.
    /// @param snapshot Данные для сохранения.
    /// @throws StorageException Если данные не удаётся записать.
    virtual void save(const DatabaseSnapshot& snapshot) const = 0;
};

} // namespace attendance
