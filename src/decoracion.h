// =====================================================================
//  Gato 3D - DECORACIÓN ESTILO CHINO (decoracion.h)
//
//  Fondo de las pantallas planas (menú, niveles, moneda, estadísticas):
//  marco de madera con esquinas de celosía (como ventana china), matas
//  de bambú a los lados, dos pandas y, en el menú, dos faroles rojos.
//
//  Todo se dibuja con figuras de raylib (círculos, elipses, triángulos
//  y rectángulos): no se necesitan imágenes. Si después se quiere usar
//  un dibujo PNG, solo se cambia la función correspondiente.
//
//  Todas las medidas se multiplican por 'escala' (alto de ventana / 720)
//  para que se vea igual en una ventana chica o en pantalla completa.
// =====================================================================
#ifndef DECORACION_H
#define DECORACION_H

#include "raylib.h"

// Dibuja todo el fondo decorado. 'conFaroles' = poner los dos faroles
// a los lados del título (solo en el menú principal).
void DibujarFondoChino(float escala, bool conFaroles);

// Decoración detrás de los tableros 3D (0 = ninguna). Se dibuja en el
// lienzo del 3D, por eso recibe su ancho y alto.
void DibujarFondoPartida(int estilo, float ancho, float alto);

// Piezas sueltas (por si se quieren usar en otra pantalla)
void DibujarHoja(Vector2 base, float angulo, float largo, float ancho, Color color, float escala);
void DibujarBambu(float x, float yAbajo, float alto, float grosor, int lado, float escala);
void DibujarPanda(float x, float y, float tamanio, bool conBambu, float escala);
void DibujarFarol(float x, float y, float tamanio, float escala);
void DibujarCelosia(float x, float y, float tamanio, int haciaX, int haciaY, float escala);

#endif
