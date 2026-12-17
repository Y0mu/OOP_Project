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

/// @brief Makes a label selectable with the mouse and copyable with Ctrl+C.
inline void makeTextSelectable(QLabel* label) {
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
}

/// @brief Adds Ctrl+C support to a table.
///
/// Copies the selected rows as tab-separated text, so the values can be
/// pasted into Excel or Word.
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

/// @brief Makes every label of the app selectable, so text can be copied.
///
/// Installed once on the application and works for dialogs too.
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

/// @brief Widens the drop-down list so the longest item fits.
///
/// Call it again after the list was refilled with new items.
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

/// @brief Opens the whole list when the field is clicked.
///
/// Typing then narrows the list down by any part of the text.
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

/// @brief Turns a combo into a small searchable drop-down list.
///
/// Shows the given number of rows with a scrollbar; typing filters the
/// list by any part of the text.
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

/// @brief Finds the item that matches the typed text.
///
/// Exact match first, then a single partial match.
/// @return Item index or -1 when nothing matches or there are several matches.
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

/// @brief ID stored in the resolved item.
/// @return Stored ID or -1 when the item cannot be resolved.
inline int comboId(const QComboBox* combo) {
    const int index = findComboIndex(combo);
    return index < 0 ? -1 : combo->itemData(index).toInt();
}

/// @brief Canonical text of the resolved item.
/// @return Item text or an empty string when nothing matches.
inline QString comboText(const QComboBox* combo) {
    const int index = findComboIndex(combo);
    return index < 0 ? QString() : combo->itemText(index);
}

/// @brief Data of the resolved item as text.
///
/// If the typed text does not match anything, the current item is used.
inline QString comboDataText(const QComboBox* combo) {
    int index = findComboIndex(combo);
    if (index < 0) {
        index = combo->currentIndex();
    }
    return index < 0 ? QString() : combo->itemData(index).toString();
}

/// @brief Leaves the combo empty, so clicking it shows the whole list.
inline void clearComboSelection(QComboBox* combo) {
    combo->setCurrentIndex(-1);
    combo->setEditText(QString());
}

/// @brief Picks the item that matches the typed text.
///
/// If nothing matches, the text is set back to the current item.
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

/// @brief Page header: title, subtitle and space for action buttons.
class PageHeader : public QWidget {
public:
    /// @brief Creates a header with a title and an optional subtitle.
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

    /// @return Layout where action buttons can be added.
    QHBoxLayout* actions() const { return actions_; }

    /// @brief Changes the subtitle. An empty text hides it.
    void setSubtitle(const QString& text) {
        subtitle_->setText(text);
        subtitle_->setVisible(!text.isEmpty());
    }

private:
    QLabel* subtitle_ = nullptr;
    QHBoxLayout* actions_ = nullptr;
};

/// @brief Card with a big number and a small caption (report stat).
class StatCard : public QFrame {
public:
    /// @brief Creates a card with the given caption.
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

    /// @brief Sets the big value of the card.
    void setValue(const QString& value) { value_->setText(value); }

private:
    QLabel* value_ = nullptr;
};

/// @brief Creates a styled card frame.
inline QFrame* createCard(QWidget* parent = nullptr) {
    auto* card = new QFrame(parent);
    card->setObjectName("Card");
    return card;
}

/// @brief Creates a green primary button.
inline QPushButton* primaryButton(const QString& text, QWidget* parent = nullptr) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName("Primary");
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

/// @brief Creates a white button with a green frame.
inline QPushButton* ghostButton(const QString& text, QWidget* parent = nullptr) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName("Ghost");
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

/// @brief Creates a bold section title label.
inline QLabel* sectionTitle(const QString& text, QWidget* parent = nullptr) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("SectionTitle");
    makeTextSelectable(label);
    return label;
}

/// @brief Creates a muted caption label.
inline QLabel* mutedLabel(const QString& text, QWidget* parent = nullptr) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("Muted");
    makeTextSelectable(label);
    return label;
}

/// @brief Creates a small caption above an input field.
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

/// @brief Creates a legend item with a colored square and a caption.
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
