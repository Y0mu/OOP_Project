#include "gui/SaveScheduler.h"

#include "core/Exceptions.h"
#include "database/DatabaseManager.h"

#include <QTimer>

namespace attendance::gui {
namespace {
constexpr int kSaveDelayMs = 350;
}

SaveScheduler::SaveScheduler(DatabaseManager& database, QObject* parent)
    : QObject(parent), database_(database) {
    timer_ = new QTimer(this);
    timer_->setSingleShot(true);
    timer_->setInterval(kSaveDelayMs);
    connect(timer_, &QTimer::timeout, this, &SaveScheduler::saveNow);
}

void SaveScheduler::schedule() {
    pending_ = true;
    timer_->start();
}

bool SaveScheduler::hasPending() const noexcept {
    return pending_;
}

void SaveScheduler::flush() {
    if (!pending_) {
        return;
    }
    timer_->stop();
    saveNow();
}

void SaveScheduler::saveNow() {
    pending_ = false;
    try {
        database_.save();
    } catch (const AppException& error) {
        // Keep it pending so the next flush tries again.
        pending_ = true;
        emit saveFailed(QString::fromStdString(error.what()));
    }
}

} // namespace attendance::gui
