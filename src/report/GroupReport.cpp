#include "report/GroupReport.h"

#include <algorithm>

namespace attendance {

// Пустой отчёт: занятий нет, значит и процент 0, без деления на ноль.
double AttendanceStats::percent() const {
    if (lessons == 0) return 0.0;
    return 100.0 * present / lessons;
}

QVector<GroupReportRow> buildGroupReport(const Database& database, const QString& group,
                                         const QString& subject) {
    // Берём только занятия нужных группы и предмета.
    QVector<Lesson> lessons;
    for (const Lesson& lesson : database.lessons()) {
        if (lesson.group == group && lesson.discipline == subject) lessons.append(lesson);
    }

    // Сортируем занятия по дате, а если даты совпадают — по id.
    std::sort(lessons.begin(), lessons.end(), [](const Lesson& left, const Lesson& right) {
        if (left.date != right.date) return left.date < right.date;
        return left.id < right.id;
    });

    // Проходим по каждому студенту этой группы.
    QVector<GroupReportRow> rows;
    for (const Student& student : database.students()) {
        if (student.group != group) continue;

        GroupReportRow row{student, {}};
        for (const Lesson& lesson : lessons) {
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

        rows.append(row);
    }

    // Студенты в отчёте идут по алфавиту.
    std::sort(rows.begin(), rows.end(),
              [](const GroupReportRow& left, const GroupReportRow& right) {
                  return left.student.fullName < right.student.fullName;
              });

    return rows;
}

} // namespace attendance