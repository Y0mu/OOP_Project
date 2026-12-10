#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QTableWidget;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

// Page with the subject list.
class SubjectsPage final : public QWidget {
    Q_OBJECT

public:
    explicit SubjectsPage(DatabaseManager& database, QWidget* parent = nullptr);

    void refresh();

signals:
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
