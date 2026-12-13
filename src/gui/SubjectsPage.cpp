#include "gui/SubjectsPage.h"

#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "domain/Subject.h"
#include "gui/GuiHelpers.h"
#include "gui/Widgets.h"

#include <QDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace attendance::gui {
namespace {

// Add/edit subject dialog.
class SubjectDialog final : public QDialog {
public:
    SubjectDialog(const QString& name, QWidget* parent)
        : QDialog(parent) {
        const bool create = name.isEmpty();
        setWindowTitle(create ? QStringLiteral("Новый предмет")
                              : QStringLiteral("Редактирование предмета"));
        setModal(true);
        setMinimumWidth(460);
        setStyleSheet(QStringLiteral("QDialog { background: #F3F5F6; }"));

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(24, 20, 24, 20);
        root->setSpacing(14);

        auto* title = new QLabel(windowTitle(), this);
        title->setObjectName("PageTitle");
        root->addWidget(title);

        nameEdit_ = new QLineEdit(name, this);
        nameEdit_->setPlaceholderText(
            QStringLiteral("Например: Основы ООП"));

        auto* card = createCard(this);
        auto* form = new QVBoxLayout(card);
        form->setContentsMargins(20, 20, 20, 20);
        form->addWidget(formField(QStringLiteral("Название предмета"),
                                  nameEdit_, card));
        root->addWidget(card);

        auto* buttons = new QHBoxLayout();
        buttons->setSpacing(10);

        auto* saveButton = primaryButton(QStringLiteral("Сохранить"), this);
        connect(saveButton, &QPushButton::clicked, this, [this]() {
            if (nameEdit_->text().trimmed().isEmpty()) {
                QMessageBox::warning(this, QStringLiteral("Проверьте данные"),
                                     QStringLiteral("Введите название предмета."));
                return;
            }
            accept();
        });
        buttons->addWidget(saveButton);

        auto* cancelButton = ghostButton(QStringLiteral("Отмена"), this);
        connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
        buttons->addWidget(cancelButton);
        buttons->addStretch();
        root->addLayout(buttons);
    }

    QString name() const { return nameEdit_->text().trimmed(); }

private:
    QLineEdit* nameEdit_ = nullptr;
};

} // namespace

SubjectsPage::SubjectsPage(DatabaseManager& database, QWidget* parent)
    : QWidget(parent), database_(database) {
    setObjectName("PageRoot");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(26, 20, 26, 22);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Предметы"),
        QStringLiteral("Список предметов для занятий"),
        this);

    auto* addButton = primaryButton(QStringLiteral("Добавить предмет"), this);
    connect(addButton, &QPushButton::clicked, this, &SubjectsPage::addSubject);
    header->actions()->addWidget(addButton);

    root->addWidget(header);

    auto* card = createCard(this);
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 16);
    cardLayout->setSpacing(12);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(10);

    searchEdit_ = new QLineEdit(card);
    searchEdit_->setPlaceholderText(
        QStringLiteral("Поиск по названию…"));
    searchEdit_->setClearButtonEnabled(true);
    searchEdit_->setMinimumWidth(300);
    connect(searchEdit_, &QLineEdit::textChanged, this, [this](const QString&) {
        refresh();
    });
    toolbar->addWidget(searchEdit_);
    toolbar->addStretch();

    countLabel_ = mutedLabel(QString(), card);
    toolbar->addWidget(countLabel_);

    auto* editButton = ghostButton(QStringLiteral("Редактировать"), card);
    connect(editButton, &QPushButton::clicked, this, &SubjectsPage::editSubject);
    toolbar->addWidget(editButton);

    auto* deleteButton = ghostButton(QStringLiteral("Удалить"), card);
    connect(deleteButton, &QPushButton::clicked, this,
            &SubjectsPage::removeSubject);
    toolbar->addWidget(deleteButton);

    cardLayout->addLayout(toolbar);

    table_ = new QTableWidget(card);
    table_->setColumnCount(2);
    table_->setHorizontalHeaderLabels(
        {QStringLiteral("№"), QStringLiteral("Название")});
    table_->verticalHeader()->setVisible(false);
    table_->verticalHeader()->setDefaultSectionSize(38);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->setColumnWidth(0, 70);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    enableTableCopy(table_);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);
    table_->setShowGrid(false);
    table_->setContextMenuPolicy(Qt::CustomContextMenu);

    connect(table_, &QTableWidget::doubleClicked, this,
            [this](const QModelIndex&) { editSubject(); });
    connect(table_, &QTableWidget::customContextMenuRequested, this,
            [this](const QPoint& position) {
                if (selectedSubjectId() <= 0) {
                    return;
                }
                QMenu menu(this);
                QAction* editAction = menu.addAction(
                    QStringLiteral("Редактировать"));
                QAction* deleteAction = menu.addAction(QStringLiteral("Удалить"));
                QAction* chosen = menu.exec(table_->viewport()->mapToGlobal(position));
                if (chosen == editAction) {
                    editSubject();
                } else if (chosen == deleteAction) {
                    removeSubject();
                }
            });

    cardLayout->addWidget(table_, 1);
    root->addWidget(card, 1);

    refresh();
}

