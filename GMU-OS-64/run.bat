@echo off
set "QEMU=C:\Program Files\qemu\qemu-system-x86_64.exe"
set "EDK2=%~dp0..\build\edk2-x86_64-code.fd"
if not exist "%EDK2%" set "EDK2=%~dp0build\edk2-x86_64-code.fd"
if not exist "%EDK2%" set "EDK2=C:\PROGRA~1\qemu\share\edk2-x86_64-code.fd"
if not exist "%EDK2%" set "EDK2=C:\Program Files\qemu\share\edk2-x86_64-code.fd"

if not exist "%QEMU%" (
    echo [ERROR] QEMU executable not found at: %QEMU%
    echo Please install QEMU using the setup installer in your Downloads folder:
    echo   qemu-w64-setup-20260811.exe
    echo.
    pause
    exit /b 1
)

if exist "%~dp0build\gmuos64-uefi.iso" (
    set "ISO=%~dp0build\gmuos64-uefi.iso"
) else if exist "%~dp0GMU-OS-64\build\gmuos64-uefi.iso" (
    set "ISO=%~dp0GMU-OS-64\build\gmuos64-uefi.iso"
) else (
    echo [ERROR] gmuos64-uefi.iso not found!
    pause
    exit /b 1
)

echo Starting GMU OS 64 in QEMU (UEFI mode with Audio)...
"%QEMU%" -drive if=pflash,format=raw,readonly=on,file="%EDK2%" -cdrom "%ISO%" -m 512M -audiodev dsound,id=snd0 -machine pc,pcspk-audiodev=snd0
if errorlevel 1 (
    echo [NOTICE] DirectSound audio failed or unavailable. Retrying in standard mode...
    "%QEMU%" -drive if=pflash,format=raw,readonly=on,file="%EDK2%" -cdrom "%ISO%" -m 512M
)
