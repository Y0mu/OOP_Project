#include "gui/TeachersPage.h"

#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "domain/Teacher.h"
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

// Add/edit teacher dialog.
class TeacherDialog final : public QDialog {
public:
    TeacherDialog(const QString& fullName,
                  const QString& department,
                  const QString& position,
                  QWidget* parent)
        : QDialog(parent) {
        const bool create = fullName.isEmpty();
        setWindowTitle(create ? QStringLiteral("Новый преподаватель")
                              : QStringLiteral("Редактирование преподавателя"));
        setModal(true);
        setMinimumWidth(480);
        setStyleSheet(QStringLiteral("QDialog { background: #F3F5F6; }"));

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(24, 20, 24, 20);
        root->setSpacing(14);

        auto* title = new QLabel(windowTitle(), this);
        title->setObjectName("PageTitle");
        root->addWidget(title);

        nameEdit_ = new QLineEdit(fullName, this);
        nameEdit_->setPlaceholderText(QStringLiteral("Фамилия Имя Отчество"));

        departmentEdit_ = new QLineEdit(department, this);
        departmentEdit_->setPlaceholderText(
            QStringLiteral("Например: Кафедра интеллектуальных систем"));

        positionEdit_ = new QLineEdit(position, this);
        positionEdit_->setPlaceholderText(
            QStringLiteral("Например: Доцент"));

        auto* card = createCard(this);
        auto* form = new QVBoxLayout(card);
        form->setContentsMargins(20, 20, 20, 20);
        form->setSpacing(14);
        form->addWidget(formField(QStringLiteral("ФИО"), nameEdit_, card));
        form->addWidget(formField(QStringLiteral("Кафедра"), departmentEdit_, card));
        form->addWidget(formField(QStringLiteral("Должность"), positionEdit_, card));
        root->addWidget(card);

        auto* buttons = new QHBoxLayout();
        buttons->setSpacing(10);

        auto* saveButton = primaryButton(QStringLiteral("Сохранить"), this);
        connect(saveButton, &QPushButton::clicked, this, [this]() {
            if (nameEdit_->text().trimmed().isEmpty() ||
                departmentEdit_->text().trimmed().isEmpty() ||
                positionEdit_->text().trimmed().isEmpty()) {
                QMessageBox::warning(this, QStringLiteral("Проверьте данные"),
                                     QStringLiteral("Заполните все поля."));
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
    QString department() const { return departmentEdit_->text().trimmed(); }
    QString position() const { return positionEdit_->text().trimmed(); }

private:
    QLineEdit* nameEdit_ = nullptr;
    QLineEdit* departmentEdit_ = nullptr;
    QLineEdit* positionEdit_ = nullptr;
};

} // namespace

TeachersPage::TeachersPage(DatabaseManager& database, QWidget* parent)
    : QWidget(parent), database_(database) {
    setObjectName("PageRoot");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(26, 20, 26, 22);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Преподаватели"),
        QStringLiteral("Список преподавателей кафедры"),
        this);

    auto* addButton = primaryButton(QStringLiteral("Добавить преподавателя"), this);
    connect(addButton, &QPushButton::clicked, this, &TeachersPage::addTeacher);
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
        QStringLiteral("Поиск по ФИО, кафедре или должности…"));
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
    connect(editButton, &QPushButton::clicked, this, &TeachersPage::editTeacher);
    toolbar->addWidget(editButton);

    auto* deleteButton = ghostButton(QStringLiteral("Удалить"), card);
    connect(deleteButton, &QPushButton::clicked, this,
            &TeachersPage::removeTeacher);
    toolbar->addWidget(deleteButton);

    cardLayout->addLayout(toolbar);

    table_ = new QTableWidget(card);
    table_->setColumnCount(4);
    table_->setHorizontalHeaderLabels({QStringLiteral("№"),
                                       QStringLiteral("ФИО"),
                                       QStringLiteral("Кафедра"),
                                       QStringLiteral("Должность")});
    table_->verticalHeader()->setVisible(false);
    table_->verticalHeader()->setDefaultSectionSize(38);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    table_->setColumnWidth(0, 70);
    table_->setColumnWidth(3, 190);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    enableTableCopy(table_);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);
    table_->setShowGrid(false);
    table_->setContextMenuPolicy(Qt::CustomContextMenu);

