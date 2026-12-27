#pragma once

#include "database/Database.h"

namespace attendance {

// Итоги посещаемости одного студента за занятия группы по предмету.
struct AttendanceStats {
    int lessons = 0;    // Сколько всего занятий было у группы.
    int present = 0;    // Сколько раз студент присутствовал.
    int excused = 0;    // Пропуски по уважительной причине.
    int unexcused = 0;  // Пропуски по неуважительной причине.

    // Посещаемость в процентах: присутствия делим на все занятия.
    double percent() const;
};

// Одна строка отчёта: студент и его итоги.
struct GroupReportRow {
    Student student;
    AttendanceStats stats;
};

// Строит строки отчёта по группе и предмету. Занятие без отметки — неуважительный пропуск.
QVector<GroupReportRow> buildGroupReport(const Database& database, const QString& group,
                                         const QString& subject);

} // namespace attendance