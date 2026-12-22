@echo off
setlocal
cd /d "%~dp0"
if not defined GLFW_ROOT set "GLFW_ROOT=..\..\..\graphics2026-tutorial\glfw"
if not exist build mkdir build
if exist "..\..\..\graphics2026-tutorial\build" for %%I in ("..\..\..\graphics2026-tutorial\build") do set "TMP=%%~fI"
set "TEMP=%TMP%"
g++ -std=c++17 -O1 -Wall main.cpp -I "%GLFW_ROOT%\include" -L "%GLFW_ROOT%\lib" -static -lglfw3 -lopengl32 -lgdi32 -o build\graphics_lab2.exe
if errorlevel 1 exit /b 1
echo Built build\graphics_lab2.exe


