#!/usr/bin/env bash
# =====================================================================
#  Compila Gato 3D en Linux (Kubuntu) con g++.
#  Uso:  ./compilar.sh          -> compila
#        ./compilar.sh correr   -> compila y abre el juego
# =====================================================================
set -e
cd "$(dirname "$0")"

if [ ! -f raylib/linux/lib/libraylib.a ]; then
    echo "Falta raylib/linux/lib/libraylib.a. Corre primero: ./armar_raylib.sh"
    exit 1
fi

echo "Compilando..."
g++ src/*.cpp -o gato3d -O2 -std=c++17 -Wall \
    -I raylib/include -L raylib/linux/lib \
    -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

echo "Listo: ./gato3d"

if [ "$1" = "correr" ]; then
    ./gato3d
fi
