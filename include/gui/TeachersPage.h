#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QTableWidget;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

// Teachers page.
class TeachersPage final : public QWidget {
    Q_OBJECT

public:
    explicit TeachersPage(DatabaseManager& database, QWidget* parent = nullptr);

    void refresh();

signals:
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
