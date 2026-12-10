@echo off
setlocal
set "PATH=C:\msys64\ucrt64\bin;%PATH%"

for /f "delims=" %%F in ('pkg-config --cflags gtk+-3.0') do set "GTK_CFLAGS=%%F"
for /f "delims=" %%F in ('pkg-config --libs gtk+-3.0') do set "GTK_LIBS=%%F"
if not defined GTK_CFLAGS (
    echo GTK 3 was not found. Install mingw-w64-ucrt-x86_64-gtk3 and pkgconf in MSYS2.
    exit /b 1
)

pushd "%~dp0src"
gcc -std=c11 -Wall -Wextra -Wno-unused-parameter -Wno-discarded-qualifiers ^
    -o "..\SimpleBankApplication.exe" greet_main.c dashboard.c bank_management.c encryptdecrypt.c ^
    -Wl,--export-all-symbols %GTK_CFLAGS% %GTK_LIBS%
set "BUILD_RESULT=%ERRORLEVEL%"
popd
exit /b %BUILD_RESULT%
