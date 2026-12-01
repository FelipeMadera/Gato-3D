// =====================================================================
//  Gato 3D - DIBUJO 3D (dibujo3d.h)
//
//  Todo lo que se ve del juego: tres tableros de madera parados, en
//  escalera (piso 1 arriba a la izquierda, piso 3 abajo a la derecha),
//  las fichas en 3D, la cámara y el clic con el mouse.
//  El tablero al que apunta el mouse se adelanta y se agranda.
//  No decide reglas: le pregunta al motor (tablero.h).
//
//  Controles:
//    - Clic izquierdo SIN arrastrar sobre una casilla = tirar ahí
//    - Arrastrar con el botón izquierdo (o derecho) = girar un poco la vista
//    - Rueda del mouse = acercar / alejar
//    - Flechas del teclado = girar
// =====================================================================
#ifndef DIBUJO3D_H
#define DIBUJO3D_H

#include "raylib.h"
#include "tablero.h"

const int TOTAL_PISOS = 3;

// Todo lo que necesita la vista 3D entre un cuadro y el siguiente
struct Vista3D {
    Camera3D camara;
    float anguloHorizontal;   // grados: girar a la izquierda / derecha
    float anguloVertical;     // grados: ver más desde arriba o desde abajo
    float distancia;          // qué tan lejos está la cámara

    // Para distinguir "clic" de "arrastrar para girar"
    Vector2 inicioClic;
    bool    arrastrando;
    bool    clicListo;        // true solo en el cuadro en que se soltó un clic

    // Tablero al que apunta el mouse (-1 = ninguno) y qué tan adelantado
    // va cada tablero (0 = en su lugar, 1 = adelantado y agrandado).
    // Va de 0 a 1 poco a poco para que el movimiento se vea suave.
    int   tableroActivo;
    float adelanto[TOTAL_PISOS];

    // "Hoja" donde se dibuja el 3D, siempre del tamaño de la ventana
    // (así nunca se deforma aunque la ventana cambie de tamaño)
    RenderTexture2D lienzo;
    int anchoLienzo;
    int altoLienzo;

    int  decoracion;          // estilo del fondo (ver decoracion.h), 0 = ninguno
    bool mostrarEtiquetas;    // escribir "Piso 1/2/3"

    Shader iluminacion;       // luz para que las figuras se vean en 3D
    Model  cubo;              // cubo 1x1x1: tablas, marcos y líneas
    Model  esfera;            // esfera de radio 1: ficha O y puntas de la X
    Model  cilindro;          // cilindro de radio 1 y alto 1: barras de la X
};

// Crea la cámara y lo que se dibuja. Llamar después de InitWindow.
Vista3D CrearVista();

// Libera la memoria de la tarjeta de video. Llamar antes de CloseWindow.
void LiberarVista(Vista3D& vista);

// Lee mouse y teclado: gira, acerca, detecta clics y mueve los tableros.
// Una vez por cuadro.
void ActualizarVista(Vista3D& vista);

// ¿Se hizo clic (sin arrastrar) en este cuadro?
bool HuboClic(const Vista3D& vista);

// Casilla libre que está bajo el mouse (índice 0-26) o -1 si no hay.
int CasillaBajoMouse(const Vista3D& vista, const Tablero& tablero);

// Dibuja todo. Llamar entre BeginDrawing y EndDrawing.
//   casillaResaltada: la que está bajo el mouse (-1 = ninguna)
//   fichaVistaPrevia: ficha "fantasma" que se muestra en esa casilla
//   lineaGanadora:    0-23 para marcarla, SIN_LINEA si no hay
void DibujarEscena3D(Vista3D& vista, const Tablero& tablero, int casillaResaltada,
                     Ficha fichaVistaPrevia, int lineaGanadora);

// Escribe el número (1-27) en cada casilla. Útil para la defensa.
void DibujarNumerosCasillas(const Vista3D& vista);

// Color de fondo (para que las pantallas usen el mismo)
Color ColorDeFondo();

#endif
