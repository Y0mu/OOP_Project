#pragma once

#include "gui/AttendanceGridWidget.h"

#include <QWidget>
#include <QVector>

class QComboBox;
class QLabel;
class QPushButton;
class QScrollArea;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

class AttendanceGridWidget;
class SaveScheduler;
/// @brief Attendance page: group and discipline filters, grid and actions.
///
/// Shows the journal "students x lessons", changes marks on click,
/// marks all students as present and switches the archive mode.
class AttendancePage final : public QWidget {
    Q_OBJECT

public:
    /// @brief Creates the page for the database.
    explicit AttendancePage(DatabaseManager& database,
                            QWidget* parent = nullptr);

    /// @brief Reloads filters, the grid and the summary.
    void refresh();

    /// @brief Writes pending changes now (called on page switch and before exit).
    void flushSaves();

signals:
    /// @brief Emitted when marks or lessons were changed.
    void dataChanged();

private:
    void rebuildGroupBox();
    void rebuildDisciplineBox();
    void createAttendance();
    void markAllPresent();
    void handleStatusChange(int studentId, int lessonId, int status);
    void updateSummary();
    void persist();

    QString currentGroup() const;
    QString currentDiscipline() const;

    DatabaseManager& database_;
    SaveScheduler* saver_ = nullptr;
    bool refreshing_ = false;
    QComboBox* groupBox_ = nullptr;
    QComboBox* disciplineBox_ = nullptr;
    QPushButton* archiveButton_ = nullptr;
    QPushButton* markAllButton_ = nullptr;
    QLabel* summaryLabel_ = nullptr;
    QLabel* archiveLabel_ = nullptr;
    AttendanceGridWidget* grid_ = nullptr;
    QScrollArea* scrollArea_ = nullptr;
    QVector<GridRow> rows_;
    QVector<GridColumn> columns_;
};

} // namespace attendance::gui
