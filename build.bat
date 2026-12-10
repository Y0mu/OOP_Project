@echo off
chcp 65001 >nul
setlocal

if not exist build mkdir build

g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude ^
    src\main.cpp ^
    src\core\TextUtils.cpp ^
    src\core\DateUtils.cpp ^
    src\core\Validators.cpp ^
    src\domain\Enums.cpp ^
    src\domain\Person.cpp ^
    src\domain\Student.cpp ^
    src\domain\Teacher.cpp ^
    src\domain\Lesson.cpp ^
    src\domain\AttendanceRecord.cpp ^
    src\factory\EducationalEntityFactory.cpp ^
    src\storage\CsvDataStorage.cpp ^
    src\database\DatabaseManager.cpp ^
    src\report\ReportUtils.cpp ^
    src\report\ReportStrategies.cpp ^
    src\ui\ConsoleApplication.cpp ^
    src\ui\DemoScenario.cpp ^
    -o build\attendance.exe

if errorlevel 1 (
    echo.
    echo Ошибка сборки.
    exit /b 1
)

echo.
echo Сборка завершена: build\attendance.exe
