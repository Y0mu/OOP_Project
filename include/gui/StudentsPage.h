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

/// @brief Страница студентов: список, поиск, фильтр группы и CRUD-диалоги.
class StudentsPage final : public QWidget {
    Q_OBJECT

public:
    /// @brief Создаёт страницу для базы данных.
    explicit StudentsPage(DatabaseManager& database, QWidget* parent = nullptr);

    /// @brief Заново загружает список студентов с текущим фильтром.
    void refresh();

signals:
    /// @brief Испускается при изменении списка студентов.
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
