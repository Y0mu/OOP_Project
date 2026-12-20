#pragma once

#include <QComboBox>
#include <QCompleter>
#include <QLineEdit>

namespace attendance::gui {

/// @brief Индекс пункта, подходящего под введённый текст (точное или единственное частичное).
inline int resolveComboIndex(const QComboBox* combo) {
    const QString typed = combo->currentText().trimmed();
    if (typed.isEmpty()) return combo->currentIndex();
    const int exact = combo->findText(typed, Qt::MatchFixedString);
    if (exact >= 0) return exact;
    int partial = -1;
    for (int i = 0; i < combo->count(); ++i) {
        if (combo->itemText(i).contains(typed, Qt::CaseInsensitive)) {
            if (partial >= 0) return -1;
            partial = i;
        }
    }
    return partial;
}

/// @brief Возвращает в поле канонический текст выбранного пункта.
inline void commitComboText(QComboBox* combo) {
    const int index = resolveComboIndex(combo);
    if (index >= 0) {
        if (index != combo->currentIndex()) combo->setCurrentIndex(index);
        else combo->setEditText(combo->itemText(index));
    } else if (combo->currentIndex() >= 0) {
        combo->setEditText(combo->itemText(combo->currentIndex()));
    }
}

/// @brief Значение (itemData) пункта, подходящего под введённый текст.
inline QString comboValue(const QComboBox* combo) {
    const int index = resolveComboIndex(combo);
    const int actual = index >= 0 ? index : combo->currentIndex();
    return actual >= 0 ? combo->itemData(actual).toString() : QString();
}

/// @brief Делает выпадающий список полем поиска с прокруткой и подсказками.
/// @param combo Список, который нужно сделать полем поиска.
/// @param visibleRows Максимальное число видимых строк списка.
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
    QObject::connect(completer, qOverload<const QString&>(&QCompleter::activated), combo,
                     [combo](const QString& text) {
                         const int index = combo->findText(text, Qt::MatchFixedString);
                         if (index >= 0 && index != combo->currentIndex())
                             combo->setCurrentIndex(index);
                     });
    QObject::connect(combo->lineEdit(), &QLineEdit::editingFinished, combo,
                     [combo]() { commitComboText(combo); });
}

} // namespace attendance::gui
