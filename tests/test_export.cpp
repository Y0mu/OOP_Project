#include <QtTest/QtTest>
#include <QDir>
#include <QFile>
#include <QTableWidget>
#include <QTemporaryDir>

#include "gui/ReportSheet.h"
#include "gui/StatementSheet.h"
#include "gui/XlsxExport.h"

using namespace attendance::gui;

namespace {

XlsxCell cellAt(const XlsxSheet& sheet, int row, int column) {
    return sheet.rows().value(row).value(column);
}

QByteArray readAll(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QByteArray();
    }
    return file.readAll();
}

void fillGroupTable(QTableWidget& table) {
    table.setColumnCount(6);
    table.setHorizontalHeaderLabels(
        {QStringLiteral("№"), QStringLiteral("ФИО"), QStringLiteral("Присут."),
         QStringLiteral("Уваж."), QStringLiteral("Неуваж."),
         QStringLiteral("Посещаемость")});
    table.setRowCount(2);

    const QStringList first{QStringLiteral("1"), QStringLiteral("Абрамова Мария Сергеевна"),
                            QStringLiteral("10"), QStringLiteral("1"),
                            QStringLiteral("2"), QStringLiteral("76.92 %")};
    const QStringList second{QStringLiteral("2"), QStringLiteral("Яковлев Антон Ильич"),
                             QStringLiteral("8"), QStringLiteral("0"),
                             QStringLiteral("4"), QStringLiteral("66.67 %")};

    for (int column = 0; column < first.size(); ++column) {
        table.setItem(0, column, new QTableWidgetItem(first.at(column)));
        table.setItem(1, column, new QTableWidgetItem(second.at(column)));
    }
}

QVector<StatementLine> sampleLines() {
    QVector<StatementLine> lines;
    lines.append(StatementLine{QStringLiteral("Абрамова Мария Сергеевна"), {2, 0}});
    lines.append(StatementLine{QStringLiteral("Яковлев Антон Ильич"), {0, 1}});
    return lines;
}

QStringList sampleSubjects() {
    return {QStringLiteral("Операционные системы"),
            QStringLiteral("Теория баз данных SQL")};
}

} // namespace

class TestExport : public QObject {
    Q_OBJECT

private slots:
    void sheetStorageAccessors();
    void statementSheetLayout();
    void statementSheetEdgeCases();
    void reportSheetLayout();
    void reportSheetWithoutRows();
    void savedStatementFile();
    void savedTableFile();
    void workbookEscapesXmlAndFormats();
    void sparseTableAndNullExport();
};

void TestExport::sheetStorageAccessors() {
    XlsxSheet sheet;
    QVERIFY(sheet.rows().isEmpty());
    QVERIFY(sheet.columnWidths().isEmpty());
    QVERIFY(sheet.rowHeights().isEmpty());
    QVERIFY(sheet.merges().isEmpty());

    sheet.setColumnWidth(2, 12.5);
    sheet.setRowHeight(5, 30.0);
    QCOMPARE(sheet.maxColumn(), 2);
    QCOMPARE(sheet.maxRow(), 5);
    QCOMPARE(sheet.columnWidths().value(2), 12.5);
    QCOMPARE(sheet.rowHeights().value(5), 30.0);

    sheet.setText(0, 0, QStringLiteral("42"));
    sheet.setText(0, 1, QStringLiteral("-3.14"));
    sheet.setText(0, 2, QStringLiteral("abc"));
    sheet.setText(0, 3, QStringLiteral(""));
    sheet.setText(0, 4, QStringLiteral("10 %"));
    QVERIFY(cellAt(sheet, 0, 0).numeric);
    QVERIFY(cellAt(sheet, 0, 1).numeric);
    QVERIFY(!cellAt(sheet, 0, 2).numeric);
    QVERIFY(!cellAt(sheet, 0, 3).numeric);
    QVERIFY(!cellAt(sheet, 0, 4).numeric);
    QCOMPARE(sheet.maxColumn(), 4);

    XlsxCell cell;
    cell.text = QStringLiteral("x");
    cell.bold = true;
    cell.align = XlsxAlignLeft;
    sheet.setCell(1, 2, cell);
    QCOMPARE(cellAt(sheet, 1, 2).text, QStringLiteral("x"));
    QVERIFY(cellAt(sheet, 1, 2).bold);
    QVERIFY(cellAt(sheet, 1, 2).align == XlsxAlignLeft);
    QCOMPARE(static_cast<int>(sheet.rows().size()), 2);

    sheet.merge(0, 0, 1, 2);
    sheet.merge(0, 26, 0, 27);
    QVERIFY(sheet.merges().contains(QStringLiteral("A1:C2")));
    QVERIFY(sheet.merges().contains(QStringLiteral("AA1:AB1")));
}

