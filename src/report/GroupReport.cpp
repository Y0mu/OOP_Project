#include "report/GroupReport.h"
#include <algorithm>

namespace attendance {
double AttendanceStats::percent() const {
    return lessons == 0 ? 0.0 : 100.0 * present / lessons;
}
GroupReport buildGroupReport(const Database& database, const QString& group) {
    GroupReport report;
    report.group = group;
    for (const Lesson& lesson : database.lessons()) {
        if (lesson.group == group) report.lessons.append(lesson);
    }
    std::sort(report.lessons.begin(), report.lessons.end(),
              [](const Lesson& a, const Lesson& b) {
                  return a.date != b.date ? a.date < b.date : a.id < b.id;
              });
    for (const Student& student : database.students()) {
        if (student.group != group) continue;
        GroupReportRow row{student, {}};
        for (const Lesson& lesson : report.lessons) {
            ++row.stats.lessons;
            if (!database.hasAttendance(student.id, lesson.id)) {
                ++row.stats.unexcused;
                continue;
            }
            switch (database.attendanceStatus(student.id, lesson.id)) {
            case AttendanceStatus::Present: ++row.stats.present; break;
            case AttendanceStatus::AbsentExcused: ++row.stats.excused; break;
            case AttendanceStatus::AbsentUnexcused: ++row.stats.unexcused; break;
            }
        }
        report.total.lessons += row.stats.lessons;
        report.total.present += row.stats.present;
        report.total.excused += row.stats.excused;
        report.total.unexcused += row.stats.unexcused;
        report.rows.append(row);
    }
    std::sort(report.rows.begin(), report.rows.end(),
              [](const GroupReportRow& a, const GroupReportRow& b) {
                  return a.student.fullName < b.student.fullName;
              });
    return report;
}
GroupReport GroupReportStrategy::generate(const Database& database,
                                          const QString& group) const {
    return buildGroupReport(database, group);
}
} // namespace attendance
