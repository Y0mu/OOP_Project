#include "gui/ReportsPage.h"

#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "domain/Lesson.h"
#include "domain/Student.h"
#include "domain/Subject.h"
#include "domain/Teacher.h"
#include "gui/GuiHelpers.h"
#include "gui/Theme.h"
#include "gui/Widgets.h"
#include "gui/XlsxExport.h"
#include "report/ReportUtils.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

namespace attendance::gui {
namespace {

QDate defaultFromDate() {
    return QDate::currentDate().addDays(-30);
}

void configureTable(QTableWidget* table) {
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(36);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
}

QHBoxLayout* createStatsRow(const QList<StatCard*>& cards, QWidget* parent) {
    auto* layout = new QHBoxLayout();
    layout->setSpacing(12);
    for (StatCard* card : cards) {
        card->setParent(parent);
        layout->addWidget(card, 1);
    }
    return layout;
}

QTableWidgetItem* makeItem(const QString& text, Qt::Alignment alignment) {
    auto* item = new QTableWidgetItem(text);
    item->setTextAlignment(alignment);
    return item;
}

} // namespace

ReportsPage::ReportsPage(DatabaseManager& database, QWidget* parent)
    : QWidget(parent), database_(database) {
    setObjectName("PageRoot");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(26, 20, 26, 22);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Кабинет пользователя  ›  Отчёты"),
        QStringLiteral("Отчёты"),
        QStringLiteral("Сводки по студенту, группе, предмету и занятию"),
        this);
    root->addWidget(header);

    auto* tabs = new QTabWidget(this);
    tabs_ = tabs;
    tabs->addTab(createStudentTab(), QStringLiteral("По студенту"));
    tabs->addTab(createGroupTab(), QStringLiteral("По группе"));
    tabs->addTab(createLessonTab(), QStringLiteral("По занятию"));
    tabs->addTab(createSubjectTab(), QStringLiteral("По предмету"));
    tabs->addTab(createStatementTab(), QStringLiteral("Ведомость"));
    root->addWidget(tabs, 1);

    refresh();
}

QWidget* ReportsPage::createStudentTab() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    auto* controls = new QHBoxLayout();
    controls->setSpacing(10);

    studentGroupBox_ = new QComboBox(page);
    studentGroupBox_->setMinimumWidth(140);
    makeComboSearchable(studentGroupBox_);
    controls->addWidget(
        formField(QStringLiteral("Группа"), studentGroupBox_, page));

    studentBox_ = new QComboBox(page);
    studentBox_->setMinimumWidth(260);
    makeComboSearchable(studentBox_);
    controls->addWidget(formField(QStringLiteral("ФИО"), studentBox_, page));

    studentWholePeriod_ = new QCheckBox(QStringLiteral("Весь период"), page);
    studentWholePeriod_->setChecked(true);
    controls->addWidget(studentWholePeriod_, 0, Qt::AlignBottom);

    studentFrom_ = new QDateEdit(defaultFromDate(), page);
    studentFrom_->setCalendarPopup(true);
    studentFrom_->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    studentFrom_->setEnabled(false);
    controls->addWidget(formField(QStringLiteral("Начало периода"),
                                  studentFrom_, page));

    studentTo_ = new QDateEdit(QDate::currentDate(), page);
    studentTo_->setCalendarPopup(true);
    studentTo_->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    studentTo_->setEnabled(false);
    controls->addWidget(formField(QStringLiteral("Конец периода"),
                                  studentTo_, page));

    controls->addStretch();

    auto* buildButton = primaryButton(QStringLiteral("Построить"), page);
    controls->addWidget(buildButton, 0, Qt::AlignBottom);

    auto* exportButton = ghostButton(QStringLiteral("Экспорт в Excel"), page);
    controls->addWidget(exportButton, 0, Qt::AlignBottom);

    layout->addLayout(controls);

    studentTotal_ = new StatCard(QStringLiteral("Всего занятий"), page);
    studentPresent_ = new StatCard(QStringLiteral("Присутствовал"), page);
    studentAbsent_ = new StatCard(
        QStringLiteral("Пропуски (уваж. + неуваж.)"), page);
    studentPercent_ = new StatCard(QStringLiteral("Посещаемость"), page);
    layout->addLayout(createStatsRow({studentTotal_, studentPresent_,
                                      studentAbsent_, studentPercent_},
                                     page));

    studentTable_ = new QTableWidget(page);
    studentTable_->setColumnCount(5);
    studentTable_->setHorizontalHeaderLabels(
        {QStringLiteral("Дата"), QStringLiteral("Предмет"),
         QStringLiteral("Тема"), QStringLiteral("Тип"),
         QStringLiteral("Статус")});
    configureTable(studentTable_);
    {
        auto* header = studentTable_->horizontalHeader();
        header->setSectionResizeMode(0, QHeaderView::Fixed);
        studentTable_->setColumnWidth(0, 110);
        header->setSectionResizeMode(1, QHeaderView::Fixed);
        studentTable_->setColumnWidth(1, 350);
        header->setSectionResizeMode(2, QHeaderView::Stretch);
        header->setSectionResizeMode(3, QHeaderView::Fixed);
        studentTable_->setColumnWidth(3, 130);
        header->setSectionResizeMode(4, QHeaderView::Fixed);
        studentTable_->setColumnWidth(4, 250);
    }
    layout->addWidget(studentTable_, 1);

    // The group field is editable, so the text is what counts here.
    connect(studentGroupBox_, &QComboBox::currentTextChanged, this,
            [this](const QString&) {
                rebuildStudentList();
                buildStudentReport();
            });
    connect(studentGroupBox_->lineEdit(), &QLineEdit::editingFinished, this,
            [this]() { commitComboText(studentGroupBox_); });
    connect(studentBox_, &QComboBox::currentIndexChanged, this,
            [this](int) { buildStudentReport(); });
    connect(studentWholePeriod_, &QCheckBox::toggled, this, [this](bool checked) {
        studentFrom_->setEnabled(!checked);
        studentTo_->setEnabled(!checked);
        buildStudentReport();
    });
    connect(studentFrom_, &QDateEdit::dateChanged, this,
            [this](const QDate&) { buildStudentReport(); });
    connect(studentTo_, &QDateEdit::dateChanged, this,
            [this](const QDate&) { buildStudentReport(); });
    connect(buildButton, &QPushButton::clicked, this,
            &ReportsPage::buildStudentReport);
    connect(exportButton, &QPushButton::clicked, this,
            &ReportsPage::exportStudentCsv);

    return page;
}

