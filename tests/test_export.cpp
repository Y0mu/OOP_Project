#include "gui/Xlsx.h"

#include <gtest/gtest.h>
#include <QApplication>
#include <QFile>
#include <QTableWidget>
#include <QTemporaryDir>

using namespace attendance::gui;

TEST(ExportTest, SavesXlsxPackage) {
    // Готовим небольшую таблицу: два студента и разные значения в клетках.
    QTableWidget table(2, 3);
    table.setHorizontalHeaderLabels({QStringLiteral("№"), QStringLiteral("ФИО"),
                                     QStringLiteral("Посещаемость")});
    table.setItem(0, 0, new QTableWidgetItem(QStringLiteral("1")));
    table.setItem(0, 1, new QTableWidgetItem(QStringLiteral("Иванов Иван")));
    table.setItem(0, 2, new QTableWidgetItem(QStringLiteral("50.00 %")));
    table.setItem(1, 0, new QTableWidgetItem(QStringLiteral("2")));
    // В имени специально есть символы <, > и & — их надо экранировать в XML.
    table.setItem(1, 1, new QTableWidgetItem(QStringLiteral("Петров <Пётр> & Ко")));
    table.setItem(1, 2, new QTableWidgetItem(QStringLiteral("0.00 %")));
    table.setColumnWidth(1, 150);

    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("report.xlsx"));
    ASSERT_TRUE(saveTableXlsx(&table, path));

    QFile file(path);
    ASSERT_TRUE(file.open(QIODevice::ReadOnly));
    const QByteArray data = file.readAll();

    // Проверяем, что получился ZIP-архив и в нём есть нужные части книги Excel.
    EXPECT_TRUE(data.startsWith("PK\x03\x04"));
    EXPECT_TRUE(data.contains("xl/worksheets/sheet1.xml"));
    EXPECT_TRUE(data.contains("xl/workbook.xml"));
    EXPECT_TRUE(data.contains("[Content_Types].xml"));
    EXPECT_TRUE(data.contains("Иванов Иван"));
    EXPECT_TRUE(data.contains("Петров &lt;Пётр&gt; &amp; Ко"));
    // Число записано как число, а не как текст.
    EXPECT_TRUE(data.contains("<c r=\"A2\"><v>1</v></c>"));

    // Ошибочные случаи: папки для файла нет и таблица не передана.
    EXPECT_FALSE(saveTableXlsx(&table, dir.filePath(QStringLiteral("missing/report.xlsx"))));
    EXPECT_FALSE(saveTableXlsx(nullptr, path));
}

int main(int argc, char** argv) {
    // Тесту нужен QApplication (он создаёт QTableWidget), но окно показывать не надо.
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}