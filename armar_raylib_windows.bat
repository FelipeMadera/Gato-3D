@echo off
rem =====================================================================
rem  Arma (compila) raylib 6.0 en Windows con el compilador de Dev-C++ 6.3
rem  UNA SOLA VEZ. Se abre con doble clic.
rem
rem  Que hace, en orden:
rem    1. Busca el compilador que viene con Dev-C++ (TDM-GCC 9.2).
rem    2. Si no esta el codigo de raylib 6.0, lo descarga de GitHub y lo
rem       descomprime en terceros\raylib-6.0  (necesita internet).
rem    3. Compila raylib (tarda 1 o 2 minutos).
rem    4. Deja el resultado donde lo busca el juego:
rem         raylib\include\       raylib.h, raymath.h, rlgl.h
rem         raylib\windows\lib\   libraylib.a
rem =====================================================================
setlocal
cd /d "%~dp0"

rem --- 1. Compilador de Dev-C++ ---
set "TDM=C:\Program Files (x86)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin"
if not exist "%TDM%\gcc.exe" set "TDM=C:\Program Files\Embarcadero\Dev-Cpp\TDM-GCC-64\bin"
if not exist "%TDM%\gcc.exe" (
    echo.
    echo [ERROR] No encuentro el compilador de Dev-C++.
    echo Busque en:  C:\Program Files (x86^)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin
    echo Si Dev-C++ esta instalado en otra carpeta, cambia la ruta TDM en este archivo.
    goto :error
)
set "PATH=%TDM%;%PATH%"
echo [1/4] Compilador encontrado: %TDM%

rem --- 2. Codigo de raylib 6.0 ---
if exist "terceros\raylib-6.0\src\raylib.h" (
    echo [2/4] El codigo de raylib 6.0 ya estaba descargado.
    goto :compilar
)
echo [2/4] Descargando raylib 6.0 de GitHub...
if not exist "terceros" mkdir "terceros"
curl -L -o "terceros\raylib-6.0.zip" "https://github.com/raysan5/raylib/archive/refs/tags/6.0.zip"
if errorlevel 1 goto :sin_descarga
echo       Descomprimiendo...
tar -xf "terceros\raylib-6.0.zip" -C "terceros"
if errorlevel 1 goto :sin_descarga
del "terceros\raylib-6.0.zip"
if not exist "terceros\raylib-6.0\src\raylib.h" goto :sin_descarga

:compilar
rem --- 3. Compilar raylib ---
echo [3/4] Compilando raylib 6.0 (tarda 1 o 2 minutos, no cierres la ventana)...
pushd "terceros\raylib-6.0\src"
mingw32-make PLATFORM=PLATFORM_DESKTOP -B
if errorlevel 1 (
    popd
    echo.
    echo [ERROR] Fallo la compilacion de raylib. Revisa el mensaje de arriba.
    goto :error
)
popd

rem --- 4. Copiar el resultado al proyecto ---
echo [4/4] Copiando archivos al proyecto...
if not exist "raylib\include" mkdir "raylib\include"
if not exist "raylib\windows\lib" mkdir "raylib\windows\lib"
copy /y "terceros\raylib-6.0\src\raylib.h"    "raylib\include\" >nul
copy /y "terceros\raylib-6.0\src\raymath.h"   "raylib\include\" >nul
copy /y "terceros\raylib-6.0\src\rlgl.h"      "raylib\include\" >nul
copy /y "terceros\raylib-6.0\src\libraylib.a" "raylib\windows\lib\" >nul

echo.
echo ============================================================
echo  LISTO: raylib 6.0 armada para Windows.
echo  Ahora abre Gato3D.dev con Dev-C++ y presiona F11.
echo ============================================================
pause
exit /b 0

:sin_descarga
echo.
echo [ERROR] No se pudo descargar o descomprimir raylib automaticamente.
echo Hazlo a mano:
echo   1. Entra a  https://github.com/raysan5/raylib/releases/tag/6.0
echo   2. Baja "Source code (zip)" (esta hasta abajo, en Assets).
echo   3. Descomprimelo dentro de la carpeta "terceros" de este proyecto.
echo      Debe quedar:  terceros\raylib-6.0\src\raylib.h
echo   4. Vuelve a abrir este archivo con doble clic.
goto :error

:error
echo.
pause
exit /b 1
