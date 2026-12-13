#pragma once

#include <QMap>
#include <QString>
#include <QVector>

class QTableWidget;
class QWidget;

namespace attendance::gui {

// Cell styles used by the hand built sheets.
// The numbers match the cellXfs order in styles.xml.
enum XlsxStyle {
    XlsxPlain = 0,      // no borders
    XlsxNumber = 1,     // borders, centered
    XlsxText = 2,       // borders, left aligned
    XlsxRotated = 3,    // borders, rotated title
    XlsxSmallHead = 4,  // borders, centered, wraps words
    XlsxBigHead = 5     // borders, bold, centered
};

// One cell of a report sheet.
struct XlsxCell {
    QString text;
    int style = XlsxPlain;
};

// Sheet built by hand, so merged cells and rotated headers are possible.
class XlsxSheet {
public:
    void setColumnWidth(int column, double width);
    void setRowHeight(int row, double height);
    void setText(int row, int column, const QString& text, int style);
    void merge(int topRow, int leftColumn, int bottomRow, int rightColumn);

    int maxRow() const;
    int maxColumn() const;

    const QMap<int, double>& columnWidths() const { return columnWidths_; }
    const QMap<int, double>& rowHeights() const { return rowHeights_; }
    const QMap<int, QMap<int, XlsxCell>>& rows() const { return rows_; }
    const QVector<QString>& merges() const { return merges_; }

private:
    QMap<int, double> columnWidths_;
    QMap<int, double> rowHeights_;
    QMap<int, QMap<int, XlsxCell>> rows_;
    QVector<QString> merges_;
};

// Saves the table as an Excel report (.xlsx) to the given path.
// Column widths are taken from the table, so the file looks like the screen.
bool saveTableToXlsx(const QTableWidget* table, const QString& path);

// Asks for a file name and saves the table as an Excel report (.xlsx).
void exportTableToXlsx(QWidget* parent,
                       QTableWidget* table,
                       const QString& fileName);

// Saves the hand built sheet to the given path.
bool saveSheetToXlsx(const XlsxSheet& sheet, const QString& path);

// Asks for a file name and saves the hand built sheet.
void exportSheetToXlsx(QWidget* parent,
                       const XlsxSheet& sheet,
                       const QString& fileName);

} // namespace attendance::gui

