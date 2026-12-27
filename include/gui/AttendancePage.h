#pragma once

#include "database/Database.h"

#include <QVector>
#include <QWidget>

#include <functional>

class QComboBox;
class QLabel;
class QTableWidget;

namespace attendance::gui {

// Журнал посещаемости: строки — студенты группы, столбцы — занятия.
class AttendancePage : public QWidget {
public:
    explicit AttendancePage(Database& database, QWidget* parent = nullptr);

    // Перечитать данные и перерисовать страницу.
    void refresh();

    // Показать журнал указанной группы и сбросить фильтр по предмету.
    void showGroup(const QString& group);

    // Что сделать при нажатии «Создать занятие». Это действие задаёт MainWindow.
    std::function<void()> onCreateLesson;

    // Что сделать при нажатии «Отчёт»: передаём выбранные группу и предмет.
    std::function<void(const QString& group, const QString& subject)> onReport;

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