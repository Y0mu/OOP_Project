#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "gui/MainWindow.h"
#include "gui/Theme.h"
#include "gui/Widgets.h"
#include "storage/CsvDataStorage.h"
#include "storage/SqliteDataStorage.h"

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QMessageBox>
#include <QPalette>
#include <QStringList>
#include <QStyleHints>

#include <iostream>
#include <memory>

namespace {

struct Options {
    QString databasePath = QStringLiteral("data/attendance.db");
    QString csvDirectory = QStringLiteral("data");
    QString screenshotDirectory;
    bool screenshot = false;
};

void printUsage() {
    std::cout << "Использование: attendance_gui [параметры]\n\n"
                 "  --database <путь>   файл SQLite (по умолчанию data/attendance.db)\n"
                 "  --csv-dir <путь>    каталог CSV для первичного импорта (data)\n"
                 "  --screenshot <путь> сохранить снимки страниц и выйти\n"
                 "  --help, -h          показать справку\n";
}

bool parseOptions(const QStringList& arguments, Options& options) {
    for (int index = 1; index < arguments.size(); ++index) {
        const QString& argument = arguments[index];

        if (argument == QStringLiteral("--help") ||
            argument == QStringLiteral("-h")) {
            printUsage();
            return false;
        }
        if (argument == QStringLiteral("--database")) {
            if (++index >= arguments.size()) {
                std::cerr << "Ошибка: после --database нужен путь.\n";
                return false;
            }
            options.databasePath = arguments[index];
            continue;
        }
        if (argument == QStringLiteral("--csv-dir")) {
            if (++index >= arguments.size()) {
                std::cerr << "Ошибка: после --csv-dir нужен путь.\n";
                return false;
            }
            options.csvDirectory = arguments[index];
            continue;
        }
        if (argument == QStringLiteral("--screenshot")) {
            if (++index >= arguments.size()) {
                std::cerr << "Ошибка: после --screenshot нужен путь.\n";
                return false;
            }
            options.screenshot = true;
            options.screenshotDirectory = arguments[index];
            continue;
        }

        std::cerr << "Неизвестный аргумент: "
                  << argument.toStdString() << "\n";
        printUsage();
        return false;
    }
    return true;
}

// First run: if there is no SQLite DB but CSV files exist,
// import them (works with the console version).
void openDatabase(attendance::DatabaseManager& database,
                  const Options& options) {
    auto sqlite =
        std::make_unique<attendance::SqliteDataStorage>(
            options.databasePath.toStdString());

    if (sqlite->exists()) {
        database.setStorage(std::move(sqlite));
        database.load();
        return;
    }

    attendance::CsvDataStorage csv(options.csvDirectory.toStdString());
    if (csv.exists()) {
        database.setStorage(std::make_unique<attendance::CsvDataStorage>(
            options.csvDirectory.toStdString()));
        database.load();

        database.setStorage(
            std::make_unique<attendance::SqliteDataStorage>(
                options.databasePath.toStdString()));
        database.save();
        return;
    }

    database.setStorage(std::move(sqlite));
}

} // namespace

int main(int argc, char* argv[]) {
    Options options;

    QStringList arguments;
    for (int index = 0; index < argc; ++index) {
        arguments.append(QString::fromLocal8Bit(argv[index]));
    }
    if (!parseOptions(arguments, options)) {
        return arguments.contains(QStringLiteral("--help")) ||
                       arguments.contains(QStringLiteral("-h"))
                   ? 0
                   : 2;
    }

    // Screenshot mode for UI checks.
    // It needs no display.
    if (options.screenshot) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }

    QApplication application(argc, argv);
    QApplication::setApplicationName(
        QStringLiteral("Учёт посещаемости учебных занятий"));
    QApplication::setOrganizationName(QStringLiteral("НГУ"));
    application.setStyle(QStringLiteral("Fusion"));
    application.setFont(QFont(QStringLiteral("Segoe UI"), 9));

    // Always use light colors, even if Windows has the dark theme.
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    application.styleHints()->setColorScheme(Qt::ColorScheme::Light);
#endif

    QPalette lightPalette;
    lightPalette.setColor(QPalette::Window, QColor("#F3F5F6"));
    lightPalette.setColor(QPalette::WindowText, QColor("#2C3238"));
    lightPalette.setColor(QPalette::Base, QColor("#FFFFFF"));
    lightPalette.setColor(QPalette::AlternateBase, QColor("#F7F8F9"));
    lightPalette.setColor(QPalette::Text, QColor("#2C3238"));
    lightPalette.setColor(QPalette::Button, QColor("#FFFFFF"));
    lightPalette.setColor(QPalette::ButtonText, QColor("#2C3238"));
    lightPalette.setColor(QPalette::Highlight, QColor("#EFF8E3"));
    lightPalette.setColor(QPalette::HighlightedText, QColor("#2C3238"));
    lightPalette.setColor(QPalette::ToolTipBase, QColor("#2C3238"));
    lightPalette.setColor(QPalette::ToolTipText, QColor("#FFFFFF"));
    lightPalette.setColor(QPalette::PlaceholderText, QColor("#9AA1A8"));
    lightPalette.setColor(QPalette::Disabled, QPalette::Text,
                          QColor("#AEB6BD"));
    lightPalette.setColor(QPalette::Disabled, QPalette::ButtonText,
                          QColor("#AEB6BD"));
    lightPalette.setColor(QPalette::Disabled, QPalette::WindowText,
                          QColor("#AEB6BD"));
    application.setPalette(lightPalette);

    application.setStyleSheet(attendance::gui::theme::styleSheet());
    application.installEventFilter(new attendance::gui::SelectableTextFilter(&application));

    attendance::DatabaseManager& database =
        attendance::DatabaseManager::getInstance();

    try {
        openDatabase(database, options);
    } catch (const attendance::AppException& error) {
        std::cerr << "Ошибка базы данных: " << error.what() << "\n";
        QMessageBox::critical(
            nullptr, QStringLiteral("Ошибка базы данных"),
            QString::fromStdString(error.what()));
        return 1;
    }

    attendance::gui::MainWindow window(database);
    window.resize(1440, 900);
    window.show();

    if (options.screenshot) {
        window.captureScreens(options.screenshotDirectory);
        return 0;
    }

    return application.exec();
}
