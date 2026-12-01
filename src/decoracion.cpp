// =====================================================================
//  Gato 3D - DECORACIÓN ESTILO CHINO (decoracion.cpp)
// =====================================================================
#include "decoracion.h"
#include <cmath>   // sinf, cosf

const float PI_DECORACION = 3.14159265f;

const Color COLOR_BAMBU        = { 120, 160, 70, 255 };
const Color COLOR_BAMBU_OSCURO = { 85, 120, 50, 255 };
const Color COLOR_HOJA         = { 95, 145, 60, 255 };
const Color COLOR_HOJA_OSCURA  = { 70, 115, 45, 255 };
const Color COLOR_NEGRO_PANDA  = { 35, 32, 30, 255 };
const Color COLOR_BLANCO_PANDA = { 252, 250, 245, 255 };
const Color COLOR_PATITA       = { 90, 80, 75, 255 };
const Color COLOR_CACHETE      = { 240, 150, 150, 128 };
const Color COLOR_ROJO         = { 190, 45, 35, 255 };
const Color COLOR_ROJO_OSCURO  = { 120, 20, 15, 150 };
const Color COLOR_ORO          = { 215, 170, 60, 255 };
const Color COLOR_MADERA       = { 182, 130, 78, 255 };
const Color COLOR_MADERA_OSC   = { 110, 68, 36, 255 };

// Punto que está a 'distancia' de 'origen' en la dirección 'angulo'
Vector2 Avanzar(Vector2 origen, float angulo, float distancia) {
    return Vector2{ origen.x + cosf(angulo) * distancia, origen.y + sinf(angulo) * distancia };
}

// ---------------------------------------------------------------------
// Hoja de bambú: forma de "lente" alargada. Se arma con triángulos que
// salen del centro de la hoja hacia su orilla.
// (raylib solo pinta un triángulo si sus puntas van en cierto sentido;
// por eso cada triángulo se manda en los dos sentidos.)
// ---------------------------------------------------------------------
void DibujarHoja(Vector2 base, float angulo, float largo, float ancho, Color color, float escala) {
    const int PASOS = 10;
    Vector2 orilla[2 * (PASOS + 1)];
    int cantidad = 0;
    float normal = angulo + PI_DECORACION / 2.0f;

    // Un lado de la hoja (de la base a la punta) y luego el otro (de regreso)
    for (int lado = 1; lado >= -1; lado -= 2) {
        for (int i = 0; i <= PASOS; i++) {
            int paso = (lado == 1) ? i : PASOS - i;
            float t = (float)paso / PASOS;
            float mitadAncho = sinf(t * PI_DECORACION) * ancho * (1.0f - 0.35f * t);
            Vector2 enMedio = Avanzar(base, angulo, t * largo);
            orilla[cantidad++] = Avanzar(enMedio, normal, lado * mitadAncho);
        }
    }

    Vector2 centro = Avanzar(base, angulo, largo * 0.5f);
    for (int i = 0; i + 1 < cantidad; i++) {
        DrawTriangle(centro, orilla[i], orilla[i + 1], color);
        DrawTriangle(centro, orilla[i + 1], orilla[i], color);
    }
    // Nervio de en medio
    DrawLineEx(base, Avanzar(base, angulo, largo * 0.9f), 1.5f * escala, COLOR_HOJA_OSCURA);
}

// ---------------------------------------------------------------------
// Caña de bambú de 5 tramos, con sus nudos y hojas.
// lado = 1 si las hojas salen hacia la derecha, -1 hacia la izquierda.
// ---------------------------------------------------------------------
void DibujarBambu(float x, float yAbajo, float alto, float grosor, int lado, float escala) {
    const int TRAMOS = 5;
    float tramo = alto / TRAMOS;
    for (int i = 0; i < TRAMOS; i++) {
        float y = yAbajo - (i + 1) * tramo;
        // tramo verde con un brillo a la izquierda
        DrawRectangleRounded(Rectangle{ x - grosor / 2, y + 2, grosor, tramo - 4 }, 0.4f, 6, COLOR_BAMBU);
        DrawRectangle((int)(x - grosor / 2 + grosor * 0.18f), (int)(y + 6), (int)(grosor * 0.12f),
                      (int)(tramo - 14), Color{ 255, 255, 255, 64 });
        // nudo
        DrawRectangleRounded(Rectangle{ x - grosor / 2 - 3, y - 3, grosor + 6, 7 }, 1.0f, 6, COLOR_BAMBU_OSCURO);

        if (i == 0) continue;   // el tramo de abajo no lleva hojas
        float haciaArriba = (lado > 0) ? -0.5f : PI_DECORACION + 0.5f;
        Vector2 nudo = { x + lado * grosor / 2, y + 4 };
        DibujarHoja(nudo, haciaArriba - 0.35f * lado, 70 * escala, 11 * escala, COLOR_HOJA, escala);
        DibujarHoja(Vector2{ nudo.x, nudo.y + 4 }, haciaArriba + 0.25f * lado, 60 * escala, 10 * escala,
                    COLOR_HOJA_OSCURA, escala);
        if (i % 2 == 0) {
            float alOtroLado = (lado > 0) ? PI_DECORACION + 0.6f : -0.6f;
            DibujarHoja(Vector2{ x - lado * grosor / 2, y + 6 }, alOtroLado, 55 * escala, 9 * escala,
                        COLOR_HOJA, escala);
        }
    }
}