void TestExport::statementSheetLayout() {
    const XlsxSheet sheet = buildStatementSheet(
        QStringLiteral("25943"), QStringLiteral("01.12.2026"),
        QStringLiteral("10.12.2026"), sampleSubjects(), sampleLines());

    QCOMPARE(sheet.maxColumn(), 5);
    QCOMPARE(sheet.maxRow(), 4);
    QVERIFY(sheet.merges().contains(QStringLiteral("A1:F1")));
    QVERIFY(sheet.merges().contains(QStringLiteral("A2:B3")));
    QVERIFY(sheet.merges().contains(QStringLiteral("C2:D2")));
    QVERIFY(sheet.merges().contains(QStringLiteral("E2:F2")));

    const XlsxCell title = cellAt(sheet, 0, 0);
    QCOMPARE(title.text,
             QStringLiteral("Результаты освоения дисциплин. За период с 01.12.2026 по 10.12.2026"));
    QVERIFY(title.align == XlsxAlignCenter);
    QVERIFY(!title.bold);
    QVERIFY(title.left == XlsxNoBorder);
    QVERIFY(title.top == XlsxNoBorder);

    const XlsxCell group = cellAt(sheet, 1, 0);
    QCOMPARE(group.text, QStringLiteral("Группа 25943"));
    QVERIFY(group.bold);
    QVERIFY(group.wrap);
    QVERIFY(group.align == XlsxAlignCenter);
    QVERIFY(group.top == XlsxMedium);
    QVERIFY(group.left == XlsxMedium);
    QVERIFY(group.bottom == XlsxThin);
    QVERIFY(group.right == XlsxThin);

    const XlsxCell firstSubject = cellAt(sheet, 1, 2);
    QCOMPARE(firstSubject.text, QStringLiteral("Операционные системы"));
    QCOMPARE(firstSubject.rotation, 90);
    QVERIFY(firstSubject.align == XlsxAlignCenter);
    QVERIFY(firstSubject.top == XlsxMedium);

    const XlsxCell secondSubject = cellAt(sheet, 1, 4);
    QCOMPARE(secondSubject.text, QStringLiteral("Теория баз данных SQL"));
    QCOMPARE(secondSubject.rotation, 90);
    QVERIFY(secondSubject.align == XlsxAlignCenter);

    const XlsxCell missing = cellAt(sheet, 2, 2);
    QCOMPARE(missing.text, QStringLiteral("кол-во пропусков"));
    QCOMPARE(missing.rotation, 90);
    QVERIFY(missing.wrap);

    const XlsxCell mark = cellAt(sheet, 2, 3);
    QCOMPARE(mark.text, QStringLiteral("Оценка"));
    QCOMPARE(mark.rotation, 90);
    QVERIFY(mark.wrap);

    QCOMPARE(cellAt(sheet, 2, 4).text, QStringLiteral("кол-во пропусков"));
    QCOMPARE(cellAt(sheet, 2, 5).text, QStringLiteral("Оценка"));

    const XlsxCell firstNumber = cellAt(sheet, 3, 0);
    QCOMPARE(firstNumber.text, QStringLiteral("1"));
    QVERIFY(firstNumber.numeric);
    QVERIFY(firstNumber.align == XlsxAlignCenter);
    QVERIFY(firstNumber.left == XlsxMedium);
    QVERIFY(firstNumber.top == XlsxThin);

    const XlsxCell firstName = cellAt(sheet, 3, 1);
    QCOMPARE(firstName.text, QStringLiteral("Абрамова Мария Сергеевна"));
    QVERIFY(!firstName.numeric);
    QVERIFY(firstName.align == XlsxAlignLeft);

    QCOMPARE(cellAt(sheet, 3, 2).text, QStringLiteral("2"));
    QVERIFY(cellAt(sheet, 3, 2).numeric);
    const XlsxCell emptyMark = cellAt(sheet, 3, 3);
    QVERIFY(emptyMark.text.isEmpty());
    QVERIFY(emptyMark.align == XlsxAlignCenter);
    QCOMPARE(cellAt(sheet, 3, 4).text, QStringLiteral("0"));
    QVERIFY(cellAt(sheet, 3, 4).numeric);

    const XlsxCell secondName = cellAt(sheet, 4, 1);
    QCOMPARE(secondName.text, QStringLiteral("Яковлев Антон Ильич"));
    QVERIFY(secondName.bottom == XlsxMedium);

    const XlsxCell lastMark = cellAt(sheet, 4, 5);
    QVERIFY(lastMark.text.isEmpty());
    QVERIFY(lastMark.bottom == XlsxMedium);
    QVERIFY(lastMark.right == XlsxMedium);
    QVERIFY(cellAt(sheet, 4, 0).bottom == XlsxMedium);
    QVERIFY(cellAt(sheet, 4, 4).text == QStringLiteral("1"));
}

