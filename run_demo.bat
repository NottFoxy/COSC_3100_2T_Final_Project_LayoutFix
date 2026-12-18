@echo off
setlocal
cd /d "%~dp0"
chcp 65001 >nul
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release || goto :error
cmake --build build --config Release || goto :error
set "program=build\Release\layoutfix.exe"
if not exist "%program%" set "program=build\layoutfix.exe"
"%program%" --test || goto :error
"%program%" --demo
exit /b %errorlevel%
:error
echo Build or regression check failed. See README.md for prerequisites.
pause
exit /b 1
