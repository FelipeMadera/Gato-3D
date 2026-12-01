// =====================================================================
//  Gato 3D - PANTALLAS 2D (pantallas.h)
//
//  Todo lo que es "pantalla plana": el menú principal, el submenú de
//  niveles del bot, la moneda para ver quién abre, el panel de turno y
//  marcador durante la partida y la ventana de resultado.
//
//  Estas funciones DIBUJAN y además dicen qué escogió el jugador
//  (con clic en un botón o con el número del teclado). No deciden
//  reglas ni cambian de pantalla: eso lo hace main.cpp.
// =====================================================================
#ifndef PANTALLAS_H
#define PANTALLAS_H

#include "raylib.h"
#include "tablero.h"

// Colores de los textos (el fondo es crema, como la madera)
const Color TEXTO_FUERTE  = { 70, 40, 20, 255 };
const Color TEXTO_SUAVE   = { 130, 95, 65, 255 };
const Color TEXTO_GANADOR = { 190, 120, 0, 255 };

// Victorias de la sesión (se borran al cerrar el juego)
struct Marcador {
    int ganadasX;
    int ganadasO;
    int empates;
};

// Opciones del menú principal (1, 2, 3 como pide el profe)
enum OpcionMenu {
    OPCION_NINGUNA = 0,
    OPCION_PVP,       // 1) Jugador contra jugador
    OPCION_PVM,       // 2) Jugador contra máquina
    OPCION_SALIR      // 3) Salir
};

// Respuestas especiales del submenú de niveles
const int NIVEL_NINGUNO = -1;   // todavía no escoge
const int NIVEL_VOLVER  = -2;   // quiere regresar al menú

// Opciones al terminar una partida
enum OpcionResultado {
    RESULTADO_NADA = 0,
    RESULTADO_OTRA_VEZ,
    RESULTADO_MENU
};

// Cuánto dura la animación de la moneda (segundos)
const float DURACION_MONEDA = 1.8f;

// Pone el marcador en ceros
void ReiniciarMarcador(Marcador& marcador);

// Suma el resultado de una partida al marcador
void ContarResultado(Marcador& marcador, Resultado resultado);

// Menú principal. Regresa lo que escogió (o OPCION_NINGUNA).
OpcionMenu PantallaMenu(const Font& fuente, const Marcador& pvp, const Marcador& pvm);

// Submenú de niveles. Regresa 0 = Fácil, 1 = Medio, 2 = Difícil, 3 = Imposible,
// NIVEL_VOLVER o NIVEL_NINGUNO.
int PantallaNivel(const Font& fuente);

// Moneda girando. 'resultado' es la ficha que salió (X u O) y
// 'textoQuienAbre' lo que se escribe cuando la moneda se detiene.
// Regresa true cuando ya terminó y el jugador da clic o Enter.
bool PantallaMoneda(const Font& fuente, float tiempo, Ficha resultado,
                    const char* textoQuienAbre);

// Panel de arriba a la izquierda durante la partida
void DibujarPanelJuego(const Font& fuente, const char* modo, const char* textoTurno,
                       int tiradas, const char* textoMarcador);

// Ventana de resultado (encima del tablero). Regresa lo que escogió.
OpcionResultado PantallaResultado(const Font& fuente, const char* mensaje,
                                  const char* textoLinea, const char* textoMarcador);

#endif
