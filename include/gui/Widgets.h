#pragma once

#include "gui/Theme.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QClipboard>
#include <QColor>
#include <QComboBox>
#include <QCompleter>
#include <QEvent>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QKeySequence>
#include <QLineEdit>
#include <QPushButton>
#include <QShortcut>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>

namespace attendance::gui {

/// @brief Разрешает выделять текст метки мышью и копировать по Ctrl+C.
inline void makeTextSelectable(QLabel* label) {
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
}

/// @brief Добавляет таблице копирование по Ctrl+C.
///
/// Копирует выделенные строки как текст с табуляцией, чтобы значения
/// можно было вставить в Excel или Word.
inline void enableTableCopy(QTableWidget* table) {
    table->setSelectionMode(QAbstractItemView::ExtendedSelection);

    auto* shortcut = new QShortcut(QKeySequence::Copy, table);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    QObject::connect(shortcut, &QShortcut::activated, table, [table]() {
        QList<int> rows;
        for (const QModelIndex& index : table->selectionModel()->selectedIndexes()) {
            if (!rows.contains(index.row())) {
                rows.append(index.row());
            }
        }
        std::sort(rows.begin(), rows.end());
        if (rows.isEmpty()) {
            return;
        }

        QStringList lines;
        for (int row : rows) {
            QStringList cells;
            for (int column = 0; column < table->columnCount(); ++column) {
                const QTableWidgetItem* item = table->item(row, column);
                cells.append(item ? item->text() : QString());
            }
            lines.append(cells.join(QLatin1Char('\t')));
        }
        QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    });
}

/// @brief Делает все метки приложения выделяемыми, чтобы текст можно было копировать.
///
/// Устанавливается один раз на приложение и работает в диалогах.
class SelectableTextFilter final : public QObject {
public:
    explicit SelectableTextFilter(QObject* parent = nullptr) : QObject(parent) {}

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (event->type() == QEvent::Show || event->type() == QEvent::Polish) {
            if (auto* label = qobject_cast<QLabel*>(watched)) {
                makeSelectable(label);
            }
            auto* widget = qobject_cast<QWidget*>(watched);
            if (widget != nullptr) {
                for (QLabel* label : widget->findChildren<QLabel*>()) {
                    makeSelectable(label);
                }
            }
        }
        return QObject::eventFilter(watched, event);
    }

private:
    static void makeSelectable(QLabel* label) {
        if (label != nullptr && label->textInteractionFlags() == Qt::NoTextInteraction) {
            label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        }
    }
};

/// @brief Расширяет выпадающий список под самый длинный пункт.
///
/// Вызывай снова после заполнения списка новыми пунктами.
inline void fitComboViewWidth(QComboBox* combo) {
    if (combo->count() == 0) {
        return;
    }

    const QFontMetrics metrics(combo->font());
    int textWidth = 0;
    for (int index = 0; index < combo->count(); ++index) {
        textWidth = std::max(textWidth, metrics.horizontalAdvance(combo->itemText(index)));
    }

    const int width = textWidth + 28;
    combo->view()->setMinimumWidth(width);
}

/// @brief Открывает весь список при клике по полю.
///
/// Ввод текста затем сужает список по любой части строки.
class ComboListOnClick final : public QObject {
public:
    ComboListOnClick(QComboBox* combo, int visibleRows)
        : QObject(combo), combo_(combo), visibleRows_(visibleRows) {}

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (event->type() == QEvent::MouseButtonRelease) {
            showAll();
        }
        return QObject::eventFilter(watched, event);
    }

private:
    void showAll() {
        QCompleter* completer = combo_->completer();
        if (completer == nullptr || combo_->count() == 0) {
            return;
        }

        // The whole text is selected, so typing replaces it.
        if (QLineEdit* edit = combo_->lineEdit()) {
            edit->selectAll();
        }

        // A few pixels below the field, so the list looks separate.
        QRect anchor = combo_->rect();
        anchor.setHeight(anchor.height() + 4);
        completer->setCompletionPrefix(QString());
        completer->complete(anchor);

        QAbstractItemView* popup = completer->popup();
        if (popup == nullptr) {
            return;
        }

        const QFontMetrics metrics(combo_->font());
        int textWidth = 0;
        for (int index = 0; index < combo_->count(); ++index) {
            textWidth = std::max(textWidth,
                                 metrics.horizontalAdvance(combo_->itemText(index)));
        }
        if (textWidth > 0) {
            popup->setMinimumWidth(textWidth + 28);
        }

        int rowHeight = popup->sizeHintForRow(0);
        if (rowHeight <= 0) {
            rowHeight = metrics.height() + 4;
        }
        popup->setMaximumHeight(visibleRows_ * rowHeight + 6);
    }

    QComboBox* combo_;
    int visibleRows_;
};

