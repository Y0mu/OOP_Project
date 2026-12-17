#pragma once

#include "gui/XlsxExport.h"

#include <QString>
#include <QTableWidget>

namespace attendance::gui {

/// @brief Builds an Excel sheet for a group or subject report.
///
/// The sheet has a merged title above the table and a frame around it:
/// thin lines inside, medium lines around the table. The first row of the
/// table becomes the header, the other rows become data rows.
/// @param title Report title shown above the table.
/// @param table Filled Qt table with columns and rows.
/// @return Prepared sheet for saving to .xlsx.
XlsxSheet buildReportSheet(const QString& title, const QTableWidget& table);

} // namespace attendance::gui
