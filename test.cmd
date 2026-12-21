@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
gcc -std=c11 -Wall -Wextra -Werror -Wconversion -pedantic -O2 -IDevelopment/Mcal/Adc -IDevelopment/IoHwAb/IoHwAb_Adc Development/Mcal/Adc/Adc.c Development/Mcal/cfg/Adc_PBcfg.c Validation/IntegrationTest/Adc/Test_Adc_Init.c -o build/validate.exe
if errorlevel 1 exit /b 1
build\validate.exe plain
if errorlevel 1 exit /b 1
build\validate.exe
exit /b %errorlevel%
