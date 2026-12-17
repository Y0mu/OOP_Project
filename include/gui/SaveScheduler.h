#pragma once

#include <QObject>
#include <QString>

class QTimer;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

/// @brief Объединяет много быстрых изменений в одно сохранение.
///
/// Таймер перезапускается при каждом schedule(), поэтому серия кликов
/// записывает базу один раз, а не на каждый клик.
class SaveScheduler final : public QObject {
    Q_OBJECT

public:
    /// @brief Создаёт планировщик для базы данных.
    /// @param database База данных для сохранения.
    /// @param parent Родительский объект Qt.
    explicit SaveScheduler(DatabaseManager& database,
                           QObject* parent = nullptr);

    /// @brief Запрашивает сохранение через небольшую задержку.
    void schedule();
    /// @brief Сразу сохраняет отложенные изменения и останавливает таймер.
    void flush();
    /// @return true, если есть несохранённые изменения.
    bool hasPending() const noexcept;

signals:
    /// @brief Испускается, если базу данных не удалось сохранить.
    /// @param message Текст ошибки.
    void saveFailed(const QString& message);

private:
    void saveNow();

    DatabaseManager& database_;
    QTimer* timer_ = nullptr;
    bool pending_ = false;
};

} // namespace attendance::gui
