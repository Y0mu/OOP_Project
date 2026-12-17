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
/// @brief Main window: sidebar, page stack and status counters.
class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    /// @brief Creates the main window for the database.
    /// @param database Data source for all pages.
    /// @param parent Qt parent widget.
    explicit MainWindow(DatabaseManager& database, QWidget* parent = nullptr);

    /// @brief Saves a screenshot of every page and closes the app.
    ///
    /// Used for automatic UI checks and for the README screenshots.
    /// @param directory Directory for the PNG files.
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
