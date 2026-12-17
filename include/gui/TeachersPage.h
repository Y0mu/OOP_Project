#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QTableWidget;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

/// @brief Teachers page: list, search and CRUD dialogs.
class TeachersPage final : public QWidget {
    Q_OBJECT

public:
    /// @brief Creates the page for the database.
    explicit TeachersPage(DatabaseManager& database, QWidget* parent = nullptr);

    /// @brief Reloads the teacher list with the current search.
    void refresh();

signals:
    /// @brief Emitted when the teacher list was changed.
    void dataChanged();

private:
    void addTeacher();
    void editTeacher();
    void removeTeacher();
    int selectedTeacherId() const;

    DatabaseManager& database_;
    QLineEdit* searchEdit_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* countLabel_ = nullptr;
};

} // namespace attendance::gui
