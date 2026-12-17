#pragma once

#include "gui/XlsxExport.h"

#include <QString>
#include <QTableWidget>

namespace attendance::gui {

/// @brief Строит лист Excel для отчёта по группе или предмету.
///
/// На листе есть объединённый заголовок над таблицей и рамка вокруг неё:
/// тонкие линии внутри, средние — по краям. Первая строка таблицы
/// становится шапкой, остальные — строками данных.
/// @param title Заголовок отчёта над таблицей.
/// @param table Заполненная таблица Qt со столбцами и строками.
/// @return Готовый лист для сохранения в .xlsx.
XlsxSheet buildReportSheet(const QString& title, const QTableWidget& table);

} // namespace attendance::gui
