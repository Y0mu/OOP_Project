#pragma once

#include "database/Database.h"
#include "report/GroupReport.h"

#include <QWidget>
#include <memory>

class QComboBox;
class QLabel;
class QTableWidget;

namespace attendance::gui {

/// @brief Единственный отчёт: посещаемость всех студентов выбранной группы.
class ReportPage : public QWidget {
public:
    explicit ReportPage(Database& database, QWidget* parent = nullptr);
    void refresh();

private:
    void buildReport();
    void exportXlsx();

    Database& database_;
    std::unique_ptr<IReportStrategy> strategy_;
    QComboBox* groupBox_ = nullptr;
    QLabel* summary_ = nullptr;
    QTableWidget* table_ = nullptr;
};

} // namespace attendance::gui