QWidget* ReportsPage::createGroupTab() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    auto* controls = new QHBoxLayout();
    controls->setSpacing(10);

    groupBox_ = new QComboBox(page);
    groupBox_->setMinimumWidth(180);
    makeComboSearchable(groupBox_);
    controls->addWidget(formField(QStringLiteral("Группа"), groupBox_, page));

    groupWholePeriod_ = new QCheckBox(QStringLiteral("Весь период"), page);
    groupWholePeriod_->setChecked(true);
    controls->addWidget(groupWholePeriod_, 0, Qt::AlignBottom);

    groupFrom_ = new QDateEdit(defaultFromDate(), page);
    groupFrom_->setCalendarPopup(true);
    groupFrom_->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    groupFrom_->setEnabled(false);
    controls->addWidget(formField(QStringLiteral("Начало периода"), groupFrom_, page));

    groupTo_ = new QDateEdit(QDate::currentDate(), page);
    groupTo_->setCalendarPopup(true);
    groupTo_->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    groupTo_->setEnabled(false);
    controls->addWidget(formField(QStringLiteral("Конец периода"), groupTo_, page));

    controls->addStretch();

    auto* buildButton = primaryButton(QStringLiteral("Построить"), page);
    controls->addWidget(buildButton, 0, Qt::AlignBottom);

    auto* exportButton = ghostButton(QStringLiteral("Экспорт в Excel"), page);
    controls->addWidget(exportButton, 0, Qt::AlignBottom);

    layout->addLayout(controls);

    groupStudents_ = new StatCard(QStringLiteral("Студентов"), page);
    groupLessons_ = new StatCard(QStringLiteral("Занятий"), page);
    groupPresent_ = new StatCard(QStringLiteral("Присутствий"), page);
    groupAbsent_ = new StatCard(QStringLiteral("Пропусков"), page);
    groupPercent_ = new StatCard(QStringLiteral("Посещаемость"), page);
    layout->addLayout(createStatsRow({groupStudents_, groupLessons_,
                                      groupPresent_, groupAbsent_,
                                      groupPercent_},
                                     page));

    groupTable_ = new QTableWidget(page);
    groupTable_->setColumnCount(6);
    groupTable_->setHorizontalHeaderLabels(
        {QStringLiteral("ID"), QStringLiteral("ФИО"),
         QStringLiteral("Присут."), QStringLiteral("Уваж."),
         QStringLiteral("Неуваж."), QStringLiteral("Посещаемость")});
    configureTable(groupTable_);
    {
        auto* header = groupTable_->horizontalHeader();
        header->setSectionResizeMode(0, QHeaderView::Fixed);
        groupTable_->setColumnWidth(0, 60);
        header->setSectionResizeMode(1, QHeaderView::Stretch);
        const int widths[] = {0, 0, 90, 80, 90, 120};
        for (int column = 2; column < 6; ++column) {
            header->setSectionResizeMode(column, QHeaderView::Fixed);
            groupTable_->setColumnWidth(column, widths[column]);
        }
    }
    layout->addWidget(groupTable_, 1);

    connect(groupBox_, &QComboBox::currentIndexChanged, this,
            [this](int) { buildGroupReport(); });
    connect(groupBox_->lineEdit(), &QLineEdit::editingFinished, this, [this]() {
        commitComboText(groupBox_);
    });
    connect(groupWholePeriod_, &QCheckBox::toggled, this, [this](bool checked) {
        groupFrom_->setEnabled(!checked);
        groupTo_->setEnabled(!checked);
        buildGroupReport();
    });
    connect(groupFrom_, &QDateEdit::dateChanged, this,
            [this](const QDate&) { buildGroupReport(); });
    connect(groupTo_, &QDateEdit::dateChanged, this,
            [this](const QDate&) { buildGroupReport(); });
    connect(buildButton, &QPushButton::clicked, this,
            &ReportsPage::buildGroupReport);
    connect(exportButton, &QPushButton::clicked, this,
            &ReportsPage::exportGroupCsv);

    return page;
}

