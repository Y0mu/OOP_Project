#pragma once

#include "domain/Enums.h"

#include <iosfwd>

namespace attendance {

/// @brief Одна отметка: студент на занятии.
///
/// Пара (studentId, lessonId) уникальна и используется как ключ map.
class AttendanceRecord {
public:
    /// @brief Создаёт отметку с проверенными полями.
    /// @param studentId Положительный ID студента.
    /// @param lessonId Положительный ID занятия.
    /// @param status Статус посещаемости.
    /// @throws ValidationException Если ID или статус некорректны.
    AttendanceRecord(int studentId, int lessonId, AttendanceStatus status);

    /// @return ID студента.
    int getStudentId() const noexcept;
    /// @return ID занятия.
    int getLessonId() const noexcept;
    /// @return Статус посещаемости.
    AttendanceStatus getStatus() const noexcept;

    /// @brief Меняет статус после проверки.
    /// @param status Новый статус посещаемости.
    /// @throws ValidationException Если статус неизвестен.
    void setStatus(AttendanceStatus status);
    /// @brief Печатает отметку.
    /// @param out Поток вывода.
    void printInfo(std::ostream& out) const;

private:
    int studentId_;
    int lessonId_;
    AttendanceStatus status_;
};

} // namespace attendance
