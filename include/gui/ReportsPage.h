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
    QWidget* createSubjectTab();
    QWidget* createStatementTab();

    void rebuildStudentList();
    void rebuildLessonList();

    void buildStudentReport();
    void buildGroupReport();
    void buildLessonReport();
    void buildSubjectReport();
    void buildStatementReport();

    void exportStudentCsv();
    void exportGroupCsv();
    void exportLessonCsv();
    void exportSubjectCsv();
    void exportStatement();

    std::pair<QString, QString> studentPeriod() const;
    std::pair<QString, QString> groupPeriod() const;

    DatabaseManager& database_;

    QComboBox* studentGroupBox_ = nullptr;
    QComboBox* studentBox_ = nullptr;
    QCheckBox* studentWholePeriod_ = nullptr;
    QDateEdit* studentFrom_ = nullptr;
    QDateEdit* studentTo_ = nullptr;

    StatCard* studentTotal_ = nullptr;
    StatCard* studentPresent_ = nullptr;
    StatCard* studentAbsent_ = nullptr;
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

    QComboBox* subjectBox_ = nullptr;
    QComboBox* subjectGroupBox_ = nullptr;

    StatCard* subjectStudents_ = nullptr;
    StatCard* subjectLessons_ = nullptr;
    StatCard* subjectPresent_ = nullptr;
    StatCard* subjectAbsent_ = nullptr;
    StatCard* subjectPercent_ = nullptr;
    QTableWidget* subjectTable_ = nullptr;

    QComboBox* lessonGroupBox_ = nullptr;
    QComboBox* lessonSubjectBox_ = nullptr;
    QComboBox* lessonBox_ = nullptr;
    QLabel* lessonInfo_ = nullptr;

    StatCard* lessonStudents_ = nullptr;
    StatCard* lessonPresent_ = nullptr;
    StatCard* lessonAbsent_ = nullptr;
    QTableWidget* lessonTable_ = nullptr;

    QComboBox* statementGroupBox_ = nullptr;
    QDateEdit* statementFrom_ = nullptr;
    QDateEdit* statementTo_ = nullptr;
    QLabel* statementInfo_ = nullptr;
    QTableWidget* statementTable_ = nullptr;

    QTabWidget* tabs_ = nullptr;
};

} // namespace attendance::gui
