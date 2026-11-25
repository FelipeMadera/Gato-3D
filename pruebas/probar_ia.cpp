// =====================================================================
//  Gato 3D - PRUEBAS DE LA IA (pruebas/probar_ia.cpp)
//
//  Revisa que los tres bots tomen buenas decisiones y los pone a jugar
//  torneos entre ellos. Las cifras sirven para el Word.
//
//  Linux (desde la carpeta gato3d):
//      g++ -std=c++17 -O2 -Wall pruebas/probar_ia.cpp src/ia.cpp src/tablero.cpp -o probar_ia && ./probar_ia
//  Windows (cmd, con el g++ de Dev-C++):
//      g++ -std=c++17 -O2 -Wall pruebas\probar_ia.cpp src\ia.cpp src\tablero.cpp -o probar_ia.exe && probar_ia.exe
// =====================================================================
#include "../src/ia.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>

struct Marcador {
    int buenas;
    int malas;
};

void Revisar(Marcador& marcador, bool condicion, const std::string& descripcion) {
    if (condicion) {
        marcador.buenas++;
    } else {
        marcador.malas++;
        std::printf("  [FALLA] %s\n", descripcion.c_str());
    }
}

const char* NOMBRE_NIVEL[3] = { "Facil", "Medio", "Imposible" };

// Arma un tablero a partir de un texto de 27 letras: X, O o '.' (vacía)
// La posición 14 del texto se ignora (la casilla cancelada).
Tablero TableroDesdeTexto(const std::string& texto) {
    Tablero tablero;
    ReiniciarTablero(tablero);
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (texto[i] == 'X') Tirar(tablero, i, FICHA_X);
        if (texto[i] == 'O') Tirar(tablero, i, FICHA_O);
    }
    return tablero;
}

// ---------------------------------------------------------------------
// Prueba 1: el orden de casillas del Imposible es correcto
// ---------------------------------------------------------------------
void ProbarOrden(Marcador& marcador) {
    std::printf("1) Orden de casillas del Imposible (de mas a menos lineas)...\n");
    bool usada[TOTAL_CASILLAS] = { false };
    for (int j = 0; j < CASILLAS_JUGABLES; j++) {
        int casilla = ORDEN_CASILLAS[j];
        Revisar(marcador, casilla >= 0 && casilla < TOTAL_CASILLAS && casilla != CASILLA_BLOQUEADA,
                "el orden incluye una casilla invalida");
        Revisar(marcador, !usada[casilla], "el orden repite una casilla");
        usada[casilla] = true;
        if (j > 0) {
            Revisar(marcador, LineasDeCasilla(ORDEN_CASILLAS[j - 1]) >= LineasDeCasilla(casilla),
                    "el orden no va de mas a menos lineas");
        }
    }
}

// ---------------------------------------------------------------------
// Prueba 2: todos los niveles ganan si pueden y bloquean si deben
// ---------------------------------------------------------------------
void ProbarDecisionesBasicas(Marcador& marcador) {
    std::printf("2) Todos los niveles ganan en un tiro y bloquean...\n");
    //                    casillas: 123456789 012345678 901234567
    Tablero puedeGanar = TableroDesdeTexto("XX.OO...." "........." "........."); // X gana en la 3
    Tablero debeBloquear = TableroDesdeTexto("X..OO...." "........." "........."); // O amenaza en la 6
    for (int nivel = 0; nivel < 3; nivel++) {
        for (int vez = 0; vez < 20; vez++) {   // varias veces, porque hay azar
            int jugada = ElegirJugada(puedeGanar, FICHA_X, (NivelBot)nivel);
            Revisar(marcador, jugada == IndiceDeCasilla(3),
                    std::string(NOMBRE_NIVEL[nivel]) + " no gano en la casilla 3");
            jugada = ElegirJugada(debeBloquear, FICHA_X, (NivelBot)nivel);
            Revisar(marcador, jugada == IndiceDeCasilla(6),
                    std::string(NOMBRE_NIVEL[nivel]) + " no bloqueo la casilla 6");
        }
    }
    // Ganar es más importante que bloquear
    Tablero ambas = TableroDesdeTexto("XX.OO...." "........." ".........");
    Revisar(marcador, ElegirJugada(ambas, FICHA_O, BOT_IMPOSIBLE) == IndiceDeCasilla(6),
            "Imposible prefirio bloquear en vez de ganar");
    // Nunca tira en la 14 ni en una ocupada
    for (int nivel = 0; nivel < 3; nivel++) {
        Tablero casiLleno = TableroDesdeTexto("XOXOXOOXO" "XOX.OXOXO" "XOOX.OXOX");
        int jugada = ElegirJugada(casiLleno, FICHA_X, (NivelBot)nivel);
        Revisar(marcador, EsTiradaValida(casiLleno, jugada),
                std::string(NOMBRE_NIVEL[nivel]) + " eligio una casilla invalida");
    }
}

// ---------------------------------------------------------------------
// Prueba 3: Medio arma dobles amenazas
// ---------------------------------------------------------------------
void ProbarMedio(Marcador& marcador) {
    std::printf("3) Medio arma una doble amenaza cuando puede...\n");
    // X tiene 2 y 9; tirando en la 3 amenaza 1-2-3 y 3-6-9 a la vez
    // (o en la 8: amenaza 2-5-8 y 7-8-9). Las O no amenazan nada.
    Tablero tablero = TableroDesdeTexto(".X......X" "O........" ".O.O.....");
    int jugada = ElegirJugada(tablero, FICHA_X, BOT_MEDIO);
    Tablero despues = tablero;
    Tirar(despues, jugada, FICHA_X);
    Revisar(marcador, ContarAmenazas(despues, FICHA_X) >= 2, "Medio no armo la doble amenaza");
}

