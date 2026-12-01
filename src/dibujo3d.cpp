// =====================================================================
//  Gato 3D - DIBUJO 3D (dibujo3d.cpp)
//
//  Tres tableros de madera parados, en escalera:
//    piso 1 arriba a la izquierda, piso 2 en medio, piso 3 abajo a la
//    derecha (cada uno un escalón más abajo y un poco más adelante).
//  Cada tablero es un gato normal de 3x3 visto de frente: la fila de
//  arriba es 1-2-3 (o 10-11-12, o 19-20-21), igual que en el PDF.
//  Fichas en 3D: X = dos barras redondeadas negras, O = canica blanca.
// =====================================================================
#include "dibujo3d.h"
#include "decoracion.h"
#include "rlgl.h"     // rlPushMatrix / rlTranslatef / rlScalef, mezcla y profundidad
#include <cmath>      // sinf, cosf, fabsf, floorf
#include <string>

// ---------------------------------------------------------------------
// Medidas (en "metros" del mundo 3D). Cada casilla mide 1 x 1.
// ---------------------------------------------------------------------
const float LADO_MARCO     = 3.3f;    // marco oscuro del tablero
const float LADO_TABLA     = 3.05f;   // tabla clara de adentro
const float GROSOR_TABLA   = 0.16f;
const float FRENTE_TABLA   = 0.10f;   // dónde está la cara de enfrente (z local)

// Escalera: cuánto se recorre cada piso respecto al anterior
const float ESCALON_X = 3.75f;        // a la derecha
const float ESCALON_Y = 1.35f;        // hacia abajo
const float ESCALON_Z = 0.6f;         // hacia enfrente

// Tablero activo (al que apunta el mouse)
const float ADELANTO_MAXIMO = 2.2f;   // cuánto se acerca hacia el jugador
const float AGRANDADO       = 0.25f;  // cuánto crece (25 % más grande)
const float VELOCIDAD_ANIMACION = 8.0f;

// Cámara (se puede girar un poco, pero no dar la vuelta completa)
const float GRADOS_A_RADIANES  = 3.14159265f / 180.0f;
const float VELOCIDAD_MOUSE    = 0.25f;   // grados por pixel arrastrado
const float VELOCIDAD_TECLADO  = 60.0f;   // grados por segundo con las flechas
const float HORIZONTAL_LIMITE  = 40.0f;
const float VERTICAL_MINIMO    = -8.0f;
const float VERTICAL_MAXIMO    = 35.0f;
const float DISTANCIA_MINIMA   = 9.0f;
const float DISTANCIA_MAXIMA   = 18.0f;
const float PIXELES_PARA_ARRASTRE = 6.0f; // si el mouse se mueve más, ya no es clic

// El lienzo se dibuja al doble de tamaño y luego se reduce: así los
// bordes se ven suaves (técnica llamada "supermuestreo").
const int ESCALA_LIENZO = 2;

// Colores
const Color COLOR_FONDO   = { 245, 235, 215, 255 };   // crema
const Color COLOR_MARCO   = { 110, 68, 36, 255 };     // madera oscura
const Color COLOR_LINEA   = { 70, 40, 20, 255 };      // líneas del "#"
const Color COLOR_TEXTO   = { 70, 40, 20, 255 };
const Color COLOR_FICHA_X = { 30, 30, 32, 255 };      // negra
const Color COLOR_FICHA_O = { 250, 250, 245, 255 };   // blanca
const Color COLOR_BRILLO  = { 255, 215, 80, 255 };    // amarillo: casilla bajo el mouse
const Color COLOR_GANADORA = { 255, 190, 0, 255 };    // dorado

// Cada piso con un tono de madera un poco distinto
Color ColorMadera(int piso) {
    if (piso == 0) return Color{ 200, 150, 96, 255 };
    if (piso == 1) return Color{ 182, 130, 78, 255 };
    return Color{ 164, 112, 62, 255 };
}

Color ColorDeFondo() {
    return COLOR_FONDO;
}

Color ColorDeFicha(Ficha ficha) {
    if (ficha == FICHA_X) return COLOR_FICHA_X;
    return COLOR_FICHA_O;
}

