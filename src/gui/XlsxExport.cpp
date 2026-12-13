#include "gui/XlsxExport.h"

#include <QByteArray>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QStringList>
#include <QTableWidget>
#include <QVector>

#include <algorithm>

namespace attendance::gui {
namespace {

// ---------------------------------------------------------------- zip helpers
// .xlsx is a zip archive, so we need a very small zip writer.
// Files are stored without compression, that is allowed by the format.

quint32 crc32Of(const QByteArray& data) {
    static quint32 table[256];
    static bool ready = false;
    if (!ready) {
        for (quint32 index = 0; index < 256; ++index) {
            quint32 value = index;
            for (int bit = 0; bit < 8; ++bit) {
                value = (value & 1) ? (0xEDB88320u ^ (value >> 1)) : (value >> 1);
            }
            table[index] = value;
        }
        ready = true;
    }

    quint32 crc = 0xFFFFFFFFu;
    for (char byte : data) {
        crc = table[(crc ^ static_cast<quint8>(byte)) & 0xFF] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFFu;
}

void put16(QByteArray& out, quint16 value) {
    out.append(static_cast<char>(value & 0xFF));
    out.append(static_cast<char>((value >> 8) & 0xFF));
}

void put32(QByteArray& out, quint32 value) {
    for (int index = 0; index < 4; ++index) {
        out.append(static_cast<char>((value >> (8 * index)) & 0xFF));
    }
}

class ZipWriter {
public:
    explicit ZipWriter(const QString& path) : file_(path) {
        opened_ = file_.open(QIODevice::WriteOnly | QIODevice::Truncate);
    }

    bool isOpen() const { return opened_; }

    void addFile(const QString& name, const QByteArray& data) {
        Entry entry;
        entry.name = name.toUtf8();
        entry.crc = crc32Of(data);
        entry.size = static_cast<quint32>(data.size());
        entry.offset = static_cast<quint32>(file_.pos());

        QByteArray header;
        put32(header, 0x04034b50);             // local file header
        put16(header, 20);                     // version needed
        put16(header, 0);                      // flags
        put16(header, 0);                      // method: stored
        put16(header, 0);                      // time
        put16(header, 0);                      // date
        put32(header, entry.crc);
        put32(header, entry.size);
        put32(header, entry.size);
        put16(header, static_cast<quint16>(entry.name.size()));
        put16(header, 0);                      // extra field length
        header.append(entry.name);

        file_.write(header);
        file_.write(data);
        entries_.append(entry);
    }

    bool close() {
        const quint32 centralStart = static_cast<quint32>(file_.pos());

        for (const Entry& entry : entries_) {
            QByteArray header;
            put32(header, 0x02014b50);         // central directory header
            put16(header, 20);                 // version made by
            put16(header, 20);                 // version needed
            put16(header, 0);                  // flags
            put16(header, 0);                  // method: stored
            put16(header, 0);                  // time
            put16(header, 0);                  // date
            put32(header, entry.crc);
            put32(header, entry.size);
            put32(header, entry.size);
            put16(header, static_cast<quint16>(entry.name.size()));
            put16(header, 0);                  // extra field length
            put16(header, 0);                  // comment length
            put16(header, 0);                  // disk number
            put16(header, 0);                  // internal attributes
            put32(header, 0);                  // external attributes
            put32(header, entry.offset);
            header.append(entry.name);
            file_.write(header);
        }

        const quint32 centralSize =
            static_cast<quint32>(file_.pos()) - centralStart;

        QByteArray end;
        put32(end, 0x06054b50);                // end of central directory
        put16(end, 0);                         // this disk
        put16(end, 0);                         // disk with central directory
        put16(end, static_cast<quint16>(entries_.size()));
        put16(end, static_cast<quint16>(entries_.size()));
        put32(end, centralSize);
        put32(end, centralStart);
        put16(end, 0);                         // comment length
        file_.write(end);

        const bool ok = file_.error() == QFileDevice::NoError;
        file_.close();
        return ok;
    }

private:
    struct Entry {
        QByteArray name;
        quint32 crc = 0;
        quint32 size = 0;
        quint32 offset = 0;
    };

    QFile file_;
    QVector<Entry> entries_;
    bool opened_ = false;
};

// ---------------------------------------------------------------- xml helpers

QString escapeXml(const QString& text) {
    QString result = text;
    result.replace('&', QStringLiteral("&amp;"));
    result.replace('<', QStringLiteral("&lt;"));
    result.replace('>', QStringLiteral("&gt;"));
    result.replace('"', QStringLiteral("&quot;"));
    result.replace('\'', QStringLiteral("&apos;"));
    return result;
}

QString columnName(int index) {
    QString name;
    int value = index + 1;
    while (value > 0) {
        const int letter = (value - 1) % 26;
        name.prepend(QChar('A' + letter));
        value = (value - 1) / 26;
    }
    return name;
}

QString cellRef(int row, int column) {
    return QStringLiteral("%1%2").arg(columnName(column)).arg(row + 1);
}

// Numbers are stored as numbers, everything else as text.
bool looksLikeNumber(const QString& text) {
    if (text.isEmpty()) {
        return false;
    }
    for (const QChar symbol : text) {
        if (!symbol.isDigit() && symbol != '-' && symbol != '.') {
            return false;
        }
    }
    return true;
}

// Styles: plain, bordered number, bordered text, rotated title,
// wrapped small header and bold big header.
QByteArray stylesXml() {
    return QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<styleSheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">"
        "<fonts count=\"2\">"
        "<font><sz val=\"11\"/><name val=\"Calibri\"/></font>"
        "<font><b/><sz val=\"11\"/><name val=\"Calibri\"/></font>"
        "</fonts>"
        "<fills count=\"2\">"
        "<fill><patternFill patternType=\"none\"/></fill>"
        "<fill><patternFill patternType=\"gray125\"/></fill>"
        "</fills>"
        "<borders count=\"2\">"
        "<border><left/><right/><top/><bottom/><diagonal/></border>"
        "<border>"
        "<left style=\"thin\"><color rgb=\"FF000000\"/></left>"
        "<right style=\"thin\"><color rgb=\"FF000000\"/></right>"
        "<top style=\"thin\"><color rgb=\"FF000000\"/></top>"
        "<bottom style=\"thin\"><color rgb=\"FF000000\"/></bottom>"
        "<diagonal/>"
        "</border>"
        "</borders>"
        "<cellStyleXfs count=\"1\">"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\"/>"
        "</cellStyleXfs>"
        "<cellXfs count=\"6\">"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\" xfId=\"0\"/>"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"1\" xfId=\"0\""
        " applyBorder=\"1\" applyAlignment=\"1\">"
        "<alignment horizontal=\"center\" vertical=\"center\"/>"
        "</xf>"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"1\" xfId=\"0\""
        " applyBorder=\"1\" applyAlignment=\"1\">"
        "<alignment horizontal=\"left\" vertical=\"center\"/>"
        "</xf>"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"1\" xfId=\"0\""
        " applyBorder=\"1\" applyAlignment=\"1\">"
        "<alignment horizontal=\"center\" vertical=\"bottom\" textRotation=\"90\"/>"
        "</xf>"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"1\" xfId=\"0\""
        " applyBorder=\"1\" applyAlignment=\"1\">"
        "<alignment horizontal=\"center\" vertical=\"center\" wrapText=\"1\"/>"
        "</xf>"
        "<xf numFmtId=\"0\" fontId=\"1\" fillId=\"0\" borderId=\"1\" xfId=\"0\""
        " applyBorder=\"1\" applyAlignment=\"1\">"
        "<alignment horizontal=\"center\" vertical=\"center\" wrapText=\"1\"/>"
        "</xf>"
        "</cellXfs>"
        "<cellStyles count=\"1\"><cellStyle name=\"Normal\" xfId=\"0\""
        " builtinId=\"0\"/></cellStyles>"
        "</styleSheet>");
}

// Writes the whole .xlsx package around the prepared sheet.
bool writePackage(const QString& path, const QByteArray& sheetXml) {
    ZipWriter zip(path);
    if (!zip.isOpen()) {
        return false;
    }

    zip.addFile(QStringLiteral("[Content_Types].xml"), QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
        "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
        "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
        "<Override PartName=\"/xl/workbook.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml\"/>"
        "<Override PartName=\"/xl/worksheets/sheet1.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>"
        "<Override PartName=\"/xl/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml\"/>"
        "</Types>"));

