@echo off
if "%1"=="16" (
    call "%~dp01_RUN_GMU_OS_16BIT.bat"
) else if "%1"=="16bit" (
    call "%~dp01_RUN_GMU_OS_16BIT.bat"
) else (
    call "%~dp03_RUN_GMU_OS_64BIT.bat"
)
