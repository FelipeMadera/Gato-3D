// =====================================================================
//  Gato 3D - DIBUJO 3D (dibujo3d.cpp)
// =====================================================================
#include "dibujo3d.h"
#include "rlgl.h"     // rlPushMatrix / rlRotatef (barras de la X) y modo de mezcla
#include <cmath>      // sinf, cosf, fabsf
#include <string>

// ---------------------------------------------------------------------
// Medidas del tablero (en "metros" del mundo 3D)
// ---------------------------------------------------------------------
const float SEPARACION_CASILLAS = 1.25f;  // de centro a centro, en un piso
const float SEPARACION_PISOS    = 2.4f;   // de un piso al de abajo
const float LADO_CASILLA        = 1.0f;   // ancho de cada casilla
const float GROSOR_CASILLA      = 0.08f;  // las casillas son "losetas" planas
const float ALTO_FICHA          = 0.25f;  // a qué altura flota la ficha sobre su loseta

// Cámara
const float GRADOS_A_RADIANES  = 3.14159265f / 180.0f;
const float VELOCIDAD_MOUSE    = 0.35f;   // grados por pixel arrastrado
const float VELOCIDAD_TECLADO  = 90.0f;   // grados por segundo con las flechas
const float VERTICAL_MINIMO    = 8.0f;
const float VERTICAL_MAXIMO    = 82.0f;
const float DISTANCIA_MINIMA   = 6.0f;
const float DISTANCIA_MAXIMA   = 20.0f;
const float PIXELES_PARA_ARRASTRE = 6.0f; // si el mouse se mueve más, ya no es clic

// El lienzo se dibuja al doble de tamaño y luego se reduce: así los
// bordes se ven suaves (técnica llamada "supermuestreo").
const int ESCALA_LIENZO = 2;

// Colores
const Color COLOR_FONDO       = { 18, 28, 54, 255 };     // azul marino
const Color COLOR_FICHA_X     = { 70, 150, 255, 255 };   // azul
const Color COLOR_FICHA_O     = { 255, 150, 40, 255 };   // naranja
const Color COLOR_RESALTADO   = { 255, 255, 255, 255 };
const Color COLOR_GANADORA    = { 255, 215, 0, 255 };    // dorado
const Color COLOR_BLOQUEADA   = { 60, 60, 70, 255 };

// =====================================================================
//  Posiciones
// =====================================================================
// Índice 0-26  ->  piso = índice / 9, fila = (índice % 9) / 3, columna = índice % 3
// El piso 1 (casillas 1-9) queda arriba, como en el dibujo del profe.
Vector3 PosicionCasilla(int indice) {
    int piso    = indice / 9;
    int fila    = (indice % 9) / 3;
    int columna = indice % 3;
    Vector3 posicion;
    posicion.x = (columna - 1) * SEPARACION_CASILLAS;
    posicion.y = (1 - piso) * SEPARACION_PISOS;
    posicion.z = (fila - 1) * SEPARACION_CASILLAS;
    return posicion;
}

// Mismos colores que el PDF del profe: piso 1 amarillo, 2 verde, 3 azul
Color ColorDelPiso(int piso) {
    if (piso == 0) return Color{ 240, 220, 60, 255 };
    if (piso == 1) return Color{ 120, 200, 110, 255 };
    return Color{ 110, 150, 230, 255 };
}

Color ColorDeFicha(Ficha ficha) {
    if (ficha == FICHA_X) return COLOR_FICHA_X;
    if (ficha == FICHA_O) return COLOR_FICHA_O;
    return GRAY;
}

// =====================================================================
//  Crear y liberar
// =====================================================================
void PrepararLienzo(Vista3D& vista) {
    vista.anchoLienzo = GetScreenWidth();
    vista.altoLienzo  = GetScreenHeight();
    vista.lienzo = LoadRenderTexture(vista.anchoLienzo * ESCALA_LIENZO,
                                     vista.altoLienzo * ESCALA_LIENZO);
    SetTextureFilter(vista.lienzo.texture, TEXTURE_FILTER_BILINEAR);
}

void ColocarCamara(Vista3D& vista) {
    float h = vista.anguloHorizontal * GRADOS_A_RADIANES;
    float v = vista.anguloVertical * GRADOS_A_RADIANES;
    vista.camara.position.x = vista.distancia * cosf(v) * sinf(h);
    vista.camara.position.y = vista.distancia * sinf(v);
    vista.camara.position.z = vista.distancia * cosf(v) * cosf(h);
}

