#include "gui/StudentsPage.h"

#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "domain/Student.h"
#include "gui/GuiHelpers.h"
#include "gui/Widgets.h"

#include <QComboBox>
#include <QDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

namespace attendance::gui {
namespace {

// Add/edit student dialog.
class StudentDialog final : public QDialog {
public:
    StudentDialog(const QString& fullName,
                  const QString& group,
                  const QStringList& groups,
                  QWidget* parent)
        : QDialog(parent) {
        setWindowTitle(fullName.isEmpty()
                           ? QStringLiteral("Новый студент")
                           : QStringLiteral("Редактирование студента"));
        setModal(true);
        setMinimumWidth(460);
        setStyleSheet(QStringLiteral("QDialog { background: #F3F5F6; }"));

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(24, 20, 24, 20);
        root->setSpacing(14);

        auto* title = new QLabel(fullName.isEmpty()
                                     ? QStringLiteral("Новый студент")
                                     : QStringLiteral("Редактирование студента"),
                                 this);
        title->setObjectName("PageTitle");
        root->addWidget(title);

        nameEdit_ = new QLineEdit(fullName, this);
        nameEdit_->setPlaceholderText(QStringLiteral("Фамилия Имя Отчество"));

        groupBox_ = new QComboBox(this);
        groupBox_->addItems(groups);
        makeComboSearchable(groupBox_);
        if (!group.isEmpty()) {
            groupBox_->setCurrentText(group);
        } else {
            clearComboSelection(groupBox_);
        }

        auto* card = createCard(this);
        auto* form = new QVBoxLayout(card);
        form->setContentsMargins(20, 20, 20, 20);
        form->setSpacing(14);
        form->addWidget(formField(QStringLiteral("ФИО"), nameEdit_, card));
        form->addWidget(formField(QStringLiteral("Номер группы"), groupBox_, card));
        root->addWidget(card);

        auto* buttons = new QHBoxLayout();
        buttons->setSpacing(10);
        auto* saveButton = primaryButton(QStringLiteral("Сохранить"), this);
        connect(saveButton, &QPushButton::clicked, this, [this]() {
            if (nameEdit_->text().trimmed().isEmpty() ||
                groupBox_->currentText().trimmed().isEmpty()) {
                QMessageBox::warning(this, QStringLiteral("Проверьте данные"),
                                     QStringLiteral("Заполните ФИО и группу."));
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

    QString fullName() const { return nameEdit_->text().trimmed(); }
    QString group() const { return groupBox_->currentText().trimmed(); }

private:
    QLineEdit* nameEdit_ = nullptr;
    QComboBox* groupBox_ = nullptr;
};

} // namespace

StudentsPage::StudentsPage(DatabaseManager& database, QWidget* parent)
    : QWidget(parent), database_(database) {
    setObjectName("PageRoot");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(26, 20, 26, 22);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Студенты"),
        QStringLiteral("Список студентов и учебных групп"),
        this);

    auto* addButton = primaryButton(QStringLiteral("Добавить студента"), this);
    connect(addButton, &QPushButton::clicked, this, &StudentsPage::addStudent);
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
        QStringLiteral("Поиск по ФИО или группе…"));
    searchEdit_->setClearButtonEnabled(true);
    searchEdit_->setMinimumWidth(280);
    connect(searchEdit_, &QLineEdit::textChanged, this, [this](const QString&) {
        refresh();
    });
    toolbar->addWidget(searchEdit_);

    groupFilterBox_ = new QComboBox(card);
    groupFilterBox_->setMinimumWidth(150);
    makeComboSearchable(groupFilterBox_);
    connect(groupFilterBox_, &QComboBox::currentIndexChanged, this,
            [this](int) { refresh(); });
    connect(groupFilterBox_->lineEdit(), &QLineEdit::editingFinished, this,
            [this]() { commitComboText(groupFilterBox_); });
    toolbar->addWidget(groupFilterBox_);

    toolbar->addStretch();

    countLabel_ = mutedLabel(QString(), card);
    toolbar->addWidget(countLabel_);

    auto* editButton = ghostButton(QStringLiteral("Редактировать"), card);
    connect(editButton, &QPushButton::clicked, this, &StudentsPage::editStudent);
    toolbar->addWidget(editButton);

    auto* deleteButton = ghostButton(QStringLiteral("Удалить"), card);
    connect(deleteButton, &QPushButton::clicked, this,
            &StudentsPage::removeStudent);
    toolbar->addWidget(deleteButton);

    cardLayout->addLayout(toolbar);

    table_ = new QTableWidget(card);
    table_->setColumnCount(3);
    table_->setHorizontalHeaderLabels(
        {QStringLiteral("№"), QStringLiteral("ФИО"), QStringLiteral("Группа")});
    table_->verticalHeader()->setVisible(false);
    table_->verticalHeader()->setDefaultSectionSize(38);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    table_->setColumnWidth(0, 70);
    table_->setColumnWidth(2, 150);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    enableTableCopy(table_);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);
    table_->setShowGrid(false);
    table_->setContextMenuPolicy(Qt::CustomContextMenu);

