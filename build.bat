@echo off
setlocal

echo [1/3] Poisk pybind11...
for /f "delims=" %%i in ('py -m pybind11 --cmakedir') do set PYBIND11_DIR=%%i

echo [2/3] Generaciya proekta CMake...
cmake -S . -B build -Dpybind11_DIR="%PYBIND11_DIR%"
if %errorlevel% neq 0 exit /b %errorlevel%

echo [3/3] Sborka modulya Release...
cmake --build build --config Release
if %errorlevel% neq 0 exit /b %errorlevel%

copy /Y build\Release\battleship_core*.pyd . >nul
echo Gotovo! Modul battleship_core uspeshno sobran v koren proekta.
