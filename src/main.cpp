// =====================================================================
//  Gato 3D - Fase 1: prueba del entorno
//  Abre una ventana de 1280x720 con el tablero 3D girando
//  (26 cubitos: 27 posiciones menos la casilla 14) y muestra en
//  pantalla si raylib, el compilador, el audio y la escritura de
//  archivos funcionan. Este archivo se reemplaza en la Fase 3.
// =====================================================================

#include "raylib.h"
#include "rlgl.h"      // rlPushMatrix / rlRotatef: para girar todo el tablero
#include <cstdio>      // std::remove
#include <string>

// ---------------------------------------------------------------------
// Constantes (las únicas "globales" permitidas)
// ---------------------------------------------------------------------
const int   ANCHO_VENTANA      = 1280;
const int   ALTO_VENTANA       = 720;
const float VELOCIDAD_GIRO     = 30.0f;  // grados por segundo
const float SEPARACION         = 1.3f;   // distancia entre casillas de un piso
const float ALTURA_ENTRE_PISOS = 1.8f;   // distancia vertical entre pisos
const float TAMANIO_CASILLA    = 0.8f;
const int   TOTAL_CASILLAS     = 27;
const int   CASILLA_BLOQUEADA  = 13;     // la casilla 14 del profe (índice 13)

// Resultado de las pruebas que se muestran en pantalla
struct Diagnostico {
    bool        audioListo;
    bool        escrituraOk;
    std::string compilador;
    std::string sistema;
};

// ---------------------------------------------------------------------
// Información del entorno
// ---------------------------------------------------------------------
std::string NombreCompilador() {
#if defined(__clang__)
    return std::string("clang ") + __clang_version__;
#elif defined(__GNUC__)
    return std::string("g++ ") + __VERSION__;
#else
    return "desconocido";
#endif
}

std::string NombreSistema() {
#if defined(_WIN32)
    return "Windows";
#elif defined(__linux__)
    return "Linux";
#else
    return "otro";
#endif
}

// Prueba que se puede escribir un archivo junto al ejecutable
// (ahí se guardará perfiles.txt en la Fase 6). Borra el archivo al terminar.
bool ProbarEscritura() {
    std::string ruta = std::string(GetApplicationDirectory()) + "prueba_escritura.txt";
    bool ok = SaveFileText(ruta.c_str(), "ok");
    if (ok) std::remove(ruta.c_str());
    return ok;
}

// ---------------------------------------------------------------------
// Ventana
// ---------------------------------------------------------------------
// Si la pantalla es chica (por ejemplo laptops de 1366x768), achica la
// ventana para que quepa con la barra de título y la de tareas.
void AjustarVentanaAPantalla() {
    int monitor     = GetCurrentMonitor();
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

Camera3D CrearCamara() {
    Camera3D camara = { 0 };
    camara.position   = Vector3{ 8.5f, 6.5f, 8.5f };
    camara.target     = Vector3{ 0.0f, 0.0f, 0.0f };
    camara.up         = Vector3{ 0.0f, 1.0f, 0.0f };
    camara.fovy       = 45.0f;
    camara.projection = CAMERA_PERSPECTIVE;
    return camara;
}

// ---------------------------------------------------------------------
// Dibujo del tablero
// ---------------------------------------------------------------------
// Convierte un índice 0-26 en su posición 3D.
// piso = índice / 9, fila = (índice % 9) / 3, columna = índice % 3
Vector3 PosicionCasilla(int indice) {
    int piso    = indice / 9;
    int fila    = (indice % 9) / 3;
    int columna = indice % 3;
    Vector3 posicion;
    posicion.x = (columna - 1) * SEPARACION;
    posicion.y = (1 - piso) * ALTURA_ENTRE_PISOS;  // el piso 1 queda arriba
    posicion.z = (fila - 1) * SEPARACION;
    return posicion;
}

// Mismos colores que el dibujo del profe: piso 1 amarillo, 2 verde, 3 azul
Color ColorDelPiso(int piso) {
    if (piso == 0) return Color{ 240, 220, 60, 255 };
    if (piso == 1) return Color{ 120, 200, 110, 255 };
    return Color{ 110, 150, 230, 255 };
}

void DibujarTablero(float angulo) {
    rlPushMatrix();
    rlRotatef(angulo, 0.0f, 1.0f, 0.0f);   // gira todo alrededor del eje vertical

    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        Vector3 posicion = PosicionCasilla(i);
        if (i == CASILLA_BLOQUEADA) {
            // La 14 se ve solo como contorno: no existe en el juego
            DrawCubeWires(posicion, TAMANIO_CASILLA, TAMANIO_CASILLA, TAMANIO_CASILLA, GRAY);
            continue;
        }
        DrawCube(posicion, TAMANIO_CASILLA, TAMANIO_CASILLA, TAMANIO_CASILLA, ColorDelPiso(i / 9));
        DrawCubeWires(posicion, TAMANIO_CASILLA, TAMANIO_CASILLA, TAMANIO_CASILLA, DARKGRAY);
    }

    rlPopMatrix();
}

