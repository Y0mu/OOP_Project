#pragma once

#include "storage/IDataStorage.h"

#include <filesystem>
#include <string>
#include <vector>

namespace attendance {

/// @brief CSV storage.
///
/// Keeps students.csv, teachers.csv, subjects.csv, lessons.csv and
/// attendance.csv in one directory. Fields are separated by ';'.
class CsvDataStorage final : public IDataStorage {
public:
    /// @brief Creates storage for a directory.
    /// @param directory Directory with CSV files. It is created on the first save.
    /// @throws ValidationException When the directory path is empty.
    explicit CsvDataStorage(std::filesystem::path directory);

    /// @brief Checks whether at least one data file exists.
    bool exists() const override;
    /// @brief Reads all CSV files.
    /// @return Data from the files. An empty snapshot if there are no files.
    /// @throws StorageException When the set of files is incomplete or a row is broken.
    DatabaseSnapshot load() const override;
    /// @brief Writes all CSV files.
    /// @throws StorageException When a file cannot be written or replaced.
    void save(const DatabaseSnapshot& snapshot) const override;

    /// @return Directory with CSV files.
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
