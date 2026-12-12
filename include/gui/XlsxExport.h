#pragma once

#include <QString>

class QTableWidget;
class QWidget;

namespace attendance::gui {

// Saves the table as an Excel report (.xlsx) to the given path.
// Column widths are taken from the table, so the file looks like the screen.
bool saveTableToXlsx(const QTableWidget* table, const QString& path);

// Asks for a file name and saves the table as an Excel report (.xlsx).
void exportTableToXlsx(QWidget* parent,
                       QTableWidget* table,
                       const QString& fileName);

} // namespace attendance::gui
