#pragma once

#include "domain/Enums.h"

#include <QHash>
#include <QPoint>
#include <QSet>
#include <QVector>
#include <QWidget>

namespace attendance::gui {

// One grid column = one lesson.
struct GridColumn {
    int lessonId = 0;
    QString shortDate;   // 03.11
    QString fullDate;    // 03.11.2026
    QString typeText;    // "Lecture"
    QString discipline;
    QString topic;
};

// One grid row = one student.
struct GridRow {
    int studentId = 0;
    QString fullName;
    QString group;
};

// Attendance grid: students x lessons.
// Drawn with QPainter to look like the university system:
// green header, striped rows, colored square marks.
// Left click changes status, right click opens a menu.
class AttendanceGridWidget final : public QWidget {
    Q_OBJECT

public:
    explicit AttendanceGridWidget(QWidget* parent = nullptr);

    void setContent(const QVector<GridColumn>& columns,
                    const QVector<GridRow>& rows);
    void setStatuses(const QHash<quint64, AttendanceStatus>& statuses);

    // Repaints one cell only; status < 0 clears the mark.
    void setCellStatus(int studentId, int lessonId, int status);

    void setReadOnly(bool readOnly);

    bool hasData() const noexcept;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    // status = -1 means "clear mark".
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
