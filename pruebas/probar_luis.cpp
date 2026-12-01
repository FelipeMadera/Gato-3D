// =====================================================================
//  Gato 3D - PRUEBA DEL NIVEL IMPOSIBLE (pruebas/probar_luis.cpp)
//
//  Revisa TODAS las partidas posibles contra el Imposible: la máquina
//  abre y luego, en cada turno de la persona, se prueban todas las
//  casillas libres. Si en alguna partida la máquina no gana, falla.
//
//  Compilar y correr (desde la carpeta del proyecto):
//    g++ -O2 -std=c++17 pruebas/probar_luis.cpp src/tablero.cpp src/ia.cpp src/ia_luis.cpp -I src -o probar_luis
//    ./probar_luis
// =====================================================================
#include "tablero.h"
#include "ia.h"
#include "ia_luis.h"
#include <cstdio>
#include <cstdlib>

struct Conteo {
    long long partidas;
    long long ganadas;
};

void TurnoPersona(const Tablero& tablero, PlanLuis plan, Conteo& conteo);

void TurnoMaquina(const Tablero& tablero, PlanLuis plan, Conteo& conteo) {
    int casilla = JugadaImposible(tablero, FICHA_X, plan);
    Tablero despues = tablero;
    if (!Tirar(despues, casilla, FICHA_X)) {   // jugada inválida = falla
        conteo.partidas++;
        return;
    }
    int linea;
    Resultado resultado = EstadoDelJuego(despues, linea);
    if (resultado == EN_JUEGO) {
        TurnoPersona(despues, plan, conteo);
        return;
    }
    conteo.partidas++;
    if (resultado == GANA_X) conteo.ganadas++;
}

// Cada copia de 'plan' sigue su propia partida
void TurnoPersona(const Tablero& tablero, PlanLuis plan, Conteo& conteo) {
    for (int casilla = 0; casilla < TOTAL_CASILLAS; casilla++) {
        if (!EsTiradaValida(tablero, casilla)) continue;
        Tablero despues = tablero;
        Tirar(despues, casilla, FICHA_O);
        int linea;
        if (EstadoDelJuego(despues, linea) == EN_JUEGO) {
            TurnoMaquina(despues, plan, conteo);
        } else {
            conteo.partidas++;   // ganó o empató la persona
        }
    }
}

int main() {
    Conteo conteo = { 0, 0 };
    // Varias semillas para probar las dos aperturas (11 y 17) y los azares del plan
    for (int semilla = 1; semilla <= 4; semilla++) {
        std::srand(semilla);
        PlanLuis plan;
        plan.Reiniciar();
        Tablero tablero;
        ReiniciarTablero(tablero);
        TurnoMaquina(tablero, plan, conteo);
    }
    std::printf("Partidas posibles revisadas: %lld\n", conteo.partidas);
    std::printf("Ganadas por la maquina:      %lld\n", conteo.ganadas);
    if (conteo.ganadas == conteo.partidas) {
        std::printf("TODO BIEN: el Imposible gana TODAS las partidas.\n");
        return 0;
    }
    std::printf("FALLA: hay partidas que el Imposible no gana.\n");
    return 1;
}
