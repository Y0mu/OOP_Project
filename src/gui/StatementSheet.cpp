#include "gui/StatementSheet.h"

namespace attendance::gui {

XlsxSheet buildStatementSheet(const QString& group,
                              const QString& fromText,
                              const QString& toText,
                              const QStringList& subjects,
                              const QVector<StatementLine>& lines) {
    // Rows: title, group block and subject names, subject sub headers,
    // then one line per student. Columns: number, name, two per subject.
    const int titleRow = 0;
    const int headerRow = 1;
    const int subHeaderRow = 2;
    const int firstLineRow = 3;
    const int lastColumn = 1 + subjects.size() * 2;
    const int lastRow = firstLineRow + lines.size() - 1;

    XlsxSheet sheet;
    sheet.setColumnWidth(0, 5);
    sheet.setColumnWidth(1, 42);
    for (int index = 0; index < subjects.size(); ++index) {
        sheet.setColumnWidth(2 + index * 2, 6.57);
        sheet.setColumnWidth(3 + index * 2, 6.57);
    }

    sheet.setRowHeight(titleRow, 15.75);
    sheet.setRowHeight(headerRow, 150);
    sheet.setRowHeight(subHeaderRow, 60);
    for (int row = firstLineRow; row <= lastRow; ++row) {
        sheet.setRowHeight(row, 18);
    }

    // Title above the table, no frame.
    XlsxCell title;
    title.text = QStringLiteral(
                     "Результаты освоения дисциплин. За период с %1 по %2")
                     .arg(fromText, toText);
    title.align = XlsxAlignCenter;
    sheet.setCell(titleRow, 0, title);
    sheet.merge(titleRow, 0, titleRow, lastColumn);

    // Thin lines inside the table, thick frame around it.
    const auto borderFor = [&](int row, int column, XlsxCell& cell) {
        cell.top = row == headerRow ? XlsxMedium : XlsxThin;
        cell.bottom = row == lastRow ? XlsxMedium : XlsxThin;
        cell.left = column == 0 ? XlsxMedium : XlsxThin;
        cell.right = column == lastColumn ? XlsxMedium : XlsxThin;
    };

    for (int row = headerRow; row <= lastRow; ++row) {
        for (int column = 0; column <= lastColumn; ++column) {
            XlsxCell cell;
            borderFor(row, column, cell);
            sheet.setCell(row, column, cell);
        }
    }

    // Group block on the left.
    XlsxCell groupCell;
    groupCell.text = QStringLiteral("Группа %1").arg(group);
    groupCell.bold = true;
    groupCell.wrap = true;
    groupCell.align = XlsxAlignCenter;
    borderFor(headerRow, 0, groupCell);
    sheet.setCell(headerRow, 0, groupCell);
    sheet.merge(headerRow, 0, subHeaderRow, 1);

    // Subject names and their two sub columns.
    for (int index = 0; index < subjects.size(); ++index) {
        const int column = 2 + index * 2;

        XlsxCell subjectCell;
        subjectCell.text = subjects.at(index);
        subjectCell.rotation = 90;
        subjectCell.align = XlsxAlignCenter;
        borderFor(headerRow, column, subjectCell);
        sheet.setCell(headerRow, column, subjectCell);
        sheet.merge(headerRow, column, headerRow, column + 1);

        XlsxCell missingCell;
        missingCell.text = QStringLiteral("кол-во пропусков");
        missingCell.rotation = 90;
        missingCell.wrap = true;
        missingCell.align = XlsxAlignCenter;
        borderFor(subHeaderRow, column, missingCell);
        sheet.setCell(subHeaderRow, column, missingCell);

        XlsxCell markCell;
        markCell.text = QStringLiteral("Оценка");
        markCell.rotation = 90;
        markCell.wrap = true;
        markCell.align = XlsxAlignCenter;
        borderFor(subHeaderRow, column + 1, markCell);
        sheet.setCell(subHeaderRow, column + 1, markCell);
    }

    // Students.
    for (int index = 0; index < lines.size(); ++index) {
        const StatementLine& line = lines.at(index);
        const int row = firstLineRow + index;

        XlsxCell numberCell;
        numberCell.text = QString::number(index + 1);
        numberCell.numeric = true;
        numberCell.align = XlsxAlignCenter;
        borderFor(row, 0, numberCell);
        sheet.setCell(row, 0, numberCell);

        XlsxCell nameCell;
        nameCell.text = line.fullName;
        nameCell.align = XlsxAlignLeft;
        borderFor(row, 1, nameCell);
        sheet.setCell(row, 1, nameCell);

        for (int subjectIndex = 0; subjectIndex < subjects.size();
             ++subjectIndex) {
            const int column = 2 + subjectIndex * 2;
            const int misses =
                subjectIndex < line.misses.size() ? line.misses.at(subjectIndex)
                                                  : 0;

            XlsxCell missing;
            missing.text = QString::number(misses);
            missing.numeric = true;
            missing.align = XlsxAlignCenter;
            borderFor(row, column, missing);
            sheet.setCell(row, column, missing);

            XlsxCell mark;
            mark.align = XlsxAlignCenter;
            borderFor(row, column + 1, mark);
            sheet.setCell(row, column + 1, mark);
        }
    }

    return sheet;
}

} // namespace attendance::gui