Color Transparentar(Color color, unsigned char opacidad) {
    color.a = opacidad;
    return color;
}

Color MezclarColores(Color a, Color b, float cantidad) {
    Color c;
    c.r = (unsigned char)(a.r + (b.r - a.r) * cantidad);
    c.g = (unsigned char)(a.g + (b.g - a.g) * cantidad);
    c.b = (unsigned char)(a.b + (b.b - a.b) * cantidad);
    c.a = a.a;
    return c;
}

// ---------------------------------------------------------------------
// Iluminación: un "shader" es un programita que corre en la tarjeta de
// video y decide el color de cada punto. Este hace luz difusa: lo que
// mira hacia la luz se ve claro y lo demás más oscuro. Sin esto todo
// se vería plano, de un solo tono.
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
    "    vec3 luz = normalize(vec3(0.35, 0.8, 0.9));\n"
    "    float difusa = max(dot(normalize(normal), luz), 0.0);\n"
    "    float brillo = 0.5 + 0.5 * difusa;\n"
    "    finalColor = vec4(colDiffuse.rgb * brillo, colDiffuse.a);\n"
    "}\n";

// =====================================================================
//  Posiciones
// =====================================================================
// Centro de cada tablero en su lugar normal de la escalera
Vector3 CentroBase(int piso) {
    return Vector3{ (piso - 1) * ESCALON_X, (1 - piso) * ESCALON_Y, (piso - 1) * ESCALON_Z };
}

// Centro real, contando cuánto se ha adelantado el tablero
Vector3 CentroTablero(const Vista3D& vista, int piso) {
    Vector3 centro = CentroBase(piso);
    centro.z += ADELANTO_MAXIMO * vista.adelanto[piso];
    return centro;
}

float EscalaTablero(const Vista3D& vista, int piso) {
    return 1.0f + AGRANDADO * vista.adelanto[piso];
}

// Posición de una casilla DENTRO de su tablero (antes de mover y escalar):
// columna 0-2 de izquierda a derecha, fila 0-2 de arriba a abajo.
Vector3 PosicionLocal(int indice) {
    int fila    = (indice % 9) / 3;
    int columna = indice % 3;
    return Vector3{ (float)(columna - 1), (float)(1 - fila), FRENTE_TABLA };
}

// Posición de una casilla en el mundo (contando adelanto y escala)
Vector3 PosicionCasilla(const Vista3D& vista, int indice) {
    int piso = indice / 9;
    Vector3 centro = CentroTablero(vista, piso);
    float escala = EscalaTablero(vista, piso);
    Vector3 local = PosicionLocal(indice);
    return Vector3{ centro.x + local.x * escala, centro.y + local.y * escala,
                    centro.z + local.z * escala };
}

// Caja invisible que ocupa el tablero completo (para saber si el mouse
// está encima)
BoundingBox CajaDelTablero(const Vista3D& vista, int piso) {
    Vector3 c = CentroTablero(vista, piso);
    float mitad = LADO_MARCO / 2.0f * EscalaTablero(vista, piso);
    float grosor = GROSOR_TABLA * EscalaTablero(vista, piso);
    BoundingBox caja;
    caja.min = Vector3{ c.x - mitad, c.y - mitad, c.z - grosor };
    caja.max = Vector3{ c.x + mitad, c.y + mitad, c.z + grosor };
    return caja;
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
    vista.anguloHorizontal = 4.0f;
    vista.anguloVertical   = 10.0f;
    vista.distancia        = 14.5f;

    vista.camara.target     = Vector3{ 0.3f, 0.1f, 0.6f };
    vista.camara.up         = Vector3{ 0.0f, 1.0f, 0.0f };
    vista.camara.fovy       = 45.0f;
    vista.camara.projection = CAMERA_PERSPECTIVE;
    ColocarCamara(vista);

    vista.inicioClic  = Vector2{ 0.0f, 0.0f };
    vista.arrastrando = false;
    vista.clicListo   = false;

    vista.decoracion = 0;
    vista.mostrarEtiquetas = true;

    vista.tableroActivo = -1;
    for (int piso = 0; piso < TOTAL_PISOS; piso++) vista.adelanto[piso] = 0.0f;

    PrepararLienzo(vista);

    // Figuras 3D de tamaño 1 que luego se estiran al tamaño necesario.
    // Todas usan la iluminación.
    vista.iluminacion = LoadShaderFromMemory(SHADER_VERTICES, SHADER_COLOR);
    vista.cubo     = LoadModelFromMesh(GenMeshCube(1.0f, 1.0f, 1.0f));
    vista.esfera   = LoadModelFromMesh(GenMeshSphere(1.0f, 32, 32));
    vista.cilindro = LoadModelFromMesh(GenMeshCylinder(1.0f, 1.0f, 24));
    vista.cubo.materials[0].shader     = vista.iluminacion;
    vista.esfera.materials[0].shader   = vista.iluminacion;
    vista.cilindro.materials[0].shader = vista.iluminacion;
    return vista;
}

