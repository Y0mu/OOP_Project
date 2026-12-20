#pragma once

#include <QString>

class QTableWidget;
class QWidget;

namespace attendance::gui {

// Сохранить таблицу в файл Excel (.xlsx).
// Возвращает true, если файл удалось записать.
bool saveTableXlsx(const QTableWidget* table, const QString& path);

// Спросить у пользователя путь и сохранить таблицу в .xlsx.
void exportTableXlsx(QWidget* parent, const QTableWidget* table, const QString& fileName);

} // namespace attendance::gui