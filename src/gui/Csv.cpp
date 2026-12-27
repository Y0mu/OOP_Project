#include "gui/Csv.h"

#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QStringConverter>
#include <QStringList>
#include <QTableWidget>
#include <QTextStream>

namespace attendance::gui {

namespace {

// Если в тексте есть разделитель, кавычки или перенос строки,
// поле берётся в кавычки, а сами кавычки удваиваются.
QString csvField(const QString& text) {
    if (!text.contains(QLatin1Char(';')) && !text.contains(QLatin1Char('"')) &&
        !text.contains(QLatin1Char('\n')) && !text.contains(QLatin1Char('\r'))) {
        return text;
    }
    QString escaped = text;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

} // namespace

bool saveTableCsv(const QTableWidget* table, const QString& path) {
    if (table == nullptr || path.isEmpty()) return false;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << QChar(0xFEFF);  // BOM, чтобы Excel правильно определил кодировку

    // Заголовки столбцов, затем строки таблицы.
    QStringList header;
    for (int column = 0; column < table->columnCount(); ++column) {
        const QTableWidgetItem* item = table->horizontalHeaderItem(column);
        header.append(item == nullptr ? QString() : item->text());
    }
    out << header.join(QLatin1Char(';')) << '\n';

    for (int row = 0; row < table->rowCount(); ++row) {
        QStringList cells;
        for (int column = 0; column < table->columnCount(); ++column) {
            const QTableWidgetItem* item = table->item(row, column);
            cells.append(csvField(item == nullptr ? QString() : item->text()));
        }
        out << cells.join(QLatin1Char(';')) << '\n';
    }

    out.flush();
    return out.status() == QTextStream::Ok && file.error() == QFileDevice::NoError;
}

void exportTableCsv(QWidget* parent, const QTableWidget* table, const QString& fileName) {
    const QString path = QFileDialog::getSaveFileName(
        parent, QStringLiteral("Экспорт отчёта в CSV"), fileName,
        QStringLiteral("Файлы CSV (*.csv)"));
    if (path.isEmpty()) return;

    if (!saveTableCsv(table, path)) {
        QMessageBox::warning(parent, QStringLiteral("Ошибка"),
                             QStringLiteral("Не удалось сохранить отчёт."));
        return;
    }

    QMessageBox::information(parent, QStringLiteral("Экспорт завершён"),
                             QStringLiteral("Отчёт сохранён:\n%1").arg(path));
}

} // namespace attendance::gui
