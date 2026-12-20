#pragma once

#include <QComboBox>
#include <QCompleter>
#include <QLineEdit>

namespace attendance::gui {

// Пользователь мог ввести текст руками. Эта функция смотрит, какой пункт списка
// подходит под введённое: сначала точное совпадение, потом единственное частичное.
// Возвращает номер подходящего пункта или -1, если подходящего нет.
inline int resolveComboIndex(const QComboBox* combo) {
    const QString typed = combo->currentText().trimmed();
    if (typed.isEmpty()) return combo->currentIndex();

    const int exact = combo->findText(typed, Qt::MatchFixedString);
    if (exact >= 0) return exact;

    int partial = -1;
    for (int i = 0; i < combo->count(); ++i) {
        if (combo->itemText(i).contains(typed, Qt::CaseInsensitive)) {
            // Если подходящих пунктов несколько, выбрать однозначно нельзя.
            if (partial >= 0) return -1;
            partial = i;
        }
    }
    return partial;
}

// Вернуть в поле нормальный текст выбранного пункта (например, после неполного ввода).
inline void commitComboText(QComboBox* combo) {
    const int index = resolveComboIndex(combo);
    if (index >= 0) {
        if (index != combo->currentIndex()) combo->setCurrentIndex(index);
        else combo->setEditText(combo->itemText(index));
    } else if (combo->currentIndex() >= 0) {
        combo->setEditText(combo->itemText(combo->currentIndex()));
    }
}

// Значение (itemData) пункта, который подходит под введённый текст.
inline QString comboValue(const QComboBox* combo) {
    const int index = resolveComboIndex(combo);
    const int actual = index >= 0 ? index : combo->currentIndex();
    return actual >= 0 ? combo->itemData(actual).toString() : QString();
}

// Превращает обычный выпадающий список в список с поиском по подстроке.
inline void makeComboSearchable(QComboBox* combo, int visibleRows = 6) {
    combo->setEditable(true);
    combo->setInsertPolicy(QComboBox::NoInsert);
    combo->setMaxVisibleItems(visibleRows);
    combo->lineEdit()->setPlaceholderText(QStringLiteral("Поиск..."));
    if (combo->currentIndex() >= 0) {
        combo->lineEdit()->setText(combo->itemText(combo->currentIndex()));
    }

    QCompleter* completer = new QCompleter(combo->model(), combo);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setFilterMode(Qt::MatchContains);
    completer->setCompletionMode(QCompleter::PopupCompletion);
    completer->setMaxVisibleItems(visibleRows);
    combo->setCompleter(completer);

    // Выбрали подсказку — переключаемся на этот пункт списка.
    QObject::connect(completer, qOverload<const QString&>(&QCompleter::activated), combo,
                     [combo](const QString& text) {
                         const int index = combo->findText(text, Qt::MatchFixedString);
                         if (index >= 0 && index != combo->currentIndex())
                             combo->setCurrentIndex(index);
                     });

    // Закончили редактирование — приводим текст в порядок.
    QObject::connect(combo->lineEdit(), &QLineEdit::editingFinished, combo,
                     [combo]() { commitComboText(combo); });
}

} // namespace attendance::gui