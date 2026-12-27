#include "gui/MainWindow.h"

#include "database/Database.h"
#include "gui/AttendancePage.h"
#include "gui/CrudPage.h"
#include "gui/Csv.h"
#include "gui/Forms.h"
#include "report/GroupReport.h"

#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include <functional>

namespace attendance::gui {

namespace {

// Описание полей формы студента. Если s == nullptr, значит добавляем нового.
QVector<FormField> studentFields(const Student* s) {
    return {{QStringLiteral("ФИО"), s ? s->fullName : QString(), {}, {}},
            {QStringLiteral("Группа"), s ? s->group : QString(), {}, {}}};
}

// Поля формы нового занятия. Списки предметов и групп берём из базы.
QVector<FormField> lessonFields(const Database& db) {
    QStringList subjectNames;
    QStringList groupNames = db.groups();
    for (const Subject& s : db.subjects()) subjectNames.append(s.name);

    return {
        {QStringLiteral("Дата"), QDate::currentDate().toString(QStringLiteral("dd.MM.yyyy")),
         {}, {}},
        {QStringLiteral("Предмет"), QString(), subjectNames, subjectNames},
        {QStringLiteral("Тип"), QStringLiteral("lecture"),
         {QStringLiteral("Лекция"), QStringLiteral("Семинар"), QStringLiteral("Лабораторная")},
         {QStringLiteral("lecture"), QStringLiteral("seminar"), QStringLiteral("laboratory")}},
        {QStringLiteral("Группа"), QString(), groupNames, groupNames}};
}

} // namespace

MainWindow::MainWindow(Database& database, QWidget* parent)
    : QMainWindow(parent), database_(database) {
    setWindowTitle(QStringLiteral("Учёт посещаемости учебных занятий"));
    setMinimumSize(960, 600);
    resize(1200, 760);

    QWidget* central = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Боковое меню слева.
    QFrame* sidebar = new QFrame(central);
    sidebar->setFixedWidth(210);
    sidebar->setStyleSheet(QStringLiteral(
        "QFrame { background: #FFFFFF; border-right: 1px solid #CBD2D8; }"));
    QVBoxLayout* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(0, 10, 0, 10);
    sidebarLayout->setSpacing(0);
    layout->addWidget(sidebar);

    // Справа — страницы, между которыми переключает меню.
    stack_ = new QStackedWidget(central);
    layout->addWidget(stack_, 1);
    setCentralWidget(central);

    // Создаём все страницы.
    attendance_ = new AttendancePage(database_, this);
    studentsPage_ = new CrudPage(QStringLiteral("Студенты"),
                                 {QStringLiteral("№"), QStringLiteral("ФИО"),
                                  QStringLiteral("Группа")}, this);
    subjectsPage_ = new CrudPage(QStringLiteral("Предметы"),
                                 {QStringLiteral("№"), QStringLiteral("Название")}, this);

    // Добавляем страницы в QStackedWidget в том же порядке, что и пункты меню.
    QVector<QWidget*> pages{attendance_, studentsPage_, subjectsPage_};
    for (QWidget* page : pages) stack_->addWidget(page);

    const QStringList names{QStringLiteral("Посещаемость"), QStringLiteral("Студенты"),
                            QStringLiteral("Предметы")};

    for (int index = 0; index < names.size(); ++index) {
        QPushButton* button = new QPushButton(names[index], sidebar);
        button->setObjectName("Nav");
        button->setCheckable(true);
        sidebarLayout->addWidget(button);

        connect(button, &QPushButton::clicked, this, [this, index]() {
            refreshAll();
            stack_->setCurrentIndex(index);
            for (int other = 0; other < navButtons_.size(); ++other)
                navButtons_[other]->setChecked(other == index);
        });
        navButtons_.append(button);
    }
    sidebarLayout->addStretch();
    navButtons_.first()->setChecked(true);

    // Кнопки в журнале вызывают эти методы.
    attendance_->onCreateLesson = [this]() { addLesson(); };
    attendance_->onReport = [this](const QString& group, const QString& subject) {
        showReport(group, subject);
    };

    connectCrudPages();
    refreshAll();
}

void MainWindow::showReport(const QString& group, const QString& subject) {
    if (group.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Отчёт"),
                                 QStringLiteral("Нет данных для отчёта."));
        return;
    }
    if (subject.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Отчёт"),
                                 QStringLiteral("Выберите предмет."));
        return;
    }

    // Таблица нужна только для выгрузки: на экран её не показываем.
    const QVector<GroupReportRow> rows = buildGroupReport(database_, group, subject);
    QTableWidget table;
    table.setColumnCount(6);
    table.setHorizontalHeaderLabels(
        {QStringLiteral("ФИО"), QStringLiteral("Всего занятий"),
         QStringLiteral("Присутствовал"), QStringLiteral("Отсутствовал без причины"),
         QStringLiteral("Отсутствовал по уважительной причине"),
         QStringLiteral("Посещаемость")});
    table.setRowCount(rows.size());
    for (int row = 0; row < rows.size(); ++row) {
        const GroupReportRow& entry = rows[row];
        const QStringList values{
            entry.student.fullName,
            QString::number(entry.stats.lessons),
            QString::number(entry.stats.present),
            QString::number(entry.stats.unexcused),
            QString::number(entry.stats.excused),
            QString::number(entry.stats.percent(), 'f', 2) + QStringLiteral(" %")};
        for (int column = 0; column < values.size(); ++column) {
            table.setItem(row, column, new QTableWidgetItem(values[column]));
        }
    }

    exportTableCsv(this, &table, QStringLiteral("report_%1_%2.csv").arg(group, subject));
}

