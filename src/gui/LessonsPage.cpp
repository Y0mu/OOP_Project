#include "gui/LessonsPage.h"

#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "domain/Lesson.h"
#include "domain/Subject.h"
#include "domain/Teacher.h"
#include "gui/GuiHelpers.h"
#include "gui/Widgets.h"

#include <QComboBox>
#include <QDateEdit>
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

// Add/edit lesson dialog.
class LessonDialog final : public QDialog {
public:
    LessonDialog(DatabaseManager& database,
                 const Lesson* lesson,
                 QWidget* parent)
        : QDialog(parent), database_(database) {
        const bool create = lesson == nullptr;
        setWindowTitle(create ? QStringLiteral("Новое занятие")
                              : QStringLiteral("Редактирование занятия"));
        setModal(true);
        setMinimumWidth(520);
        setStyleSheet(QStringLiteral("QDialog { background: #F3F5F6; }"));

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(24, 20, 24, 20);
        root->setSpacing(14);

        auto* title = new QLabel(windowTitle(), this);
        title->setObjectName("PageTitle");
        root->addWidget(title);

        dateEdit_ = new QDateEdit(
            lesson ? parseDate(lesson->getDate()) : QDate::currentDate(), this);
        dateEdit_->setCalendarPopup(true);
        dateEdit_->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));

        subjectBox_ = new QComboBox(this);
        for (const auto& entry : database_.getSubjects()) {
            subjectBox_->addItem(toQString(entry.second->getName()));
        }
        if (lesson) {
            const QString current = toQString(lesson->getDiscipline());
            if (subjectBox_->findText(current) < 0) {
                subjectBox_->addItem(current);
            }
            subjectBox_->setCurrentText(current);
        }

        topicEdit_ = new QLineEdit(
            lesson ? toQString(lesson->getTopic()) : QString(), this);
        topicEdit_->setPlaceholderText(QStringLiteral("Необязательно"));

        typeBox_ = new QComboBox(this);
        typeBox_->addItem(QStringLiteral("Лекция"),
                          static_cast<int>(LessonType::Lecture));
        typeBox_->addItem(QStringLiteral("Семинар"),
                          static_cast<int>(LessonType::Seminar));
        typeBox_->addItem(QStringLiteral("Лабораторная"),
                          static_cast<int>(LessonType::Laboratory));
        if (lesson) {
            typeBox_->setCurrentIndex(
                typeBox_->findData(static_cast<int>(lesson->getType())));
        }

        groupBox_ = new QComboBox(this);
        for (const auto& group : collectGroups(database_)) {
            groupBox_->addItem(group);
        }
        makeComboSearchable(groupBox_);
        if (lesson) {
            groupBox_->setCurrentText(toQString(lesson->getGroupNumber()));
        } else {
            clearComboSelection(groupBox_);
        }

        teacherBox_ = new QComboBox(this);
        for (const auto& entry : database_.getTeachers()) {
            teacherBox_->addItem(toQString(entry.second->getFullName()),
                                 entry.second->getId());
        }
        if (lesson) {
            teacherBox_->setCurrentIndex(
                teacherBox_->findData(lesson->getTeacherId()));
        }

        makeComboSearchable(subjectBox_);
        makeComboSearchable(teacherBox_);
        if (!lesson) {
            clearComboSelection(subjectBox_);
            clearComboSelection(teacherBox_);
        }

        auto* card = createCard(this);
        auto* form = new QVBoxLayout(card);
        form->setContentsMargins(20, 20, 20, 20);
        form->setSpacing(14);

        auto* row1 = new QHBoxLayout();
        row1->setSpacing(14);
        row1->addWidget(formField(QStringLiteral("Дата"), dateEdit_, card), 1);
        row1->addWidget(formField(QStringLiteral("Тип занятия"), typeBox_, card), 1);
        form->addLayout(row1);

        form->addWidget(formField(QStringLiteral("Предмет"),
                                  subjectBox_, card));
        form->addWidget(formField(QStringLiteral("Тема занятия"), topicEdit_, card));

        auto* row2 = new QHBoxLayout();
        row2->setSpacing(14);
        row2->addWidget(formField(QStringLiteral("Группа"), groupBox_, card), 1);
        row2->addWidget(formField(QStringLiteral("Преподаватель"),
                                  teacherBox_, card), 2);
        form->addLayout(row2);

        root->addWidget(card);

        auto* buttons = new QHBoxLayout();
        buttons->setSpacing(10);

        auto* saveButton = primaryButton(QStringLiteral("Сохранить"), this);
        connect(saveButton, &QPushButton::clicked, this, [this]() {
            if (comboText(subjectBox_).isEmpty() ||
                groupBox_->currentText().trimmed().isEmpty() ||
                comboId(teacherBox_) <= 0) {
                QMessageBox::warning(this, QStringLiteral("Проверьте данные"),
                                     QStringLiteral("Выберите предмет, группу "
                                                    "и преподавателя из списка."));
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

    QString date() const {
        return dateEdit_->date().toString(QStringLiteral("yyyy-MM-dd"));
    }
    QString discipline() const { return comboText(subjectBox_); }
    QString topic() const { return topicEdit_->text().trimmed(); }
    LessonType type() const {
        return static_cast<LessonType>(typeBox_->currentData().toInt());
    }
    QString group() const { return groupBox_->currentText().trimmed(); }
    int teacherId() const { return comboId(teacherBox_); }

private:
    DatabaseManager& database_;
    QDateEdit* dateEdit_ = nullptr;
    QComboBox* subjectBox_ = nullptr;
    QLineEdit* topicEdit_ = nullptr;
    QComboBox* typeBox_ = nullptr;
    QComboBox* groupBox_ = nullptr;
    QComboBox* teacherBox_ = nullptr;
};

} // namespace

LessonsPage::LessonsPage(DatabaseManager& database, QWidget* parent)
    : QWidget(parent), database_(database) {
    setObjectName("PageRoot");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(26, 20, 26, 22);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Занятия"),
        QStringLiteral("Расписание, предметы и темы занятий"),
        this);

    auto* addButton = primaryButton(QStringLiteral("Добавить занятие"), this);
    connect(addButton, &QPushButton::clicked, this, &LessonsPage::addLesson);
    header->actions()->addWidget(addButton);

    root->addWidget(header);

    auto* card = createCard(this);
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 16);
    cardLayout->setSpacing(12);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(10);

    groupFilterBox_ = new QComboBox(card);
    groupFilterBox_->setMinimumWidth(150);
    makeComboSearchable(groupFilterBox_);
    connect(groupFilterBox_, &QComboBox::currentIndexChanged, this,
            [this](int) { refresh(); });
    connect(groupFilterBox_->lineEdit(), &QLineEdit::editingFinished, this,
            [this]() { commitComboText(groupFilterBox_); });
    toolbar->addWidget(groupFilterBox_);

    searchEdit_ = new QLineEdit(card);
    searchEdit_->setPlaceholderText(
        QStringLiteral("Поиск по предмету или теме…"));
    searchEdit_->setClearButtonEnabled(true);
    searchEdit_->setMinimumWidth(280);
    connect(searchEdit_, &QLineEdit::textChanged, this, [this](const QString&) {
        refresh();
    });
    toolbar->addWidget(searchEdit_);
    toolbar->addStretch();

    countLabel_ = mutedLabel(QString(), card);
    toolbar->addWidget(countLabel_);

    auto* editButton = ghostButton(QStringLiteral("Редактировать"), card);
    connect(editButton, &QPushButton::clicked, this, &LessonsPage::editLesson);
    toolbar->addWidget(editButton);

    auto* deleteButton = ghostButton(QStringLiteral("Удалить"), card);
    connect(deleteButton, &QPushButton::clicked, this, &LessonsPage::removeLesson);
    toolbar->addWidget(deleteButton);

    cardLayout->addLayout(toolbar);

    table_ = new QTableWidget(card);
    table_->setColumnCount(7);
    table_->setHorizontalHeaderLabels({QStringLiteral("№"),
                                       QStringLiteral("Дата"),
                                       QStringLiteral("Предмет"),
                                       QStringLiteral("Тема"),
                                       QStringLiteral("Тип"),
                                       QStringLiteral("Группа"),
                                       QStringLiteral("Преподаватель")});
    table_->verticalHeader()->setVisible(false);
    table_->verticalHeader()->setDefaultSectionSize(38);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    table_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
    table_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Stretch);
    table_->setColumnWidth(0, 60);
    table_->setColumnWidth(1, 110);
    table_->setColumnWidth(4, 130);
    table_->setColumnWidth(5, 90);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    enableTableCopy(table_);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);
    table_->setShowGrid(false);
    table_->setContextMenuPolicy(Qt::CustomContextMenu);

    connect(table_, &QTableWidget::doubleClicked, this,
            [this](const QModelIndex&) { editLesson(); });
    connect(table_, &QTableWidget::customContextMenuRequested, this,
            [this](const QPoint& position) {
                if (selectedLessonId() <= 0) {
                    return;
                }
                QMenu menu(this);
                QAction* editAction = menu.addAction(
                    QStringLiteral("Редактировать"));
                QAction* deleteAction = menu.addAction(QStringLiteral("Удалить"));
                QAction* chosen = menu.exec(table_->viewport()->mapToGlobal(position));
                if (chosen == editAction) {
                    editLesson();
                } else if (chosen == deleteAction) {
                    removeLesson();
                }
            });

    cardLayout->addWidget(table_, 1);
    root->addWidget(card, 1);

    refresh();
}

