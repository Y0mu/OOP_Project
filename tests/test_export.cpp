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
    void statementSheetLayout();
    void statementSheetEdgeCases();
    void reportSheetLayout();
    void savedStatementFile();
    void savedTableFile();
};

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

QTEST_MAIN(TestExport)
#include "test_export.moc"