QWidget* ReportsPage::createLessonTab() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    auto* controls = new QHBoxLayout();
    controls->setSpacing(10);

    lessonGroupBox_ = new QComboBox(page);
    lessonGroupBox_->setMinimumWidth(130);
    makeComboSearchable(lessonGroupBox_);
    controls->addWidget(
        formField(QStringLiteral("Группа"), lessonGroupBox_, page));

    lessonSubjectBox_ = new QComboBox(page);
    lessonSubjectBox_->setMinimumWidth(260);
    makeComboSearchable(lessonSubjectBox_);
    controls->addWidget(
        formField(QStringLiteral("Предмет"), lessonSubjectBox_, page), 1);

    lessonBox_ = new QComboBox(page);
    lessonBox_->setMinimumWidth(220);
    makeComboSearchable(lessonBox_);
    controls->addWidget(
        formField(QStringLiteral("Занятие"), lessonBox_, page));

    auto* buildButton = primaryButton(QStringLiteral("Построить"), page);
    controls->addWidget(buildButton, 0, Qt::AlignBottom);

    auto* exportButton = ghostButton(QStringLiteral("Экспорт в Excel"), page);
    controls->addWidget(exportButton, 0, Qt::AlignBottom);

    layout->addLayout(controls);

    lessonInfo_ = mutedLabel(QString(), page);
    lessonInfo_->setWordWrap(true);
    layout->addWidget(lessonInfo_);

    lessonStudents_ = new StatCard(QStringLiteral("Студентов"), page);
    lessonPresent_ = new StatCard(QStringLiteral("Присутствовали"), page);
    lessonAbsent_ = new StatCard(QStringLiteral("Отсутствовали"), page);
    layout->addLayout(createStatsRow({lessonStudents_, lessonPresent_,
                                      lessonAbsent_},
                                     page));

    lessonTable_ = new QTableWidget(page);
    lessonTable_->setColumnCount(2);
    lessonTable_->setHorizontalHeaderLabels(
        {QStringLiteral("ФИО"), QStringLiteral("Статус")});
    configureTable(lessonTable_);
    lessonTable_->horizontalHeader()->setSectionResizeMode(
        0, QHeaderView::Stretch);
    lessonTable_->horizontalHeader()->setSectionResizeMode(
        1, QHeaderView::Fixed);
    lessonTable_->setColumnWidth(1, 340);
    layout->addWidget(lessonTable_, 1);

    connect(lessonGroupBox_, &QComboBox::currentTextChanged, this,
            [this](const QString&) {
                rebuildLessonList();
                buildLessonReport();
            });
    connect(lessonSubjectBox_, &QComboBox::currentTextChanged, this,
            [this](const QString&) {
                rebuildLessonList();
                buildLessonReport();
            });
    connect(lessonBox_, &QComboBox::currentIndexChanged, this,
            [this](int) { buildLessonReport(); });
    connect(lessonBox_->lineEdit(), &QLineEdit::editingFinished, this, [this]() {
        commitComboText(lessonBox_);
    });
    connect(buildButton, &QPushButton::clicked, this,
            &ReportsPage::buildLessonReport);
    connect(exportButton, &QPushButton::clicked, this,
            &ReportsPage::exportLessonCsv);

    return page;
}

std::pair<QString, QString> ReportsPage::studentPeriod() const {
    if (studentWholePeriod_->isChecked()) {
        return {QString(), QString()};
    }
    return {studentFrom_->date().toString(QStringLiteral("yyyy-MM-dd")),
            studentTo_->date().toString(QStringLiteral("yyyy-MM-dd"))};
}

std::pair<QString, QString> ReportsPage::groupPeriod() const {
    if (groupWholePeriod_->isChecked()) {
        return {QString(), QString()};
    }
    return {groupFrom_->date().toString(QStringLiteral("yyyy-MM-dd")),
            groupTo_->date().toString(QStringLiteral("yyyy-MM-dd"))};
}

void ReportsPage::rebuildStudentList() {
    const int previousId = comboId(studentBox_);
    const QString group = comboDataText(studentGroupBox_);

    const QSignalBlocker blocker(studentBox_);
    studentBox_->clear();

    int restoreIndex = -1;
    for (const auto& entry : database_.getStudents()) {
        const auto& student = entry.second;
        if (toQString(student->getGroupNumber()) != group) {
            continue;
        }
        studentBox_->addItem(toQString(student->getFullName()),
                             student->getId());
        if (student->getId() == previousId) {
            restoreIndex = studentBox_->count() - 1;
        }
    }

    studentBox_->setCurrentIndex(
        restoreIndex >= 0 ? restoreIndex : (studentBox_->count() > 0 ? 0 : -1));
    fitComboViewWidth(studentBox_);
}

void ReportsPage::rebuildLessonList() {
    const int previousId = comboId(lessonBox_);
    const QString group = comboDataText(lessonGroupBox_);
    const QString subject = comboDataText(lessonSubjectBox_);

    const QSignalBlocker blocker(lessonBox_);
    lessonBox_->clear();

    int restoreIndex = -1;
    for (const auto& entry : database_.getLessons()) {
        const auto& lesson = entry.second;
        if (toQString(lesson->getGroupNumber()) != group) {
            continue;
        }
        if (!subject.isEmpty() &&
            toQString(lesson->getDiscipline()) != subject) {
            continue;
        }
        const QString text = QStringLiteral("%1 · %2")
                                 .arg(displayDate(lesson->getDate()),
                                      lessonTypeText(lesson->getType()));
        lessonBox_->addItem(text, lesson->getId());
        if (lesson->getId() == previousId) {
            restoreIndex = lessonBox_->count() - 1;
        }
    }

    lessonBox_->setCurrentIndex(
        restoreIndex >= 0 ? restoreIndex : (lessonBox_->count() > 0 ? 0 : -1));
    fitComboViewWidth(lessonBox_);
}

