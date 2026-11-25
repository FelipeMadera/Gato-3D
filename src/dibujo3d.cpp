// =====================================================================
//  Gato 3D - DIBUJO 3D (dibujo3d.cpp)
//
//  El tablero es un cubo de 3x3x3 dibujado solo con líneas (como un
//  cubo de Rubik transparente): las líneas atraviesan todo el cubo y
//  delimitan los 27 espacios. El espacio del centro es la casilla 14
//  (cancelada) y se marca con una pequeña cruz roja.
//  Fichas en 3D, con luz y sombra:
//    X = dos barras redondeadas cruzadas (roja)    O = una esfera (azul)
//  La X gira para mirar siempre hacia la cámara, así se lee desde
//  cualquier lado.
// =====================================================================
#include "dibujo3d.h"
#include "rlgl.h"     // rlPushMatrix / rlRotatef, modo de mezcla y profundidad
#include <cmath>      // sinf, cosf, fabsf, sqrtf
#include <string>

// ---------------------------------------------------------------------
// Medidas (en "metros" del mundo 3D)
// ---------------------------------------------------------------------
const float LADO_ESPACIO      = 1.2f;   // cada uno de los 27 espacios es un cubo de este lado
const float GROSOR_LINEA      = 0.018f; // radio de las líneas de adentro
const float GROSOR_BORDE      = 0.035f; // radio de las aristas de afuera (más gruesas)
const float RADIO_ESFERA      = 0.36f;  // ficha O
const float LARGO_BARRA       = 0.80f;  // ficha X: largo de cada barra
const float RADIO_BARRA       = 0.12f;  // ficha X: grosor de cada barra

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

// Colores: líneas claras y fichas en colores fuertes para que resalten.
const Color COLOR_FONDO     = { 18, 28, 54, 255 };     // azul marino
const Color COLOR_LINEA     = { 150, 170, 210, 255 };  // líneas de adentro
const Color COLOR_BORDE     = { 235, 240, 255, 255 };  // aristas de afuera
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
    posicion.x = (columna - 1) * LADO_ESPACIO;
    posicion.y = (1 - piso) * LADO_ESPACIO;
    posicion.z = (fila - 1) * LADO_ESPACIO;
    return posicion;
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
    vista.anguloVertical   = 24.0f;
    vista.distancia        = 9.5f;

    vista.camara.target     = Vector3{ 0.0f, 0.35f, 0.0f };  // un poco arriba: el cubo baja y deja lugar al texto
    vista.camara.up         = Vector3{ 0.0f, 1.0f, 0.0f };
    vista.camara.fovy       = 45.0f;
    vista.camara.projection = CAMERA_PERSPECTIVE;
    ColocarCamara(vista);

    vista.inicioClic  = Vector2{ 0.0f, 0.0f };
    vista.arrastrando = false;
    vista.clicListo   = false;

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
// Caja invisible del tamaño de un espacio
BoundingBox CajaDeCasilla(int indice) {
    Vector3 centro = PosicionCasilla(indice);
    float mitad = LADO_ESPACIO / 2.0f;
    BoundingBox caja;
    caja.min = Vector3{ centro.x - mitad, centro.y - mitad, centro.z - mitad };
    caja.max = Vector3{ centro.x + mitad, centro.y + mitad, centro.z + mitad };
    return caja;
}

// Se lanza un "rayo" desde la cámara, pasando por el mouse, hacia el
// cubo. De los espacios LIBRES que atraviesa, se elige el más cercano.
// (Los ocupados y la 14 se ignoran: como el cubo es transparente, se
// puede apuntar "a través" de ellos.)
int CasillaBajoMouse(const Vista3D& vista, const Tablero& tablero) {
    Ray rayo = GetScreenToWorldRayEx(GetMousePosition(), vista.camara,
                                     GetScreenWidth(), GetScreenHeight());
    int masCercana = -1;
    float distanciaMasCercana = 1e9f;
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (!EsTiradaValida(tablero, i)) continue;
        RayCollision choque = GetRayCollisionBox(rayo, CajaDeCasilla(i));
        if (choque.hit && choque.distance < distanciaMasCercana) {
            distanciaMasCercana = choque.distance;
            masCercana = i;
        }
    }
    return masCercana;
}

