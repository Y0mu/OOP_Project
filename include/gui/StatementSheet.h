#pragma once

#include "gui/XlsxExport.h"

#include <QString>
#include <QStringList>
#include <QVector>

namespace attendance::gui {

// Data of one line of the statement: student name and the number
// of unexcused misses for every subject.
struct StatementLine {
    QString fullName;
    QVector<int> misses;
};

// Builds the statement sheet in the same shape as the printed
// form of the university: title, group block, rotated subject names
// and "кол-во пропусков" / "Оценка" columns.
XlsxSheet buildStatementSheet(const QString& group,
                              const QString& fromText,
                              const QString& toText,
                              const QStringList& subjects,
                              const QVector<StatementLine>& lines);

} // namespace attendance::gui
