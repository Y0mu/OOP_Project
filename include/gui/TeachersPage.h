#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QTableWidget;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

/// @brief Страница преподавателей: список, поиск и CRUD-диалоги.
class TeachersPage final : public QWidget {
    Q_OBJECT

public:
    /// @brief Создаёт страницу для базы данных.
    explicit TeachersPage(DatabaseManager& database, QWidget* parent = nullptr);

    /// @brief Заново загружает список преподавателей с текущим поиском.
    void refresh();

signals:
    /// @brief Испускается при изменении списка преподавателей.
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