    zip.addFile(QStringLiteral("_rels/.rels"), QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"xl/workbook.xml\"/>"
        "</Relationships>"));

    zip.addFile(QStringLiteral("xl/workbook.xml"), QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<workbook xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\" "
        "xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\">"
        "<sheets><sheet name=\"Отчёт\" sheetId=\"1\" r:id=\"rId1\"/></sheets>"
        "</workbook>"));

    zip.addFile(QStringLiteral("xl/_rels/workbook.xml.rels"), QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet\" Target=\"worksheets/sheet1.xml\"/>"
        "<Relationship Id=\"rId2\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles\" Target=\"styles.xml\"/>"
        "</Relationships>"));

    zip.addFile(QStringLiteral("xl/styles.xml"), stylesXml());
    zip.addFile(QStringLiteral("xl/worksheets/sheet1.xml"), sheetXml);

    return zip.close();
}

QByteArray sheetPrologue() {
    return QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">");
}

QByteArray buildTableSheet(const QTableWidget& table) {
    QString xml = QString::fromUtf8(sheetPrologue());

    // Column widths in Excel units, close to the screen width in pixels.
    xml += QStringLiteral("<cols>");
    for (int column = 0; column < table.columnCount(); ++column) {
        double width = table.columnWidth(column) / 7.5;
        width = std::clamp(width, 5.0, 60.0);
        xml += QStringLiteral("<col min=\"%1\" max=\"%1\" width=\"%2\" customWidth=\"1\"/>")
                   .arg(column + 1)
                   .arg(QString::number(width, 'f', 2));
    }
    xml += QStringLiteral("</cols><sheetData>");

    // The header is not a table row, so it goes first.
    xml += QStringLiteral("<row r=\"1\">");
    for (int column = 0; column < table.columnCount(); ++column) {
        const QTableWidgetItem* item = table.horizontalHeaderItem(column);
        const QString text = item ? item->text() : QString();
        xml += QStringLiteral(
                   "<c r=\"%1\" t=\"inlineStr\"><is><t xml:space=\"preserve\">%2</t></is></c>")
                   .arg(cellRef(0, column), escapeXml(text));
    }
    xml += QStringLiteral("</row>");

    for (int row = 0; row < table.rowCount(); ++row) {
        const int sheetRow = row + 2;
        xml += QStringLiteral("<row r=\"%1\">").arg(sheetRow);
        for (int column = 0; column < table.columnCount(); ++column) {
            const QTableWidgetItem* item = table.item(row, column);
            const QString text = item ? item->text() : QString();
            if (text.isEmpty()) {
                continue;
            }

            const QString cell = cellRef(row + 1, column);
            if (looksLikeNumber(text)) {
                xml += QStringLiteral("<c r=\"%1\"><v>%2</v></c>").arg(cell, text);
            } else {
                xml += QStringLiteral(
                           "<c r=\"%1\" t=\"inlineStr\"><is><t xml:space=\"preserve\">%2</t></is></c>")
                           .arg(cell, escapeXml(text));
            }
        }
        xml += QStringLiteral("</row>");
    }

    xml += QStringLiteral("</sheetData></worksheet>");
    return xml.toUtf8();
}