Vista3D CrearVista() {
    Vista3D vista;
    vista.anguloHorizontal = 20.0f;
    vista.anguloVertical   = 28.0f;
    vista.distancia        = 13.5f;

    vista.camara.target     = Vector3{ 0.0f, 0.7f, 0.0f };   // un poco arriba del centro: el cubo baja y deja lugar al texto
    vista.camara.up         = Vector3{ 0.0f, 1.0f, 0.0f };
    vista.camara.fovy       = 45.0f;
    vista.camara.projection = CAMERA_PERSPECTIVE;
    ColocarCamara(vista);

    vista.inicioClic  = Vector2{ 0.0f, 0.0f };
    vista.arrastrando = false;
    vista.clicListo   = false;

    PrepararLienzo(vista);

    // Dona para la ficha O: radio del tubo 0.35 (proporción), 0.62 de ancho
    vista.aro = LoadModelFromMesh(GenMeshTorus(0.35f, 0.62f, 24, 16));
    return vista;
}

void LiberarVista(Vista3D& vista) {
    UnloadModel(vista.aro);
    UnloadRenderTexture(vista.lienzo);
}

// =====================================================================
//  Mouse y teclado
// =====================================================================
float Limitar(float valor, float minimo, float maximo) {
    if (valor < minimo) return minimo;
    if (valor > maximo) return maximo;
    return valor;
}

void ActualizarVista(Vista3D& vista) {
    vista.clicListo = false;
    Vector2 mouse = GetMousePosition();

    // --- Clic izquierdo: ¿es un clic o un arrastre? ---
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        vista.inicioClic  = mouse;
        vista.arrastrando = false;
    }
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        float dx = mouse.x - vista.inicioClic.x;
        float dy = mouse.y - vista.inicioClic.y;
        if (fabsf(dx) + fabsf(dy) > PIXELES_PARA_ARRASTRE) vista.arrastrando = true;
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && !vista.arrastrando) {
        vista.clicListo = true;
    }

    // --- Girar arrastrando (izquierdo ya arrastrando, o derecho) ---
    bool girando = (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && vista.arrastrando) ||
                   IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    if (girando) {
        Vector2 movimiento = GetMouseDelta();
        vista.anguloHorizontal -= movimiento.x * VELOCIDAD_MOUSE;
        vista.anguloVertical   += movimiento.y * VELOCIDAD_MOUSE;
    }

    // --- Flechas del teclado ---
    float paso = VELOCIDAD_TECLADO * GetFrameTime();
    if (IsKeyDown(KEY_LEFT))  vista.anguloHorizontal -= paso;
    if (IsKeyDown(KEY_RIGHT)) vista.anguloHorizontal += paso;
    if (IsKeyDown(KEY_UP))    vista.anguloVertical   += paso;
    if (IsKeyDown(KEY_DOWN))  vista.anguloVertical   -= paso;

    // --- Rueda: acercar / alejar ---
    vista.distancia -= GetMouseWheelMove() * 0.8f;

    vista.anguloVertical = Limitar(vista.anguloVertical, VERTICAL_MINIMO, VERTICAL_MAXIMO);
    vista.distancia      = Limitar(vista.distancia, DISTANCIA_MINIMA, DISTANCIA_MAXIMA);
    ColocarCamara(vista);

    // Si la ventana cambió de tamaño, rehacer el lienzo con el tamaño nuevo
    if (GetScreenWidth() != vista.anchoLienzo || GetScreenHeight() != vista.altoLienzo) {
        if (GetScreenWidth() > 0 && GetScreenHeight() > 0) {
            UnloadRenderTexture(vista.lienzo);
            PrepararLienzo(vista);
        }
    }
}

bool HuboClic(const Vista3D& vista) {
    return vista.clicListo;
}

