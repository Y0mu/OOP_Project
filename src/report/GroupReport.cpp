#include "report/GroupReport.h"

#include <algorithm>

namespace attendance {

// Пустой отчёт: занятий нет, значит и процент 0, без деления на ноль.
double AttendanceStats::percent() const {
    if (lessons == 0) return 0.0;
    return 100.0 * present / lessons;
}

GroupReport buildGroupReport(const Database& database, const QString& group) {
    GroupReport report;
    report.group = group;

    // Берём только занятия нужной группы.
    for (const Lesson& lesson : database.lessons()) {
        if (lesson.group == group) report.lessons.append(lesson);
    }

    // Сортируем занятия по дате, а если даты совпадают — по id.
    std::sort(report.lessons.begin(), report.lessons.end(),
              [](const Lesson& left, const Lesson& right) {
                  if (left.date != right.date) return left.date < right.date;
                  return left.id < right.id;
              });

    // Проходим по каждому студенту этой группы.
    for (const Student& student : database.students()) {
        if (student.group != group) continue;

        GroupReportRow row{student, {}};
        for (const Lesson& lesson : report.lessons) {
            ++row.stats.lessons;

            // Отметки нет — считаем это неуважительным пропуском.
            if (!database.hasAttendance(student.id, lesson.id)) {
                ++row.stats.unexcused;
                continue;
            }

            const AttendanceStatus status = database.attendanceStatus(student.id, lesson.id);
            if (status == AttendanceStatus::Present) {
                ++row.stats.present;
            } else if (status == AttendanceStatus::AbsentExcused) {
                ++row.stats.excused;
            } else {
                ++row.stats.unexcused;
            }
        }

        // Добавляем строку в общий итог группы.
        report.total.lessons += row.stats.lessons;
        report.total.present += row.stats.present;
        report.total.excused += row.stats.excused;
        report.total.unexcused += row.stats.unexcused;

        report.rows.append(row);
    }

    // Студенты в отчёте идут по алфавиту.
    std::sort(report.rows.begin(), report.rows.end(),
              [](const GroupReportRow& left, const GroupReportRow& right) {
                  return left.student.fullName < right.student.fullName;
              });

    return report;
}

GroupReport GroupReportStrategy::generate(const Database& database,
                                          const QString& group) const {
    return buildGroupReport(database, group);
}

} // namespace attendance