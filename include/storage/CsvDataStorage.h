#pragma once

#include "storage/IDataStorage.h"

#include <filesystem>
#include <string>
#include <vector>

namespace attendance {

// CSV storage: students.csv, teachers.csv,
// lessons.csv and attendance.csv in the folder.
class CsvDataStorage final : public IDataStorage {
public:
    explicit CsvDataStorage(std::filesystem::path directory);

    bool exists() const override;
    DatabaseSnapshot load() const override;
    void save(const DatabaseSnapshot& snapshot) const override;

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
