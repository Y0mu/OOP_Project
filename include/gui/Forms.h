#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

class QWidget;

namespace attendance::gui {

/// @brief Описание одного поля формы.
struct FormField {
    QString label;
    QString value;
    QStringList options;  ///< Варианты списка; пусто — поле ввода текста.
    QStringList values;   ///< Значения вариантов (по умолчанию совпадают с текстом).
};

/// @brief Показывает простую форму и возвращает введённые значения.
bool runForm(QWidget* parent, const QString& title, QVector<FormField>& fields);

} // namespace attendance::gui