void ReportsPage::refresh() {
    // Group and student of the student report.
    {
        const QString previousGroup = comboDataText(studentGroupBox_);
        const QSignalBlocker blocker(studentGroupBox_);
        studentGroupBox_->clear();
        for (const auto& group : collectGroups(database_)) {
            studentGroupBox_->addItem(group, group);
        }
        const int restored = studentGroupBox_->findData(previousGroup);
        studentGroupBox_->setCurrentIndex(
            restored >= 0 ? restored
                          : (studentGroupBox_->count() > 0 ? 0 : -1));
        fitComboViewWidth(studentGroupBox_);
    }
    rebuildStudentList();

    // Groups.
    {
        const QString previousGroup = comboDataText(groupBox_);
        const QSignalBlocker blocker(groupBox_);
        groupBox_->clear();
        for (const auto& group : collectGroups(database_)) {
            groupBox_->addItem(group, group);
        }
        const int restored = groupBox_->findData(previousGroup);
        groupBox_->setCurrentIndex(restored >= 0 ? restored : 0);
        fitComboViewWidth(groupBox_);
    }

    // Groups of the subject report.
    {
        const QString previousGroup = comboDataText(subjectGroupBox_);
        const QSignalBlocker blocker(subjectGroupBox_);
        subjectGroupBox_->clear();
        for (const auto& group : collectGroups(database_)) {
            subjectGroupBox_->addItem(group, group);
        }
        const int restored = subjectGroupBox_->findData(previousGroup);
        subjectGroupBox_->setCurrentIndex(
            restored >= 0 ? restored : (subjectGroupBox_->count() > 0 ? 0 : -1));
        fitComboViewWidth(subjectGroupBox_);
    }

    // Subjects of the subject report.
    {
        const QString previousSubject = comboDataText(subjectBox_);
        const QSignalBlocker blocker(subjectBox_);
        subjectBox_->clear();
        for (const auto& entry : database_.getSubjects()) {
            const QString name = toQString(entry.second->getName());
            subjectBox_->addItem(name, name);
        }

        int restored = subjectBox_->findText(previousSubject);
        if (restored < 0) {
            // Pick the first subject that has lessons in this group.
            const QString group = comboDataText(subjectGroupBox_);
            for (int index = 0; index < subjectBox_->count() && restored < 0;
                 ++index) {
                const QString name = subjectBox_->itemText(index);
                for (const auto& entry : database_.getLessons()) {
                    const auto& lesson = entry.second;
                    if (toQString(lesson->getDiscipline()) == name &&
                        toQString(lesson->getGroupNumber()) == group) {
                        restored = index;
                        break;
                    }
                }
            }
        }
        subjectBox_->setCurrentIndex(
            restored >= 0 ? restored : (subjectBox_->count() > 0 ? 0 : -1));
        fitComboViewWidth(subjectBox_);
    }

    // Groups of the statement.
    {
        const QString previousGroup = comboDataText(statementGroupBox_);
        const QSignalBlocker blocker(statementGroupBox_);
        statementGroupBox_->clear();
        for (const auto& group : collectGroups(database_)) {
            statementGroupBox_->addItem(group, group);
        }
        const int restored = statementGroupBox_->findData(previousGroup);
        statementGroupBox_->setCurrentIndex(
            restored >= 0 ? restored
                          : (statementGroupBox_->count() > 0 ? 0 : -1));
        fitComboViewWidth(statementGroupBox_);
    }

    // Group and subject of the lesson report.
    {
        const QString previousGroup = comboDataText(lessonGroupBox_);
        const QSignalBlocker blocker(lessonGroupBox_);
        lessonGroupBox_->clear();
        for (const auto& group : collectGroups(database_)) {
            lessonGroupBox_->addItem(group, group);
        }
        const int restored = lessonGroupBox_->findData(previousGroup);
        lessonGroupBox_->setCurrentIndex(
            restored >= 0 ? restored
                          : (lessonGroupBox_->count() > 0 ? 0 : -1));
        fitComboViewWidth(lessonGroupBox_);
    }
    {
        const QString previousSubject = comboDataText(lessonSubjectBox_);
        const QSignalBlocker blocker(lessonSubjectBox_);
        lessonSubjectBox_->clear();
        lessonSubjectBox_->addItem(QStringLiteral("Все предметы"), QString());
        for (const auto& entry : database_.getSubjects()) {
            const QString name = toQString(entry.second->getName());
            lessonSubjectBox_->addItem(name, name);
        }
        const int restored = lessonSubjectBox_->findText(previousSubject);
        lessonSubjectBox_->setCurrentIndex(restored >= 0 ? restored : 0);
        fitComboViewWidth(lessonSubjectBox_);
    }
    rebuildLessonList();

    buildStudentReport();
    buildGroupReport();
    buildLessonReport();
    buildSubjectReport();
    buildStatementReport();
}

void ReportsPage::showTab(int index) {
    if (tabs_ != nullptr && index >= 0 && index < tabs_->count()) {
        tabs_->setCurrentIndex(index);
    }
}

void ReportsPage::buildStudentReport() {
    studentTable_->setRowCount(0);

    const int studentId = comboId(studentBox_);
    if (studentId <= 0) {
        studentTotal_->setValue(QStringLiteral("0"));
        studentPresent_->setValue(QStringLiteral("0"));
        studentAbsent_->setValue(QStringLiteral("0"));
        studentPercent_->setValue(QStringLiteral("—"));
        return;
    }

    try {
        const auto student = database_.findStudent(studentId);
        const auto [from, to] = studentPeriod();
        const auto lessons = lessonsOfGroup(
            database_, student->getGroupNumber(), toStdString(from),
            toStdString(to));
        const AttendanceStats stats =
            collectStatistics(database_, *student, lessons);

        studentTotal_->setValue(QString::number(stats.totalLessons));
        studentPresent_->setValue(QString::number(stats.present));
        studentAbsent_->setValue(
            QString::number(stats.excused + stats.unexcused));
        studentPercent_->setValue(percentText(stats.attendancePercent()));

        for (const auto& lesson : lessons) {
            const int row = studentTable_->rowCount();
            studentTable_->insertRow(row);

            const bool marked =
                database_.hasAttendance(student->getId(), lesson->getId());
            const AttendanceStatus status =
                marked ? database_.getAttendanceStatus(student->getId(),
                                                       lesson->getId())
                       : AttendanceStatus::Present;

            studentTable_->setItem(row, 0,
                                   makeItem(displayDate(lesson->getDate()),
                                            Qt::AlignCenter));
            studentTable_->setItem(row, 1,
                                   makeItem(toQString(lesson->getDiscipline()),
                                            Qt::AlignLeft | Qt::AlignVCenter));
            const QString topic = toQString(lesson->getTopic());
            studentTable_->setItem(row, 2,
                                   makeItem(topic.isEmpty()
                                                ? QStringLiteral("—")
                                                : topic,
                                            Qt::AlignLeft | Qt::AlignVCenter));
            studentTable_->setItem(row, 3,
                                   makeItem(lessonTypeText(lesson->getType()),
                                            Qt::AlignLeft | Qt::AlignVCenter));

            auto* statusItem =
                makeItem(statusText(status, marked), Qt::AlignLeft | Qt::AlignVCenter);
            statusItem->setForeground(statusColor(status, true));
            studentTable_->setItem(row, 4, statusItem);
        }
    } catch (const AppException&) {
        // Student may be deleted: leave the table empty.
    }
}

