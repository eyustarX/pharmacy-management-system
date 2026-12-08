@echo off
echo Building Pharmacy Management System...
g++ -std=c++17 -Wall -Wextra -Iinclude src\*.cpp -o pharmacy.exe
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo [ERROR] Build failed! Check the compiler errors above.
    exit /b %ERRORLEVEL%
)
echo [OK] Build succeeded: pharmacy.exe
echo Run with: pharmacy.exe
