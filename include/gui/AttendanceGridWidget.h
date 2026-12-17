#pragma once

#include "domain/Enums.h"

#include <QHash>
#include <QPoint>
#include <QSet>
#include <QVector>
#include <QWidget>

namespace attendance::gui {

/// @brief One grid column = one lesson.
struct GridColumn {
    int lessonId = 0;    ///< Lesson ID.
    QString shortDate;   ///< Date as "03.11".
    QString fullDate;    ///< Date as "03.11.2026".
    QString typeText;    ///< Russian lesson type.
    QString discipline;  ///< Subject name.
    QString topic;       ///< Lesson topic.
};

/// @brief One grid row = one student.
struct GridRow {
    int studentId = 0;  ///< Student ID.
    QString fullName;   ///< Full name.
    QString group;      ///< Group number.
};

/// @brief Attendance grid: students x lessons.
///
/// Drawn with QPainter to look like the university system: green header,
/// striped rows and colored square marks. Left click changes the status,
/// right click opens a menu.
class AttendanceGridWidget final : public QWidget {
    Q_OBJECT

public:
    /// @brief Creates an empty grid widget.
    explicit AttendanceGridWidget(QWidget* parent = nullptr);

    /// @brief Sets the columns (lessons) and rows (students).
    void setContent(const QVector<GridColumn>& columns,
                    const QVector<GridRow>& rows);
    /// @brief Sets all marks at once; a key is (studentId, lessonId).
    void setStatuses(const QHash<quint64, AttendanceStatus>& statuses);

    /// @brief Repaints one cell only.
    /// @param studentId Student ID.
    /// @param lessonId Lesson ID.
    /// @param status New status, or a negative value to clear the mark.
    void setCellStatus(int studentId, int lessonId, int status);

    /// @brief Disables or enables mouse editing of the marks.
    void setReadOnly(bool readOnly);

    /// @return True when there are columns and rows to draw.
    bool hasData() const noexcept;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    /// @brief Emitted when the user clicks a cell.
    /// @param studentId Student ID.
    /// @param lessonId Lesson ID.
    /// @param status New status, or -1 to clear the mark.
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