void TestExport::statementSheetEdgeCases() {
    // No students: only the header stays.
    const XlsxSheet headerOnly = buildStatementSheet(
        QStringLiteral("25943"), QStringLiteral("01.12.2026"),
        QStringLiteral("10.12.2026"), {QStringLiteral("Операционные системы")},
        {});
    QCOMPARE(headerOnly.maxRow(), 2);
    QCOMPARE(headerOnly.maxColumn(), 3);
    QVERIFY(headerOnly.merges().contains(QStringLiteral("A1:D1")));
    QVERIFY(cellAt(headerOnly, 2, 0).bottom == XlsxMedium);

    // A short misses list is padded with zeros.
    QVector<StatementLine> lines;
    lines.append(StatementLine{QStringLiteral("Иванов Иван Иванович"), {5}});
    const XlsxSheet sheet = buildStatementSheet(
        QStringLiteral("25943"), QStringLiteral("01.12.2026"),
        QStringLiteral("10.12.2026"), sampleSubjects(), lines);
    QCOMPARE(cellAt(sheet, 3, 2).text, QStringLiteral("5"));
    QCOMPARE(cellAt(sheet, 3, 4).text, QStringLiteral("0"));
    QVERIFY(cellAt(sheet, 3, 4).numeric);
}

void TestExport::reportSheetLayout() {
    QTableWidget table;
    fillGroupTable(table);

    const XlsxSheet sheet = buildReportSheet(QStringLiteral("Группа 25943"), table);

    QCOMPARE(sheet.maxColumn(), 5);
    QCOMPARE(sheet.maxRow(), 3);
    QVERIFY(sheet.merges().contains(QStringLiteral("A1:F1")));

    const XlsxCell title = cellAt(sheet, 0, 0);
    QCOMPARE(title.text, QStringLiteral("Группа 25943"));
    QVERIFY(title.align == XlsxAlignCenter);
    QVERIFY(title.left == XlsxMedium);
    QVERIFY(title.right == XlsxMedium);
    QVERIFY(title.top == XlsxMedium);
    QVERIFY(title.bottom == XlsxMedium);

    const XlsxCell firstHeader = cellAt(sheet, 1, 0);
    QCOMPARE(firstHeader.text, QStringLiteral("№"));
    QVERIFY(firstHeader.align == XlsxAlignCenter);
    QVERIFY(firstHeader.left == XlsxMedium);
    QVERIFY(firstHeader.right == XlsxThin);
    QVERIFY(firstHeader.top == XlsxMedium);
    QVERIFY(firstHeader.bottom == XlsxMedium);

    const XlsxCell lastHeader = cellAt(sheet, 1, 5);
    QCOMPARE(lastHeader.text, QStringLiteral("Посещаемость"));
    QVERIFY(lastHeader.left == XlsxThin);
    QVERIFY(lastHeader.right == XlsxMedium);
    QVERIFY(lastHeader.bottom == XlsxMedium);

    const XlsxCell number = cellAt(sheet, 2, 0);
    QCOMPARE(number.text, QStringLiteral("1"));
    QVERIFY(number.numeric);
    QVERIFY(number.align == XlsxAlignCenter);
    QVERIFY(number.left == XlsxMedium);
    QVERIFY(number.top == XlsxThin);
    QVERIFY(number.bottom == XlsxThin);

    const XlsxCell name = cellAt(sheet, 2, 1);
    QCOMPARE(name.text, QStringLiteral("Абрамова Мария Сергеевна"));
    QVERIFY(!name.numeric);
    QVERIFY(name.align == XlsxAlignLeft);

    const XlsxCell present = cellAt(sheet, 2, 2);
    QCOMPARE(present.text, QStringLiteral("10"));
    QVERIFY(present.numeric);

    const XlsxCell percent = cellAt(sheet, 2, 5);
    QCOMPARE(percent.text, QStringLiteral("76.92 %"));
    QVERIFY(!percent.numeric);
    QVERIFY(percent.align == XlsxAlignCenter);
    QVERIFY(percent.right == XlsxMedium);

    const XlsxCell lastRowPercent = cellAt(sheet, 3, 5);
    QCOMPARE(lastRowPercent.text, QStringLiteral("66.67 %"));
    QVERIFY(lastRowPercent.bottom == XlsxMedium);
    QVERIFY(lastRowPercent.top == XlsxThin);
    QVERIFY(cellAt(sheet, 3, 0).left == XlsxMedium);
    QVERIFY(cellAt(sheet, 3, 0).bottom == XlsxMedium);
}

