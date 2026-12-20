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

// Главное окно: боковое меню слева и страницы разделов справа.
class MainWindow : public QMainWindow {
public:
    explicit MainWindow(Database& database, QWidget* parent = nullptr);

    // Обновить все страницы по данным базы.
    void refreshAll();

private:
    // Подключить действия кнопок справочников к методам базы.
    void connectCrudPages();

    // Добавить занятие. fromAttendance = true, если нажали кнопку в журнале.
    void addLesson(bool fromAttendance);

    // Общая реакция на результат операции базы: успех — обновить всё, ошибка — показать её.
    void apply(bool ok);

    // Спросить у пользователя подтверждение (Да / Нет).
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