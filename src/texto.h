// =====================================================================
//  Gato 3D - TEXTOS CON ACENTOS (texto.h)
//
//  La letra que trae raylib no tiene acentos ni eñe. Aquí se carga la
//  fuente DejaVuSans.ttf (carpeta assets) con las letras del español:
//  á é í ó ú ñ ü ¿ ¡ y sus mayúsculas.
//  Si no encuentra el archivo, usa la letra normal de raylib para que
//  el juego no truene (solo se verían mal los acentos).
// =====================================================================
#ifndef TEXTO_H
#define TEXTO_H

#include "raylib.h"

// Carga la fuente. Llamar después de InitWindow.
Font CargarFuente();

// Libera la fuente. Llamar antes de CloseWindow.
void LiberarFuente(Font& fuente);

// Escribe un texto con la esquina superior izquierda en (x, y)
void EscribirTexto(const Font& fuente, const char* texto, float x, float y,
                   float tamanio, Color color);

// Escribe un texto centrado a lo ancho de la ventana, a la altura y
void EscribirCentrado(const Font& fuente, const char* texto, float y,
                      float tamanio, Color color);

// Cuánto mide de ancho un texto (en pixeles)
float AnchoDeTexto(const Font& fuente, const char* texto, float tamanio);

#endif