void LessonsPage::refresh() {
    // Group filter.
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

    const int selectedId = selectedLessonId();
    const QString groupFilter = comboDataText(groupFilterBox_);
    const QString search = searchEdit_->text().trimmed();

    table_->setRowCount(0);
    int visible = 0;
    int selectedRow = -1;

    for (const auto& entry : database_.getLessons()) {
        const auto& lesson = entry.second;

        const QString group = toQString(lesson->getGroupNumber());
        const QString discipline = toQString(lesson->getDiscipline());
        const QString topic = toQString(lesson->getTopic());

        if (!groupFilter.isEmpty() && group != groupFilter) {
            continue;
        }
        if (!search.isEmpty() &&
            !discipline.contains(search, Qt::CaseInsensitive) &&
            !topic.contains(search, Qt::CaseInsensitive)) {
            continue;
        }

        QString teacherName;
        try {
            teacherName =
                toQString(database_.findTeacher(lesson->getTeacherId())->getFullName());
        } catch (const AppException&) {
            teacherName = QStringLiteral("—");
        }

        const int row = table_->rowCount();
        table_->insertRow(row);

        // Row number, the database id is kept as hidden data.
        auto* idItem = new QTableWidgetItem(QString::number(row + 1));
        idItem->setData(Qt::UserRole, lesson->getId());
        idItem->setTextAlignment(Qt::AlignCenter);

        table_->setItem(row, 0, idItem);
        table_->setItem(row, 1, new QTableWidgetItem(displayDate(lesson->getDate())));
        table_->setItem(row, 2, new QTableWidgetItem(discipline));
        table_->setItem(row, 3,
                        new QTableWidgetItem(topic.isEmpty()
                                                 ? QStringLiteral("—")
                                                 : topic));
        table_->setItem(row, 4,
                        new QTableWidgetItem(lessonTypeText(lesson->getType())));
        table_->setItem(row, 5, new QTableWidgetItem(group));
        table_->setItem(row, 6, new QTableWidgetItem(teacherName));

        if (lesson->getId() == selectedId) {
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
            .arg(database_.lessonCount()));
}

int LessonsPage::selectedLessonId() const {
    const int row = table_->currentRow();
    if (row < 0 || table_->item(row, 0) == nullptr) {
        return 0;
    }
    return table_->item(row, 0)->data(Qt::UserRole).toInt();
}

void LessonsPage::addLesson() {
    if (database_.getTeachers().empty()) {
        QMessageBox::information(
            this, QStringLiteral("Нет преподавателей"),
            QStringLiteral("Сначала добавьте хотя бы одного преподавателя."));
        return;
    }
    if (database_.getSubjects().empty()) {
        QMessageBox::information(
            this, QStringLiteral("Нет предметов"),
            QStringLiteral("Сначала добавьте предмет в разделе «Предметы»."));
        return;
    }

    LessonDialog dialog(database_, nullptr, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    try {
        database_.addLesson(toStdString(dialog.date()),
                            toStdString(dialog.discipline()),
                            toStdString(dialog.topic()),
                            dialog.type(),
                            toStdString(dialog.group()),
                            dialog.teacherId());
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

void LessonsPage::editLesson() {
    const int id = selectedLessonId();
    if (id <= 0) {
        QMessageBox::information(this, QStringLiteral("Занятие не выбрано"),
                                 QStringLiteral("Выберите занятие в таблице."));
        return;
    }

    try {
        const auto lesson = database_.findLesson(id);
        LessonDialog dialog(database_, lesson.get(), this);
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }

        database_.updateLesson(id,
                               toStdString(dialog.date()),
                               toStdString(dialog.discipline()),
                               toStdString(dialog.topic()),
                               dialog.type(),
                               toStdString(dialog.group()),
                               dialog.teacherId());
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

void LessonsPage::removeLesson() {
    const int id = selectedLessonId();
    if (id <= 0) {
        QMessageBox::information(this, QStringLiteral("Занятие не выбрано"),
                                 QStringLiteral("Выберите занятие в таблице."));
        return;
    }

    try {
        const auto lesson = database_.findLesson(id);
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Удаление занятия"),
            QStringLiteral("Удалить занятие «%1» (%2)?\n"
                           "Все отметки по этому занятию также будут удалены.")
                .arg(toQString(lesson->getTopic()),
                     displayDate(lesson->getDate())),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            return;
        }

        database_.removeLesson(id);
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