void ReportsPage::buildGroupReport() {
    groupTable_->setRowCount(0);

    const QString group = comboDataText(groupBox_);
    if (group.isEmpty()) {
        groupStudents_->setValue(QStringLiteral("0"));
        groupLessons_->setValue(QStringLiteral("0"));
        groupPresent_->setValue(QStringLiteral("0"));
        groupAbsent_->setValue(QStringLiteral("0"));
        groupPercent_->setValue(QStringLiteral("—"));
        return;
    }

    const auto [from, to] = groupPeriod();
    const auto students = studentsOfGroup(database_, toStdString(group));
    const auto lessons = lessonsOfGroup(database_, toStdString(group),
                                        toStdString(from), toStdString(to));

    AttendanceStats total;
    for (const auto& student : students) {
        const AttendanceStats stats =
            collectStatistics(database_, *student, lessons);

        total.totalLessons += stats.totalLessons;
        total.present += stats.present;
        total.excused += stats.excused;
        total.unexcused += stats.unexcused;

        const int row = groupTable_->rowCount();
        groupTable_->insertRow(row);

        groupTable_->setItem(row, 0,
                             makeItem(QString::number(student->getId()),
                                      Qt::AlignCenter));
        groupTable_->setItem(row, 1,
                             makeItem(toQString(student->getFullName()),
                                      Qt::AlignLeft | Qt::AlignVCenter));
        groupTable_->setItem(row, 2,
                             makeItem(QString::number(stats.present), Qt::AlignCenter));
        groupTable_->setItem(row, 3,
                             makeItem(QString::number(stats.excused), Qt::AlignCenter));
        groupTable_->setItem(row, 4,
                             makeItem(QString::number(stats.unexcused), Qt::AlignCenter));
        auto* percentItem =
            makeItem(percentText(stats.attendancePercent()), Qt::AlignCenter);
        if (stats.attendancePercent() < 60.0) {
            percentItem->setForeground(QColor(theme::absentUnexcused()));
        } else {
            percentItem->setForeground(QColor(theme::present()));
        }
        groupTable_->setItem(row, 5, percentItem);
    }

    groupStudents_->setValue(QString::number(students.size()));
    groupLessons_->setValue(QString::number(lessons.size()));
    groupPresent_->setValue(QString::number(total.present));
    groupAbsent_->setValue(
        QString::number(total.excused + total.unexcused));
    groupPercent_->setValue(percentText(total.attendancePercent()));
}

void ReportsPage::buildLessonReport() {
    lessonTable_->setRowCount(0);

    const int lessonId = comboId(lessonBox_);
    if (lessonId <= 0) {
        lessonInfo_->clear();
        lessonStudents_->setValue(QStringLiteral("0"));
        lessonPresent_->setValue(QStringLiteral("0"));
        lessonAbsent_->setValue(QStringLiteral("0"));
        return;
    }

    try {
        const auto lesson = database_.findLesson(lessonId);
        const auto teacher = database_.findTeacher(lesson->getTeacherId());
        const auto students =
            studentsOfGroup(database_, lesson->getGroupNumber());

        QString info = QStringLiteral("%1 · %2")
                           .arg(displayDate(lesson->getDate()),
                                toQString(lesson->getDiscipline()));
        if (!lesson->getTopic().empty()) {
            info += QStringLiteral(" · ") + toQString(lesson->getTopic());
        }
        info += QStringLiteral(" · группа %1 · %2")
                    .arg(toQString(lesson->getGroupNumber()),
                         toQString(teacher->getFullName()));
        lessonInfo_->setText(info);

        int present = 0;
        int excused = 0;
        int unexcused = 0;

        for (const auto& student : students) {
            const int row = lessonTable_->rowCount();
            lessonTable_->insertRow(row);

            // A lesson without a mark counts as an unexcused absence.
            AttendanceStatus status = AttendanceStatus::AbsentUnexcused;
            if (database_.hasAttendance(student->getId(), lessonId)) {
                status = database_.getAttendanceStatus(student->getId(), lessonId);
            }

            switch (status) {
            case AttendanceStatus::Present:
                ++present;
                break;
            case AttendanceStatus::AbsentExcused:
                ++excused;
                break;
            case AttendanceStatus::AbsentUnexcused:
                ++unexcused;
                break;
            }

            lessonTable_->setItem(row, 0,
                                  makeItem(toQString(student->getFullName()),
                                           Qt::AlignLeft | Qt::AlignVCenter));

            auto* statusItem =
                makeItem(statusText(status, true), Qt::AlignLeft | Qt::AlignVCenter);
            statusItem->setForeground(statusColor(status, true));
            lessonTable_->setItem(row, 1, statusItem);
        }

        lessonStudents_->setValue(QString::number(students.size()));
        lessonPresent_->setValue(QString::number(present));
        lessonAbsent_->setValue(QString::number(excused + unexcused));
    } catch (const AppException&) {
        lessonInfo_->clear();
    }
}