QByteArray buildCustomSheet(const XlsxSheet& sheet) {
    QString xml = QString::fromUtf8(sheetPrologue());

    if (!sheet.columnWidths().isEmpty()) {
        xml += QStringLiteral("<cols>");
        for (auto it = sheet.columnWidths().cbegin();
             it != sheet.columnWidths().cend(); ++it) {
            xml += QStringLiteral(
                       "<col min=\"%1\" max=\"%1\" width=\"%2\" customWidth=\"1\"/>")
                       .arg(it.key() + 1)
                       .arg(QString::number(it.value(), 'f', 2));
        }
        xml += QStringLiteral("</cols>");
    }

    xml += QStringLiteral("<sheetData>");
    for (int row = 0; row <= sheet.maxRow(); ++row) {
        xml += QStringLiteral("<row r=\"%1\"").arg(row + 1);
        if (sheet.rowHeights().contains(row)) {
            xml += QStringLiteral(" ht=\"%1\" customHeight=\"1\"")
                       .arg(QString::number(sheet.rowHeights().value(row), 'f', 2));
        }
        xml += QStringLiteral(">");

        const QMap<int, XlsxCell> cells = sheet.rows().value(row);
        for (auto it = cells.cbegin(); it != cells.cend(); ++it) {
            const XlsxCell& cell = it.value();
            const QString ref = cellRef(row, it.key());
            if (cell.text.isEmpty()) {
                // Empty cell still needs the style, that is where the border is.
                xml += QStringLiteral("<c r=\"%1\" s=\"%2\"/>").arg(ref).arg(cell.style);
            } else if (cell.style == XlsxNumber && looksLikeNumber(cell.text)) {
                xml += QStringLiteral("<c r=\"%1\" s=\"%2\"><v>%3</v></c>")
                           .arg(ref)
                           .arg(cell.style)
                           .arg(cell.text);
            } else {
                xml += QStringLiteral(
                           "<c r=\"%1\" s=\"%2\" t=\"inlineStr\"><is>"
                           "<t xml:space=\"preserve\">%3</t></is></c>")
                           .arg(ref)
                           .arg(cell.style)
                           .arg(escapeXml(cell.text));
            }
        }
        xml += QStringLiteral("</row>");
    }
    xml += QStringLiteral("</sheetData>");

    if (!sheet.merges().isEmpty()) {
        xml += QStringLiteral("<mergeCells count=\"%1\">").arg(sheet.merges().size());
        for (const QString& range : sheet.merges()) {
            xml += QStringLiteral("<mergeCell ref=\"%1\"/>").arg(range);
        }
        xml += QStringLiteral("</mergeCells>");
    }

    xml += QStringLiteral("</worksheet>");
    return xml.toUtf8();
}

} // namespace

