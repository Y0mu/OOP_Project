#include "gui/AttendanceDialogs.h"

#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "domain/Lesson.h"
#include "domain/Subject.h"
#include "domain/Teacher.h"
#include "gui/GuiHelpers.h"
#include "gui/Widgets.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace attendance::gui {
namespace {

QComboBox* createTypeBox(QWidget* parent) {
    auto* box = new QComboBox(parent);
    box->addItem(QStringLiteral("Лекция"), static_cast<int>(LessonType::Lecture));
    box->addItem(QStringLiteral("Семинар"), static_cast<int>(LessonType::Seminar));
    box->addItem(QStringLiteral("Лабораторная"),
                 static_cast<int>(LessonType::Laboratory));
    return box;
}

} // namespace

// Create attendance

CreateAttendanceDialog::CreateAttendanceDialog(DatabaseManager& database,
                                               QWidget* parent)
    : QDialog(parent), database_(database) {
    setWindowTitle(QStringLiteral("Создание посещаемости занятий"));
    setModal(true);
    setMinimumWidth(720);
    setStyleSheet(QStringLiteral("QDialog { background: #F3F5F6; }"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(16);

    auto* headerRow = new QHBoxLayout();
    headerRow->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("Создание посещаемости занятий"), this);
    title->setObjectName("PageTitle");
    headerRow->addWidget(title);
    headerRow->addStretch();

    auto* importButton =
        ghostButton(QStringLiteral("Импорт с расписания занятий"), this);
    connect(importButton, &QPushButton::clicked, this,
            &CreateAttendanceDialog::importFromSchedule);
    headerRow->addWidget(importButton);
    root->addLayout(headerRow);

    root->addWidget(mutedLabel(
        QStringLiteral("Выберите предмет, группу и тип занятия — "
                       "занятие появится в журнале посещаемости."),
        this));

    auto* card = createCard(this);
    auto* form = new QGridLayout(card);
    form->setContentsMargins(20, 20, 20, 20);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(14);

    subjectBox_ = new QComboBox(card);
    subjectBox_->setMinimumWidth(220);

    groupBox_ = new QComboBox(card);
    groupBox_->setMinimumWidth(180);

    typeBox_ = createTypeBox(card);

    teacherBox_ = new QComboBox(card);
    teacherBox_->setMinimumWidth(220);

    dateEdit_ = new QDateEdit(QDate::currentDate(), card);
    dateEdit_->setCalendarPopup(true);
    dateEdit_->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));

    topicEdit_ = new QLineEdit(card);
    topicEdit_->setPlaceholderText(QStringLiteral("Необязательно"));

    form->addWidget(formField(QStringLiteral("Предмет"), subjectBox_, card),
                    0, 0);
    form->addWidget(formField(QStringLiteral("Выберите группу"), groupBox_, card), 0, 1);
    form->addWidget(formField(QStringLiteral("Тип занятия"), typeBox_, card),
                    0, 2);
    form->addWidget(formField(QStringLiteral("Преподаватель"), teacherBox_, card), 1, 0);
    form->addWidget(formField(QStringLiteral("Дата занятия"), dateEdit_, card), 1, 1);
    form->addWidget(formField(QStringLiteral("Тема занятия"), topicEdit_, card), 1, 2);

    form->setColumnStretch(0, 3);
    form->setColumnStretch(1, 2);
    form->setColumnStretch(2, 3);

    root->addWidget(card);
    root->addStretch();

    auto* buttonsRow = new QHBoxLayout();
    buttonsRow->setSpacing(10);

    auto* submitButton = primaryButton(QStringLiteral("Отправить"), this);
    submitButton->setMinimumWidth(140);
    connect(submitButton, &QPushButton::clicked, this,
            &CreateAttendanceDialog::submit);
    buttonsRow->addWidget(submitButton);

    auto* cancelButton = ghostButton(QStringLiteral("Отмена"), this);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    buttonsRow->addWidget(cancelButton);

    buttonsRow->addStretch();
    root->addLayout(buttonsRow);

    fillReferenceData();
}

void CreateAttendanceDialog::fillReferenceData() {
    const QStringList groups = collectGroups(database_);
    for (const auto& group : groups) {
        groupBox_->addItem(group, group);
    }

    for (const auto& entry : database_.getSubjects()) {
        subjectBox_->addItem(toQString(entry.second->getName()));
    }

    for (const auto& entry : database_.getTeachers()) {
        const auto& teacher = entry.second;
        teacherBox_->addItem(toQString(teacher->getFullName()),
                             teacher->getId());
    }

    makeComboSearchable(subjectBox_);
    makeComboSearchable(groupBox_);
    makeComboSearchable(teacherBox_);
    clearComboSelection(subjectBox_);
    clearComboSelection(groupBox_);
    clearComboSelection(teacherBox_);

    const bool ready = !groups.isEmpty() && teacherBox_->count() > 0 &&
                       subjectBox_->count() > 0;
    if (!ready) {
        QMessageBox::information(
            this, QStringLiteral("Недостаточно данных"),
            QStringLiteral("Для создания занятия нужны студент, преподаватель "
                           "и хотя бы один предмет (раздел «Предметы»)."));
    }
}