    connect(table_, &QTableWidget::doubleClicked, this,
            [this](const QModelIndex&) { editTeacher(); });
    connect(table_, &QTableWidget::customContextMenuRequested, this,
            [this](const QPoint& position) {
                if (selectedTeacherId() <= 0) {
                    return;
                }
                QMenu menu(this);
                QAction* editAction = menu.addAction(
                    QStringLiteral("Редактировать"));
                QAction* deleteAction = menu.addAction(QStringLiteral("Удалить"));
                QAction* chosen = menu.exec(table_->viewport()->mapToGlobal(position));
                if (chosen == editAction) {
                    editTeacher();
                } else if (chosen == deleteAction) {
                    removeTeacher();
                }
            });

    cardLayout->addWidget(table_, 1);
    root->addWidget(card, 1);

    refresh();
}

void TeachersPage::refresh() {
    const int selectedId = selectedTeacherId();
    const QString search = searchEdit_->text().trimmed();

    table_->setRowCount(0);
    int visible = 0;
    int selectedRow = -1;

    for (const auto& entry : database_.getTeachers()) {
        const auto& teacher = entry.second;

        const QString name = toQString(teacher->getFullName());
        const QString department = toQString(teacher->getDepartment());
        const QString position = toQString(teacher->getPosition());

        if (!search.isEmpty() &&
            !name.contains(search, Qt::CaseInsensitive) &&
            !department.contains(search, Qt::CaseInsensitive) &&
            !position.contains(search, Qt::CaseInsensitive)) {
            continue;
        }

        const int row = table_->rowCount();
        table_->insertRow(row);

        // Row number, the database id is kept as hidden data.
        auto* idItem = new QTableWidgetItem(QString::number(row + 1));
        idItem->setData(Qt::UserRole, teacher->getId());
        idItem->setTextAlignment(Qt::AlignCenter);

        table_->setItem(row, 0, idItem);
        table_->setItem(row, 1, new QTableWidgetItem(name));
        table_->setItem(row, 2, new QTableWidgetItem(department));
        table_->setItem(row, 3, new QTableWidgetItem(position));

        if (teacher->getId() == selectedId) {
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
            .arg(database_.teacherCount()));
}

int TeachersPage::selectedTeacherId() const {
    const int row = table_->currentRow();
    if (row < 0 || table_->item(row, 0) == nullptr) {
        return 0;
    }
    return table_->item(row, 0)->data(Qt::UserRole).toInt();
}

void TeachersPage::addTeacher() {
    TeacherDialog dialog(QString(), QString(), QString(), this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    try {
        database_.addTeacher(toStdString(dialog.fullName()),
                             toStdString(dialog.department()),
                             toStdString(dialog.position()));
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

void TeachersPage::editTeacher() {
    const int id = selectedTeacherId();
    if (id <= 0) {
        QMessageBox::information(this, QStringLiteral("Преподаватель не выбран"),
                                 QStringLiteral("Выберите преподавателя в таблице."));
        return;
    }

    try {
        const auto teacher = database_.findTeacher(id);
        TeacherDialog dialog(toQString(teacher->getFullName()),
                             toQString(teacher->getDepartment()),
                             toQString(teacher->getPosition()),
                             this);
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }

        database_.updateTeacher(id,
                                toStdString(dialog.fullName()),
                                toStdString(dialog.department()),
                                toStdString(dialog.position()));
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

void TeachersPage::removeTeacher() {
    const int id = selectedTeacherId();
    if (id <= 0) {
        QMessageBox::information(this, QStringLiteral("Преподаватель не выбран"),
                                 QStringLiteral("Выберите преподавателя в таблице."));
        return;
    }

    try {
        const auto teacher = database_.findTeacher(id);
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Удаление преподавателя"),
            QStringLiteral("Удалить преподавателя «%1»?")
                .arg(toQString(teacher->getFullName())),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            return;
        }

        database_.removeTeacher(id);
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