void LiberarVista(Vista3D& vista) {
    // Los modelos comparten el shader: se les regresa el shader normal de
    // raylib para que no lo liberen varias veces, y se libera una sola vez.
    Shader porDefecto = { rlGetShaderIdDefault(), rlGetShaderLocsDefault() };
    vista.cubo.materials[0].shader     = porDefecto;
    vista.esfera.materials[0].shader   = porDefecto;
    vista.cilindro.materials[0].shader = porDefecto;
    UnloadModel(vista.cubo);
    UnloadModel(vista.esfera);
    UnloadModel(vista.cilindro);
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

Ray RayoDelMouse(const Vista3D& vista) {
    return GetScreenToWorldRayEx(GetMousePosition(), vista.camara,
                                 GetScreenWidth(), GetScreenHeight());
}

// El tablero que el rayo del mouse toca primero (-1 = ninguno)
int TableroBajoMouse(const Vista3D& vista) {
    Ray rayo = RayoDelMouse(vista);
    int masCercano = -1;
    float distanciaMasCercana = 1e9f;
    for (int piso = 0; piso < TOTAL_PISOS; piso++) {
        RayCollision choque = GetRayCollisionBox(rayo, CajaDelTablero(vista, piso));
        if (choque.hit && choque.distance < distanciaMasCercana) {
            distanciaMasCercana = choque.distance;
            masCercano = piso;
        }
    }
    return masCercano;
}

void LeerClic(Vista3D& vista) {
    vista.clicListo = false;
    Vector2 mouse = GetMousePosition();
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
}

void MoverCamara(Vista3D& vista) {
    bool girando = (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && vista.arrastrando) ||
                   IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    if (girando) {
        Vector2 movimiento = GetMouseDelta();
        vista.anguloHorizontal -= movimiento.x * VELOCIDAD_MOUSE;
        vista.anguloVertical   += movimiento.y * VELOCIDAD_MOUSE;
    }
    float paso = VELOCIDAD_TECLADO * GetFrameTime();
    if (IsKeyDown(KEY_LEFT))  vista.anguloHorizontal -= paso;
    if (IsKeyDown(KEY_RIGHT)) vista.anguloHorizontal += paso;
    if (IsKeyDown(KEY_UP))    vista.anguloVertical   += paso;
    if (IsKeyDown(KEY_DOWN))  vista.anguloVertical   -= paso;
    vista.distancia -= GetMouseWheelMove() * 0.8f;

    vista.anguloHorizontal = Limitar(vista.anguloHorizontal, -HORIZONTAL_LIMITE, HORIZONTAL_LIMITE);
    vista.anguloVertical   = Limitar(vista.anguloVertical, VERTICAL_MINIMO, VERTICAL_MAXIMO);
    vista.distancia        = Limitar(vista.distancia, DISTANCIA_MINIMA, DISTANCIA_MAXIMA);
    ColocarCamara(vista);
}

// Cada tablero se acerca poco a poco a su meta: 1 si es el activo, 0 si no
void AnimarTableros(Vista3D& vista) {
    if (!vista.arrastrando) vista.tableroActivo = TableroBajoMouse(vista);
    float paso = VELOCIDAD_ANIMACION * GetFrameTime();
    for (int piso = 0; piso < TOTAL_PISOS; piso++) {
        float meta = (piso == vista.tableroActivo) ? 1.0f : 0.0f;
        if (vista.adelanto[piso] < meta) vista.adelanto[piso] = Limitar(vista.adelanto[piso] + paso, 0.0f, meta);
        if (vista.adelanto[piso] > meta) vista.adelanto[piso] = Limitar(vista.adelanto[piso] - paso, meta, 1.0f);
    }
}

void ActualizarVista(Vista3D& vista) {
    LeerClic(vista);
    MoverCamara(vista);
    AnimarTableros(vista);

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
// 1. Se lanza un "rayo" desde la cámara, pasando por el mouse.
// 2. Se ve en qué punto choca con el tablero activo.
// 3. Ese punto se pasa a coordenadas del tablero (quitando el
//    adelanto y la escala) y de ahí sale la fila y la columna.
int CasillaBajoMouse(const Vista3D& vista, const Tablero& tablero) {
    int piso = vista.tableroActivo;
    if (piso < 0) return -1;

    RayCollision choque = GetRayCollisionBox(RayoDelMouse(vista), CajaDelTablero(vista, piso));
    if (!choque.hit) return -1;

    Vector3 centro = CentroTablero(vista, piso);
    float escala = EscalaTablero(vista, piso);
    float x = (choque.point.x - centro.x) / escala;   // -1.5 a 1.5 dentro del "#"
    float y = (choque.point.y - centro.y) / escala;
    int columna = (int)floorf(x + 1.5f);
    int fila    = (int)floorf(1.5f - y);
    if (columna < 0 || columna > 2 || fila < 0 || fila > 2) return -1;   // en el marco

    int indice = piso * 9 + fila * 3 + columna;
    if (!EsTiradaValida(tablero, indice)) return -1;
    return indice;
}

// =====================================================================
//  Dibujo
// =====================================================================
// Todo lo que sigue se dibuja en coordenadas "locales" del tablero:
// el centro del tablero es (0, 0, 0), la cara de enfrente mira a +z.
// La función DibujarUnTablero mueve y escala cada tablero antes.

void DibujarCaja(const Vista3D& vista, Vector3 centro, Vector3 tamanio, Color color) {
    DrawModelEx(vista.cubo, centro, Vector3{ 0.0f, 1.0f, 0.0f }, 0.0f, tamanio, color);
}

// Barra redondeada (como una cápsula) en el eje Y local: un cilindro
// con una esfera en cada punta.
void DibujarBarraRedondeada(const Vista3D& vista, float largo, float radio, Color color) {
    float mitad = largo / 2.0f;
    DrawModelEx(vista.cilindro, Vector3{ 0.0f, -mitad, 0.0f }, Vector3{ 0.0f, 1.0f, 0.0f }, 0.0f,
                Vector3{ radio, largo, radio }, color);
    DrawModel(vista.esfera, Vector3{ 0.0f,  mitad, 0.0f }, radio, color);
    DrawModel(vista.esfera, Vector3{ 0.0f, -mitad, 0.0f }, radio, color);
}

// Ficha X: dos barras redondeadas cruzadas, pegadas al tablero
void DibujarFichaX(const Vista3D& vista, Vector3 centro, Color color) {
    rlPushMatrix();
    rlTranslatef(centro.x, centro.y, centro.z + 0.2f);
    rlRotatef(45.0f, 0.0f, 0.0f, 1.0f);
    DibujarBarraRedondeada(vista, 0.62f, 0.1f, color);
    rlRotatef(90.0f, 0.0f, 0.0f, 1.0f);
    DibujarBarraRedondeada(vista, 0.62f, 0.1f, color);
    rlPopMatrix();
}

// Ficha O: una canica
void DibujarFichaO(const Vista3D& vista, Vector3 centro, Color color) {
    DrawModel(vista.esfera, Vector3{ centro.x, centro.y, centro.z + 0.27f }, 0.28f, color);
}

// Punto único para cambiar las fichas por otras figuras más adelante
void DibujarFicha(const Vista3D& vista, Ficha ficha, Vector3 centro, Color color) {
    if (ficha == FICHA_X) DibujarFichaX(vista, centro, color);
    if (ficha == FICHA_O) DibujarFichaO(vista, centro, color);
}

// Marco, tabla, el "#" y la base donde se para el tablero
void DibujarTabla(const Vista3D& vista, int piso) {
    DibujarCaja(vista, Vector3{ 0, 0, 0 }, Vector3{ LADO_MARCO, LADO_MARCO, GROSOR_TABLA }, COLOR_MARCO);
    DibujarCaja(vista, Vector3{ 0, 0, 0.02f }, Vector3{ LADO_TABLA, LADO_TABLA, GROSOR_TABLA }, ColorMadera(piso));

    float z = FRENTE_TABLA + 0.005f;
    for (int k = 0; k < 2; k++) {
        float d = k - 0.5f;   // las líneas van en -0.5 y +0.5
        DibujarCaja(vista, Vector3{ 0, d, z }, Vector3{ 2.9f, 0.08f, 0.02f }, COLOR_LINEA);   // horizontal
        DibujarCaja(vista, Vector3{ d, 0, z }, Vector3{ 0.08f, 2.9f, 0.02f }, COLOR_LINEA);   // vertical
    }
    // base (la "patita" donde se para)
    DibujarCaja(vista, Vector3{ 0, -LADO_MARCO / 2.0f - 0.1f, -0.25f }, Vector3{ 1.2f, 0.12f, 0.7f }, COLOR_MARCO);
}

// La casilla 14 (centro del piso 2): cuadro oscuro con una cruz roja
void DibujarCasillaBloqueada(const Vista3D& vista) {
    Vector3 p = PosicionLocal(CASILLA_BLOQUEADA);
    p.z += 0.01f;
    DibujarCaja(vista, p, Vector3{ 0.8f, 0.8f, 0.02f }, Color{ 90, 60, 40, 255 });
    Color rojo = { 200, 50, 40, 255 };
    float m = 0.25f, z = p.z + 0.02f, r = 0.03f;
    DrawCylinderEx(Vector3{ p.x - m, p.y - m, z }, Vector3{ p.x + m, p.y + m, z }, r, r, 6, rojo);
    DrawCylinderEx(Vector3{ p.x - m, p.y + m, z }, Vector3{ p.x + m, p.y - m, z }, r, r, 6, rojo);
}

// ¿La casilla forma parte de la línea ganadora?
bool EstaEnLinea(int indice, int linea) {
    if (linea < 0) return false;
    for (int k = 0; k < 3; k++) {
        if (IndiceDeCasilla(LINEAS[linea][k]) == indice) return true;
    }
    return false;
}

// Cuadro brillante sobre una casilla (amarillo al apuntar, dorado al ganar)
void DibujarCuadroBrillante(const Vista3D& vista, Vector3 p, Color color, unsigned char opacidad) {
    rlDrawRenderBatchActive();
    rlDisableDepthMask();      // transparente: no tapa lo que está detrás
    DibujarCaja(vista, Vector3{ p.x, p.y, p.z + 0.03f }, Vector3{ 0.88f, 0.88f, 0.03f },
                Transparentar(color, opacidad));
    DibujarCaja(vista, Vector3{ p.x, p.y, p.z + 0.3f }, Vector3{ 0.88f, 0.88f, 0.55f },
                Transparentar(color, (unsigned char)(opacidad / 4)));
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
}

void DibujarUnTablero(const Vista3D& vista, const Tablero& tablero, int piso, int casillaResaltada,
                      Ficha fichaVistaPrevia, int lineaGanadora) {
    Vector3 centro = CentroTablero(vista, piso);
    float escala = EscalaTablero(vista, piso);
    float pulso = 0.5f + 0.5f * sinf((float)GetTime() * 5.0f);   // 0..1, para que "lata"

    rlPushMatrix();
    rlTranslatef(centro.x, centro.y, centro.z);
    rlScalef(escala, escala, escala);

    DibujarTabla(vista, piso);
    if (piso == 1) DibujarCasillaBloqueada(vista);

    for (int casilla = 0; casilla < 9; casilla++) {
        int i = piso * 9 + casilla;
        Ficha ficha = tablero.casillas[i];
        if (ficha == VACIA) continue;
        Color color = ColorDeFicha(ficha);
        if (EstaEnLinea(i, lineaGanadora)) color = MezclarColores(color, COLOR_GANADORA, pulso);
        DibujarFicha(vista, ficha, PosicionLocal(i), color);
    }

    // Lo transparente va al final
    for (int casilla = 0; casilla < 9; casilla++) {
        int i = piso * 9 + casilla;
        if (EstaEnLinea(i, lineaGanadora)) {
            DibujarCuadroBrillante(vista, PosicionLocal(i), COLOR_GANADORA,
                                   (unsigned char)(140 + 80 * pulso));
        }
    }
    if (casillaResaltada >= 0 && casillaResaltada / 9 == piso) {
        Vector3 p = PosicionLocal(casillaResaltada);
        DibujarCuadroBrillante(vista, p, COLOR_BRILLO, (unsigned char)(170 + 50 * pulso));
        if (fichaVistaPrevia != VACIA) {
            DibujarFicha(vista, fichaVistaPrevia, p, Transparentar(ColorDeFicha(fichaVistaPrevia), 130));
        }
    }
    rlPopMatrix();
}

void DibujarEtiquetasPisos(const Vista3D& vista) {
    for (int piso = 0; piso < TOTAL_PISOS; piso++) {
        Vector3 c = CentroTablero(vista, piso);
        float mitad = LADO_MARCO / 2.0f * EscalaTablero(vista, piso);
        Vector3 esquina = { c.x - mitad + 0.15f, c.y + mitad + 0.35f, c.z };
        Vector2 enPantalla = GetWorldToScreenEx(esquina, vista.camara, GetScreenWidth(), GetScreenHeight());
        std::string texto = "Piso " + std::to_string(piso + 1);
        DrawText(texto.c_str(), (int)enPantalla.x, (int)enPantalla.y - 10, 20, COLOR_TEXTO);
    }
}

void DibujarEscena3D(Vista3D& vista, const Tablero& tablero, int casillaResaltada,
                     Ficha fichaVistaPrevia, int lineaGanadora) {
    // 1. Dibujar los tableros en el lienzo. El activo se dibuja al
    //    final para que quede encima si se encima con otro.
    BeginTextureMode(vista.lienzo);
    ClearBackground(COLOR_FONDO);
    DibujarFondoPartida(vista.decoracion, (float)vista.lienzo.texture.width,
                        (float)vista.lienzo.texture.height);
    BeginMode3D(vista.camara);
    for (int piso = 0; piso < TOTAL_PISOS; piso++) {
        if (piso == vista.tableroActivo) continue;
        DibujarUnTablero(vista, tablero, piso, casillaResaltada, fichaVistaPrevia, lineaGanadora);
    }
    if (vista.tableroActivo >= 0) {
        DibujarUnTablero(vista, tablero, vista.tableroActivo, casillaResaltada,
                         fichaVistaPrevia, lineaGanadora);
    }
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

    if (vista.mostrarEtiquetas) DibujarEtiquetasPisos(vista);
}

// Escribe el número (1-27) en cada casilla. La 14 va en rojo.
void DibujarNumerosCasillas(const Vista3D& vista) {
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        Vector3 p = PosicionCasilla(vista, i);
        Vector2 enPantalla = GetWorldToScreenEx(p, vista.camara, GetScreenWidth(), GetScreenHeight());
        std::string texto = std::to_string(i + 1);
        int ancho = MeasureText(texto.c_str(), 18);
        int x = (int)enPantalla.x - ancho / 2;
        int y = (int)enPantalla.y - 9;
        DrawRectangle(x - 3, y - 2, ancho + 6, 22, Color{ 0, 0, 0, 160 });
        DrawText(texto.c_str(), x, y, 18, (i == CASILLA_BLOQUEADA) ? RED : WHITE);
    }
}
