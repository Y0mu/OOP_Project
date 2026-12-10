#pragma once

#include <QWidget>

#include <utility>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QTableWidget;
class QTabWidget;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

class StatCard;

// Reports page.
class ReportsPage final : public QWidget {
    Q_OBJECT

public:
    explicit ReportsPage(DatabaseManager& database, QWidget* parent = nullptr);

    void refresh();
    void showTab(int index);

private:
    QWidget* createStudentTab();
    QWidget* createGroupTab();
    QWidget* createLessonTab();

    void buildStudentReport();
    void buildGroupReport();
    void buildLessonReport();

    void exportStudentCsv();
    void exportGroupCsv();
    void exportLessonCsv();

    std::pair<QString, QString> studentPeriod() const;
    std::pair<QString, QString> groupPeriod() const;

    DatabaseManager& database_;

    QComboBox* studentBox_ = nullptr;
    QCheckBox* studentWholePeriod_ = nullptr;
    QDateEdit* studentFrom_ = nullptr;
    QDateEdit* studentTo_ = nullptr;

    StatCard* studentTotal_ = nullptr;
    StatCard* studentPresent_ = nullptr;
    StatCard* studentAbsent_ = nullptr;
    StatCard* studentNotMarked_ = nullptr;
    StatCard* studentPercent_ = nullptr;
    QTableWidget* studentTable_ = nullptr;

    QComboBox* groupBox_ = nullptr;
    QCheckBox* groupWholePeriod_ = nullptr;
    QDateEdit* groupFrom_ = nullptr;
    QDateEdit* groupTo_ = nullptr;

    StatCard* groupStudents_ = nullptr;
    StatCard* groupLessons_ = nullptr;
    StatCard* groupPresent_ = nullptr;
    StatCard* groupAbsent_ = nullptr;
    StatCard* groupPercent_ = nullptr;
    QTableWidget* groupTable_ = nullptr;

    QComboBox* lessonBox_ = nullptr;
    QLabel* lessonInfo_ = nullptr;

    StatCard* lessonStudents_ = nullptr;
    StatCard* lessonPresent_ = nullptr;
    StatCard* lessonAbsent_ = nullptr;
    StatCard* lessonNotMarked_ = nullptr;
    QTableWidget* lessonTable_ = nullptr;

    QTabWidget* tabs_ = nullptr;
};

} // namespace attendance::gui
