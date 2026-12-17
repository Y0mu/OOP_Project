#pragma once

#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "domain/Enums.h"
#include "domain/Lesson.h"
#include "domain/Student.h"
#include "gui/Theme.h"

#include <QColor>
#include <QDate>
#include <QMessageBox>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <set>

/// @brief Small helpers for the UI.
namespace attendance::gui {

/// @brief Converts std::string (UTF-8) to QString.
inline QString toQString(const std::string& value) {
    return QString::fromStdString(value);
}

/// @brief Converts QString to std::string (UTF-8).
inline std::string toStdString(const QString& value) {
    return value.toStdString();
}

/// @brief Parses a YYYY-MM-DD date. Invalid text gives today's date.
inline QDate parseDate(const std::string& isoDate) {
    const QDate date =
        QDate::fromString(QString::fromStdString(isoDate), "yyyy-MM-dd");
    return date.isValid() ? date : QDate::currentDate();
}

/// @brief Formats an ISO date as dd.MM.yyyy for the UI.
inline QString displayDate(const std::string& isoDate) {
    return parseDate(isoDate).toString("dd.MM.yyyy");
}

/// @brief Formats an ISO date as dd.MM for the grid header.
inline QString displayShortDate(const std::string& isoDate) {
    return parseDate(isoDate).toString("dd.MM");
}

/// @brief Collects the unique group numbers from all students.
/// @return Sorted group numbers for the drop-down lists.
inline QStringList collectGroups(const DatabaseManager& database) {
    std::set<std::string> groups;
    for (const auto& entry : database.getStudents()) {
        groups.insert(entry.second->getGroupNumber());
    }

    QStringList result;
    for (const auto& group : groups) {
        result.append(toQString(group));
    }
    return result;
}

/// @brief Returns the color for a mark.
/// @param status Attendance status.
/// @param marked False for a lesson without a mark.
inline QColor statusColor(AttendanceStatus status, bool marked) {
    if (!marked) {
        return QColor(theme::notMarked());
    }
    switch (status) {
    case AttendanceStatus::Present:
        return QColor(theme::present());
    case AttendanceStatus::AbsentExcused:
        return QColor(theme::absentExcused());
    case AttendanceStatus::AbsentUnexcused:
        return QColor(theme::absentUnexcused());
    }
    return QColor(theme::notMarked());
}

/// @brief Returns Russian text for a mark.
/// @param status Attendance status.
/// @param marked False gives "Не отмечен".
inline QString statusText(AttendanceStatus status, bool marked) {
    if (!marked) {
        return QStringLiteral("Не отмечен");
    }
    return toQString(toRussian(status));
}

/// @brief Returns the Russian name of a lesson type.
inline QString lessonTypeText(LessonType type) {
    return toQString(toRussian(type));
}

/// @brief Formats a percent as a string like "66.67 %".
inline QString percentText(double value) {
    return QString::number(value, 'f', 2) + QStringLiteral(" %");
}

/// @brief Saves the database and shows an error message on failure.
/// @param database Database to save.
/// @param parent Parent widget for the message box.
/// @return True when the data was saved.
inline bool saveDatabaseOrWarn(DatabaseManager& database, QWidget* parent) {
    try {
        database.save();
        return true;
    } catch (const AppException& error) {
        QMessageBox::warning(parent, QStringLiteral("Ошибка сохранения"),
                             toQString(error.what()));
        return false;
    }
}

} // namespace attendance::gui
