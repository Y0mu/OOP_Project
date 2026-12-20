#pragma once

#include <QString>

class QTableWidget;
class QWidget;

namespace attendance::gui {

/// @brief Сохраняет таблицу в файл Excel (.xlsx).
/// @return true, если файл записан.
bool saveTableXlsx(const QTableWidget* table, const QString& path);

/// @brief Спрашивает путь и сохраняет таблицу в .xlsx.
void exportTableXlsx(QWidget* parent, const QTableWidget* table, const QString& fileName);

} // namespace attendance::gui
