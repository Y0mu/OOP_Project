#include "gui/AttendancePage.h"

#include "core/DateUtils.h"
#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "domain/Lesson.h"
#include "domain/Student.h"
#include "gui/AttendanceDialogs.h"
#include "gui/AttendanceGridWidget.h"
#include "gui/GuiHelpers.h"
#include "gui/SaveScheduler.h"
#include "gui/Theme.h"
#include "gui/Widgets.h"
#include "report/ReportUtils.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>

namespace attendance::gui {

AttendancePage::AttendancePage(DatabaseManager& database, QWidget* parent)
    : QWidget(parent), database_(database) {
    setObjectName("PageRoot");

    saver_ = new SaveScheduler(database_, this);
    connect(saver_, &SaveScheduler::saveFailed, this,
            [this](const QString& message) {
                QMessageBox::warning(this, QStringLiteral("Ошибка сохранения"),
                                     message);
            });

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(26, 20, 26, 22);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Кабинет пользователя  ›  Посещаемость занятий"),
        QStringLiteral("Посещаемость занятий"),
        QStringLiteral("Журнал отметок по группам и предметам"),
        this);

    archiveButton_ = ghostButton(QStringLiteral("Архив"), this);
    archiveButton_->setCheckable(true);
    archiveButton_->setToolTip(
        QStringLiteral("Показать только прошедшие занятия"));
    connect(archiveButton_, &QPushButton::toggled, this, [this](bool) {
        refresh();
    });
    header->actions()->addWidget(archiveButton_);

    auto* createButton =
        primaryButton(QStringLiteral("Создать посещаемость"), this);
    connect(createButton, &QPushButton::clicked, this,
            &AttendancePage::createAttendance);
    header->actions()->addWidget(createButton);

    root->addWidget(header);

    auto* card = createCard(this);
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 16);
    cardLayout->setSpacing(12);

    auto* filters = new QHBoxLayout();
    filters->setSpacing(10);

    filters->addWidget(mutedLabel(QStringLiteral("Группа"), card));
    groupBox_ = new QComboBox(card);
    groupBox_->setMinimumWidth(140);
    makeComboSearchable(groupBox_);
    connect(groupBox_, &QComboBox::currentIndexChanged, this, [this](int) {
        rebuildDisciplineBox();
        refresh();
    });
    connect(groupBox_->lineEdit(), &QLineEdit::editingFinished, this, [this]() {
        commitComboText(groupBox_);
    });
    filters->addWidget(groupBox_);

    filters->addSpacing(10);
    filters->addWidget(mutedLabel(QStringLiteral("Предмет"), card));
    disciplineBox_ = new QComboBox(card);
    disciplineBox_->setMinimumWidth(260);
    makeComboSearchable(disciplineBox_);
    connect(disciplineBox_, &QComboBox::currentIndexChanged, this, [this](int) {
        refresh();
    });
    connect(disciplineBox_->lineEdit(), &QLineEdit::editingFinished, this,
            [this]() { commitComboText(disciplineBox_); });
    filters->addWidget(disciplineBox_);

    filters->addStretch();

    summaryLabel_ = mutedLabel(QString(), card);
    filters->addWidget(summaryLabel_);

    cardLayout->addLayout(filters);

    auto* legendRow = new QHBoxLayout();
    legendRow->setSpacing(18);
    legendRow->addWidget(
        legendItem(QColor(theme::present()), QStringLiteral("Присутствовал"), card));
    legendRow->addWidget(legendItem(QColor(theme::absentUnexcused()),
                                    QStringLiteral("Отсутствовал (неуваж.)"), card));
    legendRow->addWidget(legendItem(QColor(theme::absentExcused()),
                                    QStringLiteral("Отсутствовал (уваж.)"), card));
    legendRow->addWidget(legendItem(QColor(theme::notMarked()),
                                    QStringLiteral("Не отмечен"), card));
    legendRow->addStretch();

    archiveLabel_ = mutedLabel(QString(), card);
    legendRow->addWidget(archiveLabel_);

    markAllButton_ = ghostButton(
        QStringLiteral("Отметить всех присутствующими"), card);
    connect(markAllButton_, &QPushButton::clicked, this,
            &AttendancePage::markAllPresent);
    legendRow->addWidget(markAllButton_);

    cardLayout->addLayout(legendRow);

    grid_ = new AttendanceGridWidget(card);
    connect(grid_, &AttendanceGridWidget::statusChangeRequested, this,
            &AttendancePage::handleStatusChange);

    scrollArea_ = new QScrollArea(card);
    scrollArea_->setWidget(grid_);
    scrollArea_->setWidgetResizable(false);
    scrollArea_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    scrollArea_->setFrameShape(QFrame::NoFrame);
    cardLayout->addWidget(scrollArea_, 1);

    root->addWidget(card, 1);

    rebuildGroupBox();
    rebuildDisciplineBox();
    refresh();
}

