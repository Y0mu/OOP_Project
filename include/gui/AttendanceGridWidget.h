#pragma once

#include "domain/Enums.h"

#include <QHash>
#include <QPoint>
#include <QSet>
#include <QVector>
#include <QWidget>

namespace attendance::gui {

/// @brief Один столбец сетки = одно занятие.
struct GridColumn {
    int lessonId = 0;    ///< ID занятия.
    QString shortDate;   ///< Дата вида "03.11".
    QString fullDate;    ///< Дата вида "03.11.2026".
    QString typeText;    ///< Тип занятия на русском.
    QString discipline;  ///< Название предмета.
    QString topic;       ///< Тема занятия.
};

/// @brief Одна строка сетки = один студент.
struct GridRow {
    int studentId = 0;  ///< ID студента.
    QString fullName;   ///< ФИО.
    QString group;      ///< Номер группы.
};

/// @brief Сетка посещаемости: студенты × занятия.
///
/// Рисуется через QPainter в стиле университетской системы: зелёная шапка,
/// полосатые строки и цветные квадратные отметки. Левый клик меняет статус,
/// правый открывает меню.
class AttendanceGridWidget final : public QWidget {
    Q_OBJECT

public:
    /// @brief Создаёт пустую виджет-сетку.
    explicit AttendanceGridWidget(QWidget* parent = nullptr);

    /// @brief Задаёт столбцы (занятия) и строки (студентов).
    void setContent(const QVector<GridColumn>& columns,
                    const QVector<GridRow>& rows);
    /// @brief Задаёт сразу все отметки; ключ — (studentId, lessonId).
    void setStatuses(const QHash<quint64, AttendanceStatus>& statuses);

    /// @brief Перерисовывает только одну клетку.
    /// @param studentId ID студента.
    /// @param lessonId ID занятия.
    /// @param status Новый статус или отрицательное число, чтобы снять отметку.
    void setCellStatus(int studentId, int lessonId, int status);

    /// @brief Запрещает или разрешает менять отметки мышью.
    void setReadOnly(bool readOnly);

    /// @return true, если есть столбцы и строки для отрисовки.
    bool hasData() const noexcept;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    /// @brief Испускается при клике пользователя по клетке.
    /// @param studentId ID студента.
    /// @param lessonId ID занятия.
    /// @param status Новый статус или -1, чтобы снять отметку.
    void statusChangeRequested(int studentId, int lessonId, int status);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    static quint64 makeKey(int studentId, int lessonId);

    QRect cellRect(int column, int row) const;
    bool cellAt(const QPoint& position, int& column, int& row) const;
    void applyCycle(int column, int row);
    void showContextMenu(const QPoint& globalPosition, int column, int row);
    QString tooltipFor(int column, int row) const;
    AttendanceStatus currentStatus(int column, int row) const;

    void paintHeader(QPainter& painter) const;
    void paintRows(QPainter& painter) const;
    void paintEmptyState(QPainter& painter) const;
    void paintStatusMark(QPainter& painter,
                     const QRect& cell,
                     AttendanceStatus status,
                     bool marked,
                     bool hovered) const;

    QVector<GridColumn> columns_;
    QVector<GridRow> rows_;
    QHash<quint64, AttendanceStatus> statuses_;
    QSet<quint64> marked_;

    QPoint hoverPosition_{-1, -1};
    bool readOnly_ = false;
};

} // namespace attendance::gui
