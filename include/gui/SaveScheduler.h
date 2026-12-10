#pragma once

#include <QObject>
#include <QString>

class QTimer;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

// Coalesces many quick changes into one save.
// The timer restarts on every schedule(), so a burst of clicks
// writes the database once instead of on every click.
class SaveScheduler final : public QObject {
    Q_OBJECT

public:
    explicit SaveScheduler(DatabaseManager& database,
                           QObject* parent = nullptr);

    void schedule();
    void flush();
    bool hasPending() const noexcept;

signals:
    void saveFailed(const QString& message);

private:
    void saveNow();

    DatabaseManager& database_;
    QTimer* timer_ = nullptr;
    bool pending_ = false;
};

} // namespace attendance::gui