// =====================================================================
//  ¿Qué casilla está bajo el mouse?
// =====================================================================
// Se lanza un "rayo" desde la cámara, pasando por el mouse, hacia el
// cubo. Cada casilla libre tiene una caja invisible; la casilla cuya
// caja choca primero con el rayo es la que se señala.
int CasillaBajoMouse(const Vista3D& vista, const Tablero& tablero) {
    Ray rayo = GetScreenToWorldRayEx(GetMousePosition(), vista.camara,
                                     GetScreenWidth(), GetScreenHeight());
    int masCercana = -1;
    float distanciaMasCercana = 1e9f;

    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (!EsTiradaValida(tablero, i)) continue;   // ocupada o la 14: se ignora
        Vector3 centro = PosicionCasilla(i);
        float mitad = LADO_CASILLA / 2.0f;
        BoundingBox caja;
        // Caja delgada (la loseta y un poco arriba) para que una casilla
        // de enfrente no "tape" a la de atrás
        caja.min = Vector3{ centro.x - mitad, centro.y - 0.05f, centro.z - mitad };
        caja.max = Vector3{ centro.x + mitad, centro.y + 0.15f, centro.z + mitad };

        RayCollision choque = GetRayCollisionBox(rayo, caja);
        if (choque.hit && choque.distance < distanciaMasCercana) {
            distanciaMasCercana = choque.distance;
            masCercana = i;
        }
    }
    return masCercana;
}

// =====================================================================
//  Dibujo
// =====================================================================

// Ficha X: dos barras cruzadas, acostadas sobre la casilla
void DibujarFichaX(Vector3 centro, Color color) {
    rlPushMatrix();
    rlTranslatef(centro.x, centro.y, centro.z);
    rlRotatef(45.0f, 0.0f, 1.0f, 0.0f);
    DrawCube(Vector3{ 0, 0, 0 }, 0.78f, 0.18f, 0.18f, color);
    DrawCube(Vector3{ 0, 0, 0 }, 0.18f, 0.18f, 0.78f, color);
    rlPopMatrix();
}

// Ficha O: una dona acostada sobre la casilla
void DibujarFichaO(const Vista3D& vista, Vector3 centro, Color color) {
    DrawModelEx(vista.aro, centro, Vector3{ 1.0f, 0.0f, 0.0f }, 90.0f,
                Vector3{ 1.0f, 1.0f, 1.0f }, color);
}

// Punto único para cambiar las fichas por imágenes PNG más adelante
void DibujarFicha(const Vista3D& vista, Ficha ficha, Vector3 centro, Color color) {
    if (ficha == FICHA_X) DibujarFichaX(centro, color);
    if (ficha == FICHA_O) DibujarFichaO(vista, centro, color);
}

Color Transparentar(Color color, unsigned char opacidad) {
    color.a = opacidad;
    return color;
}

// Una loseta (casilla) con su borde
void DibujarLoseta(int indice, Color color) {
    Vector3 centro = PosicionCasilla(indice);
    Vector3 tamanio = { LADO_CASILLA, GROSOR_CASILLA, LADO_CASILLA };
    DrawCubeV(centro, tamanio, color);
    DrawCubeWiresV(centro, tamanio, Transparentar(BLACK, 120));
}

// La casilla 14: loseta oscura con una cruz roja
void DibujarCasillaBloqueada() {
    Vector3 centro = PosicionCasilla(CASILLA_BLOQUEADA);
    DibujarLoseta(CASILLA_BLOQUEADA, COLOR_BLOQUEADA);
    float m = LADO_CASILLA * 0.35f;
    float y = centro.y + GROSOR_CASILLA;
    DrawLine3D(Vector3{ centro.x - m, y, centro.z - m }, Vector3{ centro.x + m, y, centro.z + m }, RED);
    DrawLine3D(Vector3{ centro.x - m, y, centro.z + m }, Vector3{ centro.x + m, y, centro.z - m }, RED);
}

// ¿La casilla forma parte de la línea ganadora?
bool EstaEnLinea(int indice, int linea) {
    if (linea < 0) return false;
    for (int k = 0; k < 3; k++) {
        if (IndiceDeCasilla(LINEAS[linea][k]) == indice) return true;
    }
    return false;
}

// Barra dorada que atraviesa las 3 casillas de la línea ganadora
void DibujarLineaGanadora(int linea) {
    Vector3 inicio = PosicionCasilla(IndiceDeCasilla(LINEAS[linea][0]));
    Vector3 fin    = PosicionCasilla(IndiceDeCasilla(LINEAS[linea][2]));
    inicio.y += ALTO_FICHA;
    fin.y    += ALTO_FICHA;
    float pulso = 0.07f + 0.03f * sinf((float)GetTime() * 6.0f);   // late suavemente
    DrawCylinderEx(inicio, fin, pulso, pulso, 12, COLOR_GANADORA);
}

