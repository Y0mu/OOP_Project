#pragma once

#include <QMainWindow>
#include <QVector>

#include <functional>

class QLabel;
class QStackedWidget;
class QPushButton;
class QFrame;
class QCloseEvent;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

class AttendancePage;
class StudentsPage;
class TeachersPage;
class LessonsPage;
class ReportsPage;
/// @brief Главное окно: боковая панель, стек страниц и счётчики.
class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    /// @brief Создаёт главное окно для базы данных.
    /// @param database Источник данных для всех страниц.
    /// @param parent Родительский виджет Qt.
    explicit MainWindow(DatabaseManager& database, QWidget* parent = nullptr);

    /// @brief Сохраняет снимок каждой страницы и закрывает приложение.
    ///
    /// Используется для автоматической проверки интерфейса и скриншотов README.
    /// @param directory Каталог для PNG-файлов.
    void captureScreens(const QString& directory);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void buildSidebar();
    void buildPages();
    void switchTo(int index);
    void updateCounters();

    DatabaseManager& database_;

    QFrame* sidebar_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    ReportsPage* reportsPage_ = nullptr;
    AttendancePage* attendancePage_ = nullptr;
    QVector<QPushButton*> navButtons_;
    QVector<std::function<void()>> refreshers_;
};

} // namespace attendance::gui
