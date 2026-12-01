// =====================================================================
//  Gato 3D - PROGRAMA PRINCIPAL (main.cpp)
//
//  Fase 4: el juego completo. Une las piezas:
//    tablero.h   -> las reglas (motor)
//    ia.h        -> el bot (Fácil, Medio, Difícil)
//    ia_luis.h   -> el plan de Luis para el nivel Imposible
//    dibujo3d.h  -> los tableros 3D, la cámara y el clic
//    pantallas.h -> menú, niveles, estadísticas, moneda, panel y resultado
//    decoracion.h-> bambú, pandas y faroles de las pantallas planas
//    texto.h     -> letras con acentos y letra de pincel del título
//
//  El juego es una "máquina de estados": siempre está en UNA pantalla
//  (menú, niveles, moneda o partida) y cada pantalla dice a cuál pasar.
//
//    MENÚ --1--> MONEDA --> PARTIDA --> (otra vez) --> MONEDA
//         --2--> NIVELES --> MONEDA --> PARTIDA --> (menú) --> MENÚ
//                       (en Imposible no hay moneda: abre la máquina)
//         --3--> salir
//         --4--> ESTADÍSTICAS --> MENÚ
//         --5--> REGLAS --> MENÚ
// =====================================================================
#include "raylib.h"
#include "tablero.h"
#include "ia.h"
#include "ia_luis.h"
#include "dibujo3d.h"
#include "pantallas.h"
#include "texto.h"
#include <cstdlib>   // std::srand, std::rand
#include <ctime>     // std::time
#include <string>

const int ANCHO_VENTANA = 1280;
const int ALTO_VENTANA  = 720;

// Contra la máquina: el bot siempre es X y la persona siempre es O
const Ficha FICHA_BOT    = FICHA_X;
const Ficha FICHA_PERSONA = FICHA_O;

// Decoración detrás de los tableros (ver DibujarFondoPartida en decoracion.cpp):
// 0 = ninguna, 1 = bambú y panda, 2 = montañas, 3 = ciruelo, 4 = faroles y nubes,
// 5 = mezcla (bambú + montañas, sin faroles)
const int DECORACION_PARTIDA = 5;   // elegida por Pipe (1 dic)

// Segundos que "piensa" el bot antes de tirar, para que se vea su jugada
const float ESPERA_BOT = 0.6f;

enum Pantalla {
    PANTALLA_MENU,
    PANTALLA_NIVEL,
    PANTALLA_ESTADISTICAS,
    PANTALLA_REGLAS,
    PANTALLA_MONEDA,
    PANTALLA_PARTIDA
};

// Estado de una partida
struct Partida {
    Tablero   tablero;
    Ficha     turno;           // a quién le toca
    Resultado resultado;       // EN_JUEGO, GANA_X, GANA_O o EMPATE
    int       lineaGanadora;   // 0-23 o SIN_LINEA
};

// Todo lo que el juego tiene que recordar entre un cuadro y otro
struct Juego {
    Pantalla pantalla;
    bool     contraMaquina;
    NivelBot nivel;
    PlanLuis planLuis;           // plan del nivel Imposible (se reinicia cada partida)
    Partida  partida;
    Ficha    quienAbre;          // lo que salió en la moneda
    float    tiempoMoneda;       // segundos desde que se lanzó la moneda
    float    tiempoEntrada;      // segundos desde que abrió el juego (animación del menú)
    float    esperaBot;          // segundos que lleva "pensando" el bot
    int      casillaBajoMouse;   // índice 0-26 o -1
    bool     mostrarNumeros;
    bool     ocultarDatos;       // tecla D: solo tablero y turno
    int      paginaReglas;
    bool     salir;
    Marcador marcadorPvP;
    Marcador marcadorNivel[NIVELES_BOT];   // contra máquina, uno por nivel
};

