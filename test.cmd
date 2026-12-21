@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
set "ADC=Development/Mcal/Adc"
set "CFG=Development/Mcal/cfg"
set "TEST=Validation/IntegrationTest/Adc"
gcc -std=c11 -Wall -Wextra -Werror -Wconversion -pedantic -O2 -DADC_HOST_TEST -I%ADC% -I%CFG% -I%TEST% %ADC%/Adc_*.c %CFG%/Adc_PBcfg.c %TEST%/*.c -o build/validate.exe
if errorlevel 1 exit /b 1
build\validate.exe hardware
if errorlevel 1 exit /b 1
build\validate.exe
exit /b %errorlevel%
