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

/// @brief Страница занятий: список с фильтрами группы и текста и CRUD-диалоги.
class LessonsPage final : public QWidget {
    Q_OBJECT

public:
    /// @brief Создаёт страницу для базы данных.
    explicit LessonsPage(DatabaseManager& database, QWidget* parent = nullptr);

    /// @brief Заново загружает список занятий с текущими фильтрами.
    void refresh();

signals:
    /// @brief Испускается при изменении списка занятий.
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
