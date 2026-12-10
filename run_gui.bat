@echo off
setlocal
set "PATH=C:\msys64\ucrt64\bin;%PATH%"

if not exist "%~dp0SimpleBankApplication.exe" (
    call "%~dp0build_gui.bat"
    if errorlevel 1 exit /b 1
)

powershell -NoProfile -Command "Start-Process -FilePath '%~dp0SimpleBankApplication.exe' -WorkingDirectory '%~dp0src'"
