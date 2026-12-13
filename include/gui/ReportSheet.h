#pragma once

#include "gui/XlsxExport.h"

#include <QString>
#include <QTableWidget>

namespace attendance::gui {

// Builds a sheet with a merged title above the table and a frame around it:
// thin lines inside, medium lines around the table.
XlsxSheet buildReportSheet(const QString& title, const QTableWidget& table);

} // namespace attendance::gui
