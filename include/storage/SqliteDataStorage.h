#pragma once

#include "storage/IDataStorage.h"

#include <QSqlDatabase>
#include <string>

namespace attendance {

/// @brief Хранилище SQLite на основе Qt SQL.
///
/// Реализует тот же интерфейс IDataStorage, что и CsvDataStorage, поэтому
/// DatabaseManager не знает, где хранятся данные. Вся работа с БД здесь:
/// схема, подготовленные запросы, транзакции и проверка ошибок.
class SqliteDataStorage final : public IDataStorage {
public:
    /// @brief Создаёт хранилище для файла базы данных.
    /// @param databasePath Путь к файлу .db.
    /// @throws ValidationException Если путь пустой.
    explicit SqliteDataStorage(std::string databasePath);
    ~SqliteDataStorage() override;

    SqliteDataStorage(const SqliteDataStorage&) = delete;
    SqliteDataStorage& operator=(const SqliteDataStorage&) = delete;

    /// @brief Проверяет, существует ли файл базы данных.
    bool exists() const override;
    /// @brief Открывает базу данных и читает все таблицы.
    /// @return Данные из базы. Пустой снимок для нового файла.
    /// @throws StorageException Если файл не открывается или строка некорректна.
    DatabaseSnapshot load() const override;
    /// @brief Заменяет все таблицы снимком в одной транзакции.
    /// @throws StorageException Если запрос не выполнен; транзакция откатывается.
    void save(const DatabaseSnapshot& snapshot) const override;

    /// @return Путь к файлу базы данных.
    const std::string& getPath() const noexcept;

private:
    // Opens the DB file and creates tables if needed.
    QSqlDatabase connection() const;
    void ensureSchema(QSqlDatabase& database) const;

    std::string connectionName_;
    std::string path_;
};

} // namespace attendance
