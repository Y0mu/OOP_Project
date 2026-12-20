@echo off
setlocal
pushd "%~dp0"

if not exist "build-gui\attendance_gui.exe" (
    echo Сначала соберите проект: build_gui.bat
    popd
    exit /b 1
)

start "" "build-gui\attendance_gui.exe" %*
popd
exit /b 0
