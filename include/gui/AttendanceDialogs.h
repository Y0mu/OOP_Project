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

/// @brief "Create attendance" dialog, like in the university system.
///
/// Lets the user pick a discipline, group, type, teacher, date and topic,
/// or import lessons from a weekly schedule.
class CreateAttendanceDialog final : public QDialog {
    Q_OBJECT

public:
    /// @brief Creates the dialog for the database.
    explicit CreateAttendanceDialog(DatabaseManager& database,
                                    QWidget* parent = nullptr);

    /// @return ID of the created lesson, or zero if nothing was created.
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

/// @brief Schedule import dialog.
///
/// Creates a series of lessons by weekday, like in the university system.
class ScheduleImportDialog final : public QDialog {
    Q_OBJECT

public:
    /// @brief Creates the dialog for the database.
    explicit ScheduleImportDialog(DatabaseManager& database,
                                  QWidget* parent = nullptr);

    /// @return Number of the created lessons.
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
