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

// Students page.
class StudentsPage final : public QWidget {
    Q_OBJECT

public:
    explicit StudentsPage(DatabaseManager& database, QWidget* parent = nullptr);

    void refresh();

signals:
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
