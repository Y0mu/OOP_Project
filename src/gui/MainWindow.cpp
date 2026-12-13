#include "gui/MainWindow.h"

#include "database/DatabaseManager.h"
#include "gui/AttendanceDialogs.h"
#include "gui/AttendancePage.h"
#include "gui/LessonsPage.h"
#include "gui/ReportsPage.h"
#include "gui/StudentsPage.h"
#include "gui/SubjectsPage.h"
#include "gui/TeachersPage.h"
#include "gui/Theme.h"
#include "gui/Widgets.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace attendance::gui {

MainWindow::MainWindow(DatabaseManager& database, QWidget* parent)
    : QMainWindow(parent), database_(database) {
    setWindowTitle(QStringLiteral("Учёт посещаемости учебных занятий"));
    setMinimumSize(1100, 720);
    resize(1360, 860);

    auto* central = new QWidget(this);
    auto* layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    buildSidebar();
    layout->addWidget(sidebar_);

    stack_ = new QStackedWidget(central);
    layout->addWidget(stack_, 1);

    buildPages();
    setCentralWidget(central);

    switchTo(0);

    // Last chance to write pending changes when the app quits.
    connect(qApp, &QCoreApplication::aboutToQuit, this, [this]() {
        if (attendancePage_ != nullptr) {
            attendancePage_->flushSaves();
        }
    });
}

void MainWindow::buildSidebar() {
    auto* sidebar = new QFrame(this);
    sidebar->setObjectName("Sidebar");
    sidebar->setFixedWidth(248);
    sidebar->setFrameShape(QFrame::NoFrame);
    sidebar_ = sidebar;

    auto* layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(0, 22, 0, 18);
    layout->setSpacing(4);

    auto* appTitle = new QLabel(QStringLiteral("Отметка посещаемости"), sidebar);
    appTitle->setObjectName("AppTitle");
    appTitle->setContentsMargins(18, 0, 18, 0);
    layout->addWidget(appTitle);
    layout->addSpacing(18);

    const QVector<QString> titlesList = {
        QStringLiteral("Посещаемость занятий"),
        QStringLiteral("Студенты"),
        QStringLiteral("Преподаватели"),
        QStringLiteral("Предметы"),
        QStringLiteral("Занятия"),
        QStringLiteral("Отчёты")};

    auto* group = new QButtonGroup(sidebar);
    group->setExclusive(true);

    for (int index = 0; index < titlesList.size(); ++index) {
        auto* button = new QPushButton(titlesList[index], sidebar);
        button->setObjectName("NavButton");
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(40);
        group->addButton(button, index);
        navButtons_.append(button);
        layout->addWidget(button);

        connect(button, &QPushButton::clicked, this,
                [this, index]() { switchTo(index); });
    }

    layout->addStretch();
}

void MainWindow::buildPages() {
    auto* attendancePage = new AttendancePage(database_, this);
    attendancePage_ = attendancePage;
    auto* studentsPage = new StudentsPage(database_, this);
    auto* teachersPage = new TeachersPage(database_, this);
    auto* subjectsPage = new SubjectsPage(database_, this);
    auto* lessonsPage = new LessonsPage(database_, this);
    auto* reportsPage = new ReportsPage(database_, this);
    reportsPage_ = reportsPage;

    stack_->addWidget(attendancePage);
    stack_->addWidget(studentsPage);
    stack_->addWidget(teachersPage);
    stack_->addWidget(subjectsPage);
    stack_->addWidget(lessonsPage);
    stack_->addWidget(reportsPage);

    refreshers_ = {
        [attendancePage]() { attendancePage->refresh(); },
        [studentsPage]() { studentsPage->refresh(); },
        [teachersPage]() { teachersPage->refresh(); },
        [subjectsPage]() { subjectsPage->refresh(); },
        [lessonsPage]() { lessonsPage->refresh(); },
        [reportsPage]() { reportsPage->refresh(); }};

    // Any change updates the sidebar counters.
    // Other pages reload when opened,
    // so the UI does not jump while marking.
    connect(attendancePage, &AttendancePage::dataChanged, this,
            &MainWindow::updateCounters);
    connect(studentsPage, &StudentsPage::dataChanged, this,
            &MainWindow::updateCounters);
    connect(teachersPage, &TeachersPage::dataChanged, this,
            &MainWindow::updateCounters);
    connect(subjectsPage, &SubjectsPage::dataChanged, this,
            &MainWindow::updateCounters);
    connect(lessonsPage, &LessonsPage::dataChanged, this,
            &MainWindow::updateCounters);

    updateCounters();
}

void MainWindow::switchTo(int index) {
    if (index < 0 || index >= refreshers_.size()) {
        return;
    }

    // Save pending attendance changes before showing another page.
    if (attendancePage_ != nullptr) {
        attendancePage_->flushSaves();
    }

    // Do not rebuild the page that is already visible.
    if (stack_->currentIndex() != index) {
        refreshers_[index]();
        stack_->setCurrentIndex(index);
    }

    if (index < navButtons_.size()) {
        navButtons_[index]->setChecked(true);
    }
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (attendancePage_ != nullptr) {
        attendancePage_->flushSaves();
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::updateCounters() {
    if (navButtons_.size() < 6) {
        return;
    }

    navButtons_[1]->setText(
        QStringLiteral("Студенты  ·  %1").arg(database_.studentCount()));
    navButtons_[2]->setText(
        QStringLiteral("Преподаватели  ·  %1").arg(database_.teacherCount()));
    navButtons_[3]->setText(
        QStringLiteral("Предметы  ·  %1").arg(database_.subjectCount()));
    navButtons_[4]->setText(
        QStringLiteral("Занятия  ·  %1").arg(database_.lessonCount()));
}

void MainWindow::captureScreens(const QString& directory) {
    QDir().mkpath(directory);

    const QStringList names = {QStringLiteral("01_attendance"),
                               QStringLiteral("02_students"),
                               QStringLiteral("03_teachers"),
                               QStringLiteral("04_subjects"),
                               QStringLiteral("05_lessons"),
                               QStringLiteral("06_reports")};

    for (int index = 0; index < names.size(); ++index) {
        switchTo(index);
        QApplication::processEvents();
        QApplication::processEvents();
        grab().save(QStringLiteral("%1/%2.png").arg(directory, names[index]));
    }

    // Extra report tabs.
    if (reportsPage_ != nullptr) {
        switchTo(5);
        const QStringList reportTabs = {QStringLiteral("06_reports"),
                                        QStringLiteral("07_reports_group"),
                                        QStringLiteral("08_reports_lesson"),
                                        QStringLiteral("10_reports_subject"),
                                        QStringLiteral("11_reports_statement")};
        for (int tab = 0; tab < reportTabs.size(); ++tab) {
            reportsPage_->showTab(tab);
            QApplication::processEvents();
            QApplication::processEvents();
            grab().save(
                QStringLiteral("%1/%2.png").arg(directory, reportTabs[tab]));
        }
        reportsPage_->showTab(0);
    }

    // Screenshot the form only if the DB has data,
    // else the dialog would show a modal warning.
    if (database_.studentCount() > 0 && database_.teacherCount() > 0 &&
        database_.subjectCount() > 0) {
        CreateAttendanceDialog dialog(database_, this);
        dialog.resize(dialog.sizeHint());
        dialog.show();
        QApplication::processEvents();
        dialog.grab().save(
            QStringLiteral("%1/09_create_attendance.png").arg(directory));
        dialog.close();
    }

    switchTo(0);
}

} // namespace attendance::gui