// ---------------------------------------------------------------------
// Texto de diagnóstico (fuente por defecto: solo texto sin acentos)
// ---------------------------------------------------------------------
void DibujarLinea(const char* texto, int renglon, Color color) {
    DrawText(texto, 20, 20 + renglon * 28, 20, color);
}

void DibujarDiagnostico(const Diagnostico& diag) {
    Color verde = Color{ 120, 230, 120, 255 };
    Color rojo  = Color{ 240, 110, 110, 255 };

    DibujarLinea("Gato 3D - Prueba de entorno (Fase 1)", 0, RAYWHITE);
    DibujarLinea(TextFormat("raylib %s", RAYLIB_VERSION), 1, LIGHTGRAY);
    DibujarLinea(TextFormat("Compilador: %s", diag.compilador.c_str()), 2, LIGHTGRAY);
    DibujarLinea(TextFormat("Sistema: %s", diag.sistema.c_str()), 3, LIGHTGRAY);
    DibujarLinea(TextFormat("Ventana: %d x %d", GetScreenWidth(), GetScreenHeight()), 4, LIGHTGRAY);
    DibujarLinea(diag.audioListo  ? "Audio: OK" : "Audio: NO DISPONIBLE", 5, diag.audioListo ? verde : rojo);
    DibujarLinea(diag.escrituraOk ? "Guardar archivos junto al programa: OK"
                                  : "Guardar archivos junto al programa: FALLA", 6,
                 diag.escrituraOk ? verde : rojo);

    DrawText("F12 = captura de pantalla    ESC = salir", 20, GetScreenHeight() - 34, 20, GRAY);
    DrawFPS(GetScreenWidth() - 100, 20);
}

// ---------------------------------------------------------------------
// Programa principal
// ---------------------------------------------------------------------
int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(ANCHO_VENTANA, ALTO_VENTANA, "Gato 3D - Prueba de entorno");
    AjustarVentanaAPantalla();
    InitAudioDevice();
    SetTargetFPS(60);

    Diagnostico diag;
    diag.audioListo  = IsAudioDeviceReady();
    diag.escrituraOk = ProbarEscritura();
    diag.compilador  = NombreCompilador();
    diag.sistema     = NombreSistema();

    Camera3D camara = CrearCamara();
    float angulo = 0.0f;
    Color fondo = Color{ 18, 28, 54, 255 };   // azul marino del boceto

    while (!WindowShouldClose()) {
        angulo += VELOCIDAD_GIRO * GetFrameTime();

        BeginDrawing();
        ClearBackground(fondo);
        BeginMode3D(camara);
        DibujarTablero(angulo);
        EndMode3D();
        DibujarDiagnostico(diag);
        EndDrawing();
    }

    CloseAudioDevice();
    CloseWindow();
    return 0;
}