// ---------------------------------------------------------------------
// Panda sentado. (x, y) es el centro de la cabeza; 'tamanio' es el radio
// de la cabeza y todo lo demás se mide con él.
// ---------------------------------------------------------------------
void DibujarCaraPanda(float x, float y, float r, float escala) {
    // orejas
    DrawCircle((int)(x - r * 0.72f), (int)(y - r * 0.7f), r * 0.32f, COLOR_NEGRO_PANDA);
    DrawCircle((int)(x + r * 0.72f), (int)(y - r * 0.7f), r * 0.32f, COLOR_NEGRO_PANDA);
    // cabeza
    DrawEllipse((int)x, (int)y, r, r * 0.88f, COLOR_BLANCO_PANDA);
    DrawEllipseLines((int)x, (int)y, r, r * 0.88f, Color{ 0, 0, 0, 64 });
    // manchas de los ojos y ojos
    for (int lado = -1; lado <= 1; lado += 2) {
        DrawEllipse((int)(x + lado * r * 0.38f), (int)(y - r * 0.02f), r * 0.24f, r * 0.3f, COLOR_NEGRO_PANDA);
        DrawCircle((int)(x + lado * r * 0.34f), (int)(y - r * 0.06f), r * 0.09f, WHITE);
        DrawCircle((int)(x + lado * r * 0.34f), (int)(y - r * 0.05f), r * 0.045f, COLOR_NEGRO_PANDA);
        DrawCircle((int)(x + lado * r * 0.6f), (int)(y + r * 0.3f), r * 0.1f, COLOR_CACHETE);
    }
    // nariz y boca
    DrawEllipse((int)x, (int)(y + r * 0.3f), r * 0.13f, r * 0.08f, COLOR_NEGRO_PANDA);
    DrawLineEx(Vector2{ x, y + r * 0.36f }, Vector2{ x - r * 0.08f, y + r * 0.46f }, 2 * escala, COLOR_NEGRO_PANDA);
    DrawLineEx(Vector2{ x, y + r * 0.36f }, Vector2{ x + r * 0.08f, y + r * 0.46f }, 2 * escala, COLOR_NEGRO_PANDA);
}

void DibujarPanda(float x, float y, float tamanio, bool conBambu, float escala) {
    float r = tamanio;
    // cuerpo
    DrawEllipse((int)x, (int)(y + r * 1.25f), r * 1.15f, r * 1.05f, COLOR_BLANCO_PANDA);
    DrawEllipseLines((int)x, (int)(y + r * 1.25f), r * 1.15f, r * 1.05f, Color{ 0, 0, 0, 64 });
    // patas y brazos
    for (int lado = -1; lado <= 1; lado += 2) {
        DrawEllipse((int)(x + lado * r * 0.7f), (int)(y + r * 2.05f), r * 0.45f, r * 0.32f, COLOR_NEGRO_PANDA);
        DrawCircle((int)(x + lado * r * 0.7f), (int)(y + r * 2.05f), r * 0.16f, COLOR_PATITA);
        DrawEllipse((int)(x + lado * r * 0.85f), (int)(y + r * 1.1f), r * 0.32f, r * 0.6f, COLOR_NEGRO_PANDA);
    }
    // ramita de bambú en la mano derecha
    if (conBambu) {
        DrawRectangleRounded(Rectangle{ x + r * 0.7f, y - r * 0.3f, r * 0.22f, r * 1.7f }, 0.5f, 4, COLOR_BAMBU);
        DibujarHoja(Vector2{ x + r * 0.8f, y - r * 0.25f }, -1.1f, r * 0.8f, r * 0.16f, COLOR_HOJA, escala);
        DibujarHoja(Vector2{ x + r * 0.82f, y - r * 0.2f }, -0.4f, r * 0.7f, r * 0.14f, COLOR_HOJA_OSCURA, escala);
        DrawEllipse((int)(x + r * 0.82f), (int)(y + r * 0.75f), r * 0.3f, r * 0.24f, COLOR_NEGRO_PANDA);
    }
    DibujarCaraPanda(x, y, r, escala);
}

