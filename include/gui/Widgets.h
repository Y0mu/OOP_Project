#pragma once

#include "gui/Theme.h"

#include <QColor>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

namespace attendance::gui {

// Page header: breadcrumb, title, subtitle
// and space for action buttons.
class PageHeader : public QWidget {
public:
    explicit PageHeader(const QString& breadcrumb,
                        const QString& title,
                        const QString& subtitle = QString(),
                        QWidget* parent = nullptr)
        : QWidget(parent) {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(4);

        auto* breadcrumbLabel = new QLabel(breadcrumb, this);
        breadcrumbLabel->setObjectName("Breadcrumb");
        layout->addWidget(breadcrumbLabel);

        auto* titleRow = new QHBoxLayout();
        titleRow->setContentsMargins(0, 0, 0, 0);
        titleRow->setSpacing(12);

        auto* titleColumn = new QVBoxLayout();
        titleColumn->setContentsMargins(0, 0, 0, 0);
        titleColumn->setSpacing(2);

        auto* titleLabel = new QLabel(title, this);
        titleLabel->setObjectName("PageTitle");
        titleColumn->addWidget(titleLabel);

        subtitle_ = new QLabel(subtitle, this);
        subtitle_->setObjectName("Muted");
        subtitle_->setVisible(!subtitle.isEmpty());
        titleColumn->addWidget(subtitle_);

        titleRow->addLayout(titleColumn);
        titleRow->addStretch();

        actions_ = new QHBoxLayout();
        actions_->setContentsMargins(0, 0, 0, 0);
        actions_->setSpacing(8);
        titleRow->addLayout(actions_);

        layout->addLayout(titleRow);
    }

    QHBoxLayout* actions() const { return actions_; }

    void setSubtitle(const QString& text) {
        subtitle_->setText(text);
        subtitle_->setVisible(!text.isEmpty());
    }

private:
    QLabel* subtitle_ = nullptr;
    QHBoxLayout* actions_ = nullptr;
};

// Card with a big number (report stat).
class StatCard : public QFrame {
public:
    explicit StatCard(const QString& caption, QWidget* parent = nullptr)
        : QFrame(parent) {
        setObjectName("Card");
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(16, 12, 16, 12);
        layout->setSpacing(2);

        value_ = new QLabel(QStringLiteral("—"), this);
        value_->setObjectName("StatValue");
        layout->addWidget(value_);

        auto* captionLabel = new QLabel(caption, this);
        captionLabel->setObjectName("StatCaption");
        captionLabel->setWordWrap(true);
        layout->addWidget(captionLabel);
    }

    void setValue(const QString& value) { value_->setText(value); }

private:
    QLabel* value_ = nullptr;
};

inline QFrame* createCard(QWidget* parent = nullptr) {
    auto* card = new QFrame(parent);
    card->setObjectName("Card");
    return card;
}

inline QPushButton* primaryButton(const QString& text, QWidget* parent = nullptr) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName("Primary");
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

inline QPushButton* ghostButton(const QString& text, QWidget* parent = nullptr) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName("Ghost");
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

inline QLabel* sectionTitle(const QString& text, QWidget* parent = nullptr) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("SectionTitle");
    return label;
}

inline QLabel* mutedLabel(const QString& text, QWidget* parent = nullptr) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("Muted");
    return label;
}

// Caption above an input field.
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

// Legend item with a colored square.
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