    connect(table_, &QTableWidget::doubleClicked, this,
            [this](const QModelIndex&) { editStudent(); });
    connect(table_, &QTableWidget::customContextMenuRequested, this,
            [this](const QPoint& position) {
                if (selectedStudentId() <= 0) {
                    return;
                }
                QMenu menu(this);
                QAction* editAction = menu.addAction(
                    QStringLiteral("Редактировать"));
                QAction* deleteAction = menu.addAction(QStringLiteral("Удалить"));
                QAction* chosen = menu.exec(table_->viewport()->mapToGlobal(position));
                if (chosen == editAction) {
                    editStudent();
                } else if (chosen == deleteAction) {
                    removeStudent();
                }
            });

    cardLayout->addWidget(table_, 1);
    root->addWidget(card, 1);

    refresh();
}

void StudentsPage::refresh() {
    // Rebuild the group filter and keep the choice.
    const QString previousGroup = comboDataText(groupFilterBox_);
    const QStringList groups = collectGroups(database_);

    QStringList existing;
    for (int index = 1; index < groupFilterBox_->count(); ++index) {
        existing.append(groupFilterBox_->itemData(index).toString());
    }

    if (groups != existing) {
        const QSignalBlocker blocker(groupFilterBox_);
        groupFilterBox_->clear();
        groupFilterBox_->addItem(QStringLiteral("Все группы"), QString());
        for (const auto& group : groups) {
            groupFilterBox_->addItem(group, group);
        }
        const int restored = groupFilterBox_->findData(previousGroup);
        groupFilterBox_->setCurrentIndex(restored >= 0 ? restored : 0);
        fitComboViewWidth(groupFilterBox_);
    }

    const int selectedId = selectedStudentId();
    const QString search = searchEdit_->text().trimmed();
    const QString groupFilter = comboDataText(groupFilterBox_);

    table_->setRowCount(0);

    int visible = 0;
    int selectedRow = -1;

    for (const auto& entry : database_.getStudents()) {
        const auto& student = entry.second;

        const QString name = toQString(student->getFullName());
        const QString group = toQString(student->getGroupNumber());

        if (!groupFilter.isEmpty() && group != groupFilter) {
            continue;
        }
        if (!search.isEmpty() &&
            !name.contains(search, Qt::CaseInsensitive) &&
            !group.contains(search, Qt::CaseInsensitive)) {
            continue;
        }

        const int row = table_->rowCount();
        table_->insertRow(row);

        // Row number, the database id is kept as hidden data.
        auto* idItem = new QTableWidgetItem(QString::number(row + 1));
        idItem->setData(Qt::UserRole, student->getId());
        idItem->setTextAlignment(Qt::AlignCenter);

        table_->setItem(row, 0, idItem);
        table_->setItem(row, 1, new QTableWidgetItem(name));
        table_->setItem(row, 2, new QTableWidgetItem(group));

        if (student->getId() == selectedId) {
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
            .arg(database_.studentCount()));
}

int StudentsPage::selectedStudentId() const {
    const int row = table_->currentRow();
    if (row < 0 || table_->item(row, 0) == nullptr) {
        return 0;
    }
    return table_->item(row, 0)->data(Qt::UserRole).toInt();
}

void StudentsPage::addStudent() {
    StudentDialog dialog(QString(), QString(), collectGroups(database_), this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    try {
        database_.addStudent(toStdString(dialog.fullName()),
                             toStdString(dialog.group()));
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

void StudentsPage::editStudent() {
    const int id = selectedStudentId();
    if (id <= 0) {
        QMessageBox::information(this, QStringLiteral("Студент не выбран"),
                                 QStringLiteral("Выберите студента в таблице."));
        return;
    }

    try {
        const auto student = database_.findStudent(id);
        StudentDialog dialog(toQString(student->getFullName()),
                             toQString(student->getGroupNumber()),
                             collectGroups(database_), this);
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }

        database_.updateStudent(id,
                                toStdString(dialog.fullName()),
                                toStdString(dialog.group()));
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

void StudentsPage::removeStudent() {
    const int id = selectedStudentId();
    if (id <= 0) {
        QMessageBox::information(this, QStringLiteral("Студент не выбран"),
                                 QStringLiteral("Выберите студента в таблице."));
        return;
    }

    try {
        const auto student = database_.findStudent(id);
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Удаление студента"),
            QStringLiteral("Удалить студента «%1»?\n"
                           "Все его отметки посещаемости также будут удалены.")
                .arg(toQString(student->getFullName())),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            return;
        }

        database_.removeStudent(id);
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
