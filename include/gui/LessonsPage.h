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

// Lessons page.
class LessonsPage final : public QWidget {
    Q_OBJECT

public:
    explicit LessonsPage(DatabaseManager& database, QWidget* parent = nullptr);

    void refresh();

signals:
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
