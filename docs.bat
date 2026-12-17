@echo off
chcp 65001 >nul
setlocal

if exist "C:\msys64\mingw64\bin\doxygen.exe" set "PATH=C:\msys64\mingw64\bin;%PATH%"

where doxygen >nul 2>nul
if errorlevel 1 (
    echo Doxygen не найден. Установите его через MSYS2:
    echo   C:\msys64\usr\bin\pacman.exe -S --needed mingw-w64-x86_64-doxygen mingw-w64-x86_64-graphviz
    exit /b 1
)

doxygen Doxyfile
if errorlevel 1 exit /b 1

echo.
echo Документация готова: docs\doxygen\html\index.html