/// @brief Превращает комбобокс в небольшой выпадающий список с поиском.
///
/// Показывает заданное число строк с полосой прокрутки; ввод текста
/// фильтрует список по любой части строки.
inline void makeComboSearchable(QComboBox* combo, int visibleRows = 5) {
    combo->setEditable(true);
    combo->setInsertPolicy(QComboBox::NoInsert);
    combo->setMaxVisibleItems(visibleRows);
    combo->setPlaceholderText(QStringLiteral("Начните вводить..."));

    fitComboViewWidth(combo);

    if (QCompleter* completer = combo->completer()) {
        completer->setCaseSensitivity(Qt::CaseInsensitive);
        completer->setFilterMode(Qt::MatchContains);
        completer->setCompletionMode(QCompleter::PopupCompletion);

        if (QAbstractItemView* popup = completer->popup()) {
            // The search list is a separate widget, so it needs its own frame.
            popup->setStyleSheet(
                QStringLiteral("QListView { background: %1; border: 1px solid %2;"
                               " outline: none; padding: 2px 0; }"
                               "QListView::item { padding: 4px 8px; }"
                               "QListView::item:selected { background: %3;"
                               " color: %4; }")
                    .arg(theme::cardBackground(), theme::border(),
                         theme::primarySoft(), theme::text()));
        }
    }

    if (QLineEdit* edit = combo->lineEdit()) {
        edit->installEventFilter(new ComboListOnClick(combo, visibleRows));
    }
}

/// @brief Находит пункт, подходящий под введённый текст.
///
/// Сначала точное совпадение, затем единственное частичное.
/// @return Индекс пункта или -1, если совпадений нет или их несколько.
inline int findComboIndex(const QComboBox* combo) {
    const QString typed = combo->currentText().trimmed();
    if (typed.isEmpty()) {
        return -1;
    }

    const int current = combo->currentIndex();
    if (current >= 0 && combo->itemText(current) == combo->currentText()) {
        return current;
    }

    const int exact = combo->findText(typed, Qt::MatchFixedString);
    if (exact >= 0) {
        return exact;
    }

    int partial = -1;
    for (int index = 0; index < combo->count(); ++index) {
        if (combo->itemText(index).contains(typed, Qt::CaseInsensitive)) {
            if (partial >= 0) {
                return -1;  // several matches, ask to type more
            }
            partial = index;
        }
    }
    return partial;
}

/// @brief ID, сохранённый в найденном пункте.
/// @return Сохранённый ID или -1, если пункт не удалось определить.
inline int comboId(const QComboBox* combo) {
    const int index = findComboIndex(combo);
    return index < 0 ? -1 : combo->itemData(index).toInt();
}

/// @brief Канонический текст найденного пункта.
/// @return Текст пункта или пустая строка, если совпадений нет.
inline QString comboText(const QComboBox* combo) {
    const int index = findComboIndex(combo);
    return index < 0 ? QString() : combo->itemText(index);
}

/// @brief Данные найденного пункта в виде текста.
///
/// Если введённый текст ни с чем не совпал, используется текущий пункт.
inline QString comboDataText(const QComboBox* combo) {
    int index = findComboIndex(combo);
    if (index < 0) {
        index = combo->currentIndex();
    }
    return index < 0 ? QString() : combo->itemData(index).toString();
}

/// @brief Оставляет список пустым, чтобы клик показывал весь список.
inline void clearComboSelection(QComboBox* combo) {
    combo->setCurrentIndex(-1);
    combo->setEditText(QString());
}

/// @brief Выбирает пункт, подходящий под введённый текст.
///
/// Если совпадений нет, текст возвращается к текущему пункту.
inline void commitComboText(QComboBox* combo) {
    const int index = findComboIndex(combo);
    if (index >= 0) {
        if (index != combo->currentIndex()) {
            combo->setCurrentIndex(index);
        }
        return;
    }

    const int current = combo->currentIndex();
    if (current >= 0 && combo->currentText() != combo->itemText(current)) {
        combo->setEditText(combo->itemText(current));
    }
}

