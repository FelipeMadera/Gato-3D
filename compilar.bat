@echo off
rem =====================================================================
rem  Compila Gato3D.exe en Windows con el compilador de Dev-C++ 6.3
rem  (TDM-GCC 9.2). Sirve desde VS Code, cmd o PowerShell:
rem      compilar.bat            (cmd)
rem      .\compilar.bat          (PowerShell / terminal de VS Code)
rem      .\compilar.bat correr   (compila y abre el juego)
rem  El .exe sale estatico: corre en otra PC sin instalar nada.
rem =====================================================================
setlocal enabledelayedexpansion
cd /d "%~dp0"

rem --- Buscar el compilador de Dev-C++ ---
set "TDM=C:\Program Files (x86)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin"
if not exist "%TDM%\g++.exe" set "TDM=C:\Program Files\Embarcadero\Dev-Cpp\TDM-GCC-64\bin"
if exist "%TDM%\g++.exe" set "PATH=%TDM%;%PATH%"

where g++ >nul 2>nul
if errorlevel 1 (
    echo No encuentro g++. Revisa la ruta de TDM-GCC al inicio de este archivo.
    exit /b 1
)
if not exist "raylib\windows\lib\libraylib.a" (
    echo Falta raylib\windows\lib\libraylib.a. Corre primero: armar_raylib_windows.bat
    exit /b 1
)

rem --- Juntar todos los .cpp de src (sin depender de comodines) ---
set "ARCHIVOS="
for %%f in (src\*.cpp) do set "ARCHIVOS=!ARCHIVOS! %%f"

echo Compilando...
g++ %ARCHIVOS% -o Gato3D.exe -O2 -std=c++17 -Wall -I raylib\include -L raylib\windows\lib -lraylib -lopengl32 -lgdi32 -lwinmm -static -mwindows
if errorlevel 1 (
    echo Hubo errores al compilar.
    exit /b 1
)
echo Listo: Gato3D.exe

if /i "%~1"=="correr" start "" Gato3D.exe
