// =====================================================================
//  Gato 3D - DIBUJO 3D (dibujo3d.cpp)
//
//  El tablero se ve como un cubo de Rubik: 26 cubitos sólidos con
//  "calcomanías" del color de su piso. La pieza del centro, que en un
//  cubo de Rubik no se ve, es justo la casilla 14 (cancelada).
//  Cuando alguien tira, su cubito se cambia por la ficha en 3D:
//    X = dos barras cruzadas (roja)      O = una dona (azul)
//  Las fichas giran para mirar siempre hacia la cámara, así se leen
//  desde cualquier lado.
// =====================================================================
#include "dibujo3d.h"
#include "rlgl.h"     // rlPushMatrix / rlRotatef, modo de mezcla y profundidad
#include <cmath>      // sinf, cosf, fabsf, sqrtf
#include <string>

// ---------------------------------------------------------------------
// Medidas (en "metros" del mundo 3D)
// ---------------------------------------------------------------------
const float SEPARACION        = 1.12f;  // de centro a centro de cubitos vecinos
const float LADO_CUBITO       = 1.0f;   // el hueco entre cubitos es 0.12
const float LADO_CALCOMANIA   = 0.80f;  // cuadrito de color en cada cara
const float GROSOR_CALCOMANIA = 0.03f;

// Cámara
const float GRADOS_A_RADIANES  = 3.14159265f / 180.0f;
const float VELOCIDAD_MOUSE    = 0.35f;   // grados por pixel arrastrado
const float VELOCIDAD_TECLADO  = 90.0f;   // grados por segundo con las flechas
const float VERTICAL_MINIMO    = -75.0f;  // negativo = ver el cubo desde abajo
const float VERTICAL_MAXIMO    = 80.0f;
const float DISTANCIA_MINIMA   = 6.0f;
const float DISTANCIA_MAXIMA   = 18.0f;
const float PIXELES_PARA_ARRASTRE = 6.0f; // si el mouse se mueve más, ya no es clic

// El lienzo se dibuja al doble de tamaño y luego se reduce: así los
// bordes se ven suaves (técnica llamada "supermuestreo").
const int ESCALA_LIENZO = 2;

// Colores. Las capas van en tonos suaves y las fichas en colores
// fuertes que no se parecen a ninguna capa, para que siempre resalten.
const Color COLOR_FONDO     = { 18, 28, 54, 255 };     // azul marino
const Color COLOR_PLASTICO  = { 28, 28, 34, 255 };     // cuerpo negro de cada cubito
const Color COLOR_FICHA_X   = { 235, 45, 55, 255 };    // rojo
const Color COLOR_FICHA_O   = { 30, 120, 255, 255 };   // azul
const Color COLOR_GANADORA  = { 255, 210, 0, 255 };    // dorado

// ---------------------------------------------------------------------
// Iluminación: un "shader" es un programita que corre en la tarjeta de
// video y decide el color de cada punto. Este hace luz difusa: las caras
// que miran hacia la luz (arriba) se ven claras y las demás más oscuras.
// Sin esto todo se vería plano, de un solo tono.
// ---------------------------------------------------------------------
const char* SHADER_VERTICES =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec3 vertexNormal;\n"
    "uniform mat4 mvp;\n"
    "uniform mat4 matNormal;\n"
    "out vec3 normal;\n"
    "void main() {\n"
    "    normal = normalize(vec3(matNormal * vec4(vertexNormal, 0.0)));\n"
    "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

const char* SHADER_COLOR =
    "#version 330\n"
    "in vec3 normal;\n"
    "uniform vec4 colDiffuse;\n"
    "out vec4 finalColor;\n"
    "void main() {\n"
    "    vec3 luz = normalize(vec3(0.35, 1.0, 0.55));\n"
    "    float difusa = max(dot(normalize(normal), luz), 0.0);\n"
    "    float brillo = 0.42 + 0.58 * difusa;\n"
    "    finalColor = vec4(colDiffuse.rgb * brillo, colDiffuse.a);\n"
    "}\n";

// =====================================================================
//  Posiciones y colores
// =====================================================================
// Índice 0-26  ->  piso = índice / 9, fila = (índice % 9) / 3, columna = índice % 3
// El piso 1 (casillas 1-9) es la capa de arriba, como en el dibujo del profe.
Vector3 PosicionCasilla(int indice) {
    int piso    = indice / 9;
    int fila    = (indice % 9) / 3;
    int columna = indice % 3;
    Vector3 posicion;
    posicion.x = (columna - 1) * SEPARACION;
    posicion.y = (1 - piso) * SEPARACION;
    posicion.z = (fila - 1) * SEPARACION;
    return posicion;
}

