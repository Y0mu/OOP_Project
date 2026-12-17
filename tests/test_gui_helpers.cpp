#include <QtTest/QtTest>

#include "database/DatabaseManager.h"
#include "gui/GuiHelpers.h"
#include "gui/Theme.h"
#include "storage/IDataStorage.h"

#include <memory>

using namespace attendance;
using namespace attendance::gui;

namespace {

class MemoryStorage final : public IDataStorage {
public:
    bool exists() const override {
        return saved;
    }

    DatabaseSnapshot load() const override {
        return DatabaseSnapshot{};
    }

    void save(const DatabaseSnapshot&) const override {
        saved = true;
    }

    mutable bool saved = false;
};

} // namespace

class TestGuiHelpers : public QObject {
    Q_OBJECT

private slots:
    void init();

    void stringConversions();
    void dateHelpers();
    void groupsFromStudents();
    void statusColorsAndTexts();
    void saveSuccessDoesNotWarn();
};

void TestGuiHelpers::init() {
    DatabaseManager::getInstance().clear();
}

void TestGuiHelpers::stringConversions() {
    QCOMPARE(toQString("Привет"), QStringLiteral("Привет"));
    QCOMPARE(toStdString(QStringLiteral("Привет")), std::string("Привет"));
}

void TestGuiHelpers::dateHelpers() {
    QCOMPARE(parseDate("2026-12-08"), QDate(2026, 12, 8));
    QCOMPARE(parseDate("bad date"), QDate::currentDate());
    QCOMPARE(displayDate("2026-12-08"), QStringLiteral("08.12.2026"));
    QCOMPARE(displayShortDate("2026-12-08"), QStringLiteral("08.12"));
    QCOMPARE(displayDate("bad date"), QDate::currentDate().toString(QStringLiteral("dd.MM.yyyy")));
}

void TestGuiHelpers::groupsFromStudents() {
    auto& database = DatabaseManager::getInstance();
    database.addStudent("Иванов Иван Иванович", "25943");
    database.addStudent("Петров Пётр Петрович", "25942");
    database.addStudent("Сидоров Сидор Сидорович", "25943");

    const QStringList groups = collectGroups(database);
    QCOMPARE(groups.size(), 2);
    QCOMPARE(groups.at(0), QStringLiteral("25942"));
    QCOMPARE(groups.at(1), QStringLiteral("25943"));
}

void TestGuiHelpers::statusColorsAndTexts() {
    QCOMPARE(statusColor(AttendanceStatus::Present, false),
             QColor(theme::notMarked()));
    QCOMPARE(statusColor(AttendanceStatus::Present, true),
             QColor(theme::present()));
    QCOMPARE(statusColor(AttendanceStatus::AbsentExcused, true),
             QColor(theme::absentExcused()));
    QCOMPARE(statusColor(AttendanceStatus::AbsentUnexcused, true),
             QColor(theme::absentUnexcused()));
    QCOMPARE(statusColor(static_cast<AttendanceStatus>(99), true),
             QColor(theme::notMarked()));

    QCOMPARE(statusText(AttendanceStatus::Present, false),
             QStringLiteral("Не отмечен"));
    QCOMPARE(statusText(AttendanceStatus::Present, true),
             QStringLiteral("Присутствовал"));
    QCOMPARE(statusText(AttendanceStatus::AbsentExcused, true),
             QStringLiteral("Отсутствовал (уважительная причина)"));
    QCOMPARE(statusText(AttendanceStatus::AbsentUnexcused, true),
             QStringLiteral("Отсутствовал (неуважительная причина)"));

    QCOMPARE(lessonTypeText(LessonType::Lecture), QStringLiteral("Лекция"));
    QCOMPARE(lessonTypeText(LessonType::Seminar), QStringLiteral("Семинар"));
    QCOMPARE(lessonTypeText(LessonType::Laboratory), QStringLiteral("Лабораторная"));

    QCOMPARE(percentText(66.666), QStringLiteral("66.67 %"));
    QCOMPARE(percentText(0.0), QStringLiteral("0.00 %"));
}

void TestGuiHelpers::saveSuccessDoesNotWarn() {
    auto storage = std::make_unique<MemoryStorage>();
    MemoryStorage* raw = storage.get();
    auto& database = DatabaseManager::getInstance();
    database.setStorage(std::move(storage));

    // A successful save returns true and shows no message box.
    QVERIFY(saveDatabaseOrWarn(database, nullptr));
    QVERIFY(raw->saved);
}

QTEST_GUILESS_MAIN(TestGuiHelpers)
#include "test_gui_helpers.moc"
