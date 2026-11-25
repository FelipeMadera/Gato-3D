// =====================================================================
//  Gato 3D - MOTOR DEL JUEGO (tablero.cpp)
//  Implementa las reglas declaradas en tablero.h.
// =====================================================================
#include "tablero.h"

// ---------------------------------------------------------------------
// Las 24 líneas ganadoras, copiadas del PDF del profe.
// Se escriben con los números que ve el jugador (1-27) para que se
// puedan comparar a simple vista con el PDF.
// Corrección de errata: el PDF repite "19,23,27"; la segunda es 19,22,25
// (acordado con el profe).
// ---------------------------------------------------------------------
const int LINEAS[TOTAL_LINEAS][3] = {
    // Piso 1 (casillas 1-9): 8 líneas
    { 1,  2,  3}, { 4,  5,  6}, { 7,  8,  9},   // filas
    { 1,  4,  7}, { 2,  5,  8}, { 3,  6,  9},   // columnas
    { 1,  5,  9}, { 7,  5,  3},                 // diagonales

    // Piso 2 (casillas 10-18): solo 4 líneas, porque todas las demás
    // pasaban por la 14, que está cancelada
    {10, 11, 12}, {16, 17, 18},                 // filas de arriba y abajo
    {10, 13, 16}, {12, 15, 18},                 // columnas de los lados

    // Piso 3 (casillas 19-27): 8 líneas
    {19, 20, 21}, {22, 23, 24}, {25, 26, 27},   // filas
    {19, 22, 25}, {20, 23, 26}, {21, 24, 27},   // columnas (19-22-25 = errata corregida)
    {19, 23, 27}, {25, 23, 21},                 // diagonales

    // Entre pisos (una casilla en cada piso): 4 líneas
    { 1, 11, 21}, { 1, 13, 25}, { 3, 15, 27}, { 7, 17, 27}
};

// ---------------------------------------------------------------------
int IndiceDeCasilla(int numeroCasilla) {
    return numeroCasilla - 1;
}

void ReiniciarTablero(Tablero& tablero) {
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        tablero.casillas[i] = VACIA;
    }
    tablero.tiradas = 0;
}

bool EsTiradaValida(const Tablero& tablero, int indice) {
    if (indice < 0 || indice >= TOTAL_CASILLAS) return false;  // fuera del cubo
    if (indice == CASILLA_BLOQUEADA) return false;             // la 14 no existe
    return tablero.casillas[indice] == VACIA;                  // ya ocupada
}

bool Tirar(Tablero& tablero, int indice, Ficha ficha) {
    if (ficha == VACIA) return false;
    if (!EsTiradaValida(tablero, indice)) return false;
    tablero.casillas[indice] = ficha;
    tablero.tiradas++;
    return true;
}

void QuitarFicha(Tablero& tablero, int indice) {
    if (indice < 0 || indice >= TOTAL_CASILLAS) return;
    if (tablero.casillas[indice] == VACIA) return;
    tablero.casillas[indice] = VACIA;
    tablero.tiradas--;
}

// Una línea gana si sus 3 casillas tienen la misma ficha (y no están vacías)
Ficha BuscarGanador(const Tablero& tablero, int& lineaGanadora) {
    for (int l = 0; l < TOTAL_LINEAS; l++) {
        Ficha a = tablero.casillas[IndiceDeCasilla(LINEAS[l][0])];
        Ficha b = tablero.casillas[IndiceDeCasilla(LINEAS[l][1])];
        Ficha c = tablero.casillas[IndiceDeCasilla(LINEAS[l][2])];
        if (a != VACIA && a == b && b == c) {
            lineaGanadora = l;
            return a;
        }
    }
    lineaGanadora = SIN_LINEA;
    return VACIA;
}

Resultado EstadoDelJuego(const Tablero& tablero, int& lineaGanadora) {
    Ficha ganador = BuscarGanador(tablero, lineaGanadora);
    if (ganador == FICHA_X) return GANA_X;
    if (ganador == FICHA_O) return GANA_O;
    if (tablero.tiradas >= CASILLAS_JUGABLES) return EMPATE;  // 26 llenas sin ganador
    return EN_JUEGO;
}

Ficha FichaContraria(Ficha ficha) {
    if (ficha == FICHA_X) return FICHA_O;
    if (ficha == FICHA_O) return FICHA_X;
    return VACIA;
}
