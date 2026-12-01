// =====================================================================
//  Gato 3D - PANTALLAS 2D (pantallas.h)
//
//  Todo lo que es "pantalla plana": el menú principal (con su
//  animación de entrada), el submenú de niveles del bot, las
//  estadísticas, la moneda para ver quién abre, el panel de turno
//  durante la partida y la ventana de resultado.
//
//  Estas funciones DIBUJAN y además dicen qué escogió el jugador
//  (con clic en un botón o con el número del teclado). No deciden
//  reglas ni cambian de pantalla: eso lo hace main.cpp.
// =====================================================================
#ifndef PANTALLAS_H
#define PANTALLAS_H

#include "raylib.h"
#include "tablero.h"
#include "texto.h"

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

const int NIVELES_BOT = 4;   // Fácil, Medio, Difícil, Imposible

// Opciones del menú principal
enum OpcionMenu {
    OPCION_NINGUNA = 0,
    OPCION_PVP,           // 1) Jugador contra jugador
    OPCION_PVM,           // 2) Jugador contra máquina
    OPCION_SALIR,         // 3) Salir
    OPCION_ESTADISTICAS,  // 4) Estadísticas
    OPCION_REGLAS         // 5) Reglas del juego
};

const int PAGINAS_REGLAS = 2;   // 0 = cómo se juega, 1 = las 24 formas de ganar

// Respuestas especiales del submenú de niveles
const int NIVEL_NINGUNO = -1;   // todavía no escoge
const int NIVEL_VOLVER  = -2;   // quiere regresar al menú

// Opciones al terminar una partida
enum OpcionResultado {
    RESULTADO_NADA = 0,
    RESULTADO_OTRA_VEZ,
    RESULTADO_MENU
};

// Duraciones de las animaciones (segundos)
const float DURACION_MONEDA  = 1.8f;
const float DURACION_ENTRADA = 1.7f;   // título que sube + botones que aparecen

// Pone el marcador en ceros
void ReiniciarMarcador(Marcador& marcador);

// Suma el resultado de una partida al marcador
void ContarResultado(Marcador& marcador, Resultado resultado);

// Menú principal. 'tiempoEntrada' = segundos desde que abrió el juego
// (para la animación). Regresa lo que escogió (o OPCION_NINGUNA).
OpcionMenu PantallaMenu(const Letras& letras, float tiempoEntrada);

// Submenú de niveles. Regresa 0 = Fácil, 1 = Medio, 2 = Difícil,
// 3 = Imposible, NIVEL_VOLVER o NIVEL_NINGUNO.
int PantallaNivel(const Letras& letras);

// Estadísticas de la sesión. Regresa true cuando quiere regresar.
bool PantallaEstadisticas(const Letras& letras, const Marcador& pvp,
                          const Marcador porNivel[NIVELES_BOT]);

// Reglas del juego en dos páginas. 'pagina' cambia con las flechas o
// con las pestañas. Regresa true cuando quiere regresar al menú.
bool PantallaReglas(const Letras& letras, int& pagina);

// Moneda girando. 'resultado' es la ficha que salió (X u O) y
// 'textoQuienAbre' lo que se escribe cuando la moneda se detiene.
// Regresa true cuando ya terminó y el jugador da clic o Enter.
bool PantallaMoneda(const Letras& letras, float tiempo, Ficha resultado,
                    const char* textoQuienAbre);

// Panel de arriba a la izquierda durante la partida.
// Con 'soloTurno' (tecla D) se ocultan los datos y queda solo el turno.
void DibujarPanelJuego(const Letras& letras, const char* modo, const char* textoTurno,
                       int tiradas, const char* textoMarcador, bool soloTurno);

// Ventana de resultado (encima del tablero). Regresa lo que escogió.
OpcionResultado PantallaResultado(const Letras& letras, const char* mensaje,
                                  const char* textoLinea, const char* textoMarcador);

#endif
