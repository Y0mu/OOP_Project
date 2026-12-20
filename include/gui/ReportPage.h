#pragma once

#include "database/Database.h"
#include "report/GroupReport.h"

#include <QWidget>

#include <memory>

class QComboBox;
class QLabel;
class QTableWidget;

namespace attendance::gui {

// Страница отчёта: выбираем группу и видим посещаемость всех её студентов.
class ReportPage : public QWidget {
public:
    explicit ReportPage(Database& database, QWidget* parent = nullptr);

    // Перечитать список групп и заново построить отчёт.
    void refresh();

private:
    void buildReport();
    void exportXlsx();

    Database& database_;

    // Стратегия хранится через указатель на интерфейс, поэтому сюда можно
    // подставить любую реализацию IReportStrategy.
    std::unique_ptr<IReportStrategy> strategy_;

    QComboBox* groupBox_ = nullptr;
    QLabel* summary_ = nullptr;
    QTableWidget* table_ = nullptr;
};

} // namespace attendance::gui