// ---------------------------------------------------------------------
// Farol chino rojo colgando de un hilo
// ---------------------------------------------------------------------
void DibujarFarol(float x, float y, float tamanio, float escala) {
    float r = tamanio;
    DrawLineEx(Vector2{ x, y - r * 2.2f }, Vector2{ x, y - r * 0.9f }, 2 * escala, COLOR_MADERA_OSC);
    DrawRectangleRounded(Rectangle{ x - r * 0.5f, y - r * 1.0f, r, r * 0.22f }, 0.4f, 4, COLOR_ORO);
    DrawEllipse((int)x, (int)y, r, r * 0.85f, COLOR_ROJO);
    for (int i = 1; i <= 2; i++) {   // gajos del farol
        DrawEllipseLines((int)x, (int)y, i * r * 0.22f, r * 0.85f, COLOR_ROJO_OSCURO);
    }
    DrawLine((int)x, (int)(y - r * 0.85f), (int)x, (int)(y + r * 0.85f), COLOR_ROJO_OSCURO);
    DrawRectangleRounded(Rectangle{ x - r * 0.5f, y + r * 0.78f, r, r * 0.22f }, 0.4f, 4, COLOR_ORO);
    for (int i = -1; i <= 1; i++) {   // flecos
        DrawLineEx(Vector2{ x + i * r * 0.12f, y + r }, Vector2{ x + i * r * 0.14f, y + r * 1.6f },
                   2.5f * escala, COLOR_ROJO);
    }
}

// ---------------------------------------------------------------------
// Esquina de celosía: barras de madera en forma de L, una dentro de
// otra. haciaX / haciaY = 1 o -1 dicen hacia dónde abre la esquina.
// ---------------------------------------------------------------------
void BarraHorizontal(float x, float y, float largo, float grueso, int haciaX, int haciaY) {
    float izquierda = (haciaX > 0) ? x : x - largo;
    float arriba    = (haciaY > 0) ? y : y - grueso;
    DrawRectangle((int)izquierda, (int)arriba, (int)largo, (int)grueso, COLOR_MADERA_OSC);
}

void BarraVertical(float x, float y, float largo, float grueso, int haciaX, int haciaY) {
    float izquierda = (haciaX > 0) ? x : x - grueso;
    float arriba    = (haciaY > 0) ? y : y - largo;
    DrawRectangle((int)izquierda, (int)arriba, (int)grueso, (int)largo, COLOR_MADERA_OSC);
}

void DibujarCelosia(float x, float y, float tamanio, int haciaX, int haciaY, float escala) {
    float grueso = 6 * escala;
    BarraHorizontal(x, y, tamanio, grueso, haciaX, haciaY);
    BarraVertical(x, y, tamanio, grueso, haciaX, haciaY);
    for (int i = 1; i <= 3; i++) {
        float corrimiento = i * tamanio * 0.22f;
        float largo = tamanio - corrimiento * 1.2f;
        BarraVertical(x + haciaX * corrimiento, y, largo, grueso, haciaX, haciaY);
        BarraHorizontal(x, y + haciaY * corrimiento, largo, grueso, haciaX, haciaY);
    }
}

// =====================================================================
//  Fondo completo
// =====================================================================
void DibujarMarco(float escala) {
    float ancho = (float)GetScreenWidth();
    float alto  = (float)GetScreenHeight();
    float m = 18 * escala;          // margen del marco
    float dentro = m + 16 * escala; // donde empieza el marco delgado de adentro

    DrawRectangleLinesEx(Rectangle{ m, m, ancho - 2 * m, alto - 2 * m }, 10 * escala, COLOR_MADERA_OSC);
    DrawRectangleLinesEx(Rectangle{ dentro, dentro, ancho - 2 * dentro, alto - 2 * dentro }, 3 * escala, COLOR_MADERA);

    float t = 150 * escala;
    DibujarCelosia(dentro, dentro, t, 1, 1, escala);
    DibujarCelosia(ancho - dentro, dentro, t, -1, 1, escala);
    DibujarCelosia(dentro, alto - dentro, t, 1, -1, escala);
    DibujarCelosia(ancho - dentro, alto - dentro, t, -1, -1, escala);
}

void DibujarFondoChino(float escala, bool conFaroles) {
    float ancho = (float)GetScreenWidth();
    float alto  = (float)GetScreenHeight();
    float centro = ancho / 2.0f;
    float piso = alto - 40 * escala;   // donde "nacen" los bambúes

    DibujarMarco(escala);

    // Dos cañas de cada lado (la de atrás más chica y oscura)
    DibujarBambu(110 * escala, piso, alto * 0.62f, 22 * escala, 1, escala);
    DibujarBambu(165 * escala, piso, alto * 0.45f, 18 * escala, 1, escala);
    DibujarBambu(ancho - 110 * escala, piso, alto * 0.62f, 22 * escala, -1, escala);
    DibujarBambu(ancho - 165 * escala, piso, alto * 0.45f, 18 * escala, -1, escala);

    if (conFaroles) {
        DibujarFarol(centro - 300 * escala, 175 * escala, 40 * escala, escala);
        DibujarFarol(centro + 300 * escala, 175 * escala, 40 * escala, escala);
    }

    DibujarPanda(centro - 440 * escala, alto - 190 * escala, 55 * escala, true, escala);
    DibujarPanda(centro + 440 * escala, alto - 190 * escala, 55 * escala, false, escala);
}
