#pragma once

#include <QMap>
#include <QString>
#include <QVector>

class QTableWidget;
class QWidget;

namespace attendance::gui {

/// @brief Толщина рамки клетки.
enum XlsxBorder {
    XlsxNoBorder = 0,  ///< Без рамки.
    XlsxThin = 1,      ///< Тонкая внутренняя линия.
    XlsxMedium = 2     ///< Средняя внешняя рамка.
};

/// @brief Выравнивание текста внутри клетки.
enum XlsxAlign {
    XlsxAlignAuto = 0,   ///< По умолчанию.
    XlsxAlignLeft = 1,   ///< По левому краю.
    XlsxAlignCenter = 2  ///< По центру.
};

/// @brief Одна клетка листа отчёта.
struct XlsxCell {
    QString text;                      ///< Текст клетки.
    bool bold = false;                 ///< Жирный шрифт.
    bool wrap = false;                 ///< Перенос текста в клетке.
    int rotation = 0;                  ///< Градусы, 0 = обычный текст.
    XlsxAlign align = XlsxAlignAuto;   ///< Выравнивание текста.
    bool numeric = false;              ///< Хранить как число, а не как текст.
    int left = XlsxNoBorder;           ///< Левая рамка.
    int right = XlsxNoBorder;          ///< Правая рамка.
    int top = XlsxNoBorder;            ///< Верхняя рамка.
    int bottom = XlsxNoBorder;         ///< Нижняя рамка.
};

/// @brief Лист, собранный вручную.
///
/// Клетки могут иметь рамки, жирный текст, поворот и объединение,
/// поэтому файл может выглядеть как официальный бланк.
class XlsxSheet {
public:
    /// @brief Задаёт ширину столбца в единицах Excel.
    void setColumnWidth(int column, double width);
    /// @brief Задаёт высоту строки в пунктах.
    void setRowHeight(int row, double height);
    /// @brief Ставит клетку в позицию с индексами с нуля.
    void setCell(int row, int column, const XlsxCell& cell);

    /// @brief Ставит обычную текстовую клетку без рамок.
    void setText(int row, int column, const QString& text);

    /// @brief Объединяет прямоугольную область клеток.
    void merge(int topRow, int leftColumn, int bottomRow, int rightColumn);

    /// @return Наибольший индекс строки на листе.
    int maxRow() const;
    /// @return Наибольший индекс столбца на листе.
    int maxColumn() const;

    /// @return Ширины столбцов по индексу.
    const QMap<int, double>& columnWidths() const { return columnWidths_; }
    /// @return Высоты строк по индексу.
    const QMap<int, double>& rowHeights() const { return rowHeights_; }
    /// @return Клетки по строке и столбцу.
    const QMap<int, QMap<int, XlsxCell>>& rows() const { return rows_; }
    /// @return Объединённые диапазоны вида "A1:F1".
    const QVector<QString>& merges() const { return merges_; }

private:
    QMap<int, double> columnWidths_;
    QMap<int, double> rowHeights_;
    QMap<int, QMap<int, XlsxCell>> rows_;
    QVector<QString> merges_;
};

/// @brief Сохраняет таблицу Qt как отчёт Excel (.xlsx).
///
/// Ширины столбцов берутся из таблицы, поэтому файл похож на экран.
/// @param table Таблица для сохранения.
/// @param path Файл назначения.
/// @return true, если файл записан.
bool saveTableToXlsx(const QTableWidget* table, const QString& path);

/// @brief Спрашивает имя файла и сохраняет таблицу в .xlsx.
/// @param parent Родительское окно диалога.
/// @param table Таблица для сохранения.
/// @param fileName Предлагаемое имя файла.
void exportTableToXlsx(QWidget* parent,
                       QTableWidget* table,
                       const QString& fileName);

/// @brief Сохраняет собранный вручную лист по указанному пути.
/// @param sheet Лист для сохранения.
/// @param path Файл назначения.
/// @return true, если файл записан.
bool saveSheetToXlsx(const XlsxSheet& sheet, const QString& path);

/// @brief Спрашивает имя файла и сохраняет собранный вручную лист.
/// @param parent Родительское окно диалога.
/// @param sheet Лист для сохранения.
/// @param fileName Предлагаемое имя файла.
void exportSheetToXlsx(QWidget* parent,
                       const XlsxSheet& sheet,
                       const QString& fileName);

} // namespace attendance::gui
