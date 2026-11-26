// =====================================================================
//  Gato 3D - PROGRAMA PRINCIPAL (main.cpp)
//
//  Fase 3: el cubo 3D ya se puede jugar entre dos personas.
//  Une las piezas:
//    tablero.h  -> las reglas (motor)
//    dibujo3d.h -> el cubo, la cámara y el clic
//  En la Fase 4 aquí entran el menú, el modo contra la máquina
//  (ia.h) y la moneda para ver quién abre.
//
//  Teclas: R = reiniciar,  N = mostrar números de casilla,
//          F12 = captura de pantalla,  ESC = salir
// =====================================================================
#include "raylib.h"
#include "tablero.h"
#include "dibujo3d.h"
#include <string>

const int ANCHO_VENTANA = 1280;
const int ALTO_VENTANA  = 720;

// Colores de los textos (el fondo es crema, como la madera)
const Color TEXTO_FUERTE = { 70, 40, 20, 255 };
const Color TEXTO_SUAVE  = { 130, 95, 65, 255 };
const Color TEXTO_GANADOR = { 190, 120, 0, 255 };

// Estado de una partida
struct Partida {
    Tablero   tablero;
    Ficha     turno;           // a quién le toca
    Resultado resultado;       // EN_JUEGO, GANA_X, GANA_O o EMPATE
    int       lineaGanadora;   // 0-23 o SIN_LINEA
};

void NuevaPartida(Partida& partida) {
    ReiniciarTablero(partida.tablero);
    partida.turno = FICHA_X;
    partida.resultado = EN_JUEGO;
    partida.lineaGanadora = SIN_LINEA;
}

// Intenta tirar en la casilla. Si se pudo, revisa si alguien ganó y
// pasa el turno.
void JugarCasilla(Partida& partida, int casilla) {
    if (partida.resultado != EN_JUEGO) return;
    if (!Tirar(partida.tablero, casilla, partida.turno)) return;
    partida.resultado = EstadoDelJuego(partida.tablero, partida.lineaGanadora);
    if (partida.resultado == EN_JUEGO) partida.turno = FichaContraria(partida.turno);
}

// ---------------------------------------------------------------------
// Ventana
// ---------------------------------------------------------------------
// Si la pantalla es chica (por ejemplo laptops de 1366x768), achica la
// ventana para que quepa con la barra de título y la de tareas.
void AjustarVentanaAPantalla() {
    int monitor      = GetCurrentMonitor();
    int anchoMonitor = GetMonitorWidth(monitor);
    int altoMonitor  = GetMonitorHeight(monitor);
    int ancho = ANCHO_VENTANA;
    int alto  = ALTO_VENTANA;

    if (alto + 120 > altoMonitor && altoMonitor > 0) {
        float escala = (altoMonitor - 120) / (float)ALTO_VENTANA;
        ancho = (int)(ANCHO_VENTANA * escala);
        alto  = (int)(ALTO_VENTANA * escala);
        SetWindowSize(ancho, alto);
    }
    if (anchoMonitor > 0 && altoMonitor > 0) {
        SetWindowPosition((anchoMonitor - ancho) / 2, (altoMonitor - alto) / 2);
    }
}

// ---------------------------------------------------------------------
// Textos en pantalla
// ---------------------------------------------------------------------
const char* NombreFicha(Ficha ficha) {
    return (ficha == FICHA_X) ? "X (negras)" : "O (blancas)";
}

void DibujarTextoCentrado(const std::string& texto, int y, int tamanio, Color color) {
    int ancho = MeasureText(texto.c_str(), tamanio);
    DrawText(texto.c_str(), (GetScreenWidth() - ancho) / 2, y, tamanio, color);
}

void DibujarInformacion(const Partida& partida) {
    DrawText("GATO 3D", 20, 16, 32, TEXTO_FUERTE);

    if (partida.resultado == EN_JUEGO) {
        std::string texto = std::string("Turno de: ") + NombreFicha(partida.turno);
        DrawText(texto.c_str(), 20, 58, 26, TEXTO_FUERTE);
        std::string tiradas = "Tiradas: " + std::to_string(partida.tablero.tiradas) + " / 26";
        DrawText(tiradas.c_str(), 20, 92, 20, TEXTO_SUAVE);
    } else {
        std::string mensaje = "EMPATE";
        Color color = TEXTO_SUAVE;
        if (partida.resultado == GANA_X) { mensaje = "GANAN LAS X (negras)";  color = TEXTO_GANADOR; }
        if (partida.resultado == GANA_O) { mensaje = "GANAN LAS O (blancas)"; color = TEXTO_GANADOR; }
        DibujarTextoCentrado(mensaje, 26, 48, color);
        if (partida.lineaGanadora != SIN_LINEA) {
            const int* l = LINEAS[partida.lineaGanadora];
            std::string linea = "Linea " + std::to_string(l[0]) + " - " +
                                std::to_string(l[1]) + " - " + std::to_string(l[2]);
            DibujarTextoCentrado(linea, 92, 24, TEXTO_FUERTE);
        }
        DibujarTextoCentrado("Presiona R para jugar otra vez", 124, 22, TEXTO_SUAVE);
    }

    const char* ayuda = "Apunta a un tablero y da clic en una casilla   Arrastrar = girar   Rueda = zoom   N = numeros   R = reiniciar   ESC = salir";
    DrawText(ayuda, 20, GetScreenHeight() - 30, 18, TEXTO_SUAVE);
}

// ---------------------------------------------------------------------
// Programa principal
// ---------------------------------------------------------------------
int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(ANCHO_VENTANA, ALTO_VENTANA, "Gato 3D");
    AjustarVentanaAPantalla();
    SetExitKey(KEY_ESCAPE);
    SetTargetFPS(60);

    Vista3D vista = CrearVista();
    Partida partida;
    NuevaPartida(partida);
    bool mostrarNumeros = false;

    while (!WindowShouldClose()) {
        // 1. Leer lo que hizo el jugador
        ActualizarVista(vista);
        int casilla = SIN_LINEA;   // -1 = ninguna
        if (partida.resultado == EN_JUEGO) casilla = CasillaBajoMouse(vista, partida.tablero);

        if (HuboClic(vista) && casilla >= 0) JugarCasilla(partida, casilla);
        if (IsKeyPressed(KEY_R)) NuevaPartida(partida);
        if (IsKeyPressed(KEY_N)) mostrarNumeros = !mostrarNumeros;

        // 2. Dibujar
        BeginDrawing();
        DibujarEscena3D(vista, partida.tablero, casilla, partida.turno, partida.lineaGanadora);
        if (mostrarNumeros) DibujarNumerosCasillas(vista);
        DibujarInformacion(partida);
        EndDrawing();
    }

    LiberarVista(vista);
    CloseWindow();
    return 0;
}
