#include "gui/Csv.h"

#include <gtest/gtest.h>
#include <QApplication>
#include <QFile>
#include <QTableWidget>
#include <QTemporaryDir>

using namespace attendance::gui;

TEST(ExportTest, SavesCsvFile) {
    // Готовим небольшую таблицу: два студента и разные значения в клетках.
    QTableWidget table(2, 3);
    table.setHorizontalHeaderLabels({QStringLiteral("№"), QStringLiteral("ФИО"),
                                     QStringLiteral("Посещаемость")});
    table.setItem(0, 0, new QTableWidgetItem(QStringLiteral("1")));
    table.setItem(0, 1, new QTableWidgetItem(QStringLiteral("Иванов Иван")));
    table.setItem(0, 2, new QTableWidgetItem(QStringLiteral("50.00 %")));
    table.setItem(1, 0, new QTableWidgetItem(QStringLiteral("2")));
    // В имени специально есть разделитель и кавычки — поле должно попасть в кавычки.
    table.setItem(1, 1, new QTableWidgetItem(QStringLiteral("Петров; Пётр \"Мл.\"")));
    table.setItem(1, 2, new QTableWidgetItem(QStringLiteral("0.00 %")));

    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("report.csv"));
    ASSERT_TRUE(saveTableCsv(&table, path));

    QFile file(path);
    ASSERT_TRUE(file.open(QIODevice::ReadOnly));
    const QByteArray data = file.readAll();

    // Файл в UTF-8 с BOM, разделитель — «;».
    EXPECT_TRUE(data.startsWith(QByteArray::fromHex("EFBBBF")));
    const QString text = QString::fromUtf8(data);
    EXPECT_TRUE(text.contains(QStringLiteral("№;ФИО;Посещаемость")));
    EXPECT_TRUE(text.contains(QStringLiteral("1;Иванов Иван;50.00 %")));
    EXPECT_TRUE(text.contains(QStringLiteral("2;\"Петров; Пётр \"\"Мл.\"\"\";0.00 %")));

    // Ошибочные случаи: папки для файла нет и таблица не передана.
    EXPECT_FALSE(saveTableCsv(&table, dir.filePath(QStringLiteral("missing/report.csv"))));
    EXPECT_FALSE(saveTableCsv(nullptr, path));
}

int main(int argc, char** argv) {
    // Тесту нужен QApplication (он создаёт QTableWidget), но окно показывать не надо.
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
