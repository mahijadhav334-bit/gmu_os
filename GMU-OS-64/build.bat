@echo off
setlocal
echo ========================================================
echo Building GMU OS 64-Bit (UEFI Long Mode)
echo Academic Course: UE25CS2304 OS with Practice (PBL)
echo Student: Mahi Jadhav ^| USN: U25E01CC022 ^| Section: CSE-CC
echo ========================================================

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\build_kernel.ps1"
if %ERRORLEVEL% neq 0 (
    echo [ERROR] Kernel compilation failed!
    pause
    exit /b 1
)

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\inject_kernel_to_iso.ps1"
if %ERRORLEVEL% neq 0 (
    echo [ERROR] ISO injection failed!
    pause
    exit /b 1
)

echo.
echo [SUCCESS] GMU OS 64 Kernel and UEFI ISO successfully built!
echo Launch with 3_RUN_GMU_OS_64BIT.bat
echo ========================================================
