#include "gui/Xlsx.h"

#include <QByteArray>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QTableWidget>
#include <QVector>

#include <algorithm>

namespace attendance::gui {

namespace {

// Файл .xlsx — это ZIP-архив с XML-файлами внутри.
// Архив собираем сами, без сторонних библиотек, и храним файлы без сжатия.

// CRC32 нужен в заголовке ZIP для проверки целостности файла.
quint32 crc32(const QByteArray& data) {
    // Таблицу считаем один раз и запоминаем.
    static quint32 table[256];
    static bool ready = false;
    if (!ready) {
        for (quint32 i = 0; i < 256; ++i) {
            quint32 value = i;
            for (int bit = 0; bit < 8; ++bit) {
                value = (value & 1) ? (0xEDB88320u ^ (value >> 1)) : (value >> 1);
            }
            table[i] = value;
        }
        ready = true;
    }

    quint32 result = 0xFFFFFFFFu;
    for (char byte : data) {
        result = table[(result ^ static_cast<quint8>(byte)) & 0xFF] ^ (result >> 8);
    }
    return result ^ 0xFFFFFFFFu;
}

// Числа в ZIP записываются в little-endian (сначала младший байт).
void put16(QByteArray& out, quint16 value) {
    out.append(static_cast<char>(value & 0xFF));
    out.append(static_cast<char>(value >> 8));
}

void put32(QByteArray& out, quint32 value) {
    for (int i = 0; i < 4; ++i) out.append(static_cast<char>(value >> (8 * i)));
}

// Маленький класс для записи ZIP-архива: добавляем файлы и закрываем архив.
class ZipWriter {
public:
    explicit ZipWriter(const QString& path) : file_(path) {
        opened_ = file_.open(QIODevice::WriteOnly | QIODevice::Truncate);
    }

    bool isOpen() const { return opened_; }

    void addFile(const QString& name, const QByteArray& data) {
        // Запоминаем сведения о файле для центрального каталога в конце архива.
        Entry entry{name.toUtf8(), crc32(data), quint32(data.size()), quint32(file_.pos())};

        // Локальный заголовок файла.
        QByteArray header;
        put32(header, 0x04034b50);  // сигнатура локального заголовка
        put16(header, 20);          // версия, необходимая для распаковки
        put16(header, 0);           // флаги
        put16(header, 0);           // метод сжатия: 0 — без сжатия
        put16(header, 0);           // время изменения
        put16(header, 0);           // дата изменения
        put32(header, entry.crc);
        put32(header, entry.size);  // сжатый размер
        put32(header, entry.size);  // исходный размер (они равны, сжатия нет)
        put16(header, quint16(entry.name.size()));
        put16(header, 0);           // длина дополнительных данных
        header.append(entry.name);

        file_.write(header);
        file_.write(data);
        entries_.append(entry);
    }

