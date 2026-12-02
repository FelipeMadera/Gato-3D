// =====================================================================
//  Gato 3D - NIVEL IMPOSIBLE: EL PLAN DE LUIS (ia_luis.h)
//
//  Luis escribió un "plan de jugadas" para que la máquina, abriendo
//  ella, gane siempre. Su idea:
//    1. Abrir en la casilla 11 o 17 (piso 2, a la mitad de la orilla).
//    2. Según dónde conteste la persona (centro de un piso, esquina o
//       arista) sigue una de cuatro rutas: jugada1_centro,
//       jugada2_esquina, jugada3_esquinado y jugada4_arista.
//    3. Cada ruta arma amenazas que obligan a la persona a tapar,
//       hasta tener dos líneas a punto de ganar a la vez.
//
//  Su código usaba un arreglo gato[piso][fila][columna] y variables
//  globales. Aquí esas variables viven DENTRO de un objeto (PlanLuis),
//  así cada partida tiene su propio plan y no hay globales.
//
//  Luis: aquí te dejo lo que le cambié a tu código para que lo leas
//  (busca "CORREGIDO" en ia_luis.cpp):
//    - Tu inspeccion() nunca tapaba: comparabas con peligro1, pero esa
//      variable nunca se calculaba. También contaba la casilla 14 como
//      ficha del humano. Ya gana si puede y si no, tapa, con las 24
//      líneas del motor.
//    - Tus dos ciclos "for (i = 0; i < 2; i += 2)" solo revisaban i = 0;
//      los dejé con i < 3 para que revisen las dos esquinas (0 y 2).
//    - Llamabas srand(time(NULL)) en cada jugada; lo dejé una sola vez
//      al abrir el juego (main.cpp).
//    - Le puse una red de seguridad: antes de cada jugada de tu plan, el
//      Minimax revisa que todavía asegure la victoria. Si tu plan no
//      tiene jugada (se atoraba en 12 de 33,573 partidas) o ya no
//      asegura ganar, tira el Minimax.
// =====================================================================
#ifndef IA_LUIS_H
#define IA_LUIS_H

#include "tablero.h"

class PlanLuis {
public:
    // Deja el plan listo para una partida nueva
    void Reiniciar();

    // Jugada del nivel Imposible (índice 0-26). La máquina debe abrir.
    int Jugar(const Tablero& tablero, Ficha fichaBot);

private:
    // ---- Variables que en el código de Luis eran globales ----
    int  gato[3][3][3];   // [piso][fila][columna]: 0 vacía, 1 humano, 2 bot, 5 casilla 14
    int  player1;         // humano
    int  player2;         // bot
    int  x, xtem;         // filas/pisos elegidos al azar en la apertura
    int  jugada;          // ruta que se está siguiendo (1 a 4)
    int  juego;           // número de jugada del bot (1, 2, 3...)
    bool ataque1, ataque2, alternativa, remate, play;

    Tablero tableroActual;   // para que inspeccion() use las 24 líneas del motor
    Ficha   fichaBot;

    // ---- Funciones de Luis ----
    void inspeccion();
    void jugada1_centro();
    void jugada4_arista();
    void jugada3_esquinado();
    void jugada2_esquina();
    void ia_definitiva();

    // ---- Apoyo para conectar el plan con el motor ----
    void CopiarTablero(const Tablero& tablero);
    int  CasillaQuePuso(const Tablero& tablero);
    void PonerEnGato(int indice, int valor);
};

// Jugada del Imposible: la del plan de Luis si sigue asegurando la
// victoria; si no, la del Minimax.
int JugadaImposible(const Tablero& tablero, Ficha fichaBot, PlanLuis& plan);

#endif
