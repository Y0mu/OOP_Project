#pragma once

#include <QObject>
#include <QString>

class QTimer;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

/// @brief Coalesces many quick changes into one save.
///
/// The timer restarts on every schedule(), so a burst of clicks writes
/// the database once instead of on every click.
class SaveScheduler final : public QObject {
    Q_OBJECT

public:
    /// @brief Creates a scheduler for the database.
    /// @param database Database to save.
    /// @param parent Qt parent object.
    explicit SaveScheduler(DatabaseManager& database,
                           QObject* parent = nullptr);

    /// @brief Requests a save after a short delay.
    void schedule();
    /// @brief Saves pending changes right now and stops the timer.
    void flush();
    /// @return True when there are unsaved changes.
    bool hasPending() const noexcept;

signals:
    /// @brief Emitted when the database could not be saved.
    /// @param message Error text.
    void saveFailed(const QString& message);

private:
    void saveNow();

    DatabaseManager& database_;
    QTimer* timer_ = nullptr;
    bool pending_ = false;
};

} // namespace attendance::gui