void MainWindow::addLesson() {
    // Без студентов и предметов занятие создать не из чего.
    if (database_.subjects().isEmpty() || database_.groups().isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Недостаточно данных"),
                                 QStringLiteral("Сначала добавьте студентов и предметы."));
        return;
    }

    // Готовим поля формы и показываем её. Если нажали «Отмена», выходим.
    QVector<FormField> f = lessonFields(database_);
    if (!runForm(this, QStringLiteral("Новое занятие"), f)) return;

    if (!database_.addLesson(f[0].value, f[1].value, lessonTypeFromString(f[2].value),
                             f[3].value)) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"), database_.lastError());
        return;
    }

    // Сразу показываем группу нового занятия.
    attendance_->showGroup(database_.lessons().last().group);

    refreshAll();
}

void MainWindow::apply(bool ok) {
    // Если база вернула false, показываем причину из lastError().
    if (!ok) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"), database_.lastError());
        return;
    }
    refreshAll();
}

bool MainWindow::confirm(const QString& text) {
    return QMessageBox::question(this, QStringLiteral("Подтверждение"), text) ==
           QMessageBox::Yes;
}

void MainWindow::connectCrudPages() {
    // Здесь объясняем кнопкам справочников, что им делать.
    // Сами страницы про базу ничего не знают — они только вызывают колбэки.

    // --- Студенты ---
    studentsPage_->onAdd = [this]() {
        QVector<FormField> f = studentFields(nullptr);
        if (runForm(this, QStringLiteral("Новый студент"), f))
            apply(database_.addStudent(f[0].value, f[1].value));
    };
    studentsPage_->onEdit = [this](int id) {
        const Student* s = database_.student(id);
        if (s == nullptr) return;
        QVector<FormField> f = studentFields(s);
        if (runForm(this, QStringLiteral("Редактирование студента"), f))
            apply(database_.updateStudent(id, f[0].value, f[1].value));
    };
    studentsPage_->onRemove = [this](int id) {
        const Student* s = database_.student(id);
        if (s == nullptr) return;
        if (confirm(QStringLiteral("Удалить студента «%1»?\nВсе его отметки будут удалены.")
                        .arg(s->fullName)))
            apply(database_.removeStudent(id));
    };

    // --- Предметы ---
    subjectsPage_->onAdd = [this]() {
        QVector<FormField> f{{QStringLiteral("Название"), QString(), {}, {}}};
        if (runForm(this, QStringLiteral("Новый предмет"), f))
            apply(database_.addSubject(f[0].value));
    };
    subjectsPage_->onEdit = [this](int id) {
        const Subject* s = database_.subject(id);
        if (s == nullptr) return;
        QVector<FormField> f{{QStringLiteral("Название"), s->name, {}, {}}};
        if (runForm(this, QStringLiteral("Редактирование предмета"), f))
            apply(database_.updateSubject(id, f[0].value));
    };
    subjectsPage_->onRemove = [this](int id) {
        const Subject* s = database_.subject(id);
        if (s == nullptr) return;
        if (confirm(QStringLiteral("Удалить предмет «%1»?").arg(s->name)))
            apply(database_.removeSubject(id));
    };

}

void MainWindow::refreshAll() {
    // Заново заполняем все таблицы данными из базы.

    attendance_->refresh();

    QVector<QStringList> rows;
    QVector<int> ids;

    // Небольшая помощница: добавляет строку и её id в два вектора.
    const std::function<void(int, const QStringList&)> fill =
        [&rows, &ids](int id, const QStringList& row) {
            rows.append(row);
            ids.append(id);
        };

    for (const Student& s : database_.students()) {
        fill(s.id, {QString::number(rows.size() + 1), s.fullName, s.group});
    }
    studentsPage_->setRows(rows, ids);

    rows.clear();
    ids.clear();
    for (const Subject& s : database_.subjects()) {
        fill(s.id, {QString::number(rows.size() + 1), s.name});
    }
    subjectsPage_->setRows(rows, ids);
}

} // namespace attendance::gui