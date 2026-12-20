#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

class QWidget;

namespace attendance::gui {

// Описание одного поля формы.
struct FormField {
    QString label;        // Подпись поля.
    QString value;        // Текущее значение.
    QStringList options;  // Варианты выпадающего списка. Пусто — обычное поле ввода.
    QStringList values;   // Значения вариантов (если пусто, совпадают с текстом).
};

// Показать простую форму с полями из fields и кнопками «Сохранить» / «Отмена».
// Если пользователь нажал «Сохранить», введённые значения запишутся обратно в fields
// и функция вернёт true. Если «Отмена» — вернёт false.
bool runForm(QWidget* parent, const QString& title, QVector<FormField>& fields);

} // namespace attendance::gui