#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QTableWidget;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

/// @brief Page with the subject list, search and CRUD dialogs.
class SubjectsPage final : public QWidget {
    Q_OBJECT

public:
    /// @brief Creates the page for the database.
    explicit SubjectsPage(DatabaseManager& database, QWidget* parent = nullptr);

    /// @brief Reloads the subject list with the current search.
    void refresh();

signals:
    /// @brief Emitted when the subject list was changed.
    void dataChanged();

private:
    void addSubject();
    void editSubject();
    void removeSubject();
    int selectedSubjectId() const;

    DatabaseManager& database_;
    QLineEdit* searchEdit_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* countLabel_ = nullptr;
};

} // namespace attendance::gui
