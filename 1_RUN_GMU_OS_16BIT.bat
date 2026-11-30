
@echo off
title GMU OS 0.1 - 16-Bit PBL Edition (QEMU i386)
echo ========================================================
echo   GM UNIVERSITY - UE25CS2304 OPERATING SYSTEM (PBL)
echo   GMU OS 0.1 (16-bit Real Mode Edition)
echo   Developer: Mahi Jadhav - USN: U25E01CC022 - CSE-CC
echo ========================================================
echo.

set "QEMU=C:\Program Files\qemu\qemu-system-i386.exe"
if not exist "%QEMU%" (
    for /f "tokens=*" %%i in ('where qemu-system-i386.exe 2^>nul') do set "QEMU=%%i"
)

if not exist "%QEMU%" (
    echo [ERROR] qemu-system-i386.exe not found!
    echo Please make sure QEMU is installed in C:\Program Files\qemu\
    pause
    exit /b 1
)

set "NEW_FLP=%~dp0GMU-OS-64\original\GMU_OS_0.1_C_Oriented\disk_images\gmuos_new.flp"
if exist "%NEW_FLP%" (
    copy /y "%NEW_FLP%" "%~dp0GMU-OS-64\original\GMU_OS_0.1_C_Oriented\disk_images\gmuos.flp" >nul 2>&1
    if not errorlevel 1 (
        del "%NEW_FLP%" >nul 2>&1
    )
)

set "FLP=%~dp0GMU-OS-64\original\GMU_OS_0.1_C_Oriented\disk_images\gmuos.flp"
if exist "%NEW_FLP%" set "FLP=%NEW_FLP%"
if not exist "%FLP%" set "FLP=%~dp0disk_images\gmuos.flp"

if not exist "%FLP%" (
    echo [ERROR] Floppy image not found: %FLP%
    echo Please run 2_BUILD_GMU_OS_16BIT.bat first to build the OS.
    pause
    exit /b 1
)

echo [BOOT] Starting GMU OS 0.1 in QEMU...
echo.
if "%1"=="audio" (
    "%QEMU%" -m 16 -drive format=raw,file="%FLP%",if=floppy,index=0 -boot order=a -audiodev dsound,id=snd0 -machine pcspk-audiodev=snd0
) else (
    "%QEMU%" -m 16 -drive format=raw,file="%FLP%",if=floppy,index=0 -boot order=a
)

echo.
echo ========================================================
echo [QEMU] Session closed.
echo ========================================================
pause
