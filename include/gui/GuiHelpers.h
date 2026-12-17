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

/// @brief Небольшие вспомогательные функции для интерфейса.
namespace attendance::gui {

/// @brief Переводит std::string (UTF-8) в QString.
inline QString toQString(const std::string& value) {
    return QString::fromStdString(value);
}

/// @brief Переводит QString в std::string (UTF-8).
inline std::string toStdString(const QString& value) {
    return value.toStdString();
}

/// @brief Разбирает дату YYYY-MM-DD. Для некорректного текста даёт сегодняшнюю дату.
inline QDate parseDate(const std::string& isoDate) {
    const QDate date =
        QDate::fromString(QString::fromStdString(isoDate), "yyyy-MM-dd");
    return date.isValid() ? date : QDate::currentDate();
}

/// @brief Форматирует дату ISO как dd.MM.yyyy для интерфейса.
inline QString displayDate(const std::string& isoDate) {
    return parseDate(isoDate).toString("dd.MM.yyyy");
}

/// @brief Форматирует дату ISO как dd.MM для заголовка сетки.
inline QString displayShortDate(const std::string& isoDate) {
    return parseDate(isoDate).toString("dd.MM");
}

/// @brief Собирает уникальные номера групп всех студентов.
/// @return Отсортированные номера групп для выпадающих списков.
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

/// @brief Возвращает цвет для отметки.
/// @param status Статус посещаемости.
/// @param marked false для занятия без отметки.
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

/// @brief Возвращает русский текст для отметки.
/// @param status Статус посещаемости.
/// @param marked false даёт "Не отмечен".
inline QString statusText(AttendanceStatus status, bool marked) {
    if (!marked) {
        return QStringLiteral("Не отмечен");
    }
    return toQString(toRussian(status));
}

/// @brief Возвращает русское название типа занятия.
inline QString lessonTypeText(LessonType type) {
    return toQString(toRussian(type));
}

/// @brief Форматирует процент как строку вида "66.67 %".
inline QString percentText(double value) {
    return QString::number(value, 'f', 2) + QStringLiteral(" %");
}

/// @brief Сохраняет базу данных и показывает ошибку при неудаче.
/// @param database База данных для сохранения.
/// @param parent Родительское окно для сообщения.
/// @return true, если данные сохранены.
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
