#pragma once

#include "storage/DatabaseSnapshot.h"

namespace attendance {

/// @brief Storage interface (CSV, SQLite or another format).
///
/// DatabaseManager works only with this interface, so the storage can be
/// replaced without changing the business logic.
class IDataStorage {
public:
    virtual ~IDataStorage() = default;

    /// @brief Checks whether saved data exists on disk.
    /// @return True when there is a file or a database to load.
    virtual bool exists() const = 0;

    /// @brief Loads all data as one snapshot.
    /// @return Empty snapshot when nothing is saved yet.
    /// @throws StorageException When the data cannot be read.
    virtual DatabaseSnapshot load() const = 0;

    /// @brief Saves the whole snapshot.
    /// @param snapshot Data to save.
    /// @throws StorageException When the data cannot be written.
    virtual void save(const DatabaseSnapshot& snapshot) const = 0;
};

} // namespace attendance
