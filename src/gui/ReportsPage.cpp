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
#include "report/ReportUtils.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextStream>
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

// Export a table to CSV (';' separator, BOM),
// so Excel opens the file correctly.
void exportTableCsv(QWidget* parent, QTableWidget* table, const QString& fileName) {
    const QString path = QFileDialog::getSaveFileName(
        parent, QStringLiteral("Экспорт отчёта в CSV"),
        fileName, QStringLiteral("CSV-файлы (*.csv)"));
    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(parent, QStringLiteral("Ошибка"),
                             QStringLiteral("Не удалось открыть файл для записи."));
        return;
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    stream << QChar(0xFEFF);

    const auto writeRow = [&stream](const QStringList& fields) {
        QStringList escaped;
        escaped.reserve(fields.size());
        for (const QString& field : fields) {
            QString value = field;
            if (value.contains(';') || value.contains('"') ||
                value.contains('\n')) {
                value.replace('"', QStringLiteral("\"\""));
                value = QStringLiteral("\"%1\"").arg(value);
            }
            escaped.append(value);
        }
        stream << escaped.join(';') << '\n';
    };

    QStringList header;
    for (int column = 0; column < table->columnCount(); ++column) {
        header.append(table->horizontalHeaderItem(column)
                          ? table->horizontalHeaderItem(column)->text()
                          : QString());
    }
    writeRow(header);

    for (int row = 0; row < table->rowCount(); ++row) {
        QStringList fields;
        for (int column = 0; column < table->columnCount(); ++column) {
            const QTableWidgetItem* item = table->item(row, column);
            fields.append(item ? item->text() : QString());
        }
        writeRow(fields);
    }

    QMessageBox::information(
        parent, QStringLiteral("Экспорт завершён"),
        QStringLiteral("Отчёт сохранён:\n%1").arg(path));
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

    studentBox_ = new QComboBox(page);
    studentBox_->setMinimumWidth(280);
    controls->addWidget(formField(QStringLiteral("Студент"), studentBox_, page));
    makeComboSearchable(studentBox_);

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

    auto* exportButton = ghostButton(QStringLiteral("Экспорт CSV"), page);
    controls->addWidget(exportButton, 0, Qt::AlignBottom);

    layout->addLayout(controls);

    studentTotal_ = new StatCard(QStringLiteral("Всего занятий"), page);
    studentPresent_ = new StatCard(QStringLiteral("Присутствовал"), page);
    studentAbsent_ = new StatCard(
        QStringLiteral("Пропуски (уваж. + неуваж.)"), page);
    studentNotMarked_ = new StatCard(QStringLiteral("Не отмечено"), page);
    studentPercent_ = new StatCard(QStringLiteral("Посещаемость"), page);
    layout->addLayout(createStatsRow({studentTotal_, studentPresent_,
                                      studentAbsent_, studentNotMarked_,
                                      studentPercent_},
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

    auto* exportButton = ghostButton(QStringLiteral("Экспорт CSV"), page);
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
    groupTable_->setColumnCount(7);
    groupTable_->setHorizontalHeaderLabels(
        {QStringLiteral("ID"), QStringLiteral("ФИО"),
         QStringLiteral("Присут."), QStringLiteral("Уваж."),
         QStringLiteral("Неуваж."), QStringLiteral("Не отмечено"),
         QStringLiteral("Посещаемость")});
    configureTable(groupTable_);
    {
        auto* header = groupTable_->horizontalHeader();
        header->setSectionResizeMode(0, QHeaderView::Fixed);
        groupTable_->setColumnWidth(0, 60);
        header->setSectionResizeMode(1, QHeaderView::Stretch);
        const int widths[] = {0, 0, 90, 80, 90, 110, 120};
        for (int column = 2; column < 7; ++column) {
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

    lessonBox_ = new QComboBox(page);
    lessonBox_->setMinimumWidth(420);
    makeComboSearchable(lessonBox_);
    controls->addWidget(formField(QStringLiteral("Занятие"), lessonBox_, page), 1);

    auto* buildButton = primaryButton(QStringLiteral("Построить"), page);
    controls->addWidget(buildButton, 0, Qt::AlignBottom);

    auto* exportButton = ghostButton(QStringLiteral("Экспорт CSV"), page);
    controls->addWidget(exportButton, 0, Qt::AlignBottom);

    layout->addLayout(controls);

    lessonInfo_ = mutedLabel(QString(), page);
    lessonInfo_->setWordWrap(true);
    layout->addWidget(lessonInfo_);

    lessonStudents_ = new StatCard(QStringLiteral("Студентов"), page);
    lessonPresent_ = new StatCard(QStringLiteral("Присутствовали"), page);
    lessonAbsent_ = new StatCard(QStringLiteral("Отсутствовали"), page);
    lessonNotMarked_ = new StatCard(QStringLiteral("Не отмечено"), page);
    layout->addLayout(createStatsRow({lessonStudents_, lessonPresent_,
                                      lessonAbsent_, lessonNotMarked_},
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

void ReportsPage::refresh() {
    // Students.
    {
        const int previousId = comboId(studentBox_);
        const QSignalBlocker blocker(studentBox_);
        studentBox_->clear();

        int restoreIndex = -1;
        for (const auto& entry : database_.getStudents()) {
            const auto& student = entry.second;
            const QString text =
                QStringLiteral("%1 · %2")
                    .arg(toQString(student->getFullName()),
                         toQString(student->getGroupNumber()));
            studentBox_->addItem(text, student->getId());
            if (student->getId() == previousId) {
                restoreIndex = studentBox_->count() - 1;
            }
        }
        if (restoreIndex >= 0) {
            studentBox_->setCurrentIndex(restoreIndex);
        } else if (studentBox_->count() > 0) {
            studentBox_->setCurrentIndex(0);
        }
        fitComboViewWidth(studentBox_);
    }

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

    // Lessons.
    {
        const int previousId = lessonBox_->currentData().toInt();
        const QSignalBlocker blocker(lessonBox_);
        lessonBox_->clear();

        int restoreIndex = -1;
        for (const auto& entry : database_.getLessons()) {
            const auto& lesson = entry.second;
            const QString text =
                QStringLiteral("%1 · %2 · %3 · %4")
                    .arg(displayDate(lesson->getDate()),
                         toQString(lesson->getDiscipline()),
                         lessonTypeText(lesson->getType()),
                         toQString(lesson->getGroupNumber()));
            lessonBox_->addItem(text, lesson->getId());
            if (lesson->getId() == previousId) {
                restoreIndex = lessonBox_->count() - 1;
            }
        }
        if (restoreIndex >= 0) {
            lessonBox_->setCurrentIndex(restoreIndex);
        }
        fitComboViewWidth(lessonBox_);
    }

    buildStudentReport();
    buildGroupReport();
    buildLessonReport();
    buildSubjectReport();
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
        studentNotMarked_->setValue(QStringLiteral("0"));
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
        studentNotMarked_->setValue(QString::number(stats.notMarked));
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
            statusItem->setForeground(statusColor(status, marked));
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
        total.notMarked += stats.notMarked;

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
        groupTable_->setItem(row, 5,
                             makeItem(QString::number(stats.notMarked), Qt::AlignCenter));

        auto* percentItem =
            makeItem(percentText(stats.attendancePercent()), Qt::AlignCenter);
        if (stats.attendancePercent() < 60.0) {
            percentItem->setForeground(QColor(theme::absentUnexcused()));
        } else {
            percentItem->setForeground(QColor(theme::present()));
        }
        groupTable_->setItem(row, 6, percentItem);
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
        lessonNotMarked_->setValue(QStringLiteral("0"));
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
        int notMarked = 0;

        for (const auto& student : students) {
            const int row = lessonTable_->rowCount();
            lessonTable_->insertRow(row);

            const bool marked =
                database_.hasAttendance(student->getId(), lessonId);
            AttendanceStatus status = AttendanceStatus::Present;
            if (marked) {
                status = database_.getAttendanceStatus(student->getId(), lessonId);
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
            } else {
                ++notMarked;
            }

            lessonTable_->setItem(row, 0,
                                  makeItem(toQString(student->getFullName()),
                                           Qt::AlignLeft | Qt::AlignVCenter));

            auto* statusItem =
                makeItem(statusText(status, marked), Qt::AlignLeft | Qt::AlignVCenter);
            statusItem->setForeground(statusColor(status, marked));
            lessonTable_->setItem(row, 1, statusItem);
        }

        lessonStudents_->setValue(QString::number(students.size()));
        lessonPresent_->setValue(QString::number(present));
        lessonAbsent_->setValue(QString::number(excused + unexcused));
        lessonNotMarked_->setValue(QString::number(notMarked));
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

    auto* exportButton = ghostButton(QStringLiteral("Экспорт CSV"), page);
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
    subjectTable_->setColumnCount(7);
    subjectTable_->setHorizontalHeaderLabels(
        {QStringLiteral("ID"), QStringLiteral("ФИО"),
         QStringLiteral("Присут."), QStringLiteral("Уваж."),
         QStringLiteral("Неуваж."), QStringLiteral("Не отмечено"),
         QStringLiteral("Посещаемость")});
    configureTable(subjectTable_);
    {
        auto* header = subjectTable_->horizontalHeader();
        header->setSectionResizeMode(0, QHeaderView::Fixed);
        subjectTable_->setColumnWidth(0, 60);
        header->setSectionResizeMode(1, QHeaderView::Stretch);
        const int widths[] = {0, 0, 90, 80, 90, 110, 120};
        for (int column = 2; column < 7; ++column) {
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
        total.notMarked += stats.notMarked;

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
        subjectTable_->setItem(
            row, 5, makeItem(QString::number(stats.notMarked), Qt::AlignCenter));

        auto* percentItem =
            makeItem(percentText(stats.attendancePercent()), Qt::AlignCenter);
        if (stats.attendancePercent() < 60.0) {
            percentItem->setForeground(QColor(theme::absentUnexcused()));
        } else {
            percentItem->setForeground(QColor(theme::present()));
        }
        subjectTable_->setItem(row, 6, percentItem);
    }

    subjectStudents_->setValue(QString::number(students.size()));
    subjectLessons_->setValue(QString::number(lessons.size()));
    subjectPresent_->setValue(QString::number(total.present));
    subjectAbsent_->setValue(
        QString::number(total.excused + total.unexcused));
    subjectPercent_->setValue(percentText(total.attendancePercent()));
}

void ReportsPage::exportStudentCsv() {
    exportTableCsv(this, studentTable_, QStringLiteral("student_report.csv"));
}

void ReportsPage::exportGroupCsv() {
    exportTableCsv(this, groupTable_, QStringLiteral("group_report.csv"));
}

void ReportsPage::exportLessonCsv() {
    exportTableCsv(this, lessonTable_, QStringLiteral("lesson_report.csv"));
}

void ReportsPage::exportSubjectCsv() {
    exportTableCsv(this, subjectTable_, QStringLiteral("subject_report.csv"));
}

} // namespace attendance::gui