// =====================================================================
//  Dibujo de las piezas
// =====================================================================

// Barra redondeada (como una cápsula) en el eje Y local, centrada en el
// origen: un cilindro con una esfera en cada punta.
void DibujarBarraRedondeada(const Vista3D& vista, float largo, float radio, Color color) {
    float mitad = largo / 2.0f;
    DrawModelEx(vista.cilindro, Vector3{ 0.0f, -mitad, 0.0f }, Vector3{ 0.0f, 1.0f, 0.0f }, 0.0f,
                Vector3{ radio, largo, radio }, color);
    DrawModel(vista.esfera, Vector3{ 0.0f,  mitad, 0.0f }, radio, color);
    DrawModel(vista.esfera, Vector3{ 0.0f, -mitad, 0.0f }, radio, color);
}

// Ficha X: dos barras redondeadas cruzadas, giradas hacia la cámara
void DibujarFichaX(const Vista3D& vista, Vector3 centro, Color color) {
    rlPushMatrix();
    rlTranslatef(centro.x, centro.y, centro.z);
    rlRotatef(vista.anguloHorizontal, 0.0f, 1.0f, 0.0f);   // girar hacia la cámara...
    rlRotatef(-vista.anguloVertical, 1.0f, 0.0f, 0.0f);    // ...y también inclinarse hacia ella
    rlRotatef(45.0f, 0.0f, 0.0f, 1.0f);
    DibujarBarraRedondeada(vista, LARGO_BARRA, RADIO_BARRA, color);
    rlRotatef(90.0f, 0.0f, 0.0f, 1.0f);
    DibujarBarraRedondeada(vista, LARGO_BARRA, RADIO_BARRA, color);
    rlPopMatrix();
}

// Ficha O: una esfera
void DibujarFichaO(const Vista3D& vista, Vector3 centro, Color color) {
    DrawModel(vista.esfera, centro, RADIO_ESFERA, color);
}

// Punto único para cambiar las fichas por otras figuras más adelante
void DibujarFicha(const Vista3D& vista, Ficha ficha, Vector3 centro, Color color) {
    if (ficha == FICHA_X) DibujarFichaX(vista, centro, color);
    if (ficha == FICHA_O) DibujarFichaO(vista, centro, color);
}

// =====================================================================
//  Dibujo de la rejilla (las líneas del cubo)
// =====================================================================
// En cada dirección (x, y, z) hay 4 x 4 = 16 líneas que cruzan todo el
// cubo: en las posiciones -1.5, -0.5, 0.5 y 1.5 (por el lado de un espacio)
// de los otros dos ejes. Las que van por la orilla son las aristas de
// afuera y se dibujan más gruesas y claras.
void DibujarRejilla() {
    float mitad = 1.5f * LADO_ESPACIO;               // del centro a la orilla del cubo
    for (int a = 0; a < 4; a++) {
        for (int b = 0; b < 4; b++) {
            float u = (a - 1.5f) * LADO_ESPACIO;
            float v = (b - 1.5f) * LADO_ESPACIO;
            bool esBorde = (a == 0 || a == 3) && (b == 0 || b == 3);
            float radio = esBorde ? GROSOR_BORDE : GROSOR_LINEA;
            Color color = esBorde ? COLOR_BORDE : COLOR_LINEA;
            DrawCylinderEx(Vector3{ -mitad, u, v }, Vector3{ mitad, u, v }, radio, radio, 6, color);  // a lo ancho (x)
            DrawCylinderEx(Vector3{ u, -mitad, v }, Vector3{ u, mitad, v }, radio, radio, 6, color);  // a lo alto (y)
            DrawCylinderEx(Vector3{ u, v, -mitad }, Vector3{ u, v, mitad }, radio, radio, 6, color);  // a lo fondo (z)
        }
    }
}