LessonType CreateAttendanceDialog::selectedType() const {
    return static_cast<LessonType>(typeBox_->currentData().toInt());
}

void CreateAttendanceDialog::submit() {
    const QString discipline = comboText(subjectBox_);
    const QString group = comboText(groupBox_);
    const QString topic = topicEdit_->text().trimmed();
    const QString date = dateEdit_->date().toString(QStringLiteral("yyyy-MM-dd"));
    const int teacherId = comboId(teacherBox_);

    if (group.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Проверьте данные"),
                             QStringLiteral("Выберите учебную группу."));
        return;
    }
    if (teacherId <= 0) {
        QMessageBox::warning(this, QStringLiteral("Проверьте данные"),
                             QStringLiteral("Выберите преподавателя из списка."));
        return;
    }
    if (discipline.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Проверьте данные"),
                             QStringLiteral("Выберите предмет из списка."));
        return;
    }

    try {
        // Check for the same lesson (group, date,
        // discipline and type are the same).
        for (const auto& entry : database_.getLessons()) {
            const auto& lesson = entry.second;
            if (lesson->getGroupNumber() == toStdString(group) &&
                lesson->getDate() == toStdString(date) &&
                lesson->getDiscipline() == toStdString(discipline) &&
                lesson->getType() == selectedType()) {
                QMessageBox::warning(
                    this, QStringLiteral("Занятие уже существует"),
                    QStringLiteral("Такое занятие уже есть в журнале (ID=%1).")
                        .arg(lesson->getId()));
                return;
            }
        }

        const auto lesson = database_.addLesson(
            toStdString(date),
            toStdString(discipline),
            toStdString(topic),
            selectedType(),
            toStdString(group),
            teacherId);

        createdLessonId_ = lesson->getId();
        accept();
    } catch (const AppException& error) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             toQString(error.what()));
    }
}

void CreateAttendanceDialog::importFromSchedule() {
    ScheduleImportDialog dialog(database_, this);
    if (dialog.exec() == QDialog::Accepted && dialog.createdCount() > 0) {
        createdLessonId_ = 0;  // the page will reload the grid
        accept();
    }
}

// Schedule import

ScheduleImportDialog::ScheduleImportDialog(DatabaseManager& database,
                                           QWidget* parent)
    : QDialog(parent), database_(database) {
    setWindowTitle(QStringLiteral("Импорт с расписания занятий"));
    setModal(true);
    setMinimumWidth(680);
    setStyleSheet(QStringLiteral("QDialog { background: #F3F5F6; }"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("Импорт с расписания занятий"), this);
    title->setObjectName("PageTitle");
    root->addWidget(title);

    root->addWidget(mutedLabel(
        QStringLiteral("Создайте серию занятий: укажите день недели, дату "
                       "начала и количество недель."),
        this));

    auto* card = createCard(this);
    auto* form = new QGridLayout(card);
    form->setContentsMargins(20, 20, 20, 20);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(14);

    subjectBox_ = new QComboBox(card);
    groupBox_ = new QComboBox(card);
    groupBox_->setMinimumWidth(180);
    typeBox_ = createTypeBox(card);

    teacherBox_ = new QComboBox(card);

    topicEdit_ = new QLineEdit(card);
    topicEdit_->setPlaceholderText(QStringLiteral("Необязательно"));

    weekdayBox_ = new QComboBox(card);
    const QStringList weekdays = {QStringLiteral("Понедельник"),
                                  QStringLiteral("Вторник"),
                                  QStringLiteral("Среда"),
                                  QStringLiteral("Четверг"),
                                  QStringLiteral("Пятница"),
                                  QStringLiteral("Суббота"),
                                  QStringLiteral("Воскресенье")};
    for (const auto& weekday : weekdays) {
        weekdayBox_->addItem(weekday);
    }

    startDateEdit_ = new QDateEdit(QDate::currentDate(), card);
    startDateEdit_->setCalendarPopup(true);
    startDateEdit_->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));

    weeksSpin_ = new QSpinBox(card);
    weeksSpin_->setRange(1, 20);
    weeksSpin_->setValue(8);
    weeksSpin_->setSuffix(QStringLiteral(" нед."));

    form->addWidget(formField(QStringLiteral("Предмет"), subjectBox_, card),
                    0, 0);
    form->addWidget(formField(QStringLiteral("Выберите группу"), groupBox_, card), 0, 1);
    form->addWidget(formField(QStringLiteral("Тип занятия"), typeBox_, card), 0, 2);
    form->addWidget(formField(QStringLiteral("Преподаватель"), teacherBox_, card), 1, 0);
    form->addWidget(formField(QStringLiteral("День недели"), weekdayBox_, card), 1, 1);
    form->addWidget(formField(QStringLiteral("Дата начала"), startDateEdit_, card), 1, 2);
    form->addWidget(formField(QStringLiteral("Тема занятия"), topicEdit_, card), 2, 0);
    form->addWidget(formField(QStringLiteral("Количество недель"), weeksSpin_, card), 2, 1);

    form->setColumnStretch(0, 3);
    form->setColumnStretch(1, 2);
    form->setColumnStretch(2, 2);

    root->addWidget(card);
    root->addStretch();

    auto* buttonsRow = new QHBoxLayout();
    buttonsRow->setSpacing(10);

    auto* createButton = primaryButton(QStringLiteral("Создать серию"), this);
    connect(createButton, &QPushButton::clicked, this,
            &ScheduleImportDialog::createSeries);
    buttonsRow->addWidget(createButton);

    auto* cancelButton = ghostButton(QStringLiteral("Отмена"), this);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    buttonsRow->addWidget(cancelButton);
    buttonsRow->addStretch();

    root->addLayout(buttonsRow);

    fillReferenceData();
}