// Color de las calcomanías de cada capa: amarillo, verde y lila
Color ColorDelPiso(int piso) {
    if (piso == 0) return Color{ 240, 215, 110, 255 };
    if (piso == 1) return Color{ 135, 205, 145, 255 };
    return Color{ 185, 160, 230, 255 };
}

Color ColorDeFicha(Ficha ficha) {
    if (ficha == FICHA_X) return COLOR_FICHA_X;
    if (ficha == FICHA_O) return COLOR_FICHA_O;
    return GRAY;
}

// Mezcla dos colores: cantidad 0 = solo a, 1 = solo b
Color MezclarColores(Color a, Color b, float cantidad) {
    Color c;
    c.r = (unsigned char)(a.r + (b.r - a.r) * cantidad);
    c.g = (unsigned char)(a.g + (b.g - a.g) * cantidad);
    c.b = (unsigned char)(a.b + (b.b - a.b) * cantidad);
    c.a = 255;
    return c;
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
    vista.camara.position.x = vista.camara.target.x + vista.distancia * cosf(v) * sinf(h);
    vista.camara.position.y = vista.camara.target.y + vista.distancia * sinf(v);
    vista.camara.position.z = vista.camara.target.z + vista.distancia * cosf(v) * cosf(h);
}

Vista3D CrearVista() {
    Vista3D vista;
    vista.anguloHorizontal = 30.0f;
    vista.anguloVertical   = 25.0f;
    vista.distancia        = 9.0f;

    vista.camara.target     = Vector3{ 0.0f, 0.35f, 0.0f };  // un poco arriba: el cubo baja y deja lugar al texto
    vista.camara.up         = Vector3{ 0.0f, 1.0f, 0.0f };
    vista.camara.fovy       = 45.0f;
    vista.camara.projection = CAMERA_PERSPECTIVE;
    ColocarCamara(vista);

    vista.inicioClic  = Vector2{ 0.0f, 0.0f };
    vista.arrastrando = false;
    vista.clicListo   = false;

    PrepararLienzo(vista);

    // Figuras 3D: un cubo de 1x1x1 (se estira para cubitos, calcomanías
    // y barras de la X) y una dona para la O. Las dos usan la iluminación.
    vista.iluminacion = LoadShaderFromMemory(SHADER_VERTICES, SHADER_COLOR);
    vista.cubo = LoadModelFromMesh(GenMeshCube(1.0f, 1.0f, 1.0f));
    vista.aro  = LoadModelFromMesh(GenMeshTorus(0.42f, 0.78f, 32, 20));
    vista.cubo.materials[0].shader = vista.iluminacion;
    vista.aro.materials[0].shader  = vista.iluminacion;
    return vista;
}

void LiberarVista(Vista3D& vista) {
    // Los dos modelos comparten el shader: se les regresa el shader normal
    // de raylib para que no lo liberen dos veces, y se libera una sola vez.
    Shader porDefecto = { rlGetShaderIdDefault(), rlGetShaderLocsDefault() };
    vista.cubo.materials[0].shader = porDefecto;
    vista.aro.materials[0].shader  = porDefecto;
    UnloadModel(vista.cubo);
    UnloadModel(vista.aro);
    UnloadShader(vista.iluminacion);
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
// Caja invisible del tamaño del cubito
BoundingBox CajaDeCasilla(int indice) {
    Vector3 centro = PosicionCasilla(indice);
    float mitad = LADO_CUBITO / 2.0f;
    BoundingBox caja;
    caja.min = Vector3{ centro.x - mitad, centro.y - mitad, centro.z - mitad };
    caja.max = Vector3{ centro.x + mitad, centro.y + mitad, centro.z + mitad };
    return caja;
}

// Primer cubito (libre u ocupado) que toca un rayo, o -1.
// La 14 no cuenta: está escondida en el centro.
int PrimerCubitoQueToca(Ray rayo) {
    int masCercano = -1;
    float distanciaMasCercana = 1e9f;
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (i == CASILLA_BLOQUEADA) continue;
        RayCollision choque = GetRayCollisionBox(rayo, CajaDeCasilla(i));
        if (choque.hit && choque.distance < distanciaMasCercana) {
            distanciaMasCercana = choque.distance;
            masCercano = i;
        }
    }
    return masCercano;
}

// Se lanza un "rayo" desde la cámara, pasando por el mouse, hacia el
// cubo. El primer cubito que toca es el señalado. Si ya tiene ficha,
// no se puede tirar ahí (las fichas tapan lo que está detrás, igual
// que en un cubo de verdad).
int CasillaBajoMouse(const Vista3D& vista, const Tablero& tablero) {
    Ray rayo = GetScreenToWorldRayEx(GetMousePosition(), vista.camara,
                                     GetScreenWidth(), GetScreenHeight());
    int casilla = PrimerCubitoQueToca(rayo);
    if (casilla == -1 || !EsTiradaValida(tablero, casilla)) return -1;
    return casilla;
}

