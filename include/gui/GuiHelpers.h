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

// Small helpers for the UI.
namespace attendance::gui {

inline QString toQString(const std::string& value) {
    return QString::fromStdString(value);
}

inline std::string toStdString(const QString& value) {
    return value.toStdString();
}

inline QDate parseDate(const std::string& isoDate) {
    const QDate date =
        QDate::fromString(QString::fromStdString(isoDate), "yyyy-MM-dd");
    return date.isValid() ? date : QDate::currentDate();
}

inline QString displayDate(const std::string& isoDate) {
    return parseDate(isoDate).toString("dd.MM.yyyy");
}

inline QString displayShortDate(const std::string& isoDate) {
    return parseDate(isoDate).toString("dd.MM");
}

// Groups from students.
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

inline QString statusText(AttendanceStatus status, bool marked) {
    if (!marked) {
        return QStringLiteral("Не отмечен");
    }
    return toQString(toRussian(status));
}

inline QString lessonTypeText(LessonType type) {
    return toQString(toRussian(type));
}

// Percent as a string like "66.67 %".
inline QString percentText(double value) {
    return QString::number(value, 'f', 2) + QStringLiteral(" %");
}

// Save and show an error message on failure.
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
