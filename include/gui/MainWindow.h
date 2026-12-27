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

// Главное окно: боковое меню слева и страницы разделов справа.
class MainWindow : public QMainWindow {
public:
    explicit MainWindow(Database& database, QWidget* parent = nullptr);

    // Обновить все страницы по данным базы.
    void refreshAll();

private:
    // Подключить действия кнопок справочников к методам базы.
    void connectCrudPages();

    // Добавить занятие по кнопке в журнале посещаемости.
    void addLesson();

    // Показать отчёт по выбранным группе и предмету.
    void showReport(const QString& group, const QString& subject);

    // Общая реакция на результат операции базы: успех — обновить всё, ошибка — показать её.
    void apply(bool ok);

    // Спросить у пользователя подтверждение (Да / Нет).
    bool confirm(const QString& text);

    Database& database_;
    QStackedWidget* stack_ = nullptr;
    AttendancePage* attendance_ = nullptr;
    CrudPage* studentsPage_ = nullptr;
    CrudPage* subjectsPage_ = nullptr;
    QVector<QPushButton*> navButtons_;
};

} // namespace attendance::gui