// Las placas transparentes de cada piso (se dibujan al final)
void DibujarPlacasDePisos() {
    for (int piso = 0; piso < 3; piso++) {
        Vector3 centro = PosicionCasilla(piso * 9 + 4);   // centro del piso
        centro.y -= 0.12f;
        float lado = SEPARACION_CASILLAS * 3.0f;
        DrawCubeV(centro, Vector3{ lado, 0.04f, lado }, Transparentar(ColorDelPiso(piso), 60));
        DrawCubeWiresV(centro, Vector3{ lado, 0.04f, lado }, Transparentar(ColorDelPiso(piso), 160));
    }
}

void DibujarCubo(const Vista3D& vista, const Tablero& tablero, int casillaResaltada,
                 Ficha fichaVistaPrevia, int lineaGanadora) {
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (i == CASILLA_BLOQUEADA) {
            DibujarCasillaBloqueada();
            continue;
        }
        Color colorLoseta = ColorDelPiso(i / 9);
        if (EstaEnLinea(i, lineaGanadora)) colorLoseta = COLOR_GANADORA;
        if (i == casillaResaltada)         colorLoseta = COLOR_RESALTADO;
        DibujarLoseta(i, colorLoseta);

        Vector3 posicionFicha = PosicionCasilla(i);
        posicionFicha.y += ALTO_FICHA;
        Ficha ficha = tablero.casillas[i];
        if (ficha != VACIA) {
            DibujarFicha(vista, ficha, posicionFicha, ColorDeFicha(ficha));
        } else if (i == casillaResaltada && fichaVistaPrevia != VACIA) {
            // Vista previa "fantasma" de dónde caería la ficha
            DibujarFicha(vista, fichaVistaPrevia, posicionFicha,
                         Transparentar(ColorDeFicha(fichaVistaPrevia), 110));
        }
    }
    if (lineaGanadora >= 0) DibujarLineaGanadora(lineaGanadora);
    DibujarPlacasDePisos();
}

void DibujarEscena3D(Vista3D& vista, const Tablero& tablero, int casillaResaltada,
                     Ficha fichaVistaPrevia, int lineaGanadora) {
    // 1. Dibujar el cubo en el lienzo
    BeginTextureMode(vista.lienzo);
    ClearBackground(COLOR_FONDO);
    BeginMode3D(vista.camara);
    DibujarCubo(vista, tablero, casillaResaltada, fichaVistaPrevia, lineaGanadora);
    EndMode3D();
    EndTextureMode();

    // 2. Pasar el lienzo a la ventana. (En OpenGL las texturas quedan de
    //    cabeza, por eso el alto del recorte va negativo.)
    Rectangle origen  = { 0.0f, 0.0f, (float)vista.lienzo.texture.width,
                          -(float)vista.lienzo.texture.height };
    Rectangle destino = { 0.0f, 0.0f, (float)GetScreenWidth(), (float)GetScreenHeight() };
    ClearBackground(COLOR_FONDO);
    // Se pega "tal cual" (sin volver a mezclar transparencias); si no,
    // lo semitransparente se vería más oscuro.
    rlSetBlendFactors(RL_ONE, RL_ZERO, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
    DrawTexturePro(vista.lienzo.texture, origen, destino, Vector2{ 0, 0 }, 0.0f, WHITE);
    EndBlendMode();
}

void DibujarNumerosCasillas(const Vista3D& vista) {
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        Vector3 punto = PosicionCasilla(i);
        punto.y += 0.45f;
        Vector2 enPantalla = GetWorldToScreenEx(punto, vista.camara,
                                                GetScreenWidth(), GetScreenHeight());
        std::string texto = std::to_string(i + 1);
        int ancho = MeasureText(texto.c_str(), 20);
        int x = (int)enPantalla.x - ancho / 2;
        int y = (int)enPantalla.y - 10;
        DrawRectangle(x - 4, y - 2, ancho + 8, 24, Transparentar(BLACK, 150));
        DrawText(texto.c_str(), x, y, 20, (i == CASILLA_BLOQUEADA) ? RED : WHITE);
    }
}