// ---------------------------------------------------------------------
// Partidas completas
// ---------------------------------------------------------------------
// Juega una partida. 'abre' tira primero. Regresa quién ganó (o VACIA si
// fue empate) y guarda el tiempo más largo que tardó un bot en decidir.
Ficha JugarPartida(NivelBot nivelX, NivelBot nivelO, Ficha abre, int primeraCasilla,
                   double& msMaximo) {
    Tablero tablero;
    ReiniciarTablero(tablero);
    Ficha turno = abre;
    if (primeraCasilla != SIN_CASILLA) {
        Tirar(tablero, primeraCasilla, turno);
        turno = FichaContraria(turno);
    }
    int linea;
    while (EstadoDelJuego(tablero, linea) == EN_JUEGO) {
        NivelBot nivel = (turno == FICHA_X) ? nivelX : nivelO;
        auto inicio = std::chrono::steady_clock::now();
        int casilla = ElegirJugada(tablero, turno, nivel);
        auto fin = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(fin - inicio).count();
        if (ms > msMaximo) msMaximo = ms;

        if (!Tirar(tablero, casilla, turno)) return VACIA;  // no debería pasar
        turno = FichaContraria(turno);
    }
    Resultado resultado = EstadoDelJuego(tablero, linea);
    if (resultado == GANA_X) return FICHA_X;
    if (resultado == GANA_O) return FICHA_O;
    return VACIA;
}

// ---------------------------------------------------------------------
// Prueba 4: con juego perfecto, ¿qué aperturas gana el que abre?
// (debe coincidir con el análisis: pierden las aperturas 2, 4, 10, 18, 24, 26)
// ---------------------------------------------------------------------
void ProbarAperturas(Marcador& marcador, double& msMaximo) {
    std::printf("4) Imposible contra Imposible para cada una de las 26 aperturas...\n");
    std::string ganan, pierden;
    for (int numero = 1; numero <= 27; numero++) {
        if (numero == 14) continue;
        Ficha ganador = JugarPartida(BOT_IMPOSIBLE, BOT_IMPOSIBLE, FICHA_X,
                                     IndiceDeCasilla(numero), msMaximo);
        bool esperadaPerdedora = (numero == 2 || numero == 4 || numero == 10 ||
                                  numero == 18 || numero == 24 || numero == 26);
        Revisar(marcador, ganador != VACIA, "con la apertura " + std::to_string(numero) + " hubo empate");
        if (ganador == FICHA_X) ganan += std::to_string(numero) + " ";
        if (ganador == FICHA_O) pierden += std::to_string(numero) + " ";
        Revisar(marcador, (ganador == FICHA_O) == esperadaPerdedora,
                "la apertura " + std::to_string(numero) + " no dio lo esperado");
    }
    std::printf("   Aperturas que GANA el que abre:   %s\n", ganan.c_str());
    std::printf("   Aperturas que PIERDE el que abre: %s\n", pierden.c_str());
}

// ---------------------------------------------------------------------
// Prueba 5: torneos entre niveles (para el Word)
// ---------------------------------------------------------------------
void Torneo(Marcador& marcador, NivelBot a, NivelBot b, int partidas, double& msMaximo,
            bool aNuncaPierdeSiAbre) {
    int ganaA = 0, ganaB = 0, empates = 0;
    for (int p = 0; p < partidas; p++) {
        Ficha abre = (p % 2 == 0) ? FICHA_X : FICHA_O;   // se turnan para abrir
        Ficha ganador = JugarPartida(a, b, abre, SIN_CASILLA, msMaximo);
        if (ganador == FICHA_X) ganaA++;
        else if (ganador == FICHA_O) ganaB++;
        else empates++;
        if (aNuncaPierdeSiAbre && abre == FICHA_X) {
            Revisar(marcador, ganador != FICHA_O,
                    std::string(NOMBRE_NIVEL[a]) + " perdio abriendo");
        }
    }
    std::printf("   %-9s vs %-9s (%d partidas): gana %s %d, gana %s %d, empates %d\n",
                NOMBRE_NIVEL[a], NOMBRE_NIVEL[b], partidas,
                NOMBRE_NIVEL[a], ganaA, NOMBRE_NIVEL[b], ganaB, empates);
}

int main() {
    std::srand((unsigned)std::time(nullptr));
    std::setvbuf(stdout, nullptr, _IONBF, 0);   // mostrar el avance al momento
    Marcador marcador = { 0, 0 };
    double msMaximo = 0.0;

    std::printf("=== Pruebas de la IA del Gato 3D ===\n");
    ProbarOrden(marcador);
    ProbarDecisionesBasicas(marcador);
    ProbarMedio(marcador);
    ProbarAperturas(marcador, msMaximo);

    std::printf("5) Torneos (se turnan para abrir):\n");
    Torneo(marcador, BOT_MEDIO, BOT_FACIL, 200, msMaximo, false);
    Torneo(marcador, BOT_IMPOSIBLE, BOT_FACIL, 50, msMaximo, true);
    Torneo(marcador, BOT_IMPOSIBLE, BOT_MEDIO, 50, msMaximo, true);
    Torneo(marcador, BOT_IMPOSIBLE, BOT_IMPOSIBLE, 20, msMaximo, true);

    std::printf("\nLo mas que tardo un bot en decidir una jugada: %.1f ms\n", msMaximo);
    Revisar(marcador, msMaximo < 1000.0, "un bot tardo mas de un segundo");

    std::printf("\nResultado: %d pruebas bien, %d con falla.\n", marcador.buenas, marcador.malas);
    if (marcador.malas == 0) std::printf("TODO BIEN: los tres bots funcionan.\n");
    return marcador.malas == 0 ? 0 : 1;
}
