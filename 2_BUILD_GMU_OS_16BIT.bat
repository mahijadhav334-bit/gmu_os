@echo off
title Rebuilding GMU OS 0.1 (16-Bit PBL Edition)
echo ========================================================
echo   GM UNIVERSITY - UE25CS2304 OPERATING SYSTEM (PBL)
echo   Rebuilding GMU OS 0.1 Kernel and Disk Image
echo   Developer: Mahi Jadhav - USN: U25E01CC022 - CSE-CC
echo ========================================================
echo.

powershell -ExecutionPolicy Bypass -File "%~dp0GMU-OS-64\original\GMU_OS_0.1_C_Oriented\build-gmu.ps1"
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo [ERROR] Build failed! Check the output above.
    pause
    exit /b %ERRORLEVEL%
)

echo.
echo ========================================================
echo [SUCCESS] Build completed!
echo To test the OS, run: 1_RUN_GMU_OS_16BIT.bat
echo ========================================================
pause
