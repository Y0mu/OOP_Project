#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QTableWidget;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

/// @brief Страница списка предметов, поиска и CRUD-диалогов.
class SubjectsPage final : public QWidget {
    Q_OBJECT

public:
    /// @brief Создаёт страницу для базы данных.
    explicit SubjectsPage(DatabaseManager& database, QWidget* parent = nullptr);

    /// @brief Заново загружает список предметов с текущим поиском.
    void refresh();

signals:
    /// @brief Испускается при изменении списка предметов.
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