QString AttendancePage::currentGroup() const {
    return comboDataText(groupBox_);
}

QString AttendancePage::currentDiscipline() const {
    return comboDataText(disciplineBox_);
}

void AttendancePage::rebuildGroupBox() {
    const QStringList groups = collectGroups(database_);
    QStringList existing;
    for (int index = 0; index < groupBox_->count(); ++index) {
        existing.append(groupBox_->itemData(index).toString());
    }

    if (groups == existing) {
        return;
    }

    const QString previous = currentGroup();
    const QSignalBlocker blocker(groupBox_);
    groupBox_->clear();
    for (const auto& group : groups) {
        groupBox_->addItem(group, group);
    }

    const int restored = groupBox_->findData(previous);
    groupBox_->setCurrentIndex(restored >= 0 ? restored : 0);
    fitComboViewWidth(groupBox_);
}

void AttendancePage::rebuildDisciplineBox() {
    const QString group = currentGroup();
    QStringList disciplines;

    if (!group.isEmpty()) {
        for (const auto& entry : database_.getLessons()) {
            if (toQString(entry.second->getGroupNumber()) == group) {
                const QString discipline =
                    toQString(entry.second->getDiscipline());
                if (!disciplines.contains(discipline)) {
                    disciplines.append(discipline);
                }
            }
        }
    }
    disciplines.sort();

    QStringList existing;
    for (int index = 1; index < disciplineBox_->count(); ++index) {
        existing.append(disciplineBox_->itemData(index).toString());
    }

    if (disciplineBox_->count() > 0 && disciplines == existing) {
        return;
    }

    const QString previous = currentDiscipline();
    const QSignalBlocker blocker(disciplineBox_);
    disciplineBox_->clear();
    disciplineBox_->addItem(QStringLiteral("Все предметы"), QString());
    for (const auto& discipline : disciplines) {
        disciplineBox_->addItem(discipline, discipline);
    }

    const int restored = disciplineBox_->findData(previous);
    disciplineBox_->setCurrentIndex(restored >= 0 ? restored : 0);
    fitComboViewWidth(disciplineBox_);
}

void AttendancePage::refresh() {
    if (refreshing_) {
        return;
    }
    refreshing_ = true;
    rebuildGroupBox();

    const QString group = currentGroup();
    const bool hasGroup = !group.isEmpty();

    markAllButton_->setEnabled(hasGroup);
    archiveButton_->setEnabled(hasGroup && !database_.getLessons().empty());

    if (!hasGroup) {
        rows_.clear();
        columns_.clear();
        grid_->setContent({}, {});
        grid_->setStatuses({});
        summaryLabel_->setText(QStringLiteral("Нет студентов"));
        archiveLabel_->clear();
        refreshing_ = false;
        return;
    }

    const int horizontal = scrollArea_->horizontalScrollBar()->value();
    const int vertical = scrollArea_->verticalScrollBar()->value();

    const QString discipline = currentDiscipline();
    const bool archive = archiveButton_->isChecked();
    const std::string today = dates::todayIso();

    rows_.clear();
    for (const auto& student : studentsOfGroup(database_, toStdString(group))) {
        rows_.append(GridRow{student->getId(),
                             toQString(student->getFullName()),
                             toQString(student->getGroupNumber())});
    }

    columns_.clear();
    for (const auto& lesson : lessonsOfGroup(database_, toStdString(group), "", "")) {
        if (!discipline.isEmpty() &&
            toQString(lesson->getDiscipline()) != discipline) {
            continue;
        }
        if (archive && lesson->getDate() >= today) {
            continue;
        }

        columns_.append(GridColumn{lesson->getId(),
                                   displayShortDate(lesson->getDate()),
                                   displayDate(lesson->getDate()),
                                   lessonTypeText(lesson->getType()),
                                   toQString(lesson->getDiscipline()),
                                   toQString(lesson->getTopic())});
    }

    QHash<quint64, AttendanceStatus> statuses;
    for (const auto& record : database_.getAttendanceRecords()) {
        const quint64 key =
            (static_cast<quint64>(static_cast<quint32>(record.first.first))
             << 32) |
            static_cast<quint32>(record.first.second);
        statuses.insert(key, record.second.getStatus());
    }

    grid_->setContent(columns_, rows_);
    grid_->setStatuses(statuses);

    updateSummary();

    archiveLabel_->setText(
        archive ? QStringLiteral("Показаны занятия до %1").arg(displayDate(today))
                : QString());

    if (columns_.isEmpty()) {
        markAllButton_->setEnabled(false);
    }

    scrollArea_->horizontalScrollBar()->setValue(horizontal);
    scrollArea_->verticalScrollBar()->setValue(vertical);
    refreshing_ = false;
}

