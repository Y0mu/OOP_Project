#pragma once

#include <QString>

class QTableWidget;
class QWidget;

namespace attendance::gui {

// Сохранить таблицу в файл CSV (разделитель «;», кодировка UTF-8 с BOM).
// Возвращает true, если файл удалось записать.
bool saveTableCsv(const QTableWidget* table, const QString& path);

// Спросить у пользователя путь и сохранить таблицу в CSV.
void exportTableCsv(QWidget* parent, const QTableWidget* table, const QString& fileName);

} // namespace attendance::gui
