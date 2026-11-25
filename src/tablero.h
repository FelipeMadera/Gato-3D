// =====================================================================
//  Gato 3D - MOTOR DEL JUEGO (tablero.h)
//
//  Aquí están las REGLAS del juego y nada más: no dibuja, no usa
//  raylib, no sabe de menús. Por eso se puede probar solo, en consola.
//
//  Cómo se numeran las casillas:
//    - El jugador ve los números del profe: 1 a 27.
//    - El código usa índices 0 a 26 (casilla = índice + 1).
//    - Piso 1 = casillas 1-9, piso 2 = 10-18, piso 3 = 19-27.
//    - La casilla 14 (índice 13) está cancelada: nunca se puede tirar ahí
//      y no forma parte de ninguna línea.
// =====================================================================
#ifndef TABLERO_H
#define TABLERO_H

// ---------------------------------------------------------------------
// Constantes del juego
// ---------------------------------------------------------------------
const int TOTAL_CASILLAS    = 27;  // 3 pisos x 9 casillas
const int CASILLA_BLOQUEADA = 13;  // índice de la casilla 14 del profe
const int CASILLAS_JUGABLES = 26;  // 27 menos la casilla 14
const int TOTAL_LINEAS      = 24;  // formas de ganar que da el profe
const int SIN_LINEA         = -1;  // "no hay línea ganadora"

// Tabla fija con las 24 líneas ganadoras, escrita con los MISMOS números
// del PDF del profe (1-27). Está definida en tablero.cpp.
extern const int LINEAS[TOTAL_LINEAS][3];

// ---------------------------------------------------------------------
// Tipos
// ---------------------------------------------------------------------
// Lo que puede haber en una casilla
enum Ficha {
    VACIA = 0,
    FICHA_X,
    FICHA_O
};

// Cómo va la partida
enum Resultado {
    EN_JUEGO = 0,
    GANA_X,
    GANA_O,
    EMPATE
};

// El tablero completo: qué hay en cada casilla y cuántas tiradas van
struct Tablero {
    Ficha casillas[TOTAL_CASILLAS];
    int   tiradas;
};

// ---------------------------------------------------------------------
// Funciones del motor
// ---------------------------------------------------------------------
// Convierte el número que ve el jugador (1-27) al índice del código (0-26)
int IndiceDeCasilla(int numeroCasilla);

// Deja el tablero vacío para una partida nueva
void ReiniciarTablero(Tablero& tablero);

// ¿Se puede tirar en este índice? (existe, no es la 14 y está vacía)
bool EsTiradaValida(const Tablero& tablero, int indice);

// Pone la ficha si la tirada es válida. Regresa true si se pudo tirar.
bool Tirar(Tablero& tablero, int indice, Ficha ficha);

// Quita una ficha. Lo usa la IA para "imaginar" jugadas y deshacerlas.
void QuitarFicha(Tablero& tablero, int indice);

// Revisa las 24 líneas. Regresa la ficha que ganó (o VACIA si nadie)
// y guarda en lineaGanadora el número de línea 0-23 (o SIN_LINEA).
Ficha BuscarGanador(const Tablero& tablero, int& lineaGanadora);

// Dice si alguien ganó, si es empate o si se sigue jugando.
Resultado EstadoDelJuego(const Tablero& tablero, int& lineaGanadora);

// La ficha del rival: X -> O, O -> X
Ficha FichaContraria(Ficha ficha);

#endif