// =====================================================================
//  Cambios de pantalla
// =====================================================================
void IniciarJuego(Juego& juego) {
    juego.pantalla = PANTALLA_MENU;
    juego.contraMaquina = false;
    juego.nivel = BOT_MEDIO;
    juego.quienAbre = FICHA_X;
    juego.tiempoMoneda = 0.0f;
    juego.tiempoEntrada = 0.0f;
    juego.esperaBot = 0.0f;
    juego.casillaBajoMouse = -1;
    juego.mostrarNumeros = false;
    juego.ocultarDatos = false;
    juego.paginaReglas = 0;
    juego.salir = false;
    juego.planLuis.Reiniciar();
    ReiniciarMarcador(juego.marcadorPvP);
    for (int i = 0; i < NIVELES_BOT; i++) ReiniciarMarcador(juego.marcadorNivel[i]);
}

void EmpezarPartida(Juego& juego);

// Lanza la moneda: 50 % X, 50 % O.
// En el nivel Imposible no hay moneda: siempre abre la máquina.
void LanzarMoneda(Juego& juego) {
    if (juego.contraMaquina && juego.nivel == BOT_IMPOSIBLE) {
        juego.quienAbre = FICHA_BOT;
        EmpezarPartida(juego);
        return;
    }
    juego.quienAbre = (std::rand() % 2 == 0) ? FICHA_X : FICHA_O;
    juego.tiempoMoneda = 0.0f;
    juego.pantalla = PANTALLA_MONEDA;
}

void EmpezarPartida(Juego& juego) {
    juego.planLuis.Reiniciar();
    ReiniciarTablero(juego.partida.tablero);
    juego.partida.turno = juego.quienAbre;
    juego.partida.resultado = EN_JUEGO;
    juego.partida.lineaGanadora = SIN_LINEA;
    juego.esperaBot = 0.0f;
    juego.casillaBajoMouse = -1;
    juego.pantalla = PANTALLA_PARTIDA;
}

// =====================================================================
//  Partida
// =====================================================================
Marcador& MarcadorActual(Juego& juego) {
    if (juego.contraMaquina) return juego.marcadorNivel[juego.nivel];
    return juego.marcadorPvP;
}

bool EsTurnoDelBot(const Juego& juego) {
    return juego.contraMaquina && juego.partida.turno == FICHA_BOT &&
           juego.partida.resultado == EN_JUEGO;
}

// Intenta tirar en la casilla. Si se pudo, revisa si alguien ganó,
// lo anota en el marcador y si no, pasa el turno.
void JugarCasilla(Juego& juego, int casilla) {
    Partida& partida = juego.partida;
    if (partida.resultado != EN_JUEGO) return;
    if (!Tirar(partida.tablero, casilla, partida.turno)) return;

    partida.resultado = EstadoDelJuego(partida.tablero, partida.lineaGanadora);
    if (partida.resultado == EN_JUEGO) {
        partida.turno = FichaContraria(partida.turno);
    } else {
        ContarResultado(MarcadorActual(juego), partida.resultado);
    }
}

// El bot espera un momento y luego tira
void TurnoDelBot(Juego& juego) {
    juego.esperaBot += GetFrameTime();
    if (juego.esperaBot < ESPERA_BOT) return;
    juego.esperaBot = 0.0f;
    int casilla;
    if (juego.nivel == BOT_IMPOSIBLE) {
        casilla = JugadaImposible(juego.partida.tablero, FICHA_BOT, juego.planLuis);
    } else {
        casilla = ElegirJugada(juego.partida.tablero, FICHA_BOT, juego.nivel);
    }
    if (casilla != SIN_CASILLA) JugarCasilla(juego, casilla);
}

// Lee mouse y teclado durante la partida. Va ANTES de BeginDrawing.
void ActualizarPartida(Juego& juego, Vista3D& vista) {
    ActualizarVista(vista);
    if (IsKeyPressed(KEY_N)) juego.mostrarNumeros = !juego.mostrarNumeros;
    if (IsKeyPressed(KEY_D)) juego.ocultarDatos = !juego.ocultarDatos;
    vista.mostrarEtiquetas = !juego.ocultarDatos;

    juego.casillaBajoMouse = -1;
    if (juego.partida.resultado != EN_JUEGO) return;

    if (EsTurnoDelBot(juego)) {
        TurnoDelBot(juego);
        return;
    }
    juego.casillaBajoMouse = CasillaBajoMouse(vista, juego.partida.tablero);
    if (HuboClic(vista) && juego.casillaBajoMouse >= 0) {
        JugarCasilla(juego, juego.casillaBajoMouse);
        juego.casillaBajoMouse = -1;
    }
}