// =====================================================================
//  Dibujo de las piezas
// =====================================================================

// Dibuja el modelo de cubo estirado a 'tamanio' y centrado en 'centro'
void DibujarCaja(const Vista3D& vista, Vector3 centro, Vector3 tamanio, Color color) {
    DrawModelEx(vista.cubo, centro, Vector3{ 0.0f, 1.0f, 0.0f }, 0.0f, tamanio, color);
}

// Un cubito vacío: cuerpo negro con una calcomanía de color en cada cara
void DibujarCubito(const Vista3D& vista, int indice, Color colorCalcomania) {
    Vector3 c = PosicionCasilla(indice);
    float lado = LADO_CUBITO * 0.98f;
    DibujarCaja(vista, c, Vector3{ lado, lado, lado }, COLOR_PLASTICO);

    float afuera = LADO_CUBITO / 2.0f;                 // distancia del centro a cada cara
    float l = LADO_CALCOMANIA;
    float g = GROSOR_CALCOMANIA;
    DibujarCaja(vista, Vector3{ c.x, c.y + afuera, c.z }, Vector3{ l, g, l }, colorCalcomania);  // arriba
    DibujarCaja(vista, Vector3{ c.x, c.y - afuera, c.z }, Vector3{ l, g, l }, colorCalcomania);  // abajo
    DibujarCaja(vista, Vector3{ c.x + afuera, c.y, c.z }, Vector3{ g, l, l }, colorCalcomania);  // derecha
    DibujarCaja(vista, Vector3{ c.x - afuera, c.y, c.z }, Vector3{ g, l, l }, colorCalcomania);  // izquierda
    DibujarCaja(vista, Vector3{ c.x, c.y, c.z + afuera }, Vector3{ l, l, g }, colorCalcomania);  // frente
    DibujarCaja(vista, Vector3{ c.x, c.y, c.z - afuera }, Vector3{ l, l, g }, colorCalcomania);  // atrás
}

// Ficha X: dos barras gruesas cruzadas, giradas hacia la cámara
void DibujarFichaX(const Vista3D& vista, Vector3 centro, Color color) {
    rlPushMatrix();
    rlTranslatef(centro.x, centro.y, centro.z);
    rlRotatef(vista.anguloHorizontal, 0.0f, 1.0f, 0.0f);   // mirar hacia la cámara
    rlRotatef(45.0f, 0.0f, 0.0f, 1.0f);
    DibujarCaja(vista, Vector3{ 0, 0, 0 }, Vector3{ 0.95f, 0.24f, 0.24f }, color);
    rlRotatef(90.0f, 0.0f, 0.0f, 1.0f);
    DibujarCaja(vista, Vector3{ 0, 0, 0 }, Vector3{ 0.95f, 0.24f, 0.24f }, color);
    rlPopMatrix();
}

// Ficha O: una dona parada, girada hacia la cámara
void DibujarFichaO(const Vista3D& vista, Vector3 centro, Color color) {
    rlPushMatrix();
    rlTranslatef(centro.x, centro.y, centro.z);
    rlRotatef(vista.anguloHorizontal, 0.0f, 1.0f, 0.0f);   // mirar hacia la cámara
    DrawModel(vista.aro, Vector3{ 0, 0, 0 }, 1.0f, color);
    rlPopMatrix();
}

// Punto único para cambiar las fichas por otras figuras más adelante
void DibujarFicha(const Vista3D& vista, Ficha ficha, Vector3 centro, Color color) {
    if (ficha == FICHA_X) DibujarFichaX(vista, centro, color);
    if (ficha == FICHA_O) DibujarFichaO(vista, centro, color);
}

// ¿La casilla forma parte de la línea ganadora?
bool EstaEnLinea(int indice, int linea) {
    if (linea < 0) return false;
    for (int k = 0; k < 3; k++) {
        if (IndiceDeCasilla(LINEAS[linea][k]) == indice) return true;
    }
    return false;
}

// Barra dorada que atraviesa las 3 casillas de la línea ganadora.
// Se dibuja "encima de todo" (sin profundidad) para que se vea aunque
// pase por dentro del cubo.
void DibujarLineaGanadora(int linea) {
    Vector3 inicio = PosicionCasilla(IndiceDeCasilla(LINEAS[linea][0]));
    Vector3 fin    = PosicionCasilla(IndiceDeCasilla(LINEAS[linea][2]));
    float grosor = 0.07f + 0.02f * sinf((float)GetTime() * 6.0f);   // late suavemente
    rlDrawRenderBatchActive();
    rlDisableDepthTest();
    DrawCylinderEx(inicio, fin, grosor, grosor, 12, Color{ 255, 210, 0, 200 });
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
}

