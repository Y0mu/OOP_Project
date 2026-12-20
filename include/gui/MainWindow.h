#pragma once

#include <QMainWindow>
#include <QVector>

class QPushButton;
class QStackedWidget;

namespace attendance {
class Database;
}

namespace attendance::gui {

class AttendancePage;
class CrudPage;
class ReportPage;

/// @brief Главное окно: боковое меню и страницы разделов.
class MainWindow : public QMainWindow {
public:
    explicit MainWindow(Database& database, QWidget* parent = nullptr);

    /// @brief Обновляет все страницы по данным базы.
    void refreshAll();

private:
    void connectCrudPages();
    void addLesson(bool fromAttendance);
    void apply(bool ok);
    bool confirm(const QString& text);

    Database& database_;
    QStackedWidget* stack_ = nullptr;
    AttendancePage* attendance_ = nullptr;
    CrudPage* studentsPage_ = nullptr;
    CrudPage* teachersPage_ = nullptr;
    CrudPage* subjectsPage_ = nullptr;
    CrudPage* lessonsPage_ = nullptr;
    ReportPage* report_ = nullptr;
    QVector<QPushButton*> navButtons_;
};

} // namespace attendance::gui
