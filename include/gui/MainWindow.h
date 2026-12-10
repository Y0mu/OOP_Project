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
// Main window: sidebar and page stack.
class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(DatabaseManager& database, QWidget* parent = nullptr);

    // Used for automatic UI checks:
    // saves a screenshot of every page.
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
