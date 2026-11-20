#!/usr/bin/env bash
# =====================================================================
#  Arma (compila) raylib 6.0 en Linux una sola vez y deja:
#    raylib/include/          raylib.h, raymath.h, rlgl.h
#    raylib/linux/lib/        libraylib.a
#  Requiere internet la primera vez (descarga raylib 6.0 de GitHub).
# =====================================================================
set -e
cd "$(dirname "$0")"

echo "1/4 Instalando lo que raylib necesita (pide tu contrasena)..."
sudo apt update
sudo apt install -y build-essential git libasound2-dev libx11-dev libxrandr-dev \
    libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev \
    libwayland-dev libxkbcommon-dev

echo "2/4 Descargando raylib 6.0..."
mkdir -p terceros
if [ ! -d terceros/raylib-6.0 ]; then
    git clone --depth 1 --branch 6.0 https://github.com/raysan5/raylib.git terceros/raylib-6.0
fi

echo "3/4 Compilando raylib..."
make -C terceros/raylib-6.0/src PLATFORM=PLATFORM_DESKTOP -B -j4

echo "4/4 Copiando archivos al proyecto..."
mkdir -p raylib/include raylib/linux/lib
cp terceros/raylib-6.0/src/raylib.h terceros/raylib-6.0/src/raymath.h \
   terceros/raylib-6.0/src/rlgl.h raylib/include/
cp terceros/raylib-6.0/src/libraylib.a raylib/linux/lib/

echo "raylib 6.0 lista. Ahora corre: ./compilar.sh correr"
