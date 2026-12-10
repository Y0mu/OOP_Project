#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "storage/CsvDataStorage.h"
#include "ui/ConsoleApplication.h"
#include "ui/DemoScenario.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

void configureConsole() {
#ifdef _WIN32
    // UTF-8 console for Windows.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

void printUsage(const char* executable) {
    std::cout << "Использование: " << executable
              << " [--demo] [--data-dir <каталог>]\n\n";
    std::cout << "  --demo            запустить демонстрационный сценарий\n";
    std::cout << "                    (данные сохраняются в <каталог>/demo)\n";
    std::cout << "  --data-dir <путь> каталог CSV-файлов (по умолчанию: data)\n";
    std::cout << "  --help, -h        показать эту справку\n";
}

} // namespace

int main(int argc, char* argv[]) {
    configureConsole();

    std::string dataDirectory = "data";
    bool demoMode = false;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--demo") {
            demoMode = true;
        } else if (argument == "--data-dir") {
            if (i + 1 >= argc) {
                std::cerr << "Ошибка: после --data-dir требуется путь.\n";
                return 2;
            }
            dataDirectory = argv[++i];
        } else if (argument == "--help" || argument == "-h") {
            printUsage(argv[0]);
            return 0;
        } else {
            std::cerr << "Неизвестный аргумент: " << argument << "\n";
            printUsage(argv[0]);
            return 2;
        }
    }

    try {
        auto& database = attendance::DatabaseManager::getInstance();

        if (demoMode) {
            const std::filesystem::path demoDirectory =
                std::filesystem::path(dataDirectory) / "demo";
            attendance::DemoScenario::run(database, demoDirectory.string());
            return 0;
        }

        database.setStorage(
            std::make_unique<attendance::CsvDataStorage>(dataDirectory));

        attendance::ConsoleApplication application(database, dataDirectory);
        application.run();
    } catch (const attendance::AppException& error) {
        std::cerr << "Ошибка: " << error.what() << "\n";
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "Непредвиденная ошибка: " << error.what() << "\n";
        return 1;
    }

    return 0;
}