void TestExport::reportSheetWithoutRows() {
    QTableWidget table(0, 3);
    table.setHorizontalHeaderLabels(
        {QStringLiteral("№"), QStringLiteral("ФИО"), QStringLiteral("Посещаемость")});

    const XlsxSheet sheet = buildReportSheet(QStringLiteral("Пустой отчёт"), table);
    QCOMPARE(sheet.maxColumn(), 2);
    QCOMPARE(sheet.maxRow(), 1);
    QVERIFY(sheet.merges().contains(QStringLiteral("A1:C1")));
    QCOMPARE(cellAt(sheet, 0, 0).text, QStringLiteral("Пустой отчёт"));
    QVERIFY(cellAt(sheet, 1, 0).bottom == XlsxMedium);
    QVERIFY(cellAt(sheet, 1, 2).right == XlsxMedium);
}

void TestExport::savedStatementFile() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = QDir(dir.path()).filePath(QStringLiteral("vedomost.xlsx"));

    const XlsxSheet sheet = buildStatementSheet(
        QStringLiteral("25943"), QStringLiteral("01.12.2026"),
        QStringLiteral("10.12.2026"), sampleSubjects(), sampleLines());
    QVERIFY(saveSheetToXlsx(sheet, path));

    const QByteArray bytes = readAll(path);
    QVERIFY(!bytes.isEmpty());
    QVERIFY(bytes.startsWith(QByteArray("PK\x03\x04", 4)));
    QVERIFY(bytes.contains("xl/worksheets/sheet1.xml"));
    QVERIFY(bytes.contains("xl/styles.xml"));
    QVERIFY(bytes.contains(QStringLiteral("Результаты освоения дисциплин").toUtf8()));
    QVERIFY(bytes.contains(QStringLiteral("Абрамова Мария Сергеевна").toUtf8()));
    QVERIFY(bytes.contains("textRotation=\"90\""));
    QVERIFY(bytes.contains("medium"));
    QVERIFY(bytes.contains("thin"));

    QVERIFY(!saveSheetToXlsx(sheet, QString()));
    QVERIFY(!saveSheetToXlsx(
        sheet, QDir(dir.path()).filePath(QStringLiteral("missing/out.xlsx"))));
}

