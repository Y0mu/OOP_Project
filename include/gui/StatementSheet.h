#pragma once

#include "gui/XlsxExport.h"

#include <QString>
#include <QStringList>
#include <QVector>

namespace attendance::gui {

/// @brief Данные одной строки ведомости.
struct StatementLine {
    QString fullName;      ///< ФИО студента.
    QVector<int> misses;   ///< Неуважительные пропуски по предметам по порядку.
};

/// @brief Строит лист ведомости по образцу печатного бланка университета.
///
/// На листе есть заголовок, блок группы, повёрнутые названия предметов
/// и столбцы «кол-во пропусков» / «Оценка» для каждого предмета.
/// @param group Номер группы.
/// @param fromText Первый день в формате dd.MM.yyyy.
/// @param toText Последний день в формате dd.MM.yyyy.
/// @param subjects Предметы в порядке столбцов.
/// @param lines По одной строке на студента.
/// @return Готовый лист для сохранения в .xlsx.
XlsxSheet buildStatementSheet(const QString& group,
                              const QString& fromText,
                              const QString& toText,
                              const QStringList& subjects,
                              const QVector<StatementLine>& lines);

} // namespace attendance::gui
