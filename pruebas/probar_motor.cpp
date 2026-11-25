// =====================================================================
//  Gato 3D - PRUEBAS DEL MOTOR (pruebas/probar_motor.cpp)
//
//  Programa de consola que revisa solo, sin jugar, que las reglas
//  funcionen. No usa raylib. Se compila aparte del juego:
//
//  Linux (desde la carpeta gato3d):
//      g++ -std=c++17 -Wall pruebas/probar_motor.cpp src/tablero.cpp -o probar_motor && ./probar_motor
//  Windows (cmd, con el g++ de Dev-C++):
//      g++ -std=c++17 -Wall pruebas\probar_motor.cpp src\tablero.cpp -o probar_motor.exe && probar_motor.exe
//
//  Los textos de salida van sin acentos para que se vean bien en la
//  consola de Windows.
// =====================================================================
#include "../src/tablero.h"
#include <cstdio>
#include <string>

// Lleva la cuenta de pruebas buenas y malas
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

// Pone una ficha usando el número que ve el jugador (1-27)
void PonerEnCasilla(Tablero& tablero, int numeroCasilla, Ficha ficha) {
    Tirar(tablero, IndiceDeCasilla(numeroCasilla), ficha);
}

std::string TextoLinea(int a, int b, int c) {
    return std::to_string(a) + "-" + std::to_string(b) + "-" + std::to_string(c);
}

// ---------------------------------------------------------------------
// Prueba 1: la tabla está bien escrita
// ---------------------------------------------------------------------
void ProbarTabla(Marcador& marcador) {
    std::printf("1) Revisando la tabla de 24 lineas...\n");
    for (int l = 0; l < TOTAL_LINEAS; l++) {
        for (int k = 0; k < 3; k++) {
            int numero = LINEAS[l][k];
            Revisar(marcador, numero >= 1 && numero <= 27,
                    "linea " + std::to_string(l + 1) + " tiene un numero fuera de 1-27");
            Revisar(marcador, numero != 14,
                    "linea " + std::to_string(l + 1) + " usa la casilla 14");
        }
        // Que no haya dos líneas repetidas (sin importar el orden)
        for (int otra = l + 1; otra < TOTAL_LINEAS; otra++) {
            int iguales = 0;
            for (int a = 0; a < 3; a++)
                for (int b = 0; b < 3; b++)
                    if (LINEAS[l][a] == LINEAS[otra][b]) iguales++;
            Revisar(marcador, iguales < 3,
                    "lineas " + std::to_string(l + 1) + " y " + std::to_string(otra + 1) + " estan repetidas");
        }
    }
}

// ---------------------------------------------------------------------
// Prueba 2: cada una de las 24 líneas hace ganar a X y a O
// ---------------------------------------------------------------------
void ProbarLineasGanadoras(Marcador& marcador) {
    std::printf("2) Cada una de las 24 lineas gana (con X y con O)...\n");
    Ficha fichas[2] = { FICHA_X, FICHA_O };
    for (int f = 0; f < 2; f++) {
        for (int l = 0; l < TOTAL_LINEAS; l++) {
            Tablero tablero;
            ReiniciarTablero(tablero);
            for (int k = 0; k < 3; k++) PonerEnCasilla(tablero, LINEAS[l][k], fichas[f]);

            int lineaGanadora;
            Resultado resultado = EstadoDelJuego(tablero, lineaGanadora);
            Resultado esperado = (fichas[f] == FICHA_X) ? GANA_X : GANA_O;
            std::string nombre = TextoLinea(LINEAS[l][0], LINEAS[l][1], LINEAS[l][2]);
            Revisar(marcador, resultado == esperado, "la linea " + nombre + " no gana");
            Revisar(marcador, lineaGanadora == l, "la linea " + nombre + " gana pero se reporta otra");
        }
    }
}

// ---------------------------------------------------------------------
// Prueba 3: tres en fila que NO están en la lista del profe NO ganan
// ---------------------------------------------------------------------
void ProbarLineasProhibidas(Marcador& marcador) {
    std::printf("3) Lineas que NO son del profe no deben ganar...\n");
    const int TOTAL_PROHIBIDAS = 12;
    const int PROHIBIDAS[TOTAL_PROHIBIDAS][3] = {
        { 1, 10, 19}, { 3, 12, 21}, { 9, 18, 27},   // columnas verticales
        { 7, 13, 19}, { 3, 11, 19}, { 9, 17, 25},   // diagonales entre pisos no aceptadas
        { 9, 15, 21},
        { 1, 14, 27}, { 5, 14, 23}, {13, 14, 15},   // pasan por la 14 cancelada
        {11, 14, 17},
        { 1,  2,  4}                                // forma de "L", ni siquiera es recta
    };
    for (int p = 0; p < TOTAL_PROHIBIDAS; p++) {
        Tablero tablero;
        ReiniciarTablero(tablero);
        for (int k = 0; k < 3; k++) PonerEnCasilla(tablero, PROHIBIDAS[p][k], FICHA_X);
        int lineaGanadora;
        Resultado resultado = EstadoDelJuego(tablero, lineaGanadora);
        std::string nombre = TextoLinea(PROHIBIDAS[p][0], PROHIBIDAS[p][1], PROHIBIDAS[p][2]);
        Revisar(marcador, resultado == EN_JUEGO, nombre + " gano y no deberia");
    }
}

