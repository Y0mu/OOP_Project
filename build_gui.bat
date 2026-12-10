@echo off
chcp 65001 >nul
setlocal

where cmake >nul 2>nul
if errorlevel 1 (
    echo CMake не найден. Установите его через MSYS2:
    echo   pacman -S mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja
    exit /b 1
)

cmake -S . -B build-gui -G Ninja -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1

cmake --build build-gui
if errorlevel 1 exit /b 1

echo.
echo Сборка завершена:
echo   консольная версия : build-gui\attendance.exe
echo   графическая версия: build-gui\attendance_gui.exe
