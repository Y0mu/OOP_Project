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
// Attendance page: group and discipline filters,
// grid and quick actions.
class AttendancePage final : public QWidget {
    Q_OBJECT

public:
    explicit AttendancePage(DatabaseManager& database,
                            QWidget* parent = nullptr);

    void refresh();

    // Writes pending changes now (called on page switch and before exit).
    void flushSaves();

signals:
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
