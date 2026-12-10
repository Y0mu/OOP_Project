#pragma once

#include "storage/DatabaseSnapshot.h"

namespace attendance {

// Storage interface. CSV, JSON or DB
// without changing DatabaseManager.
class IDataStorage {
public:
    virtual ~IDataStorage() = default;

    // Is there saved data on disk?
    virtual bool exists() const = 0;

    // Loads data. Empty snapshot if nothing is saved yet.
    virtual DatabaseSnapshot load() const = 0;

    // Saves data. May throw StorageException.
    virtual void save(const DatabaseSnapshot& snapshot) const = 0;
};

} // namespace attendance
