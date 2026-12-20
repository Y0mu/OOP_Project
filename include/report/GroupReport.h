/**
 * \file GroupReport.h
 * \brief Отчёт по группе и паттерн «Стратегия» для построения отчётов.
 */
#pragma once

#include "database/Database.h"

namespace attendance {

/// \brief Итоги посещаемости студента за занятия группы.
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

/// \brief Интерфейс стратегии построения отчёта (паттерн «Стратегия»).
class IReportStrategy {
public:
    virtual ~IReportStrategy() = default;
    /// \brief Строит отчёт по группе.
    /// \param database Хранилище данных.
    /// \param group Номер группы.
    /// \return Готовый отчёт.
    virtual GroupReport generate(const Database& database, const QString& group) const = 0;
};

/// \brief Стратегия отчёта: посещаемость всех студентов группы.
class GroupReportStrategy : public IReportStrategy {
public:
    GroupReport generate(const Database& database, const QString& group) const override;
};

} // namespace attendance
