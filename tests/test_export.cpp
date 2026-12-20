#include "gui/Xlsx.h"

#include <QApplication>
#include <QFile>
#include <QTableWidget>
#include <QTemporaryDir>

#include <cstdio>

using namespace attendance::gui;

static int failures = 0;
#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            ++failures;                                                      \
        }                                                                    \
    } while (false)

int main(int argc, char* argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);

    QTableWidget table(2, 3);
    table.setHorizontalHeaderLabels({QStringLiteral("№"), QStringLiteral("ФИО"),
                                     QStringLiteral("Посещаемость")});
    table.setItem(0, 0, new QTableWidgetItem(QStringLiteral("1")));
    table.setItem(0, 1, new QTableWidgetItem(QStringLiteral("Иванов Иван")));
    table.setItem(0, 2, new QTableWidgetItem(QStringLiteral("50.00 %")));
    table.setItem(1, 0, new QTableWidgetItem(QStringLiteral("2")));
    table.setItem(1, 1, new QTableWidgetItem(QStringLiteral("Петров <Пётр> & Ко")));
    table.setItem(1, 2, new QTableWidgetItem(QStringLiteral("0.00 %")));
    table.setColumnWidth(1, 150);

    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("report.xlsx"));
    CHECK(saveTableXlsx(&table, path));
    QFile file(path);
    CHECK(file.open(QIODevice::ReadOnly));
    const QByteArray data = file.readAll();
    CHECK(data.startsWith("PK\x03\x04"));
    CHECK(data.contains("xl/worksheets/sheet1.xml"));
    CHECK(data.contains("xl/workbook.xml"));
    CHECK(data.contains("[Content_Types].xml"));
    CHECK(data.contains("Иванов Иван"));
    CHECK(data.contains("Петров &lt;Пётр&gt; &amp; Ко"));
    CHECK(data.contains("<c r=\"A2\"><v>1</v></c>"));
    CHECK(!saveTableXlsx(&table, dir.filePath(QStringLiteral("missing/report.xlsx"))));
    CHECK(!saveTableXlsx(nullptr, path));

    if (failures == 0) std::printf("test_export: OK\n");
    return failures == 0 ? 0 : 1;
}
