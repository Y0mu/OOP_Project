@echo off
chcp 65001 >nul
setlocal EnableExtensions
pushd "%~dp0"

rem Find MSYS2 with the MinGW-w64 toolchain (D:\msys64 is this machine's install).
set "MSYS_ROOT="
if exist "D:\msys64\mingw64\bin\cmake.exe" set "MSYS_ROOT=D:\msys64"
if not defined MSYS_ROOT if exist "C:\msys64\mingw64\bin\cmake.exe" set "MSYS_ROOT=C:\msys64"
if not defined MSYS_ROOT (
    echo MSYS2 с CMake не найден. Установите зависимости:
    echo   pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-qt6-base mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja
    popd
    exit /b 1
)
if not exist "%MSYS_ROOT%\mingw64\bin\g++.exe" (
    echo GCC не найден в %MSYS_ROOT%\mingw64. Установите его:
    echo   pacman -S --needed mingw-w64-x86_64-gcc
    popd
    exit /b 1
)
set "PATH=%MSYS_ROOT%\mingw64\bin;%MSYS_ROOT%\ucrt64\bin;%MSYS_ROOT%\usr\bin;%PATH%"
set "QT_PREFIX=%MSYS_ROOT:\=/%/mingw64"

cmake -S . -B build-gui -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QT_PREFIX%"
if errorlevel 1 goto :fail

cmake --build build-gui
if errorlevel 1 goto :fail

cmake --build build-gui --target deploy_gui
if errorlevel 1 goto :fail

echo.
echo Сборка завершена:
echo   графическая версия: build-gui\attendance_gui.exe
echo Запуск из папки проекта: build-gui\attendance_gui.exe
popd
exit /b 0

:fail
popd
echo Сборка не удалась.
exit /b 1