// =====================================================================
//  Textos que cambian según el modo
// =====================================================================
const char* NombreNivel(NivelBot nivel) {
    if (nivel == BOT_FACIL) return "Fácil";
    if (nivel == BOT_MEDIO) return "Medio";
    if (nivel == BOT_DIFICIL) return "Difícil";
    return "Imposible";
}

std::string TextoModo(const Juego& juego) {
    if (!juego.contraMaquina) return "Jugador contra jugador";
    return std::string("Contra máquina - nivel ") + NombreNivel(juego.nivel);
}

// Quién abre, para la pantalla de la moneda
std::string TextoQuienAbre(const Juego& juego) {
    if (!juego.contraMaquina) {
        return (juego.quienAbre == FICHA_X) ? "Abren las X (negras)" : "Abren las O (blancas)";
    }
    return (juego.quienAbre == FICHA_PERSONA) ? "¡Abres tú! (O blancas)" : "Abre la máquina (X negras)";
}

std::string TextoTurno(const Juego& juego) {
    if (!juego.contraMaquina) {
        return (juego.partida.turno == FICHA_X) ? "Turno de: X (negras)" : "Turno de: O (blancas)";
    }
    if (juego.partida.turno == FICHA_BOT) return "La máquina está pensando...";
    return "Tu turno (O blancas)";
}

std::string TextoMarcador(const Juego& juego) {
    if (!juego.contraMaquina) {
        const Marcador& m = juego.marcadorPvP;
        return "Marcador:  X " + std::to_string(m.ganadasX) + "  -  O " +
               std::to_string(m.ganadasO) + "   Empates " + std::to_string(m.empates);
    }
    const Marcador& m = juego.marcadorNivel[juego.nivel];
    return "Marcador:  Tú " + std::to_string(m.ganadasO) + "  -  Máquina " +
           std::to_string(m.ganadasX) + "   Empates " + std::to_string(m.empates);
}

std::string TextoResultado(const Juego& juego) {
    Resultado r = juego.partida.resultado;
    if (r == EMPATE) return "Empate: 26 casillas llenas";
    if (!juego.contraMaquina) return (r == GANA_X) ? "¡Ganan las X (negras)!" : "¡Ganan las O (blancas)!";
    if (r == GANA_O) return "¡Ganaste!";
    return "Ganó la máquina";
}

std::string TextoLineaGanadora(const Juego& juego) {
    if (juego.partida.lineaGanadora == SIN_LINEA) return "Nadie completó una de las 24 líneas";
    const int* l = LINEAS[juego.partida.lineaGanadora];
    return "Línea ganadora: " + std::to_string(l[0]) + " - " + std::to_string(l[1]) +
           " - " + std::to_string(l[2]);
}

// =====================================================================
//  Lo que se hace en cada pantalla (va entre BeginDrawing y EndDrawing)
// =====================================================================
void PasoMenu(Juego& juego, const Letras& letras) {
    OpcionMenu opcion = PantallaMenu(letras, juego.tiempoEntrada);

    // Animación de entrada: avanza sola; un clic o una tecla la salta
    if (juego.tiempoEntrada < DURACION_ENTRADA) {
        juego.tiempoEntrada += GetFrameTime();
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) || GetKeyPressed() != 0) {
            juego.tiempoEntrada = DURACION_ENTRADA;
        }
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) opcion = OPCION_SALIR;

    if (opcion == OPCION_PVP) {
        juego.contraMaquina = false;
        LanzarMoneda(juego);
    }
    if (opcion == OPCION_PVM) {
        juego.contraMaquina = true;
        juego.pantalla = PANTALLA_NIVEL;
    }
    if (opcion == OPCION_ESTADISTICAS) juego.pantalla = PANTALLA_ESTADISTICAS;
    if (opcion == OPCION_REGLAS) {
        juego.paginaReglas = 0;
        juego.pantalla = PANTALLA_REGLAS;
    }
    if (opcion == OPCION_SALIR) juego.salir = true;
}

void PasoEstadisticas(Juego& juego, const Letras& letras) {
    if (PantallaEstadisticas(letras, juego.marcadorPvP, juego.marcadorNivel)) {
        juego.pantalla = PANTALLA_MENU;
    }
}

