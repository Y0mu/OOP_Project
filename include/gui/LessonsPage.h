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

/// @brief Lessons page: list with group and text filters and CRUD dialogs.
class LessonsPage final : public QWidget {
    Q_OBJECT

public:
    /// @brief Creates the page for the database.
    explicit LessonsPage(DatabaseManager& database, QWidget* parent = nullptr);

    /// @brief Reloads the lesson list with the current filters.
    void refresh();

signals:
    /// @brief Emitted when the lesson list was changed.
    void dataChanged();

private:
    void addLesson();
    void editLesson();
    void removeLesson();
    int selectedLessonId() const;

    DatabaseManager& database_;
    QComboBox* groupFilterBox_ = nullptr;
    QLineEdit* searchEdit_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* countLabel_ = nullptr;
};

} // namespace attendance::gui
