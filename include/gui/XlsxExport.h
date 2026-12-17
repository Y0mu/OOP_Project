#pragma once

#include <QMap>
#include <QString>
#include <QVector>

class QTableWidget;
class QWidget;

namespace attendance::gui {

/// @brief Line thickness of a cell border.
enum XlsxBorder {
    XlsxNoBorder = 0,  ///< No border.
    XlsxThin = 1,      ///< Thin inner line.
    XlsxMedium = 2     ///< Medium outer frame.
};

/// @brief Text placement inside a cell.
enum XlsxAlign {
    XlsxAlignAuto = 0,   ///< Default placement.
    XlsxAlignLeft = 1,   ///< Align to the left edge.
    XlsxAlignCenter = 2  ///< Align to the center.
};

/// @brief One cell of a report sheet.
struct XlsxCell {
    QString text;                      ///< Cell text.
    bool bold = false;                 ///< Use bold font.
    bool wrap = false;                 ///< Wrap text inside the cell.
    int rotation = 0;                  ///< Degrees, 0 = usual text.
    XlsxAlign align = XlsxAlignAuto;   ///< Text placement.
    bool numeric = false;              ///< Store as a number, not as text.
    int left = XlsxNoBorder;           ///< Left border.
    int right = XlsxNoBorder;          ///< Right border.
    int top = XlsxNoBorder;            ///< Top border.
    int bottom = XlsxNoBorder;         ///< Bottom border.
};

/// @brief Sheet built by hand.
///
/// Cells can have borders, bold text, rotation and merges, so the file
/// can look like an official form.
class XlsxSheet {
public:
    /// @brief Sets the column width in Excel units.
    void setColumnWidth(int column, double width);
    /// @brief Sets the row height in points.
    void setRowHeight(int row, double height);
    /// @brief Puts a cell at the given zero-based position.
    void setCell(int row, int column, const XlsxCell& cell);

    /// @brief Sets a plain text cell without borders.
    void setText(int row, int column, const QString& text);

    /// @brief Merges a rectangular area of cells.
    void merge(int topRow, int leftColumn, int bottomRow, int rightColumn);

    /// @return Largest row index in the sheet.
    int maxRow() const;
    /// @return Largest column index in the sheet.
    int maxColumn() const;

    /// @return Column widths by index.
    const QMap<int, double>& columnWidths() const { return columnWidths_; }
    /// @return Row heights by index.
    const QMap<int, double>& rowHeights() const { return rowHeights_; }
    /// @return Cells by row and column.
    const QMap<int, QMap<int, XlsxCell>>& rows() const { return rows_; }
    /// @return Merged ranges like "A1:F1".
    const QVector<QString>& merges() const { return merges_; }

private:
    QMap<int, double> columnWidths_;
    QMap<int, double> rowHeights_;
    QMap<int, QMap<int, XlsxCell>> rows_;
    QVector<QString> merges_;
};

/// @brief Saves a Qt table as an Excel report (.xlsx).
///
/// Column widths are taken from the table, so the file looks like the screen.
/// @param table Table to save.
/// @param path Destination file.
/// @return True when the file was written.
bool saveTableToXlsx(const QTableWidget* table, const QString& path);

/// @brief Asks for a file name and saves the table as .xlsx.
/// @param parent Dialog parent.
/// @param table Table to save.
/// @param fileName Suggested file name.
void exportTableToXlsx(QWidget* parent,
                       QTableWidget* table,
                       const QString& fileName);

/// @brief Saves a hand built sheet to the given path.
/// @param sheet Sheet to save.
/// @param path Destination file.
/// @return True when the file was written.
bool saveSheetToXlsx(const XlsxSheet& sheet, const QString& path);

/// @brief Asks for a file name and saves the hand built sheet.
/// @param parent Dialog parent.
/// @param sheet Sheet to save.
/// @param fileName Suggested file name.
void exportSheetToXlsx(QWidget* parent,
                       const XlsxSheet& sheet,
                       const QString& fileName);

} // namespace attendance::gui