/// @brief Заголовок страницы: название, подзаголовок и место для кнопок.
class PageHeader : public QWidget {
public:
    /// @brief Создаёт заголовок с названием и необязательным подзаголовком.
    explicit PageHeader(const QString& title,
                        const QString& subtitle = QString(),
                        QWidget* parent = nullptr)
        : QWidget(parent) {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(4);

        auto* titleRow = new QHBoxLayout();
        titleRow->setContentsMargins(0, 0, 0, 0);
        titleRow->setSpacing(12);

        auto* titleColumn = new QVBoxLayout();
        titleColumn->setContentsMargins(0, 0, 0, 0);
        titleColumn->setSpacing(2);

        auto* titleLabel = new QLabel(title, this);
        titleLabel->setObjectName("PageTitle");
        makeTextSelectable(titleLabel);
        titleColumn->addWidget(titleLabel);

        subtitle_ = new QLabel(subtitle, this);
        subtitle_->setObjectName("Muted");
        subtitle_->setVisible(!subtitle.isEmpty());
        makeTextSelectable(subtitle_);
        titleColumn->addWidget(subtitle_);

        titleRow->addLayout(titleColumn);
        titleRow->addStretch();

        actions_ = new QHBoxLayout();
        actions_->setContentsMargins(0, 0, 0, 0);
        actions_->setSpacing(8);
        titleRow->addLayout(actions_);

        layout->addLayout(titleRow);
    }

    /// @return Раскладка, куда можно добавить кнопки действий.
    QHBoxLayout* actions() const { return actions_; }

    /// @brief Меняет подзаголовок. Пустой текст скрывает его.
    void setSubtitle(const QString& text) {
        subtitle_->setText(text);
        subtitle_->setVisible(!text.isEmpty());
    }

private:
    QLabel* subtitle_ = nullptr;
    QHBoxLayout* actions_ = nullptr;
};

/// @brief Карточка с большим числом и маленькой подписью (показатель отчёта).
class StatCard : public QFrame {
public:
    /// @brief Создаёт карточку с заданной подписью.
    explicit StatCard(const QString& caption, QWidget* parent = nullptr)
        : QFrame(parent) {
        setObjectName("Card");
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(16, 12, 16, 12);
        layout->setSpacing(2);

        value_ = new QLabel(QStringLiteral("—"), this);
        value_->setObjectName("StatValue");
        makeTextSelectable(value_);
        layout->addWidget(value_);

        auto* captionLabel = new QLabel(caption, this);
        captionLabel->setObjectName("StatCaption");
        captionLabel->setWordWrap(true);
        layout->addWidget(captionLabel);
    }

    /// @brief Задаёт большое значение карточки.
    void setValue(const QString& value) { value_->setText(value); }

private:
    QLabel* value_ = nullptr;
};

/// @brief Создаёт оформленную рамку-карточку.
inline QFrame* createCard(QWidget* parent = nullptr) {
    auto* card = new QFrame(parent);
    card->setObjectName("Card");
    return card;
}

/// @brief Создаёт зелёную основную кнопку.
inline QPushButton* primaryButton(const QString& text, QWidget* parent = nullptr) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName("Primary");
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

/// @brief Создаёт белую кнопку с зелёной рамкой.
inline QPushButton* ghostButton(const QString& text, QWidget* parent = nullptr) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName("Ghost");
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

/// @brief Создаёт жирный заголовок раздела.
inline QLabel* sectionTitle(const QString& text, QWidget* parent = nullptr) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("SectionTitle");
    makeTextSelectable(label);
    return label;
}

/// @brief Создаёт приглушённую подпись.
inline QLabel* mutedLabel(const QString& text, QWidget* parent = nullptr) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("Muted");
    makeTextSelectable(label);
    return label;
}

/// @brief Создаёт маленькую подпись над полем ввода.
inline QWidget* formField(const QString& caption,
                          QWidget* input,
                          QWidget* parent = nullptr) {
    auto* container = new QWidget(parent);
    auto* layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    layout->addWidget(mutedLabel(caption, container));
    layout->addWidget(input);
    return container;
}

/// @brief Создаёт элемент легенды с цветным квадратом и подписью.
inline QWidget* legendItem(const QColor& color,
                           const QString& text,
                           QWidget* parent = nullptr) {
    auto* item = new QWidget(parent);
    auto* layout = new QHBoxLayout(item);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    auto* dot = new QLabel(item);
    dot->setFixedSize(12, 12);
    dot->setStyleSheet(QStringLiteral(
                           "background: %1; border: 1px solid #C6CCD2;"
                           "border-radius: 0;")
                           .arg(color.name()));
    layout->addWidget(dot);

    auto* label = mutedLabel(text, item);
    layout->addWidget(label);
    return item;
}

} // namespace attendance::gui