void XlsxSheet::setColumnWidth(int column, double width) {
    columnWidths_.insert(column, width);
}

void XlsxSheet::setRowHeight(int row, double height) {
    rowHeights_.insert(row, height);
}

void XlsxSheet::setText(int row, int column, const QString& text, int style) {
    rows_[row].insert(column, XlsxCell{text, style});
}

void XlsxSheet::merge(int topRow, int leftColumn, int bottomRow, int rightColumn) {
    merges_.append(QStringLiteral("%1:%2")
                       .arg(cellRef(topRow, leftColumn),
                            cellRef(bottomRow, rightColumn)));
}

int XlsxSheet::maxRow() const {
    int result = 0;
    for (auto it = rows_.cbegin(); it != rows_.cend(); ++it) {
        result = std::max(result, it.key());
    }
    for (auto it = rowHeights_.cbegin(); it != rowHeights_.cend(); ++it) {
        result = std::max(result, it.key());
    }
    return result;
}

int XlsxSheet::maxColumn() const {
    int result = 0;
    for (auto it = rows_.cbegin(); it != rows_.cend(); ++it) {
        for (auto column = it.value().cbegin(); column != it.value().cend(); ++column) {
            result = std::max(result, column.key());
        }
    }
    for (auto it = columnWidths_.cbegin(); it != columnWidths_.cend(); ++it) {
        result = std::max(result, it.key());
    }
    return result;
}

bool saveTableToXlsx(const QTableWidget* table, const QString& path) {
    if (table == nullptr || path.isEmpty()) {
        return false;
    }
    return writePackage(path, buildTableSheet(*table));
}

bool saveSheetToXlsx(const XlsxSheet& sheet, const QString& path) {
    if (path.isEmpty()) {
        return false;
    }
    return writePackage(path, buildCustomSheet(sheet));
}

void exportTableToXlsx(QWidget* parent,
                       QTableWidget* table,
                       const QString& fileName) {
    if (table == nullptr) {
        return;
    }

    const QString path = QFileDialog::getSaveFileName(
        parent, QStringLiteral("Экспорт отчёта в Excel"), fileName,
        QStringLiteral("Файлы Excel (*.xlsx)"));
    if (path.isEmpty()) {
        return;
    }

    if (!saveTableToXlsx(table, path)) {
        QMessageBox::warning(parent, QStringLiteral("Ошибка"),
                             QStringLiteral("Не удалось сохранить отчёт."));
        return;
    }

    QMessageBox::information(
        parent, QStringLiteral("Экспорт завершён"),
        QStringLiteral("Отчёт сохранён:\n%1").arg(path));
}

void exportSheetToXlsx(QWidget* parent,
                       const XlsxSheet& sheet,
                       const QString& fileName) {
    const QString path = QFileDialog::getSaveFileName(
        parent, QStringLiteral("Экспорт ведомости в Excel"), fileName,
        QStringLiteral("Файлы Excel (*.xlsx)"));
    if (path.isEmpty()) {
        return;
    }

    if (!saveSheetToXlsx(sheet, path)) {
        QMessageBox::warning(parent, QStringLiteral("Ошибка"),
                             QStringLiteral("Не удалось сохранить ведомость."));
        return;
    }

    QMessageBox::information(
        parent, QStringLiteral("Экспорт завершён"),
        QStringLiteral("Ведомость сохранена:\n%1").arg(path));
}

} // namespace attendance::gui
