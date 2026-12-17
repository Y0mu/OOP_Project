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
/// @brief Страница посещаемости: фильтры группы и предмета, сетка и действия.
///
/// Показывает журнал «студенты × занятия», меняет отметки по клику,
/// отмечает всех студентов присутствующими и включает режим архива.
class AttendancePage final : public QWidget {
    Q_OBJECT

public:
    /// @brief Создаёт страницу для базы данных.
    explicit AttendancePage(DatabaseManager& database,
                            QWidget* parent = nullptr);

    /// @brief Заново загружает фильтры, сетку и сводку.
    void refresh();

    /// @brief Сразу записывает отложенные изменения (при переходе и выходе).
    void flushSaves();

signals:
    /// @brief Испускается при изменении отметок или занятий.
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
