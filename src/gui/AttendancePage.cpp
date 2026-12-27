#include "gui/AttendancePage.h"

#include "gui/Theme.h"

#include <QComboBox>
#include <QDate>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace attendance::gui {

AttendancePage::AttendancePage(Database& database, QWidget* parent)
    : QWidget(parent), database_(database) {
    setObjectName("Page");

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(10);

    QLabel* title = new QLabel(QStringLiteral("Посещаемость занятий"), this);
    title->setObjectName("Title");
    root->addWidget(title);

    // Верхняя строка: выбор группы и предмета, кнопки отчёта и создания занятия.
    QHBoxLayout* filters = new QHBoxLayout();

    filters->addWidget(new QLabel(QStringLiteral("Группа:"), this));
    groupBox_ = new QComboBox(this);
    groupBox_->setMinimumWidth(140);
    filters->addWidget(groupBox_);

    filters->addSpacing(12);

    filters->addWidget(new QLabel(QStringLiteral("Предмет:"), this));
    subjectBox_ = new QComboBox(this);
    subjectBox_->setMinimumWidth(240);
    filters->addWidget(subjectBox_);

    filters->addStretch();

    // Обычная (белая) кнопка отчёта стоит рядом с зелёной кнопкой создания занятия.
    QPushButton* reportButton = new QPushButton(QStringLiteral("Отчёт"), this);
    filters->addWidget(reportButton);

    QPushButton* createLessonButton = new QPushButton(QStringLiteral("Создать занятие"), this);
    createLessonButton->setObjectName("Primary");
    filters->addWidget(createLessonButton);

    root->addLayout(filters);

    QLabel* legend = new QLabel(QStringLiteral(
        "Клик по клетке меняет статус: ✓ — присутствовал, Н — неуважительная причина, "
        "У — уважительная причина."), this);
    legend->setStyleSheet(QStringLiteral("color: #6B747C;"));
    root->addWidget(legend);

    // Таблица: строки — студенты, столбцы — занятия.
    table_ = new QTableWidget(this);
    table_->setSelectionMode(QAbstractItemView::NoSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->setVisible(false);
    table_->verticalHeader()->setDefaultSectionSize(32);
    table_->horizontalHeader()->setFixedHeight(62);
    table_->horizontalHeader()->setDefaultSectionSize(120);
    root->addWidget(table_, 1);

    summary_ = new QLabel(this);
    root->addWidget(summary_);

    connect(groupBox_, &QComboBox::currentIndexChanged, this, [this](int) { refresh(); });
    connect(subjectBox_, &QComboBox::currentIndexChanged, this, [this](int) { updateTable(); });

    // Кнопки не знают, что делать: они просто вызывают колбэки, которые задал MainWindow.
    connect(createLessonButton, &QPushButton::clicked, this, [this]() {
        if (onCreateLesson) onCreateLesson();
    });
    connect(reportButton, &QPushButton::clicked, this, [this]() {
        if (onReport)
            onReport(groupBox_->currentData().toString(), subjectBox_->currentData().toString());
    });

    connect(table_, &QTableWidget::cellClicked, this, &AttendancePage::onCellClicked);

    refresh();
}

void AttendancePage::showGroup(const QString& group) {
    // QSignalBlocker не даёт спискам вызвать refresh() лишний раз во время настройки.
    const QSignalBlocker groupBlocker(groupBox_);
    const QSignalBlocker subjectBlocker(subjectBox_);

    const int index = groupBox_->findData(group);
    if (index >= 0) groupBox_->setCurrentIndex(index);
    subjectBox_->setCurrentIndex(0);

    refresh();
}

void AttendancePage::refresh() {
    const QString previousGroup = groupBox_->currentData().toString();
    const QString previousSubject = subjectBox_->currentData().toString();

    // Обновляем список групп, стараясь оставить выбранной прежнюю группу.
    {
        const QSignalBlocker blocker(groupBox_);
        groupBox_->clear();
        for (const QString& group : database_.groups()) groupBox_->addItem(group, group);

        const int index = groupBox_->findData(previousGroup);
        groupBox_->setCurrentIndex(index >= 0 ? index : (groupBox_->count() > 0 ? 0 : -1));
    }

    // Список предметов зависит от выбранной группы.
    {
        const QSignalBlocker blocker(subjectBox_);
        subjectBox_->clear();
        subjectBox_->addItem(QStringLiteral("Все предметы"), QString());

        const QString group = groupBox_->currentData().toString();
        QStringList subjects;
        for (const Lesson& lesson : database_.lessons()) {
            if (lesson.group == group && !subjects.contains(lesson.discipline))
                subjects.append(lesson.discipline);
        }
        subjects.sort();
        for (const QString& subject : subjects) subjectBox_->addItem(subject, subject);

        const int index = subjectBox_->findData(previousSubject);
        subjectBox_->setCurrentIndex(index >= 0 ? index : 0);
    }

    updateTable();
}

void AttendancePage::updateTable() {
    const QString group = groupBox_->currentData().toString();
    const QString subject = subjectBox_->currentData().toString();

    // Собираем студентов выбранной группы.
    students_.clear();
    for (const Student& student : database_.students()) {
        if (student.group == group) students_.append(student);
    }

    // Собираем занятия группы, при необходимости только по выбранному предмету.
    lessons_.clear();
    for (const Lesson& lesson : database_.lessons()) {
        if (lesson.group == group && (subject.isEmpty() || lesson.discipline == subject))
            lessons_.append(lesson);
    }
    std::sort(lessons_.begin(), lessons_.end(), [](const Lesson& left, const Lesson& right) {
        if (left.date != right.date) return left.date < right.date;
        return left.id < right.id;
    });

    const QSignalBlocker blocker(table_);
    table_->clear();

    if (group.isEmpty()) {
        table_->setRowCount(0);
        table_->setColumnCount(0);
        summary_->setText(QStringLiteral("Нет данных"));
        return;
    }

    // Первый столбец — ФИО студента, дальше по одному столбцу на каждое занятие.
    table_->setColumnCount(lessons_.size() + 1);
    QStringList headers{QStringLiteral("Студент")};
    for (const Lesson& lesson : lessons_) {
        const QDate date = QDate::fromString(lesson.date, QStringLiteral("yyyy-MM-dd"));
        headers.append(QStringLiteral("%1\n%2\n%3")
                           .arg(date.toString(QStringLiteral("dd.MM.yyyy")), lesson.discipline,
                                toRussian(lesson.type)));
    }
    table_->setHorizontalHeaderLabels(headers);
    table_->setColumnWidth(0, 260);
    for (int column = 1; column < table_->columnCount(); ++column) {
        table_->setColumnWidth(column, 120);
    }

    table_->setRowCount(students_.size());
    for (int row = 0; row < students_.size(); ++row) {
        table_->setItem(row, 0, new QTableWidgetItem(students_[row].fullName));
        for (int column = 1; column < table_->columnCount(); ++column) paintCell(row, column);
    }

    updateSummary();
}

void AttendancePage::paintCell(int row, int column) {
    const Student& student = students_[row];
    const Lesson& lesson = lessons_[column - 1];

    QTableWidgetItem* item = table_->item(row, column);
    if (item == nullptr) {
        item = new QTableWidgetItem();
        item->setTextAlignment(Qt::AlignCenter);
        table_->setItem(row, column, item);
    }

    // Отметки нет — клетка пустая и белая.
    if (!database_.hasAttendance(student.id, lesson.id)) {
        item->setText(QString());
        item->setBackground(QColor(theme::notMarked()));
        item->setForeground(QColor(QStringLiteral("#2C3238")));
        item->setToolTip(QStringLiteral("Не отмечен"));
        return;
    }

    // Отметка есть — выбираем цвет и букву по статусу.
    const AttendanceStatus status = database_.attendanceStatus(student.id, lesson.id);
    if (status == AttendanceStatus::Present) {
        item->setText(QStringLiteral("✓"));
        item->setBackground(QColor(theme::present()));
    } else if (status == AttendanceStatus::AbsentExcused) {
        item->setText(QStringLiteral("У"));
        item->setBackground(QColor(theme::absentExcused()));
    } else {
        item->setText(QStringLiteral("Н"));
        item->setBackground(QColor(theme::absentUnexcused()));
    }

    item->setForeground(Qt::white);
    item->setToolTip(toRussian(status));
}

void AttendancePage::onCellClicked(int row, int column) {
    // Клик по заголовку или мимо клетки с занятием ничего не делает.
    if (row < 0 || row >= students_.size() || column < 1 || column - 1 >= lessons_.size()) return;

    const Student& student = students_[row];
    const Lesson& lesson = lessons_[column - 1];

    // Статусы переключаются по кругу:
    // нет отметки -> присутствовал -> неуважительная -> уважительная -> нет отметки.
    bool ok = true;
    if (!database_.hasAttendance(student.id, lesson.id)) {
        ok = database_.setAttendance(student.id, lesson.id, AttendanceStatus::Present);
    } else {
        const AttendanceStatus status = database_.attendanceStatus(student.id, lesson.id);
        if (status == AttendanceStatus::Present) {
            ok = database_.setAttendance(student.id, lesson.id,
                                         AttendanceStatus::AbsentUnexcused);
        } else if (status == AttendanceStatus::AbsentUnexcused) {
            ok = database_.setAttendance(student.id, lesson.id,
                                         AttendanceStatus::AbsentExcused);
        } else {
            ok = database_.removeAttendance(student.id, lesson.id);
        }
    }

    if (!ok) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"), database_.lastError());
        return;
    }

    paintCell(row, column);
    updateSummary();
}

void AttendancePage::updateSummary() {
    // Считаем, сколько клеток уже отмечено.
    int marked = 0;
    for (const Student& student : students_) {
        for (const Lesson& lesson : lessons_) {
            if (database_.hasAttendance(student.id, lesson.id)) ++marked;
        }
    }

    summary_->setText(QStringLiteral("Студентов: %1   Занятий: %2   Отмечено: %3")
                          .arg(students_.size()).arg(lessons_.size()).arg(marked));
}

} // namespace attendance::gui