void AttendancePage::updateSummary() {
    int markedCount = 0;
    for (const auto& row : rows_) {
        for (const auto& column : columns_) {
            if (database_.hasAttendance(row.studentId, column.lessonId)) {
                ++markedCount;
            }
        }
    }

    summaryLabel_->setText(
        QStringLiteral("Студентов: %1  ·  Занятий: %2  ·  Отмечено: %3")
            .arg(rows_.size())
            .arg(columns_.size())
            .arg(markedCount));
}

void AttendancePage::persist() {
    saver_->schedule();
}

void AttendancePage::flushSaves() {
    saver_->flush();
}

void AttendancePage::createAttendance() {
    CreateAttendanceDialog dialog(database_, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    try {
        persist();
    } catch (const AppException& error) {
        QMessageBox::warning(this, QStringLiteral("Ошибка сохранения"),
                             toQString(error.what()));
    }

    rebuildGroupBox();
    rebuildDisciplineBox();

    if (dialog.createdLessonId() > 0) {
        try {
            const auto lesson = database_.findLesson(dialog.createdLessonId());
            const int groupIndex =
                groupBox_->findData(toQString(lesson->getGroupNumber()));
            if (groupIndex >= 0) {
                const QSignalBlocker blocker(groupBox_);
                groupBox_->setCurrentIndex(groupIndex);
            }
            rebuildDisciplineBox();
            const int disciplineIndex = disciplineBox_->findData(
                toQString(lesson->getDiscipline()));
            if (disciplineIndex >= 0) {
                const QSignalBlocker blocker(disciplineBox_);
                disciplineBox_->setCurrentIndex(disciplineIndex);
            }
        } catch (const AppException&) {
            // Lesson not found: keep current filters.
        }
    }

    refresh();
    emit dataChanged();
}

void AttendancePage::markAllPresent() {
    const QString group = currentGroup();
    if (group.isEmpty()) {
        return;
    }

    const auto answer = QMessageBox::question(
        this, QStringLiteral("Отметить всех"),
        QStringLiteral("Отметить всех студентов присутствующими на всех "
                       "видимых занятиях?\nУже выставленные отметки не изменятся."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
    if (answer != QMessageBox::Yes) {
        return;
    }

    int updated = 0;
    try {
        QString discipline = currentDiscipline();
        const bool archive = archiveButton_->isChecked();
        const std::string today = dates::todayIso();

        for (const auto& student :
             studentsOfGroup(database_, toStdString(group))) {
            for (const auto& lesson :
                 lessonsOfGroup(database_, toStdString(group), "", "")) {
                if (!discipline.isEmpty() &&
                    toQString(lesson->getDiscipline()) != discipline) {
                    continue;
                }
                if (archive && lesson->getDate() >= today) {
                    continue;
                }
                if (database_.hasAttendance(student->getId(), lesson->getId())) {
                    continue;
                }
                database_.markAttendance(student->getId(), lesson->getId(),
                                         AttendanceStatus::Present);
                ++updated;
            }
        }
        persist();
    } catch (const AppException& error) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             toQString(error.what()));
    }

    refresh();
    if (updated > 0) {
        emit dataChanged();
    }
}

void AttendancePage::handleStatusChange(int studentId,
                                        int lessonId,
                                        int status) {
    try {
        if (status < 0) {
            if (database_.hasAttendance(studentId, lessonId)) {
                database_.removeAttendance(studentId, lessonId);
            }
        } else {
            database_.markAttendance(
                studentId, lessonId,
                static_cast<AttendanceStatus>(status));
        }
    } catch (const AppException& error) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             toQString(error.what()));
        return;
    }

    // Update one cell only: no full reload, so quick clicks stay smooth.
    grid_->setCellStatus(studentId, lessonId, status);
    updateSummary();
    persist();
    emit dataChanged();
}

} // namespace attendance::gui