void TestExport::savedTableFile() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = QDir(dir.path()).filePath(QStringLiteral("group_report.xlsx"));

    QTableWidget table;
    fillGroupTable(table);
    QVERIFY(saveTableToXlsx(&table, path));

    const QByteArray bytes = readAll(path);
    QVERIFY(bytes.startsWith(QByteArray("PK\x03\x04", 4)));
    QVERIFY(bytes.contains(QStringLiteral("Абрамова Мария Сергеевна").toUtf8()));
    QVERIFY(bytes.contains(QStringLiteral("Посещаемость").toUtf8()));
    QVERIFY(bytes.contains("<v>10</v>"));

    QVERIFY(!saveTableToXlsx(nullptr, path));
    QVERIFY(!saveTableToXlsx(&table, QString()));
}

void TestExport::workbookEscapesXmlAndFormats() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = QDir(dir.path()).filePath(QStringLiteral("formats.xlsx"));

    XlsxSheet sheet;
    sheet.setColumnWidth(0, 7.5);
    sheet.setRowHeight(0, 20);

    // An empty cell without borders must not be written.
    XlsxCell empty;
    sheet.setCell(0, 0, empty);

    XlsxCell special;
    special.text = QStringLiteral("A&B <tag> \"quoted\" 'apos'");
    special.bold = true;
    special.wrap = true;
    special.rotation = 45;
    special.align = XlsxAlignLeft;
    special.left = XlsxThin;
    special.right = XlsxMedium;
    special.top = XlsxThin;
    special.bottom = XlsxMedium;
    sheet.setCell(0, 1, special);

    XlsxCell number;
    number.text = QStringLiteral("12.5");
    number.numeric = true;
    number.align = XlsxAlignCenter;
    sheet.setCell(0, 2, number);

    XlsxCell textNumber;
    textNumber.text = QStringLiteral("12.5");
    textNumber.numeric = false;
    sheet.setCell(0, 3, textNumber);

    XlsxCell oddBorder;
    oddBorder.text = QStringLiteral("border");
    oddBorder.left = static_cast<XlsxBorder>(99);
    sheet.setCell(0, 4, oddBorder);

    QVERIFY(saveSheetToXlsx(sheet, path));
    const QByteArray bytes = readAll(path);
    QVERIFY(!bytes.isEmpty());
    QVERIFY(bytes.contains("&amp;"));
    QVERIFY(bytes.contains("&lt;tag&gt;"));
    QVERIFY(bytes.contains("&quot;quoted&quot;"));
    QVERIFY(bytes.contains("&apos;apos&apos;"));
    QVERIFY(bytes.contains("<v>12.5</v>"));
    QVERIFY(bytes.contains("textRotation=\"45\""));
    QVERIFY(bytes.contains("wrapText=\"1\""));
    QVERIFY(bytes.contains("horizontal=\"left\""));
    QVERIFY(bytes.contains("horizontal=\"center\""));
    QVERIFY(bytes.contains("ht=\"20.00\""));
    QVERIFY(bytes.contains("<left style=\"none\">"));
    QVERIFY(!bytes.contains("<c r=\"A1\""));
}

void TestExport::sparseTableAndNullExport() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = QDir(dir.path()).filePath(QStringLiteral("sparse.xlsx"));

    QTableWidget table(1, 2);
    table.setItem(0, 0, new QTableWidgetItem(QStringLiteral("5")));
    // The second cell is empty and must be skipped.

    QVERIFY(saveTableToXlsx(&table, path));
    const QByteArray bytes = readAll(path);
    QVERIFY(bytes.contains("<v>5</v>"));
    QVERIFY(!bytes.contains("<c r=\"B2\""));

    // A null table is ignored before any dialog is shown.
    exportTableToXlsx(nullptr, nullptr, QStringLiteral("unused.xlsx"));
}

QTEST_MAIN(TestExport)
#include "test_export.moc"
