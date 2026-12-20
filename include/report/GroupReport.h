#pragma once

#include "database/Database.h"

namespace attendance {

/// @brief Итоги посещаемости студента за занятия группы.
struct AttendanceStats {
    int lessons = 0;
    int present = 0;
    int excused = 0;
    int unexcused = 0;
    /// @return Посещаемость в процентах (присутствия / всего занятий).
    double percent() const;
};

/// @brief Строка отчёта: студент и его итоги.
struct GroupReportRow {
    Student student;
    AttendanceStats stats;
};

/// @brief Отчёт по группе: посещаемость всех её студентов.
struct GroupReport {
    QString group;
    QVector<Lesson> lessons;
    QVector<GroupReportRow> rows;
    AttendanceStats total;
};

/// @brief Строит отчёт по группе; занятие без отметки — неуважительный пропуск.
GroupReport buildGroupReport(const Database& database, const QString& group);

} // namespace attendance
