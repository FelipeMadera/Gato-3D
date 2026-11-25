// =====================================================================
//  Gato 3D - DIBUJO 3D (dibujo3d.h)
//
//  Todo lo que se ve del cubo: la cámara que gira alrededor, la rejilla
//  de líneas que divide los 27 espacios (como un cubo de Rubik hecho
//  solo de aristas), las fichas en 3D, la línea ganadora y el clic con
//  el mouse. No decide reglas: le pregunta al motor (tablero.h).
//
//  Controles:
//    - Arrastrar con el botón izquierdo (o derecho) = girar el cubo
//    - Rueda del mouse = acercar / alejar
//    - Flechas del teclado = girar
//    - Clic izquierdo SIN arrastrar sobre una casilla = tirar ahí
// =====================================================================
#ifndef DIBUJO3D_H
#define DIBUJO3D_H

#include "raylib.h"
#include "tablero.h"

// Todo lo que necesita la vista 3D entre un cuadro y el siguiente
struct Vista3D {
    Camera3D camara;
    float anguloHorizontal;   // grados: vuelta alrededor del cubo
    float anguloVertical;     // grados: qué tan desde arriba se ve
    float distancia;          // qué tan lejos está la cámara

    // Para distinguir "clic" de "arrastrar para girar"
    Vector2 inicioClic;
    bool    arrastrando;
    bool    clicListo;        // true solo en el cuadro en que se soltó un clic

    // "Hoja" donde se dibuja el 3D, siempre del tamaño de la ventana
    // (así el cubo nunca se deforma aunque la ventana cambie de tamaño)
    RenderTexture2D lienzo;
    int anchoLienzo;
    int altoLienzo;

    Shader iluminacion;       // luz para que las figuras se vean en 3D
    Model  cubo;              // cubo 1x1x1: el espacio resaltado bajo el mouse
    Model  esfera;            // esfera de radio 1: la ficha O y las puntas de la X
    Model  cilindro;          // cilindro de radio 1 y alto 1: las barras de la X
};

// Crea la cámara y lo que se dibuja. Llamar después de InitWindow.
Vista3D CrearVista();

// Libera la memoria de la tarjeta de video. Llamar antes de CloseWindow.
void LiberarVista(Vista3D& vista);

// Lee mouse y teclado: gira, acerca y detecta clics. Una vez por cuadro.
void ActualizarVista(Vista3D& vista);

// ¿Se hizo clic (sin arrastrar) en este cuadro?
bool HuboClic(const Vista3D& vista);

// Casilla libre que está bajo el mouse (índice 0-26) o -1 si no hay.
int CasillaBajoMouse(const Vista3D& vista, const Tablero& tablero);

// Posición 3D del centro de una casilla (índice 0-26)
Vector3 PosicionCasilla(int indice);

// Dibuja el cubo completo. Llamar entre BeginDrawing y EndDrawing.
//   casillaResaltada: la que está bajo el mouse (-1 = ninguna)
//   fichaVistaPrevia: de qué color se pinta esa casilla (quién va a tirar)
//   lineaGanadora:    0-23 para marcarla, SIN_LINEA si no hay
void DibujarEscena3D(Vista3D& vista, const Tablero& tablero, int casillaResaltada,
                     Ficha fichaVistaPrevia, int lineaGanadora);

// Escribe el número (1-27) encima de cada casilla. Útil para la defensa.
void DibujarNumerosCasillas(const Vista3D& vista);

// Colores de las fichas (se usan también en los textos de la pantalla)
Color ColorDeFicha(Ficha ficha);

#endif