void PasoReglas(Juego& juego, const Letras& letras) {
    if (PantallaReglas(letras, juego.paginaReglas)) juego.pantalla = PANTALLA_MENU;
}

void PasoNivel(Juego& juego, const Letras& letras) {
    int nivel = PantallaNivel(letras);
    if (nivel == NIVEL_VOLVER) juego.pantalla = PANTALLA_MENU;
    if (nivel >= 0) {
        juego.nivel = (NivelBot)nivel;
        LanzarMoneda(juego);
    }
}

void PasoMoneda(Juego& juego, const Letras& letras) {
    juego.tiempoMoneda += GetFrameTime();
    std::string texto = TextoQuienAbre(juego);
    if (PantallaMoneda(letras, juego.tiempoMoneda, juego.quienAbre, texto.c_str())) {
        EmpezarPartida(juego);
    }
    if (IsKeyPressed(KEY_ESCAPE)) juego.pantalla = PANTALLA_MENU;
}

void PasoPartida(Juego& juego, Vista3D& vista, const Letras& letras) {
    const Partida& partida = juego.partida;
    DibujarEscena3D(vista, partida.tablero, juego.casillaBajoMouse, partida.turno,
                    partida.lineaGanadora);
    if (juego.mostrarNumeros) DibujarNumerosCasillas(vista);

    std::string modo = TextoModo(juego);
    std::string marcador = TextoMarcador(juego);

    if (partida.resultado == EN_JUEGO) {
        std::string turno = TextoTurno(juego);
        DibujarPanelJuego(letras, modo.c_str(), turno.c_str(), partida.tablero.tiradas,
                          marcador.c_str(), juego.ocultarDatos);
        // ESC a media partida = regresar al menú (la partida se abandona)
        if (IsKeyPressed(KEY_ESCAPE)) juego.pantalla = PANTALLA_MENU;
        return;
    }

    // Al terminar, el marcador va dentro del panel de resultado
    DibujarPanelJuego(letras, modo.c_str(), "Partida terminada", partida.tablero.tiradas, "",
                      juego.ocultarDatos);
    std::string mensaje = TextoResultado(juego);
    std::string linea = TextoLineaGanadora(juego);
    OpcionResultado opcion = PantallaResultado(letras, mensaje.c_str(), linea.c_str(),
                                               marcador.c_str());
    if (opcion == RESULTADO_OTRA_VEZ) LanzarMoneda(juego);
    if (opcion == RESULTADO_MENU) juego.pantalla = PANTALLA_MENU;
}

// =====================================================================
//  Ventana
// =====================================================================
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

// =====================================================================
//  Programa principal
// =====================================================================
int main() {
    std::srand((unsigned)std::time(nullptr));   // para que cada partida sea distinta

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(ANCHO_VENTANA, ALTO_VENTANA, "Gato 3D");
    AjustarVentanaAPantalla();
    SetExitKey(KEY_NULL);   // ESC no cierra: regresa al menú (en el menú sí sale)
    SetTargetFPS(60);

    Vista3D vista = CrearVista();
    vista.decoracion = DECORACION_PARTIDA;
    Letras letras = CargarLetras();
    Juego juego;
    IniciarJuego(juego);

    while (!WindowShouldClose() && !juego.salir) {
        // 1. Leer lo que hizo el jugador en el tablero (y que tire el bot)
        if (juego.pantalla == PANTALLA_PARTIDA) ActualizarPartida(juego, vista);

        // 2. Dibujar la pantalla en la que estamos
        BeginDrawing();
        if (juego.pantalla == PANTALLA_MENU)        PasoMenu(juego, letras);
        else if (juego.pantalla == PANTALLA_NIVEL)  PasoNivel(juego, letras);
        else if (juego.pantalla == PANTALLA_ESTADISTICAS) PasoEstadisticas(juego, letras);
        else if (juego.pantalla == PANTALLA_REGLAS) PasoReglas(juego, letras);
        else if (juego.pantalla == PANTALLA_MONEDA) PasoMoneda(juego, letras);
        else                                        PasoPartida(juego, vista, letras);
        EndDrawing();
    }

    LiberarLetras(letras);
    LiberarVista(vista);
    CloseWindow();
    return 0;
}
