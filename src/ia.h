// =====================================================================
//  Gato 3D - INTELIGENCIA ARTIFICIAL DEL BOT (ia.h)
//
//  Decide en qué casilla tira la máquina. Solo usa el motor
//  (tablero.h): no dibuja ni usa raylib, por eso se prueba en consola.
//
//  Tres niveles:
//    FÁCIL      Gana si puede en un tiro, bloquea si el rival está a
//               punto de ganar y si no, tira al azar.
//    MEDIO      Lo del Fácil, más estrategia: arma "dobles amenazas"
//               (dos líneas a punto de ganar a la vez), evita las del
//               rival y prefiere las casillas que están en más líneas.
//    IMPOSIBLE  Minimax con poda alfa-beta y memoria: imagina TODAS las partidas
//               posibles hasta el final y escoge la mejor jugada.
//               Si puede ganar, gana (prefiere dobles amenazas); si va
//               perdiendo, resiste como el Medio para alargar la partida.
//
//  Para que haya variedad, cuando varias jugadas son igual de buenas
//  escoge una al azar (std::rand). El juego llama a std::srand una vez
//  al iniciar para que cada partida sea distinta.
// =====================================================================
#ifndef IA_H
#define IA_H

#include "tablero.h"

enum NivelBot {
    BOT_FACIL = 0,
    BOT_MEDIO,
    BOT_IMPOSIBLE
};

const int SIN_CASILLA = -1;  // "no hay casilla" (tablero lleno o sin amenaza)

// Regresa el índice (0-26) donde tira el bot, o SIN_CASILLA si
// ya no hay casillas libres.
int ElegirJugada(const Tablero& tablero, Ficha fichaBot, NivelBot nivel);

// ---- Funciones de apoyo (públicas para poder probarlas) ----

// Casilla donde 'ficha' completaría una línea en este tiro, o SIN_CASILLA.
int BuscarCasillaGanadora(const Tablero& tablero, Ficha ficha);

// Cuántas casillas distintas le dan la victoria a 'ficha' en un tiro.
// 2 o más = "doble amenaza": el rival solo puede tapar una.
int ContarAmenazas(const Tablero& tablero, Ficha ficha);

// En cuántas de las 24 líneas aparece la casilla (índice 0-26).
int LineasDeCasilla(int indice);

// Orden en que el nivel Imposible revisa las casillas (las de más líneas
// primero). Está definido en ia.cpp.
extern const int ORDEN_CASILLAS[CASILLAS_JUGABLES];

#endif
