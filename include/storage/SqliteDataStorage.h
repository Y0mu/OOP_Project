#pragma once

#include "storage/IDataStorage.h"

#include <QSqlDatabase>
#include <string>

namespace attendance {

// SQLite storage (Qt SQL).
// Same IDataStorage interface as CSV storage,
// so DatabaseManager does not know where data is stored.
// All DB work is here: schema, prepared queries,
// transactions and error checks.
class SqliteDataStorage final : public IDataStorage {
public:
    explicit SqliteDataStorage(std::string databasePath);
    ~SqliteDataStorage() override;

    SqliteDataStorage(const SqliteDataStorage&) = delete;
    SqliteDataStorage& operator=(const SqliteDataStorage&) = delete;

    bool exists() const override;
    DatabaseSnapshot load() const override;
    void save(const DatabaseSnapshot& snapshot) const override;

    const std::string& getPath() const noexcept;

private:
    // Opens the DB file and creates tables if needed.
    QSqlDatabase connection() const;
    void ensureSchema(QSqlDatabase& database) const;

    std::string connectionName_;
    std::string path_;
};

} // namespace attendance