    bool finish() {
        // Центральный каталог: список всех файлов архива.
        const quint32 centralStart = quint32(file_.pos());
        for (const Entry& entry : entries_) {
            QByteArray header;
            put32(header, 0x02014b50);  // сигнатура записи центрального каталога
            put16(header, 20);          // версия, которой создан архив
            put16(header, 20);          // версия, необходимая для распаковки
            put16(header, 0);           // флаги
            put16(header, 0);           // метод сжатия
            put16(header, 0);           // время изменения
            put16(header, 0);           // дата изменения
            put32(header, entry.crc);
            put32(header, entry.size);
            put32(header, entry.size);
            put16(header, quint16(entry.name.size()));
            put16(header, 0);           // длина дополнительных данных
            put16(header, 0);           // комментарий к файлу
            put16(header, 0);           // номер диска
            put16(header, 0);           // внутренние атрибуты
            put32(header, 0);           // внешние атрибуты
            put32(header, entry.offset);  // где в файле лежит этот файл
            header.append(entry.name);
            file_.write(header);
        }

        // Конец центрального каталога.
        const quint32 centralSize = quint32(file_.pos()) - centralStart;
        QByteArray end;
        put32(end, 0x06054b50);  // сигнатура конца центрального каталога
        put16(end, 0);           // номер этого диска
        put16(end, 0);           // номер диска с началом каталога
        put16(end, quint16(entries_.size()));
        put16(end, quint16(entries_.size()));
        put32(end, centralSize);
        put32(end, centralStart);
        put16(end, 0);           // длина комментария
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

// Экранируем символы, которые в XML имеют особый смысл.
QString escapeXml(const QString& text) {
    QString result = text;
    result.replace('&', QStringLiteral("&amp;"));
    result.replace('<', QStringLiteral("&lt;"));
    result.replace('>', QStringLiteral("&gt;"));
    result.replace('"', QStringLiteral("&quot;"));
    result.replace('\'', QStringLiteral("&apos;"));
    return result;
}

// Номер столбца в буквенной записи Excel: 0 -> A, 1 -> B, ..., 26 -> AA.
QString columnName(int index) {
    QString name;
    for (int value = index + 1; value > 0; value = (value - 1) / 26) {
        name.prepend(QChar('A' + (value - 1) % 26));
    }
    return name;
}

// Похожа ли строка на число (тогда в Excel запишем её как число).
bool looksNumeric(const QString& text) {
    if (text.isEmpty()) return false;
    bool digit = false;
    for (const QChar symbol : text) {
        if (symbol.isDigit()) {
            digit = true;
        } else if (symbol != '.' && symbol != '-') {
            return false;
        }
    }
    return digit;
}

// Собираем XML главного листа книги: заголовки и данные таблицы.
QByteArray buildSheetXml(const QTableWidget& table) {
    QString xml = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\"><cols>");

    // Ширина столбцов.
    for (int column = 0; column < table.columnCount(); ++column) {
        const double width = std::clamp(table.columnWidth(column) / 7.5, 8.0, 60.0);
        xml += QStringLiteral("<col min=\"%1\" max=\"%1\" width=\"%2\" customWidth=\"1\"/>")
                   .arg(column + 1).arg(width, 0, 'f', 1);
    }
    xml += QStringLiteral("</cols><sheetData>");

    // Первая строка — заголовки столбцов, остальные — данные таблицы.
    for (int row = 0; row <= table.rowCount(); ++row) {
        xml += QStringLiteral("<row r=\"%1\">").arg(row + 1);
        for (int column = 0; column < table.columnCount(); ++column) {
            const QTableWidgetItem* item =
                row == 0 ? table.horizontalHeaderItem(column) : table.item(row - 1, column);
            const QString text = item == nullptr ? QString() : item->text();
            if (text.isEmpty()) continue;

            const QString ref = columnName(column) + QString::number(row + 1);
            if (row > 0 && looksNumeric(text)) {
                xml += QStringLiteral("<c r=\"%1\"><v>%2</v></c>").arg(ref, text);
            } else {
                xml += QStringLiteral("<c r=\"%1\" t=\"inlineStr\" s=\"%2\">"
                                      "<is><t xml:space=\"preserve\">%3</t></is></c>")
                           .arg(ref).arg(row == 0 ? 1 : 0).arg(escapeXml(text));
            }
        }
        xml += QStringLiteral("</row>");
    }
    xml += QStringLiteral("</sheetData></worksheet>");
    return xml.toUtf8();
}

// Остальные XML-файлы, без которых Excel не откроет книгу.
// Они всегда одинаковые, поэтому храним их готовыми строками.

const char* kContentTypes =
    R"xml(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>)xml"
    R"xml(<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">)xml"
    R"xml(<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>)xml"
    R"xml(<Default Extension="xml" ContentType="application/xml"/>)xml"
    R"xml(<Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/>)xml"
    R"xml(<Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/>)xml"
    R"xml(<Override PartName="/xl/styles.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml"/></Types>)xml";

const char* kRootRels =
    R"xml(<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="xl/workbook.xml"/></Relationships>)xml";

const char* kWorkbook =
    R"xml(<?xml version="1.0" encoding="UTF-8" standalone="yes"?><workbook xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships"><sheets><sheet name="Отчёт" sheetId="1" r:id="rId1"/></sheets></workbook>)xml";

const char* kWorkbookRels =
    R"xml(<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet" Target="worksheets/sheet1.xml"/><Relationship Id="rId2" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles" Target="styles.xml"/></Relationships>)xml";

const char* kStyles =
    R"xml(<?xml version="1.0" encoding="UTF-8" standalone="yes"?><styleSheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main"><fonts count="2"><font><sz val="11"/><name val="Calibri"/></font><font><b/><sz val="11"/><name val="Calibri"/></font></fonts><fills count="2"><fill><patternFill patternType="none"/></fill><fill><patternFill patternType="gray125"/></fill></fills><borders count="1"><border><left/><right/><top/><bottom/><diagonal/></border></borders><cellStyleXfs count="1"><xf numFmtId="0" fontId="0" fillId="0" borderId="0"/></cellStyleXfs><cellXfs count="2"><xf numFmtId="0" fontId="0" fillId="0" borderId="0" xfId="0"/><xf numFmtId="0" fontId="1" fillId="0" borderId="0" xfId="0" applyFont="1"/></cellXfs></styleSheet>)xml";

} // namespace

bool saveTableXlsx(const QTableWidget* table, const QString& path) {
    if (table == nullptr || path.isEmpty()) return false;

    ZipWriter zip(path);
    if (!zip.isOpen()) return false;

    zip.addFile(QStringLiteral("[Content_Types].xml"), QByteArray(kContentTypes));
    zip.addFile(QStringLiteral("_rels/.rels"), QByteArray(kRootRels));
    zip.addFile(QStringLiteral("xl/workbook.xml"), QByteArray(kWorkbook));
    zip.addFile(QStringLiteral("xl/_rels/workbook.xml.rels"), QByteArray(kWorkbookRels));
    zip.addFile(QStringLiteral("xl/styles.xml"), QByteArray(kStyles));
    zip.addFile(QStringLiteral("xl/worksheets/sheet1.xml"), buildSheetXml(*table));

    return zip.finish();
}

void exportTableXlsx(QWidget* parent, const QTableWidget* table, const QString& fileName) {
    // Спрашиваем, куда сохранить файл.
    const QString path = QFileDialog::getSaveFileName(
        parent, QStringLiteral("Экспорт отчёта в Excel"), fileName,
        QStringLiteral("Файлы Excel (*.xlsx)"));
    if (path.isEmpty()) return;

    if (!saveTableXlsx(table, path)) {
        QMessageBox::warning(parent, QStringLiteral("Ошибка"),
                             QStringLiteral("Не удалось сохранить отчёт."));
        return;
    }

    QMessageBox::information(parent, QStringLiteral("Экспорт завершён"),
                             QStringLiteral("Отчёт сохранён:\n%1").arg(path));
}

} // namespace attendance::gui