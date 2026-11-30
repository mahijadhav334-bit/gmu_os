@echo off
set "QEMU=C:\Program Files\qemu\qemu-system-i386.exe"
set "FLP=%~dp0disk_images\gmuos.flp"

if not exist "%QEMU%" (
    echo [ERROR] qemu-system-i386.exe not found at %QEMU%!
    pause
    exit /b 1
)

echo Starting GMU OS 0.1 (16-bit PBL Edition) in QEMU...
"%QEMU%" -m 16 -fda "%FLP%"
