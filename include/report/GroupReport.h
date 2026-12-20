#pragma once

#include "database/Database.h"

namespace attendance {

// Итоги посещаемости одного студента за занятия группы.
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

// Отчёт по группе: её занятия, строки студентов и общий итог.
struct GroupReport {
    QString group;
    QVector<Lesson> lessons;
    QVector<GroupReportRow> rows;
    AttendanceStats total;
};

// Строит отчёт по группе. Занятие без отметки — неуважительный пропуск.
GroupReport buildGroupReport(const Database& database, const QString& group);

// Интерфейс стратегии: так можно будет добавить другие виды отчётов.
class IReportStrategy {
public:
    virtual ~IReportStrategy() = default;

    // Построить отчёт по группе. Что именно считать — решает наследник.
    virtual GroupReport generate(const Database& database, const QString& group) const = 0;
};

// Стратегия единственного отчёта: посещаемость всех студентов группы.
class GroupReportStrategy : public IReportStrategy {
public:
    GroupReport generate(const Database& database, const QString& group) const override;
};

} // namespace attendance