QWidget* ReportsPage::createSubjectTab() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    auto* controls = new QHBoxLayout();
    controls->setSpacing(10);

    subjectBox_ = new QComboBox(page);
    subjectBox_->setMinimumWidth(320);
    makeComboSearchable(subjectBox_);
    controls->addWidget(formField(QStringLiteral("Предмет"), subjectBox_, page), 1);

    subjectGroupBox_ = new QComboBox(page);
    subjectGroupBox_->setMinimumWidth(180);
    makeComboSearchable(subjectGroupBox_);
    controls->addWidget(
        formField(QStringLiteral("Группа"), subjectGroupBox_, page));

    controls->addStretch();

    auto* buildButton = primaryButton(QStringLiteral("Построить"), page);
    controls->addWidget(buildButton, 0, Qt::AlignBottom);

    auto* exportButton = ghostButton(QStringLiteral("Экспорт в Excel"), page);
    controls->addWidget(exportButton, 0, Qt::AlignBottom);

    layout->addLayout(controls);

    subjectStudents_ = new StatCard(QStringLiteral("Студентов"), page);
    subjectLessons_ = new StatCard(QStringLiteral("Занятий"), page);
    subjectPresent_ = new StatCard(QStringLiteral("Присутствий"), page);
    subjectAbsent_ = new StatCard(QStringLiteral("Пропусков"), page);
    subjectPercent_ = new StatCard(QStringLiteral("Посещаемость"), page);
    layout->addLayout(createStatsRow({subjectStudents_, subjectLessons_,
                                      subjectPresent_, subjectAbsent_,
                                      subjectPercent_},
                                     page));

    subjectTable_ = new QTableWidget(page);
    subjectTable_->setColumnCount(6);
    subjectTable_->setHorizontalHeaderLabels(
        {QStringLiteral("ID"), QStringLiteral("ФИО"),
         QStringLiteral("Присут."), QStringLiteral("Уваж."),
         QStringLiteral("Неуваж."), QStringLiteral("Посещаемость")});
    configureTable(subjectTable_);
    {
        auto* header = subjectTable_->horizontalHeader();
        header->setSectionResizeMode(0, QHeaderView::Fixed);
        subjectTable_->setColumnWidth(0, 60);
        header->setSectionResizeMode(1, QHeaderView::Stretch);
        const int widths[] = {0, 0, 90, 80, 90, 120};
        for (int column = 2; column < 6; ++column) {
            header->setSectionResizeMode(column, QHeaderView::Fixed);
            subjectTable_->setColumnWidth(column, widths[column]);
        }
    }
    layout->addWidget(subjectTable_, 1);

    connect(subjectBox_, &QComboBox::currentIndexChanged, this,
            [this](int) { buildSubjectReport(); });
    connect(subjectGroupBox_, &QComboBox::currentIndexChanged, this,
            [this](int) { buildSubjectReport(); });
    connect(subjectBox_->lineEdit(), &QLineEdit::editingFinished, this, [this]() {
        commitComboText(subjectBox_);
    });
    connect(subjectGroupBox_->lineEdit(), &QLineEdit::editingFinished, this,
            [this]() { commitComboText(subjectGroupBox_); });
    connect(buildButton, &QPushButton::clicked, this,
            &ReportsPage::buildSubjectReport);
    connect(exportButton, &QPushButton::clicked, this,
            &ReportsPage::exportSubjectCsv);

    return page;
}

void ReportsPage::buildSubjectReport() {
    subjectTable_->setRowCount(0);

    const QString subject = comboDataText(subjectBox_);
    const QString group = comboDataText(subjectGroupBox_);
    if (subject.isEmpty() || group.isEmpty()) {
        subjectStudents_->setValue(QStringLiteral("0"));
        subjectLessons_->setValue(QStringLiteral("0"));
        subjectPresent_->setValue(QStringLiteral("0"));
        subjectAbsent_->setValue(QStringLiteral("0"));
        subjectPercent_->setValue(QStringLiteral("—"));
        return;
    }

    // Only the lessons of this subject in this group.
    std::vector<std::shared_ptr<Lesson>> lessons;
    for (const auto& entry : database_.getLessons()) {
        const auto& lesson = entry.second;
        if (toQString(lesson->getDiscipline()) == subject &&
            toQString(lesson->getGroupNumber()) == group) {
            lessons.push_back(lesson);
        }
    }

    const auto students = studentsOfGroup(database_, toStdString(group));

    AttendanceStats total;
    for (const auto& student : students) {
        const AttendanceStats stats =
            collectStatistics(database_, *student, lessons);

        total.totalLessons += stats.totalLessons;
        total.present += stats.present;
        total.excused += stats.excused;
        total.unexcused += stats.unexcused;

        const int row = subjectTable_->rowCount();
        subjectTable_->insertRow(row);

        subjectTable_->setItem(
            row, 0, makeItem(QString::number(student->getId()), Qt::AlignCenter));
        subjectTable_->setItem(
            row, 1, makeItem(toQString(student->getFullName()),
                             Qt::AlignLeft | Qt::AlignVCenter));
        subjectTable_->setItem(
            row, 2, makeItem(QString::number(stats.present), Qt::AlignCenter));
        subjectTable_->setItem(
            row, 3, makeItem(QString::number(stats.excused), Qt::AlignCenter));
        subjectTable_->setItem(
            row, 4, makeItem(QString::number(stats.unexcused), Qt::AlignCenter));
        auto* percentItem =
            makeItem(percentText(stats.attendancePercent()), Qt::AlignCenter);
        if (stats.attendancePercent() < 60.0) {
            percentItem->setForeground(QColor(theme::absentUnexcused()));
        } else {
            percentItem->setForeground(QColor(theme::present()));
        }
        subjectTable_->setItem(row, 5, percentItem);
    }

    subjectStudents_->setValue(QString::number(students.size()));
    subjectLessons_->setValue(QString::number(lessons.size()));
    subjectPresent_->setValue(QString::number(total.present));
    subjectAbsent_->setValue(
        QString::number(total.excused + total.unexcused));
    subjectPercent_->setValue(percentText(total.attendancePercent()));
}

