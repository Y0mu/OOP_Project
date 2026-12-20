#include "gui/ReportPage.h"

#include "gui/ComboSearch.h"
#include "gui/Theme.h"
#include "gui/Xlsx.h"
#include "report/GroupReport.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

namespace attendance::gui {

ReportPage::ReportPage(Database& database, QWidget* parent)
    : QWidget(parent),
      database_(database),
      strategy_(std::make_unique<GroupReportStrategy>()) {
    setObjectName("Page");

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(10);

    QLabel* title = new QLabel(QStringLiteral("Отчёт по группе"), this);
    title->setObjectName("Title");
    root->addWidget(title);

    // Выбор группы и кнопка экспорта.
    QHBoxLayout* controls = new QHBoxLayout();
    controls->addWidget(new QLabel(QStringLiteral("Группа:"), this));

    groupBox_ = new QComboBox(this);
    groupBox_->setMinimumWidth(180);
    makeComboSearchable(groupBox_);
    controls->addWidget(groupBox_);

    controls->addStretch();

    QPushButton* exportButton = new QPushButton(QStringLiteral("Экспорт в Excel"), this);
    exportButton->setObjectName("Primary");
    controls->addWidget(exportButton);

    root->addLayout(controls);

    summary_ = new QLabel(this);
    root->addWidget(summary_);

    // Таблица отчёта: по одной строке на студента.
    table_ = new QTableWidget(this);
    table_->setColumnCount(7);
    table_->setHorizontalHeaderLabels(
        {QStringLiteral("№"), QStringLiteral("ФИО"), QStringLiteral("Занятий"),
         QStringLiteral("Присутствовал"), QStringLiteral("Уваж."), QStringLiteral("Неуваж."),
         QStringLiteral("Посещаемость")});
    table_->verticalHeader()->setVisible(false);
    table_->verticalHeader()->setDefaultSectionSize(32);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    for (int column = 2; column < table_->columnCount(); ++column) {
        table_->horizontalHeader()->setSectionResizeMode(column, QHeaderView::ResizeToContents);
    }
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);
    root->addWidget(table_, 1);

    connect(groupBox_, &QComboBox::currentIndexChanged, this, [this](int) { buildReport(); });
    connect(exportButton, &QPushButton::clicked, this, &ReportPage::exportXlsx);

    refresh();
}

void ReportPage::refresh() {
    // Перечитываем список групп, стараясь оставить прежнюю группу выбранной.
    const QString previous = comboValue(groupBox_);

    const QSignalBlocker blocker(groupBox_);
    groupBox_->clear();
    for (const QString& group : database_.groups()) groupBox_->addItem(group, group);

    const int index = groupBox_->findData(previous);
    groupBox_->setCurrentIndex(index >= 0 ? index : (groupBox_->count() > 0 ? 0 : -1));

    buildReport();
}

void ReportPage::buildReport() {
    const QString group = comboValue(groupBox_);

    // Страница не знает, как именно считается отчёт: она просто просит стратегию.
    // Это виртуальный вызов: сработает generate() той стратегии, которая подставлена.
    const GroupReport report = strategy_->generate(database_, group);

    table_->setRowCount(0);
    if (group.isEmpty()) {
        summary_->setText(QStringLiteral("Нет групп"));
        return;
    }

    table_->setRowCount(report.rows.size());
    for (int row = 0; row < report.rows.size(); ++row) {
        const GroupReportRow& entry = report.rows[row];
        const QStringList values{
            QString::number(row + 1),
            entry.student.fullName,
            QString::number(entry.stats.lessons),
            QString::number(entry.stats.present),
            QString::number(entry.stats.excused),
            QString::number(entry.stats.unexcused),
            QString::number(entry.stats.percent(), 'f', 2) + QStringLiteral(" %")};

        for (int column = 0; column < values.size(); ++column) {
            QTableWidgetItem* item = new QTableWidgetItem(values[column]);
            item->setTextAlignment(column == 1 ? (Qt::AlignLeft | Qt::AlignVCenter)
                                               : Qt::AlignCenter);

            // Низкую посещаемость подсвечиваем красным, нормальную — зелёным.
            if (column == 6) {
                item->setForeground(QColor(entry.stats.percent() < 60.0
                                               ? theme::absentUnexcused()
                                               : theme::present()));
            }
            table_->setItem(row, column, item);
        }
    }

    summary_->setText(QStringLiteral("Студентов: %1   Занятий: %2   Посещаемость: %3 %")
                          .arg(report.rows.size())
                          .arg(report.lessons.size())
                          .arg(report.total.percent(), 0, 'f', 2));
}

void ReportPage::exportXlsx() {
    const QString group = comboValue(groupBox_);
    if (group.isEmpty()) return;
    exportTableXlsx(this, table_, QStringLiteral("report_%1.xlsx").arg(group));
}

} // namespace attendance::gui