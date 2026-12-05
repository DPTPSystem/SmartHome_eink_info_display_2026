@echo off
setlocal

for %%I in ("%~dp0..\..") do set "PROJECT_ROOT=%%~fI"
set "PYTHON_SCRIPT=%PROJECT_ROOT%\python\convert_bg800x480.py"
set "INPUT_BMP=%PROJECT_ROOT%\IMG\bg800x480.bmp"
set "OUTPUT_HEADER=%PROJECT_ROOT%\STM32F072\SmartHome_2026\Drivers\BSP\EPD\UC8179\bg800x480_1bit.h"

where py >nul 2>nul
if errorlevel 1 (
    python "%PYTHON_SCRIPT%" --input "%INPUT_BMP%" --output "%OUTPUT_HEADER%"
) else (
    py -3 "%PYTHON_SCRIPT%" --input "%INPUT_BMP%" --output "%OUTPUT_HEADER%"
)

if errorlevel 1 (
    echo.
    echo Background conversion failed.
    pause
    exit /b 1
)

echo.
echo Background conversion completed.
pause
exit /b 0
