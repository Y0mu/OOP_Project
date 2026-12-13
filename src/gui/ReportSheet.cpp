#include "gui/ReportSheet.h"

#include <algorithm>

namespace attendance::gui {

XlsxSheet buildReportSheet(const QString& title, const QTableWidget& table) {
    const int columns = table.columnCount();
    const int lastColumn = columns - 1;
    const int headerRow = 1;
    const int lastRow = headerRow + table.rowCount();

    XlsxSheet sheet;
    for (int column = 0; column < columns; ++column) {
        double width = table.columnWidth(column) / 7.5;
        width = std::clamp(width, 5.0, 60.0);
        sheet.setColumnWidth(column, width);
    }
    sheet.setRowHeight(0, 15.75);
    sheet.setRowHeight(headerRow, 15.75);

    // Title over the whole table.
    XlsxCell titleCell;
    titleCell.text = title;
    titleCell.align = XlsxAlignCenter;
    titleCell.left = XlsxMedium;
    titleCell.right = XlsxMedium;
    titleCell.top = XlsxMedium;
    titleCell.bottom = XlsxMedium;
    sheet.setCell(0, 0, titleCell);
    sheet.merge(0, 0, 0, lastColumn);

    // Thin lines inside the table, medium lines around it.
    const auto borderFor = [&](int row, int column, XlsxCell& cell) {
        cell.left = column == 0 ? XlsxMedium : XlsxThin;
        cell.right = column == lastColumn ? XlsxMedium : XlsxThin;
        cell.top = row == headerRow ? XlsxMedium : XlsxThin;
        cell.bottom = row == headerRow || row == lastRow ? XlsxMedium : XlsxThin;
    };

    for (int column = 0; column < columns; ++column) {
        XlsxCell cell;
        const QTableWidgetItem* item = table.horizontalHeaderItem(column);
        cell.text = item ? item->text() : QString();
        cell.align = XlsxAlignCenter;
        borderFor(headerRow, column, cell);
        sheet.setCell(headerRow, column, cell);
    }

    for (int row = 0; row < table.rowCount(); ++row) {
        for (int column = 0; column < columns; ++column) {
            const QTableWidgetItem* item = table.item(row, column);

            XlsxCell cell;
            cell.text = item ? item->text() : QString();
            cell.numeric = !cell.text.isEmpty();
            for (const QChar symbol : cell.text) {
                if (!symbol.isDigit() && symbol != '-' && symbol != '.') {
                    cell.numeric = false;
                    break;
                }
            }
            // The name column reads better from the left edge.
            cell.align = column == 1 ? XlsxAlignLeft : XlsxAlignCenter;
            borderFor(headerRow + 1 + row, column, cell);
            sheet.setCell(headerRow + 1 + row, column, cell);
        }
    }

    return sheet;
}

} // namespace attendance::gui
