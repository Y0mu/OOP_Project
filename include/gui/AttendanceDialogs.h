#pragma once

#include "domain/Enums.h"
#include "gui/AttendanceGridWidget.h"

#include <QDialog>
#include <QHash>
#include <QVector>

class QComboBox;
class QDateEdit;
class QLineEdit;
class QSpinBox;

namespace attendance {
class DatabaseManager;
}

namespace attendance::gui {

/// @brief Диалог «Создание посещаемости», как в университетской системе.
///
/// Позволяет выбрать предмет, группу, тип, преподавателя, дату и тему
/// или импортировать занятия из недельного расписания.
class CreateAttendanceDialog final : public QDialog {
    Q_OBJECT

public:
    /// @brief Создаёт диалог для базы данных.
    explicit CreateAttendanceDialog(DatabaseManager& database,
                                    QWidget* parent = nullptr);

    /// @return ID созданного занятия или ноль, если ничего не создано.
    int createdLessonId() const noexcept { return createdLessonId_; }

private:
    void submit();
    void importFromSchedule();
    void fillReferenceData();
    LessonType selectedType() const;

    DatabaseManager& database_;
    QComboBox* subjectBox_ = nullptr;
    QComboBox* groupBox_ = nullptr;
    QComboBox* typeBox_ = nullptr;
    QComboBox* teacherBox_ = nullptr;
    QDateEdit* dateEdit_ = nullptr;
    QLineEdit* topicEdit_ = nullptr;
    int createdLessonId_ = 0;
};

/// @brief Диалог импорта расписания.
///
/// Создаёт серию занятий по дню недели, как в университетской системе.
class ScheduleImportDialog final : public QDialog {
    Q_OBJECT

public:
    /// @brief Создаёт диалог для базы данных.
    explicit ScheduleImportDialog(DatabaseManager& database,
                                  QWidget* parent = nullptr);

    /// @return Количество созданных занятий.
    int createdCount() const noexcept { return createdCount_; }

private:
    void createSeries();
    void fillReferenceData();

    DatabaseManager& database_;
    QComboBox* subjectBox_ = nullptr;
    QComboBox* groupBox_ = nullptr;
    QComboBox* typeBox_ = nullptr;
    QComboBox* teacherBox_ = nullptr;
    QComboBox* weekdayBox_ = nullptr;
    QLineEdit* topicEdit_ = nullptr;
    QDateEdit* startDateEdit_ = nullptr;
    QSpinBox* weeksSpin_ = nullptr;
    int createdCount_ = 0;
};

} // namespace attendance::gui