void SubjectsPage::refresh() {
    const int selectedId = selectedSubjectId();
    const QString search = searchEdit_->text().trimmed();

    table_->setRowCount(0);
    int visible = 0;
    int selectedRow = -1;

    for (const auto& entry : database_.getSubjects()) {
        const auto& subject = entry.second;
        const QString name = toQString(subject->getName());

        if (!search.isEmpty() &&
            !name.contains(search, Qt::CaseInsensitive)) {
            continue;
        }

        const int row = table_->rowCount();
        table_->insertRow(row);

        // Row number, the database id is kept as hidden data.
        auto* idItem = new QTableWidgetItem(QString::number(row + 1));
        idItem->setData(Qt::UserRole, subject->getId());
        idItem->setTextAlignment(Qt::AlignCenter);

        table_->setItem(row, 0, idItem);
        table_->setItem(row, 1, new QTableWidgetItem(name));

        if (subject->getId() == selectedId) {
            selectedRow = row;
        }
        ++visible;
    }

    if (selectedRow >= 0) {
        table_->selectRow(selectedRow);
    } else {
        table_->clearSelection();
    }

    countLabel_->setText(
        QStringLiteral("Показано: %1 из %2")
            .arg(visible)
            .arg(database_.subjectCount()));
}

int SubjectsPage::selectedSubjectId() const {
    const int row = table_->currentRow();
    if (row < 0 || table_->item(row, 0) == nullptr) {
        return 0;
    }
    return table_->item(row, 0)->data(Qt::UserRole).toInt();
}

void SubjectsPage::addSubject() {
    SubjectDialog dialog(QString(), this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    try {
        database_.addSubject(toStdString(dialog.name()));
    } catch (const AppException& error) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             toQString(error.what()));
        return;
    }

    if (saveDatabaseOrWarn(database_, this)) {
        refresh();
        emit dataChanged();
    }
}

void SubjectsPage::editSubject() {
    const int id = selectedSubjectId();
    if (id <= 0) {
        QMessageBox::information(this, QStringLiteral("Предмет не выбран"),
                                 QStringLiteral("Выберите предмет в таблице."));
        return;
    }

    try {
        const auto subject = database_.findSubject(id);
        SubjectDialog dialog(toQString(subject->getName()), this);
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }

        database_.updateSubject(id, toStdString(dialog.name()));
    } catch (const AppException& error) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             toQString(error.what()));
        return;
    }

    if (saveDatabaseOrWarn(database_, this)) {
        refresh();
        emit dataChanged();
    }
}

void SubjectsPage::removeSubject() {
    const int id = selectedSubjectId();
    if (id <= 0) {
        QMessageBox::information(this, QStringLiteral("Предмет не выбран"),
                                 QStringLiteral("Выберите предмет в таблице."));
        return;
    }

    try {
        const auto subject = database_.findSubject(id);
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Удаление предмета"),
            QStringLiteral("Удалить предмет «%1»?")
                .arg(toQString(subject->getName())),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            return;
        }

        database_.removeSubject(id);
    } catch (const AppException& error) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             toQString(error.what()));
        return;
    }

    if (saveDatabaseOrWarn(database_, this)) {
        refresh();
        emit dataChanged();
    }
}

} // namespace attendance::gui
