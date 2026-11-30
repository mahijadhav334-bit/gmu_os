@echo off
cd /d "%~dp0"
title GMU OS 64 - 64-Bit Modern Edition (QEMU x86_64)
echo ========================================================
echo   GM UNIVERSITY - GMU OS 64 (Modern 64-bit Edition)
echo   Limine Bootloader + 32-bpp Graphical Desktop
echo   Developer: Mahi Jadhav - USN: U25E01CC022 - CSE-CC
echo ========================================================
echo.

set "QEMU=C:\Program Files\qemu\qemu-system-x86_64.exe"
if not exist "%QEMU%" (
    for /f "tokens=*" %%i in ('where qemu-system-x86_64.exe 2^>nul') do set "QEMU=%%i"
)

if not exist "%QEMU%" (
    echo [ERROR] qemu-system-x86_64.exe not found!
    echo Please make sure QEMU is installed in C:\Program Files\qemu\
    pause
    exit /b 1
)

set "EDK2=%~dp0build\edk2-x86_64-code.fd"
if not exist "%EDK2%" set "EDK2=%~dp0GMU-OS-64\build\edk2-x86_64-code.fd"
if not exist "%EDK2%" set "EDK2=C:\PROGRA~1\qemu\share\edk2-x86_64-code.fd"
if not exist "%EDK2%" set "EDK2=C:\Program Files\qemu\share\edk2-x86_64-code.fd"

if exist "%~dp0build\gmuos64-uefi.iso" (
    set "ISO=%~dp0build\gmuos64-uefi.iso"
) else if exist "%~dp0GMU-OS-64\build\gmuos64-uefi.iso" (
    set "ISO=%~dp0GMU-OS-64\build\gmuos64-uefi.iso"
) else (
    echo [ERROR] gmuos64-uefi.iso not found!
    pause
    exit /b 1
)

echo [BOOT] Starting GMU OS 64 in QEMU (UEFI mode)...
echo.
if "%1"=="audio" (
    "%QEMU%" -drive if=pflash,format=raw,readonly=on,file="%EDK2%" -cdrom "%ISO%" -m 512M -audiodev dsound,id=snd0 -machine pc,pcspk-audiodev=snd0
) else (
    "%QEMU%" -drive if=pflash,format=raw,readonly=on,file="%EDK2%" -cdrom "%ISO%" -m 512M
)

echo.
echo ========================================================
echo [QEMU] Session closed.
echo ========================================================
pause