void ScheduleImportDialog::fillReferenceData() {
    for (const auto& group : collectGroups(database_)) {
        groupBox_->addItem(group, group);
    }
    for (const auto& entry : database_.getSubjects()) {
        subjectBox_->addItem(toQString(entry.second->getName()));
    }

    for (const auto& entry : database_.getTeachers()) {
        teacherBox_->addItem(toQString(entry.second->getFullName()),
                             entry.second->getId());
    }

    makeComboSearchable(subjectBox_);
    makeComboSearchable(groupBox_);
    makeComboSearchable(teacherBox_);
    clearComboSelection(subjectBox_);
    clearComboSelection(groupBox_);
    clearComboSelection(teacherBox_);
}

void ScheduleImportDialog::createSeries() {
    const QString discipline = comboText(subjectBox_);
    const QString group = comboText(groupBox_);
    const QString topicPrefix = topicEdit_->text().trimmed();
    const int teacherId = comboId(teacherBox_);

    if (discipline.isEmpty() || group.isEmpty() || teacherId <= 0) {
        QMessageBox::warning(
            this, QStringLiteral("Проверьте данные"),
            QStringLiteral("Выберите предмет, группу и преподавателя из списка."));
        return;
    }

    // Qt: Monday = 1 ... Sunday = 7, combo index 0..6.
    const int targetDay = weekdayBox_->currentIndex() + 1;

    QDate first = startDateEdit_->date();
    while (first.dayOfWeek() != targetDay) {
        first = first.addDays(1);
    }

    const int weeks = weeksSpin_->value();
    const auto type = static_cast<LessonType>(typeBox_->currentData().toInt());

    int created = 0;
    int skipped = 0;

    for (int index = 0; index < weeks; ++index) {
        const QDate date = first.addDays(7 * index);
        const std::string isoDate = date.toString(QStringLiteral("yyyy-MM-dd")).toStdString();

        bool duplicate = false;
        for (const auto& entry : database_.getLessons()) {
            const auto& lesson = entry.second;
            if (lesson->getGroupNumber() == toStdString(group) &&
                lesson->getDiscipline() == toStdString(discipline) &&
                lesson->getType() == type && lesson->getDate() == isoDate) {
                duplicate = true;
                break;
            }
        }
        if (duplicate) {
            ++skipped;
            continue;
        }

        const QString topic = topicPrefix.isEmpty()
                                  ? QString()
                                  : QStringLiteral("%1 №%2").arg(topicPrefix).arg(index + 1);

        try {
            database_.addLesson(isoDate,
                                toStdString(discipline),
                                toStdString(topic),
                                type,
                                toStdString(group),
                                teacherId);
            ++created;
        } catch (const AppException& error) {
            QMessageBox::warning(this, QStringLiteral("Ошибка"),
                                 toQString(error.what()));
            return;
        }
    }

    createdCount_ = created;

    QString message = QStringLiteral("Создано занятий: %1.").arg(created);
    if (skipped > 0) {
        message += QStringLiteral("\nПропущено (уже существуют): %1.").arg(skipped);
    }
    QMessageBox::information(this, QStringLiteral("Импорт завершён"), message);
    accept();
}

} // namespace attendance::gui
