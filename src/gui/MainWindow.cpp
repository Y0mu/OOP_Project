#include "gui/MainWindow.h"

#include "database/Database.h"
#include "gui/AttendancePage.h"
#include "gui/CrudPage.h"
#include "gui/Forms.h"
#include "gui/ReportPage.h"

#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <functional>

namespace attendance::gui {

namespace {

// Описание полей формы студента. Если s == nullptr, значит добавляем нового.
QVector<FormField> studentFields(const Student* s) {
    return {{QStringLiteral("ФИО"), s ? s->fullName : QString(), {}, {}},
            {QStringLiteral("Группа"), s ? s->group : QString(), {}, {}}};
}

// Поля формы преподавателя.
QVector<FormField> teacherFields(const Teacher* t) {
    return {{QStringLiteral("ФИО"), t ? t->fullName : QString(), {}, {}},
            {QStringLiteral("Кафедра"), t ? t->department : QString(), {}, {}},
            {QStringLiteral("Должность"), t ? t->position : QString(), {}, {}}};
}

// Поля формы занятия. Списки предметов, групп и преподавателей берём из базы.
QVector<FormField> lessonFields(const Database& db, const Lesson* l) {
    QStringList subjectNames;
    QStringList groupNames = db.groups();
    QStringList teacherNames;
    QStringList teacherIds;

    for (const Subject& s : db.subjects()) subjectNames.append(s.name);
    for (const Teacher& t : db.teachers()) {
        teacherNames.append(t.fullName);
        teacherIds.append(QString::number(t.id));
    }

    // Если у занятия преподаватель не назначен, добавляем такой пункт в список.
    if (l != nullptr && l->teacherId == 0) {
        teacherNames.prepend(QStringLiteral("— не назначен"));
        teacherIds.prepend(QStringLiteral("0"));
    }

    return {
        {QStringLiteral("Дата"),
         l ? l->date : QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd")), {}, {}},
        {QStringLiteral("Предмет"), l ? l->discipline : QString(), subjectNames, subjectNames},
        {QStringLiteral("Тема"), l ? l->topic : QString(), {}, {}},
        {QStringLiteral("Тип"), l ? toString(l->type) : QStringLiteral("lecture"),
         {QStringLiteral("Лекция"), QStringLiteral("Семинар"), QStringLiteral("Лабораторная")},
         {QStringLiteral("lecture"), QStringLiteral("seminar"), QStringLiteral("laboratory")}},
        {QStringLiteral("Группа"), l ? l->group : QString(), groupNames, groupNames},
        {QStringLiteral("Преподаватель"),
         l ? QString::number(l->teacherId)
           : (teacherIds.isEmpty() ? QString() : teacherIds.first()),
         teacherNames, teacherIds}};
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
    teachersPage_ = new CrudPage(QStringLiteral("Преподаватели"),
                                 {QStringLiteral("№"), QStringLiteral("ФИО"),
                                  QStringLiteral("Кафедра"), QStringLiteral("Должность")}, this);
    subjectsPage_ = new CrudPage(QStringLiteral("Предметы"),
                                 {QStringLiteral("№"), QStringLiteral("Название")}, this);
    lessonsPage_ = new CrudPage(
        QStringLiteral("Занятия"),
        {QStringLiteral("№"), QStringLiteral("Дата"), QStringLiteral("Предмет"),
         QStringLiteral("Тема"), QStringLiteral("Тип"), QStringLiteral("Группа"),
         QStringLiteral("Преподаватель")}, this);
    report_ = new ReportPage(database_, this);

    // Добавляем страницы в QStackedWidget в том же порядке, что и пункты меню.
    QVector<QWidget*> pages{attendance_, studentsPage_, teachersPage_,
                            subjectsPage_, lessonsPage_, report_};
    for (QWidget* page : pages) stack_->addWidget(page);

    const QStringList names{QStringLiteral("Посещаемость"), QStringLiteral("Студенты"),
                            QStringLiteral("Преподаватели"), QStringLiteral("Предметы"),
                            QStringLiteral("Занятия"), QStringLiteral("Отчёт")};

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

    // Кнопка «Создать занятие» в журнале вызывает этот метод.
    attendance_->onCreateLesson = [this]() { addLesson(true); };

    connectCrudPages();
    refreshAll();
}

void MainWindow::addLesson(bool fromAttendance) {
    // Без студентов, преподавателей и предметов занятие создать не из чего.
    if (database_.subjects().isEmpty() || database_.teachers().isEmpty() ||
        database_.groups().isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Недостаточно данных"),
                                 QStringLiteral("Сначала добавьте студентов, "
                                                "преподавателей и предметы."));
        return;
    }

    // Готовим поля формы и показываем её. Если нажали «Отмена», выходим.
    QVector<FormField> f = lessonFields(database_, nullptr);
    if (!runForm(this, QStringLiteral("Новое занятие"), f)) return;

    const int before = database_.lessons().size();
    if (!database_.addLesson(f[0].value, f[1].value, f[2].value,
                             lessonTypeFromString(f[3].value), f[4].value,
                             f[5].value.toInt())) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"), database_.lastError());
        return;
    }

