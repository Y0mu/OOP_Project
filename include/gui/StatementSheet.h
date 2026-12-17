#pragma once

#include "gui/XlsxExport.h"

#include <QString>
#include <QStringList>
#include <QVector>

namespace attendance::gui {

/// @brief Data of one line of the statement.
struct StatementLine {
    QString fullName;      ///< Student full name.
    QVector<int> misses;   ///< Unexcused misses for every subject, in order.
};

/// @brief Builds the statement sheet like the printed form of the university.
///
/// The sheet has a title, a group block, rotated subject names and
/// "кол-во пропусков" / "Оценка" columns for every subject.
/// @param group Group number.
/// @param fromText First day as dd.MM.yyyy.
/// @param toText Last day as dd.MM.yyyy.
/// @param subjects Subjects in the order of columns.
/// @param lines One line per student.
/// @return Prepared sheet for saving to .xlsx.
XlsxSheet buildStatementSheet(const QString& group,
                              const QString& fromText,
                              const QString& toText,
                              const QStringList& subjects,
                              const QVector<StatementLine>& lines);

} // namespace attendance::gui
