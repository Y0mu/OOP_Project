#pragma once

#include <QMap>
#include <QString>
#include <QVector>

class QTableWidget;
class QWidget;

namespace attendance::gui {

// Line thickness of a cell border.
enum XlsxBorder {
    XlsxNoBorder = 0,
    XlsxThin = 1,
    XlsxMedium = 2
};

// Text placement inside a cell.
enum XlsxAlign {
    XlsxAlignAuto = 0,
    XlsxAlignLeft = 1,
    XlsxAlignCenter = 2
};

// One cell of a report sheet.
struct XlsxCell {
    QString text;
    bool bold = false;
    bool wrap = false;
    int rotation = 0;                 // degrees, 0 = usual text
    XlsxAlign align = XlsxAlignAuto;
    bool numeric = false;             // store as a number, not as text
    int left = XlsxNoBorder;
    int right = XlsxNoBorder;
    int top = XlsxNoBorder;
    int bottom = XlsxNoBorder;
};

// Sheet built by hand, so merged cells, borders and rotated
// headers are possible.
class XlsxSheet {
public:
    void setColumnWidth(int column, double width);
    void setRowHeight(int row, double height);
    void setCell(int row, int column, const XlsxCell& cell);

    // Shortcut for a plain text cell without borders.
    void setText(int row, int column, const QString& text);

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
