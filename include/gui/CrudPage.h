#pragma once

#include <QStringList>
#include <QVector>
#include <QWidget>

#include <functional>

class QLabel;
class QTableWidget;

namespace attendance::gui {

/// @brief Страница справочника: таблица и кнопки «Добавить», «Изменить», «Удалить».
class CrudPage : public QWidget {
public:
    CrudPage(const QString& title, const QStringList& columns, QWidget* parent = nullptr);
    /// @brief Заполняет таблицу строками; ids — идентификаторы записей.
    void setRows(const QVector<QStringList>& rows, const QVector<int>& ids);

    std::function<void()> onAdd;
    std::function<void(int)> onEdit;
    std::function<void(int)> onRemove;

private:
    int selectedId() const;
    QTableWidget* table_ = nullptr;
    QLabel* countLabel_ = nullptr;
    QVector<int> ids_;
};

} // namespace attendance::gui
