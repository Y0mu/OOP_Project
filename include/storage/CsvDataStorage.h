#pragma once

#include "storage/IDataStorage.h"

#include <filesystem>
#include <string>
#include <vector>

namespace attendance {

/// @brief Хранилище в CSV-файлах.
///
/// Хранит students.csv, teachers.csv, subjects.csv, lessons.csv и
/// attendance.csv в одном каталоге. Поля разделены ';'.
class CsvDataStorage final : public IDataStorage {
public:
    /// @brief Создаёт хранилище для каталога.
    /// @param directory Каталог с CSV-файлами. Создаётся при первом сохранении.
    /// @throws ValidationException Если путь к каталогу пустой.
    explicit CsvDataStorage(std::filesystem::path directory);

    /// @brief Проверяет, существует ли хотя бы один файл данных.
    bool exists() const override;
    /// @brief Читает все CSV-файлы.
    /// @return Данные из файлов. Пустой снимок, если файлов нет.
    /// @throws StorageException Если набор файлов неполный или строка повреждена.
    DatabaseSnapshot load() const override;
    /// @brief Записывает все CSV-файлы.
    /// @throws StorageException Если файл не удаётся записать или заменить.
    void save(const DatabaseSnapshot& snapshot) const override;

    /// @return Каталог с CSV-файлами.
    const std::filesystem::path& getDirectory() const noexcept;

private:
    std::filesystem::path studentsPath() const;
    std::filesystem::path teachersPath() const;
    std::filesystem::path subjectsPath() const;
    std::filesystem::path lessonsPath() const;
    std::filesystem::path attendancePath() const;

    std::filesystem::path directory_;
};

} // namespace attendance
