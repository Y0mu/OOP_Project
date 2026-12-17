#include <QtTest/QtTest>

#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "gui/SaveScheduler.h"
#include "storage/IDataStorage.h"

#include <memory>

using namespace attendance;

namespace {

class CountingStorage final : public IDataStorage {
public:
    bool exists() const override {
        return saved;
    }

    DatabaseSnapshot load() const override {
        return DatabaseSnapshot{};
    }

    void save(const DatabaseSnapshot&) const override {
        if (failing) {
            throw StorageException("disk is full");
        }
        ++saves;
        saved = true;
    }

    mutable int saves = 0;
    mutable bool saved = false;
    bool failing = false;
};

} // namespace

class TestScheduler : public QObject {
    Q_OBJECT

private slots:
    void init();

    void batchesRapidSchedules();
    void timerSavesAfterDelay();
    void keepsPendingOnFailure();

private:
    CountingStorage* storage_ = nullptr;
};

void TestScheduler::init() {
    auto& database = DatabaseManager::getInstance();
    database.clear();

    auto storage = std::make_unique<CountingStorage>();
    storage_ = storage.get();
    database.setStorage(std::move(storage));
}

void TestScheduler::batchesRapidSchedules() {
    auto& database = DatabaseManager::getInstance();
    gui::SaveScheduler scheduler(database);

    QVERIFY(!scheduler.hasPending());
    scheduler.flush();
    QCOMPARE(storage_->saves, 0);

    // Several quick clicks are saved once.
    scheduler.schedule();
    scheduler.schedule();
    scheduler.schedule();
    QVERIFY(scheduler.hasPending());
    QCOMPARE(storage_->saves, 0);

    scheduler.flush();
    QCOMPARE(storage_->saves, 1);
    QVERIFY(!scheduler.hasPending());

    scheduler.flush();
    QCOMPARE(storage_->saves, 1);
}

void TestScheduler::timerSavesAfterDelay() {
    auto& database = DatabaseManager::getInstance();
    gui::SaveScheduler scheduler(database);
    QSignalSpy failed(&scheduler, &gui::SaveScheduler::saveFailed);

    scheduler.schedule();
    QTest::qWait(100);
    QCOMPARE(storage_->saves, 0);
    QVERIFY(scheduler.hasPending());

    QTRY_COMPARE_WITH_TIMEOUT(storage_->saves, 1, 2000);
    QVERIFY(!scheduler.hasPending());
    QCOMPARE(failed.count(), 0);
}

void TestScheduler::keepsPendingOnFailure() {
    auto& database = DatabaseManager::getInstance();
    gui::SaveScheduler scheduler(database);
    QSignalSpy failed(&scheduler, &gui::SaveScheduler::saveFailed);

    storage_->failing = true;
    scheduler.schedule();
    scheduler.flush();

    QCOMPARE(failed.count(), 1);
    QVERIFY(failed.first().first().toString().contains(QStringLiteral("disk is full")));
    QVERIFY(scheduler.hasPending());
    QCOMPARE(storage_->saves, 0);

    // The next try saves the pending changes.
    storage_->failing = false;
    scheduler.flush();
    QVERIFY(!scheduler.hasPending());
    QCOMPARE(storage_->saves, 1);
    QCOMPARE(failed.count(), 1);
}

QTEST_GUILESS_MAIN(TestScheduler)
#include "test_scheduler.moc"
