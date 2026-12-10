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

// "Create attendance" dialog, like in the university system:
// discipline, group, type, teacher, date and topic.
class CreateAttendanceDialog final : public QDialog {
    Q_OBJECT

public:
    explicit CreateAttendanceDialog(DatabaseManager& database,
                                    QWidget* parent = nullptr);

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

// Schedule import: creates a series
// of lessons by weekday (like the university system).
class ScheduleImportDialog final : public QDialog {
    Q_OBJECT

public:
    explicit ScheduleImportDialog(DatabaseManager& database,
                                  QWidget* parent = nullptr);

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
