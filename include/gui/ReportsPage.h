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

/// @brief Reports page with three tabs: group, subject and statement.
///
/// Every tab builds its table from the database and can be exported
/// to an Excel file (.xlsx).
class ReportsPage final : public QWidget {
    Q_OBJECT

public:
    /// @brief Creates the page for the database.
    explicit ReportsPage(DatabaseManager& database, QWidget* parent = nullptr);

    /// @brief Reloads filter lists and rebuilds all tabs.
    void refresh();
    /// @brief Switches to a tab by its index.
    /// @param index Zero-based tab index.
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