// ---------------------------------------------------------------------
// Prueba 4: tiradas que no se permiten
// ---------------------------------------------------------------------
void ProbarTiradasInvalidas(Marcador& marcador) {
    std::printf("4) Tiradas invalidas (casilla 14, ocupada, fuera del cubo)...\n");
    Tablero tablero;
    ReiniciarTablero(tablero);

    Revisar(marcador, !Tirar(tablero, IndiceDeCasilla(14), FICHA_X), "se pudo tirar en la 14");
    Revisar(marcador, Tirar(tablero, IndiceDeCasilla(5), FICHA_X), "no se pudo tirar en la 5 vacia");
    Revisar(marcador, !Tirar(tablero, IndiceDeCasilla(5), FICHA_O), "se pudo tirar en la 5 ocupada");
    Revisar(marcador, !Tirar(tablero, -1, FICHA_X), "se pudo tirar en el indice -1");
    Revisar(marcador, !Tirar(tablero, 27, FICHA_X), "se pudo tirar en el indice 27");
    Revisar(marcador, tablero.tiradas == 1, "el contador de tiradas no quedo en 1");

    QuitarFicha(tablero, IndiceDeCasilla(5));
    Revisar(marcador, tablero.tiradas == 0 && EsTiradaValida(tablero, IndiceDeCasilla(5)),
            "QuitarFicha no dejo la casilla 5 libre");
}

// ---------------------------------------------------------------------
// Prueba 5: empate = 26 casillas llenas sin ganador
// ---------------------------------------------------------------------
void ProbarEmpate(Marcador& marcador) {
    std::printf("5) Empate con 26 casillas llenas...\n");
    // Partida real de empate, casilla 1 a 27 ('#' = la 14 cancelada)
    const std::string PARTIDA = "XOOOXXOXOOOXO#XXXOOXOOXXXOX";
    Tablero tablero;
    ReiniciarTablero(tablero);
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (PARTIDA[i] == 'X') Tirar(tablero, i, FICHA_X);
        if (PARTIDA[i] == 'O') Tirar(tablero, i, FICHA_O);
    }
    int lineaGanadora;
    Resultado resultado = EstadoDelJuego(tablero, lineaGanadora);
    Revisar(marcador, tablero.tiradas == 26, "no quedaron 26 casillas llenas");
    Revisar(marcador, resultado == EMPATE, "26 casillas llenas sin ganador no dio EMPATE");

    // Y con 25 llenas todavía se sigue jugando
    QuitarFicha(tablero, IndiceDeCasilla(27));
    resultado = EstadoDelJuego(tablero, lineaGanadora);
    Revisar(marcador, resultado == EN_JUEGO, "con 25 casillas llenas no deberia ser empate");
}

// ---------------------------------------------------------------------
// Dato para la defensa: en cuántas líneas está cada casilla
// ---------------------------------------------------------------------
void MostrarLineasPorCasilla() {
    std::printf("\nEn cuantas lineas esta cada casilla:\n");
    for (int numero = 1; numero <= 27; numero++) {
        int cuenta = 0;
        for (int l = 0; l < TOTAL_LINEAS; l++)
            for (int k = 0; k < 3; k++)
                if (LINEAS[l][k] == numero) cuenta++;
        std::printf("  casilla %2d: %d%s", numero, cuenta, (numero % 9 == 0) ? "\n" : "");
        if (numero % 3 == 0 && numero % 9 != 0) std::printf("   |");
    }
}

int main() {
    Marcador marcador = { 0, 0 };
    std::printf("=== Pruebas del motor del Gato 3D ===\n");
    ProbarTabla(marcador);
    ProbarLineasGanadoras(marcador);
    ProbarLineasProhibidas(marcador);
    ProbarTiradasInvalidas(marcador);
    ProbarEmpate(marcador);
    MostrarLineasPorCasilla();

    std::printf("\nResultado: %d pruebas bien, %d con falla.\n", marcador.buenas, marcador.malas);
    if (marcador.malas == 0) std::printf("TODO BIEN: el motor cumple las reglas.\n");
    return marcador.malas == 0 ? 0 : 1;
}
