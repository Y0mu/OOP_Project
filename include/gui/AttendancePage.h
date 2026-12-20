#pragma once

#include "database/Database.h"

#include <QVector>
#include <QWidget>

#include <functional>

class QComboBox;
class QLabel;
class QTableWidget;

namespace attendance::gui {

/// @brief Журнал посещаемости: студенты выбранной группы против занятий.
class AttendancePage : public QWidget {
public:
    explicit AttendancePage(Database& database, QWidget* parent = nullptr);
    void refresh();
    /// @brief Переключает журнал на указанную группу и сбрасывает фильтр предмета.
    void showGroup(const QString& group);

    std::function<void()> onCreateLesson;

private:
    void updateTable();
    void updateSummary();
    void paintCell(int row, int column);
    void onCellClicked(int row, int column);

    Database& database_;
    QComboBox* groupBox_ = nullptr;
    QComboBox* subjectBox_ = nullptr;
    QLabel* summary_ = nullptr;
    QTableWidget* table_ = nullptr;
    QVector<Student> students_;
    QVector<Lesson> lessons_;
};

} // namespace attendance::gui
