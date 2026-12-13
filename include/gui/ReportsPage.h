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
    QWidget* createGroupTab();
    QWidget* createSubjectTab();
    QWidget* createStatementTab();

    void buildGroupReport();
    void buildSubjectReport();
    void buildStatementReport();

    void exportGroupCsv();
    void exportSubjectCsv();
    void exportStatement();

    std::pair<QString, QString> groupPeriod() const;

    DatabaseManager& database_;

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

    QComboBox* statementGroupBox_ = nullptr;
    QDateEdit* statementFrom_ = nullptr;
    QDateEdit* statementTo_ = nullptr;
    QLabel* statementInfo_ = nullptr;
    QTableWidget* statementTable_ = nullptr;

    QTabWidget* tabs_ = nullptr;
};

} // namespace attendance::gui
