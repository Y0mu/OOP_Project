#pragma once

#include "storage/IDataStorage.h"

#include <QSqlDatabase>
#include <string>

namespace attendance {

/// @brief SQLite storage based on Qt SQL.
///
/// Implements the same IDataStorage interface as CsvDataStorage, so
/// DatabaseManager does not know where the data is stored. All database
/// work is here: schema, prepared queries, transactions and error checks.
class SqliteDataStorage final : public IDataStorage {
public:
    /// @brief Creates storage for a database file.
    /// @param databasePath Path to the .db file.
    /// @throws ValidationException When the path is empty.
    explicit SqliteDataStorage(std::string databasePath);
    ~SqliteDataStorage() override;

    SqliteDataStorage(const SqliteDataStorage&) = delete;
    SqliteDataStorage& operator=(const SqliteDataStorage&) = delete;

    /// @brief Checks whether the database file exists.
    bool exists() const override;
    /// @brief Opens the database and reads all tables.
    /// @return Data from the database. An empty snapshot for a new file.
    /// @throws StorageException When the file cannot be opened or a row is invalid.
    DatabaseSnapshot load() const override;
    /// @brief Replaces all tables with the snapshot inside one transaction.
    /// @throws StorageException When a query fails; the transaction is rolled back.
    void save(const DatabaseSnapshot& snapshot) const override;

    /// @return Path to the database file.
    const std::string& getPath() const noexcept;

private:
    // Opens the DB file and creates tables if needed.
    QSqlDatabase connection() const;
    void ensureSchema(QSqlDatabase& database) const;

    std::string connectionName_;
    std::string path_;
};

} // namespace attendance