    // Если добавляли из журнала, сразу показываем группу нового занятия.
    if (fromAttendance && database_.lessons().size() > before) {
        attendance_->showGroup(database_.lessons().last().group);
    }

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

    // --- Преподаватели ---
    teachersPage_->onAdd = [this]() {
        QVector<FormField> f = teacherFields(nullptr);
        if (runForm(this, QStringLiteral("Новый преподаватель"), f))
            apply(database_.addTeacher(f[0].value, f[1].value, f[2].value));
    };
    teachersPage_->onEdit = [this](int id) {
        const Teacher* t = database_.teacher(id);
        if (t == nullptr) return;
        QVector<FormField> f = teacherFields(t);
        if (runForm(this, QStringLiteral("Редактирование преподавателя"), f))
            apply(database_.updateTeacher(id, f[0].value, f[1].value, f[2].value));
    };
    teachersPage_->onRemove = [this](int id) {
        const Teacher* t = database_.teacher(id);
        if (t == nullptr) return;
        if (confirm(QStringLiteral("Удалить преподавателя «%1»?").arg(t->fullName)))
            apply(database_.removeTeacher(id));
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

    // --- Занятия ---
    lessonsPage_->onAdd = [this]() { addLesson(false); };
    lessonsPage_->onEdit = [this](int id) {
        const Lesson* l = database_.lesson(id);
        if (l == nullptr) return;
        QVector<FormField> f = lessonFields(database_, l);
        if (runForm(this, QStringLiteral("Редактирование занятия"), f))
            apply(database_.updateLesson(id, f[0].value, f[1].value, f[2].value,
                                         lessonTypeFromString(f[3].value), f[4].value,
                                         f[5].value.toInt()));
    };
    lessonsPage_->onRemove = [this](int id) {
        const Lesson* l = database_.lesson(id);
        if (l == nullptr) return;
        if (confirm(QStringLiteral("Удалить занятие «%1» (%2)?\nВсе его отметки будут удалены.")
                        .arg(l->discipline, l->date)))
            apply(database_.removeLesson(id));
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
    for (const Teacher& t : database_.teachers()) {
        fill(t.id, {QString::number(rows.size() + 1), t.fullName, t.department, t.position});
    }
    teachersPage_->setRows(rows, ids);

    rows.clear();
    ids.clear();
    for (const Subject& s : database_.subjects()) {
        fill(s.id, {QString::number(rows.size() + 1), s.name});
    }
    subjectsPage_->setRows(rows, ids);

    rows.clear();
    ids.clear();
    for (const Lesson& l : database_.lessons()) {
        const Teacher* teacher = database_.teacher(l.teacherId);
        fill(l.id, {QString::number(rows.size() + 1), l.date, l.discipline, l.topic,
                    toRussian(l.type), l.group,
                    teacher ? teacher->fullName : QStringLiteral("—")});
    }
    lessonsPage_->setRows(rows, ids);

    report_->refresh();
}

} // namespace attendance::gui