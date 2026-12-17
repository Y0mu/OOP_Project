#pragma once

#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

/// @brief Students page: list, search, group filter and CRUD dialogs.
class StudentsPage final : public QWidget {
    Q_OBJECT

public:
    /// @brief Creates the page for the database.
    explicit StudentsPage(DatabaseManager& database, QWidget* parent = nullptr);

    /// @brief Reloads the student list with the current filter.
    void refresh();

signals:
    /// @brief Emitted when the student list was changed.
    void dataChanged();

private:
    void addStudent();
    void editStudent();
    void removeStudent();
    int selectedStudentId() const;

    DatabaseManager& database_;
    QLineEdit* searchEdit_ = nullptr;
    QComboBox* groupFilterBox_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* countLabel_ = nullptr;
};

} // namespace attendance::gui