QWidget* ReportsPage::createStatementTab() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto* controls = new QHBoxLayout();
    controls->setSpacing(10);

    statementGroupBox_ = new QComboBox(page);
    statementGroupBox_->setMinimumWidth(180);
    makeComboSearchable(statementGroupBox_);
    controls->addWidget(
        formField(QStringLiteral("Группа"), statementGroupBox_, page));

    statementFrom_ = new QDateEdit(QDate::currentDate().addDays(-30), page);
    statementFrom_->setCalendarPopup(true);
    statementFrom_->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    controls->addWidget(
        formField(QStringLiteral("Начало периода"), statementFrom_, page));

    statementTo_ = new QDateEdit(QDate::currentDate(), page);
    statementTo_->setCalendarPopup(true);
    statementTo_->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    controls->addWidget(
        formField(QStringLiteral("Конец периода"), statementTo_, page));

    controls->addStretch();

    auto* buildButton = primaryButton(QStringLiteral("Построить"), page);
    controls->addWidget(buildButton, 0, Qt::AlignBottom);

    auto* exportButton = ghostButton(QStringLiteral("Экспорт в Excel"), page);
    controls->addWidget(exportButton, 0, Qt::AlignBottom);

    layout->addLayout(controls);

    statementInfo_ = mutedLabel(QString(), page);
    statementInfo_->setWordWrap(true);
    layout->addWidget(statementInfo_);

    statementTable_ = new QTableWidget(page);
    configureTable(statementTable_);
    statementTable_->horizontalHeader()->setFixedHeight(52);
    layout->addWidget(statementTable_, 1);

    connect(statementGroupBox_, &QComboBox::currentTextChanged, this,
            [this](const QString&) { buildStatementReport(); });
    connect(statementGroupBox_->lineEdit(), &QLineEdit::editingFinished, this,
            [this]() { commitComboText(statementGroupBox_); });
    connect(statementFrom_, &QDateEdit::dateChanged, this,
            [this](const QDate&) { buildStatementReport(); });
    connect(statementTo_, &QDateEdit::dateChanged, this,
            [this](const QDate&) { buildStatementReport(); });
    connect(buildButton, &QPushButton::clicked, this,
            &ReportsPage::buildStatementReport);
    connect(exportButton, &QPushButton::clicked, this,
            &ReportsPage::exportStatement);

    return page;
}

void ReportsPage::buildStatementReport() {
    statementTable_->setRowCount(0);
    statementTable_->setColumnCount(0);

    const QString group = comboDataText(statementGroupBox_);
    if (group.isEmpty()) {
        statementInfo_->setText(QStringLiteral("Выберите группу"));
        return;
    }

    const QString from =
        statementFrom_->date().toString(QStringLiteral("yyyy-MM-dd"));
    const QString to =
        statementTo_->date().toString(QStringLiteral("yyyy-MM-dd"));

    // Lessons of this group inside the period.
    const auto lessons = lessonsOfGroup(database_, toStdString(group),
                                        toStdString(from), toStdString(to));

    // Subjects that were taught in the period, in alphabetical order.
    QStringList subjects;
    for (const auto& lesson : lessons) {
        const QString subject = toQString(lesson->getDiscipline());
        if (!subjects.contains(subject)) {
            subjects.append(subject);
        }
    }
    subjects.sort();

    // Two columns for every subject: lessons and unexcused absences.
    QStringList headers{QStringLiteral("№"), QStringLiteral("ФИО")};
    for (const auto& subject : subjects) {
        headers.append(subject + QLatin1Char('\n') + QStringLiteral("занятий"));
        headers.append(QStringLiteral("\nпропущено"));
    }
    headers.append(QStringLiteral("Итого\nпропущено"));
    headers.append(QStringLiteral("Посещаемость"));
    headers.append(QString());  // spacer, takes the leftover width

    statementTable_->setColumnCount(headers.size());
    statementTable_->setHorizontalHeaderLabels(headers);

    auto* header = statementTable_->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::Fixed);
    statementTable_->setColumnWidth(0, 46);
    // Full names stay readable, the table is scrolled sideways if needed.
    header->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    for (int column = 2; column < headers.size() - 1; ++column) {
        header->setSectionResizeMode(column, QHeaderView::Fixed);
        const bool subjectColumn =
            column < headers.size() - 3 && (column - 2) % 2 == 0;
        int width = subjectColumn ? 150 : 90;
        if (column == headers.size() - 2) {
            width = 130;  // "Посещаемость"
        }
        statementTable_->setColumnWidth(column, width);
    }
    header->setSectionResizeMode(headers.size() - 1, QHeaderView::Stretch);

    statementInfo_->setText(
        QStringLiteral("Ведомость посещаемости · группа %1 · с %2 по %3")
            .arg(group, statementFrom_->date().toString(QStringLiteral("dd.MM.yyyy")),
                 statementTo_->date().toString(QStringLiteral("dd.MM.yyyy"))));

    if (subjects.isEmpty()) {
        return;
    }

    const auto students = studentsOfGroup(database_, toStdString(group));

    int number = 0;
    for (const auto& student : students) {
        ++number;

        const int row = statementTable_->rowCount();
        statementTable_->insertRow(row);

        statementTable_->setItem(row, 0,
                                 makeItem(QString::number(number), Qt::AlignCenter));
        statementTable_->setItem(
            row, 1, makeItem(toQString(student->getFullName()),
                             Qt::AlignLeft | Qt::AlignVCenter));

        int totalLessons = 0;
        int totalPresent = 0;
        int totalUnexcused = 0;

        int column = 2;
        for (const auto& subject : subjects) {
            std::vector<std::shared_ptr<Lesson>> bySubject;
            for (const auto& lesson : lessons) {
                if (toQString(lesson->getDiscipline()) == subject) {
                    bySubject.push_back(lesson);
                }
            }

            const AttendanceStats stats =
                collectStatistics(database_, *student, bySubject);
            totalLessons += stats.totalLessons;
            totalPresent += stats.present;
            totalUnexcused += stats.unexcused;

            statementTable_->setItem(
                row, column,
                makeItem(QString::number(stats.totalLessons), Qt::AlignCenter));

            auto* absentItem =
                makeItem(QString::number(stats.unexcused), Qt::AlignCenter);
            if (stats.unexcused > 0) {
                absentItem->setForeground(QColor(theme::absentUnexcused()));
            }
            statementTable_->setItem(row, column + 1, absentItem);

            column += 2;
        }

        statementTable_->setItem(
            row, column,
            makeItem(QString::number(totalUnexcused), Qt::AlignCenter));

        AttendanceStats total;
        total.totalLessons = totalLessons;
        total.present = totalPresent;
        auto* percentItem =
            makeItem(percentText(total.attendancePercent()), Qt::AlignCenter);
        if (total.attendancePercent() < 60.0) {
            percentItem->setForeground(QColor(theme::absentUnexcused()));
        } else {
            percentItem->setForeground(QColor(theme::present()));
        }
        statementTable_->setItem(row, column + 1, percentItem);
    }
}

