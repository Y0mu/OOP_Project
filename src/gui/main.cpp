#include "database/Database.h"
#include "gui/MainWindow.h"
#include "gui/Theme.h"

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QMessageBox>
#include <QPalette>
#include <QStyleHints>

#include <cstdio>

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Учёт посещаемости учебных занятий"));

    // Единый стиль оформления для всех систем.
    application.setStyle(QStringLiteral("Fusion"));
    application.setFont(QFont(QStringLiteral("Segoe UI"), 9));

    // Светлая цветовая схема обязательна: с тёмной палитрой Fusion
    // таблицы на Windows становятся фиолетовыми и чёрными.
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    application.styleHints()->setColorScheme(Qt::ColorScheme::Light);
#endif

    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#F5F6F7"));
    palette.setColor(QPalette::WindowText, QColor("#2C3238"));
    palette.setColor(QPalette::Base, QColor("#FFFFFF"));
    palette.setColor(QPalette::AlternateBase, QColor("#F7F8F9"));
    palette.setColor(QPalette::Text, QColor("#2C3238"));
    palette.setColor(QPalette::Button, QColor("#FFFFFF"));
    palette.setColor(QPalette::ButtonText, QColor("#2C3238"));
    palette.setColor(QPalette::Highlight, QColor("#EFF8E3"));
    palette.setColor(QPalette::HighlightedText, QColor("#2C3238"));
    palette.setColor(QPalette::ToolTipBase, QColor("#2C3238"));
    palette.setColor(QPalette::ToolTipText, QColor("#FFFFFF"));
    palette.setColor(QPalette::PlaceholderText, QColor("#9AA1A8"));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor("#AEB6BD"));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#AEB6BD"));
    palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor("#AEB6BD"));
    application.setPalette(palette);
    application.setStyleSheet(attendance::gui::theme::styleSheet());

    // По умолчанию база лежит в data/attendance.db, путь можно поменять через --database.
    QString databasePath = QStringLiteral("data/attendance.db");
    const QStringList arguments = QCoreApplication::arguments();
    for (int index = 1; index < arguments.size(); ++index) {
        if (arguments[index] == QStringLiteral("--database") && index + 1 < arguments.size()) {
            databasePath = arguments[++index];
        } else if (arguments[index] == QStringLiteral("--help") ||
                   arguments[index] == QStringLiteral("-h")) {
            std::printf("Использование: attendance_gui [--database <путь>]\n");
            return 0;
        }
    }

    // Открываем базу. Если не получилось — показываем ошибку и выходим.
    attendance::Database& database = attendance::Database::instance();
    if (!database.open(databasePath)) {
        QMessageBox::critical(nullptr, QStringLiteral("Ошибка базы данных"),
                              database.lastError());
        return 1;
    }

    attendance::gui::MainWindow window(database);
    window.show();
    return application.exec();
}