@echo off
chcp 65001 >nul
setlocal
pushd "%~dp0"

rem Find MSYS2 with Doxygen (D:\msys64 is this machine's install).
set "MSYS_ROOT="
if exist "D:\msys64\mingw64\bin\doxygen.exe" set "MSYS_ROOT=D:\msys64"
if not defined MSYS_ROOT if exist "C:\msys64\mingw64\bin\doxygen.exe" set "MSYS_ROOT=C:\msys64"
if defined MSYS_ROOT set "PATH=%MSYS_ROOT%\mingw64\bin;%MSYS_ROOT%\ucrt64\bin;%PATH%"

where doxygen >nul 2>nul
if errorlevel 1 (
    echo Doxygen не найден. Установите его через MSYS2:
    echo   pacman -S --needed mingw-w64-x86_64-doxygen mingw-w64-ucrt-x86_64-graphviz
    popd
    exit /b 1
)

rem Doxygen on Windows cannot create the output directory itself for non-ASCII project paths.
if not exist "docs\doxygen" mkdir "docs\doxygen"

doxygen Doxyfile
if errorlevel 1 (
    popd
    exit /b 1
)

echo.
echo Документация готова: docs\doxygen\html\index.html
popd
exit /b 0