void ReportsPage::exportStatement() {
    const QString group = comboDataText(statementGroupBox_);
    if (group.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Ведомость"),
                             QStringLiteral("Сначала выберите группу."));
        return;
    }

    const QString from =
        statementFrom_->date().toString(QStringLiteral("yyyy-MM-dd"));
    const QString to =
        statementTo_->date().toString(QStringLiteral("yyyy-MM-dd"));

    const auto lessons = lessonsOfGroup(database_, toStdString(group),
                                        toStdString(from), toStdString(to));

    QStringList subjects;
    for (const auto& lesson : lessons) {
        const QString subject = toQString(lesson->getDiscipline());
        if (!subjects.contains(subject)) {
            subjects.append(subject);
        }
    }
    subjects.sort();

    // Sheet has the same shape as the printed form of the university:
    // group block on the left, then two columns per subject.
    XlsxSheet sheet;
    sheet.setColumnWidth(0, 5);
    sheet.setColumnWidth(1, 42);
    for (int index = 0; index < subjects.size(); ++index) {
        sheet.setColumnWidth(2 + index * 2, 12);
        sheet.setColumnWidth(3 + index * 2, 9);
    }

    sheet.setRowHeight(0, 150);
    sheet.setRowHeight(1, 60);

    sheet.merge(0, 0, 1, 1);
    sheet.setText(0, 0,
                  QStringLiteral("Группа %1\nс %2 по %3")
                      .arg(group,
                           statementFrom_->date().toString(
                               QStringLiteral("dd.MM.yyyy")),
                           statementTo_->date().toString(
                               QStringLiteral("dd.MM.yyyy"))),
                  XlsxBigHead);

    for (int index = 0; index < subjects.size(); ++index) {
        const int column = 2 + index * 2;
        sheet.merge(0, column, 0, column + 1);
        sheet.setText(0, column, subjects.at(index), XlsxRotated);
        sheet.setText(1, column, QStringLiteral("кол-во пропусков"),
                      XlsxSmallHead);
        sheet.setText(1, column + 1, QStringLiteral("Оценка"), XlsxSmallHead);
    }

    const auto students = studentsOfGroup(database_, toStdString(group));
    for (std::size_t index = 0; index < students.size(); ++index) {
        const auto& student = students.at(index);
        const int row = 2 + static_cast<int>(index);
        sheet.setRowHeight(row, 18);

        sheet.setText(row, 0,
                      QString::number(static_cast<int>(index) + 1), XlsxNumber);
        sheet.setText(row, 1, toQString(student->getFullName()), XlsxText);

        for (int subjectIndex = 0; subjectIndex < subjects.size();
             ++subjectIndex) {
            const QString subject = subjects.at(subjectIndex);

            std::vector<std::shared_ptr<Lesson>> bySubject;
            for (const auto& lesson : lessons) {
                if (toQString(lesson->getDiscipline()) == subject) {
                    bySubject.push_back(lesson);
                }
            }

            const AttendanceStats stats =
                collectStatistics(database_, *student, bySubject);
            const int column = 2 + subjectIndex * 2;
            sheet.setText(row, column, QString::number(stats.unexcused),
                          XlsxNumber);
            sheet.setText(row, column + 1, QString(), XlsxNumber);
        }
    }

    exportSheetToXlsx(this, sheet,
                      QStringLiteral("vedomost_%1.xlsx").arg(group));
}

void ReportsPage::exportStudentCsv() {
    exportTableToXlsx(this, studentTable_, QStringLiteral("student_report.xlsx"));
}

void ReportsPage::exportGroupCsv() {
    exportTableToXlsx(this, groupTable_, QStringLiteral("group_report.xlsx"));
}

void ReportsPage::exportLessonCsv() {
    exportTableToXlsx(this, lessonTable_, QStringLiteral("lesson_report.xlsx"));
}

void ReportsPage::exportSubjectCsv() {
    exportTableToXlsx(this, subjectTable_, QStringLiteral("subject_report.xlsx"));
}

} // namespace attendance::gui
