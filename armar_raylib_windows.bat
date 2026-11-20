@echo off
rem =====================================================================
rem  Arma (compila) raylib 6.0 en Windows con el compilador de Dev-C++ 6.3
rem  una sola vez, y deja el resultado en:
rem      raylib\include\          raylib.h, raymath.h, rlgl.h
rem      raylib\windows\lib\      libraylib.a
rem  Antes: descarga el codigo de raylib 6.0 (ver LEEME.md) y descomprimelo
rem  para que exista terceros\raylib-6.0\src\raylib.h
rem =====================================================================
setlocal
cd /d "%~dp0"

set "TDM=C:\Program Files (x86)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin"
if not exist "%TDM%\gcc.exe" set "TDM=C:\Program Files\Embarcadero\Dev-Cpp\TDM-GCC-64\bin"
if not exist "%TDM%\gcc.exe" (
    echo No encuentro el compilador de Dev-C++ en "%TDM%".
    exit /b 1
)
set "PATH=%TDM%;%PATH%"

if not exist "terceros\raylib-6.0\src\raylib.h" (
    echo No encuentro terceros\raylib-6.0\src\raylib.h
    echo Descarga el codigo de raylib 6.0 y descomprimelo en terceros\raylib-6.0
    exit /b 1
)

echo Compilando raylib 6.0 (tarda 1 o 2 minutos)...
pushd terceros\raylib-6.0\src
mingw32-make PLATFORM=PLATFORM_DESKTOP -B
if errorlevel 1 (
    popd
    echo Fallo la compilacion de raylib. Copia el error y pasaselo a Claude.
    exit /b 1
)
popd

if not exist "raylib\include" mkdir "raylib\include"
if not exist "raylib\windows\lib" mkdir "raylib\windows\lib"
copy /y "terceros\raylib-6.0\src\raylib.h"  "raylib\include\" >nul
copy /y "terceros\raylib-6.0\src\raymath.h" "raylib\include\" >nul
copy /y "terceros\raylib-6.0\src\rlgl.h"    "raylib\include\" >nul
copy /y "terceros\raylib-6.0\src\libraylib.a" "raylib\windows\lib\" >nul

echo raylib 6.0 lista. Ahora corre: compilar.bat correr
