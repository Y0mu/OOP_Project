#include "gui/CrudPage.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace attendance::gui {

CrudPage::CrudPage(const QString& title, const QStringList& columns, QWidget* parent)
    : QWidget(parent) {
    setObjectName("Page");
    setWindowTitle(title);

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(12);

    QLabel* titleLabel = new QLabel(title, this);
    titleLabel->setObjectName("Title");
    root->addWidget(titleLabel);

    // Кнопки управления справочником.
    QHBoxLayout* toolbar = new QHBoxLayout();

    QPushButton* addButton = new QPushButton(QStringLiteral("Добавить"), this);
    addButton->setObjectName("Primary");
    QPushButton* editButton = new QPushButton(QStringLiteral("Изменить"), this);
    QPushButton* removeButton = new QPushButton(QStringLiteral("Удалить"), this);

    toolbar->addWidget(addButton);
    toolbar->addWidget(editButton);
    toolbar->addWidget(removeButton);
    toolbar->addStretch();

    countLabel_ = new QLabel(this);
    toolbar->addWidget(countLabel_);
    root->addLayout(toolbar);

    // Таблица с данными справочника.
    table_ = new QTableWidget(this);
    table_->setColumnCount(columns.size());
    table_->setHorizontalHeaderLabels(columns);
    table_->verticalHeader()->setVisible(false);
    table_->verticalHeader()->setDefaultSectionSize(32);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    table_->setColumnWidth(0, 50);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);
    root->addWidget(table_, 1);

    // Для «Изменить» и «Удалить» сначала нужно выбрать строку.
    // Эта функция проверяет выбор и передаёт id выбранной записи нужному действию.
    const std::function<void(const std::function<void(int)>&)> request =
        [this](const std::function<void(int)>& action) {
            if (selectedId() <= 0) {
                QMessageBox::information(this, windowTitle(),
                                         QStringLiteral("Выберите строку в таблице."));
                return;
            }
            if (action) action(selectedId());
        };

    // Кнопки не знают про базу: они просто вызывают колбэки, которые задал MainWindow.
    connect(addButton, &QPushButton::clicked, this, [this]() {
        if (onAdd) onAdd();
    });
    connect(editButton, &QPushButton::clicked, this,
            [this, request]() { request(onEdit); });
    connect(removeButton, &QPushButton::clicked, this,
            [this, request]() { request(onRemove); });
    connect(table_, &QTableWidget::doubleClicked, this,
            [this, request](const QModelIndex&) { request(onEdit); });
}

void CrudPage::setRows(const QVector<QStringList>& rows, const QVector<int>& ids) {
    ids_ = ids;

    table_->setRowCount(rows.size());
    for (int row = 0; row < rows.size(); ++row) {
        for (int column = 0; column < table_->columnCount(); ++column) {
            const QString text = column < rows[row].size() ? rows[row][column] : QString();
            QTableWidgetItem* item = new QTableWidgetItem(text);
            if (column == 0) item->setTextAlignment(Qt::AlignCenter);
            table_->setItem(row, column, item);
        }
    }

    countLabel_->setText(QStringLiteral("Всего: %1").arg(rows.size()));
}

int CrudPage::selectedId() const {
    const int row = table_->currentRow();
    if (row < 0 || row >= ids_.size()) return 0;
    return ids_[row];
}

} // namespace attendance::gui