void DibujarCubo(const Vista3D& vista, const Tablero& tablero, int casillaResaltada,
                 Ficha fichaVistaPrevia, int lineaGanadora) {
    float pulso = 0.5f + 0.5f * sinf((float)GetTime() * 5.0f);   // 0..1, para que "lata"

    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (i == CASILLA_BLOQUEADA) continue;   // el centro escondido: la 14 no existe

        Ficha ficha = tablero.casillas[i];
        if (ficha != VACIA) {
            Color color = ColorDeFicha(ficha);
            if (EstaEnLinea(i, lineaGanadora)) color = MezclarColores(color, COLOR_GANADORA, pulso);
            DibujarFicha(vista, ficha, PosicionCasilla(i), color);
            continue;
        }

        Color calcomania = ColorDelPiso(i / 9);
        if (i == casillaResaltada && fichaVistaPrevia != VACIA) {
            // El cubito bajo el mouse se pinta del color de quien va a tirar
            calcomania = MezclarColores(WHITE, ColorDeFicha(fichaVistaPrevia), 0.55f + 0.25f * pulso);
        }
        DibujarCubito(vista, i, calcomania);
    }
    if (lineaGanadora >= 0) DibujarLineaGanadora(lineaGanadora);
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
    // Se pega "tal cual" (sin volver a mezclar transparencias)
    rlSetBlendFactors(RL_ONE, RL_ZERO, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
    DrawTexturePro(vista.lienzo.texture, origen, destino, Vector2{ 0, 0 }, 0.0f, WHITE);
    EndBlendMode();
}

// ¿Se alcanza a ver este punto de la casilla desde la cámara? Se lanza
// un rayo de la cámara al punto: el primer cubito que toca debe ser ella.
bool PuntoVisible(const Vista3D& vista, Vector3 punto, int indice) {
    Vector3 direccion = { punto.x - vista.camara.position.x,
                          punto.y - vista.camara.position.y,
                          punto.z - vista.camara.position.z };
    float largo = sqrtf(direccion.x * direccion.x + direccion.y * direccion.y +
                        direccion.z * direccion.z);
    Ray rayo;
    rayo.position  = vista.camara.position;
    rayo.direction = Vector3{ direccion.x / largo, direccion.y / largo, direccion.z / largo };
    return PrimerCubitoQueToca(rayo) == indice;
}

// Escribe el número (1-27) de cada casilla en la cara que mejor se ve.
// Las casillas totalmente tapadas no se rotulan.
void DibujarNumerosCasillas(const Vista3D& vista) {
    const Vector3 CARAS[6] = { { 0, 1, 0 }, { 0, -1, 0 }, { 1, 0, 0 },
                               { -1, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (i == CASILLA_BLOQUEADA) continue;
        Vector3 centro = PosicionCasilla(i);

        // Buscar la cara visible que mira más de frente a la cámara
        bool hayCara = false;
        float mejorFrente = 0.0f;
        Vector3 mejorPunto = centro;
        for (int c = 0; c < 6; c++) {
            Vector3 punto = { centro.x + CARAS[c].x * 0.45f,
                              centro.y + CARAS[c].y * 0.45f,
                              centro.z + CARAS[c].z * 0.45f };
            Vector3 haciaCamara = { vista.camara.position.x - punto.x,
                                    vista.camara.position.y - punto.y,
                                    vista.camara.position.z - punto.z };
            float frente = CARAS[c].x * haciaCamara.x + CARAS[c].y * haciaCamara.y +
                           CARAS[c].z * haciaCamara.z;
            if (frente <= mejorFrente) continue;              // la cara no mira a la cámara
            if (!PuntoVisible(vista, punto, i)) continue;     // otra pieza la tapa
            hayCara = true;
            mejorFrente = frente;
            mejorPunto = punto;
        }
        if (!hayCara) continue;

        Vector2 enPantalla = GetWorldToScreenEx(mejorPunto, vista.camara,
                                                GetScreenWidth(), GetScreenHeight());
        std::string texto = std::to_string(i + 1);
        int ancho = MeasureText(texto.c_str(), 20);
        int x = (int)enPantalla.x - ancho / 2;
        int y = (int)enPantalla.y - 10;
        DrawRectangle(x - 4, y - 2, ancho + 8, 24, Color{ 0, 0, 0, 170 });
        DrawText(texto.c_str(), x, y, 20, WHITE);
    }
}