// La casilla 14 (el centro del cubo): una cruz roja en 3D, chiquita,
// hecha con 4 barritas que van de esquina a esquina
void DibujarCasillaBloqueada() {
    Vector3 c = PosicionCasilla(CASILLA_BLOQUEADA);
    float m = 0.2f;
    float r = 0.025f;
    Color rojo = { 220, 60, 60, 255 };
    DrawCylinderEx(Vector3{ c.x - m, c.y - m, c.z - m }, Vector3{ c.x + m, c.y + m, c.z + m }, r, r, 6, rojo);
    DrawCylinderEx(Vector3{ c.x - m, c.y + m, c.z - m }, Vector3{ c.x + m, c.y - m, c.z + m }, r, r, 6, rojo);
    DrawCylinderEx(Vector3{ c.x - m, c.y - m, c.z + m }, Vector3{ c.x + m, c.y + m, c.z - m }, r, r, 6, rojo);
    DrawCylinderEx(Vector3{ c.x - m, c.y + m, c.z + m }, Vector3{ c.x + m, c.y - m, c.z - m }, r, r, 6, rojo);
}

// El espacio bajo el mouse: un cubo transparente del color de quien tira
void DibujarEspacioResaltado(const Vista3D& vista, int indice, Ficha ficha) {
    Color color = ColorDeFicha(ficha);
    color.a = 70;
    float lado = LADO_ESPACIO * 0.96f;
    rlDrawRenderBatchActive();
    rlDisableDepthMask();      // transparente: no tapa lo que está detrás
    DrawModelEx(vista.cubo, PosicionCasilla(indice), Vector3{ 0.0f, 1.0f, 0.0f }, 0.0f,
                Vector3{ lado, lado, lado }, color);
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    Color fantasma = ColorDeFicha(ficha);
    fantasma.a = 120;
    DibujarFicha(vista, ficha, PosicionCasilla(indice), fantasma);   // vista previa de la ficha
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

    DibujarRejilla();
    DibujarCasillaBloqueada();

    // Fichas
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        Ficha ficha = tablero.casillas[i];
        if (ficha == VACIA) continue;
        Color color = ColorDeFicha(ficha);
        if (EstaEnLinea(i, lineaGanadora)) color = MezclarColores(color, COLOR_GANADORA, pulso);
        DibujarFicha(vista, ficha, PosicionCasilla(i), color);
    }

    if (lineaGanadora >= 0) DibujarLineaGanadora(lineaGanadora);
    // Lo transparente va al final, para que se mezcle con lo que ya está dibujado
    if (casillaResaltada >= 0 && fichaVistaPrevia != VACIA) {
        DibujarEspacioResaltado(vista, casillaResaltada, fichaVistaPrevia);
    }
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

// Distancia de la cámara al centro de una casilla
float DistanciaACamara(const Vista3D& vista, int indice) {
    Vector3 p = PosicionCasilla(indice);
    float dx = p.x - vista.camara.position.x;
    float dy = p.y - vista.camara.position.y;
    float dz = p.z - vista.camara.position.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

// Escribe el número (1-27) en el centro de cada espacio. La 14 va en rojo.
// Se dibujan primero los de atrás y al final los de adelante, para que
// cuando dos números caen en el mismo lugar se lea el más cercano.
void DibujarNumerosCasillas(const Vista3D& vista) {
    int orden[TOTAL_CASILLAS];
    for (int i = 0; i < TOTAL_CASILLAS; i++) orden[i] = i;
    // Ordenar de más lejos a más cerca (método de la burbuja: son solo 27)
    for (int a = 0; a < TOTAL_CASILLAS - 1; a++) {
        for (int b = 0; b < TOTAL_CASILLAS - 1 - a; b++) {
            if (DistanciaACamara(vista, orden[b]) < DistanciaACamara(vista, orden[b + 1])) {
                int temporal = orden[b];
                orden[b] = orden[b + 1];
                orden[b + 1] = temporal;
            }
        }
    }
    for (int k = 0; k < TOTAL_CASILLAS; k++) {
        int i = orden[k];
        Vector2 enPantalla = GetWorldToScreenEx(PosicionCasilla(i), vista.camara,
                                                GetScreenWidth(), GetScreenHeight());
        std::string texto = std::to_string(i + 1);
        int ancho = MeasureText(texto.c_str(), 20);
        int x = (int)enPantalla.x - ancho / 2;
        int y = (int)enPantalla.y - 10;
        DrawRectangle(x - 4, y - 2, ancho + 8, 24, Color{ 0, 0, 0, 190 });
        DrawText(texto.c_str(), x, y, 20, (i == CASILLA_BLOQUEADA) ? RED : WHITE);
    }
}
