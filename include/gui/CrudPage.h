#pragma once

#include <QStringList>
#include <QVector>
#include <QWidget>

#include <functional>

class QLabel;
class QTableWidget;

namespace attendance::gui {

// Универсальная страница справочника: таблица и кнопки «Добавить», «Изменить», «Удалить».
// Одна и та же страница используется для студентов, преподавателей, предметов и занятий.
class CrudPage : public QWidget {
public:
    CrudPage(const QString& title, const QStringList& columns, QWidget* parent = nullptr);

    // Заполнить таблицу строками. ids — id записей, они идут в том же порядке.
    void setRows(const QVector<QStringList>& rows, const QVector<int>& ids);

    // Действия задаёт MainWindow через эти колбэки.
    std::function<void()> onAdd;
    std::function<void(int)> onEdit;
    std::function<void(int)> onRemove;

private:
    // id выбранной в таблице строки или 0, если строка не выбрана.
    int selectedId() const;

    QTableWidget* table_ = nullptr;
    QLabel* countLabel_ = nullptr;
    QVector<int> ids_;
};

} // namespace attendance::gui