// =====================================================================
//  Gato 3D - PANTALLAS 2D (pantallas.cpp)
// =====================================================================
#include "pantallas.h"
#include "texto.h"
#include <cmath>     // cosf, sinf, fabsf
#include <string>

// Colores de botones y paneles
const Color COLOR_FONDO_MENU  = { 245, 235, 215, 255 };   // crema
const Color COLOR_BOTON       = { 182, 130, 78, 255 };    // madera
const Color COLOR_BOTON_ENCIMA = { 210, 160, 100, 255 };  // madera clara
const Color COLOR_BORDE       = { 110, 68, 36, 255 };     // madera oscura
const Color COLOR_TEXTO_BOTON = { 255, 248, 235, 255 };
const Color COLOR_PANEL       = { 255, 248, 235, 225 };   // crema casi opaco
const Color COLOR_MONEDA_X    = { 40, 40, 42, 255 };
const Color COLOR_MONEDA_O    = { 250, 250, 245, 255 };
const Color COLOR_CANTO       = { 205, 160, 40, 255 };    // dorado

const float PI_FLOAT = 3.14159265f;

// Todo se dibuja pensando en una ventana de 720 de alto. Si la ventana
// es más chica o más grande, se multiplica por esta escala.
float Escala() {
    return GetScreenHeight() / 720.0f;
}

float CentroX() {
    return GetScreenWidth() / 2.0f;
}

// ---------------------------------------------------------------------
// Marcador
// ---------------------------------------------------------------------
void ReiniciarMarcador(Marcador& marcador) {
    marcador.ganadasX = 0;
    marcador.ganadasO = 0;
    marcador.empates  = 0;
}

void ContarResultado(Marcador& marcador, Resultado resultado) {
    if (resultado == GANA_X) marcador.ganadasX++;
    if (resultado == GANA_O) marcador.ganadasO++;
    if (resultado == EMPATE) marcador.empates++;
}

// ---------------------------------------------------------------------
// Botón: un rectángulo de madera con texto. Se ilumina cuando el mouse
// está encima y regresa true cuando se SUELTA el clic sobre él.
// (Se usa "soltar" y no "presionar" para que ese mismo clic no se
// cuele como tirada en el tablero de la siguiente pantalla.)
// ---------------------------------------------------------------------
bool Boton(const Font& fuente, Rectangle caja, const char* texto) {
    bool encima = CheckCollisionPointRec(GetMousePosition(), caja);
    DrawRectangleRounded(caja, 0.3f, 8, encima ? COLOR_BOTON_ENCIMA : COLOR_BOTON);
    DrawRectangleRoundedLinesEx(caja, 0.3f, 8, 3.0f, COLOR_BORDE);

    float tamanio = 30.0f * Escala();
    float x = caja.x + (caja.width - AnchoDeTexto(fuente, texto, tamanio)) / 2.0f;
    float y = caja.y + (caja.height - tamanio) / 2.0f;
    EscribirTexto(fuente, texto, x, y, tamanio, COLOR_TEXTO_BOTON);

    return encima && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

// Caja del botón número 'fila' de una columna centrada
Rectangle CajaDeBoton(int fila, float yInicial) {
    float s = Escala();
    float ancho = 460.0f * s;
    float alto  = 64.0f * s;
    float separacion = 84.0f * s;
    return Rectangle{ CentroX() - ancho / 2.0f, yInicial + fila * separacion, ancho, alto };
}

// ¿Se presionó la tecla del número (arriba de las letras o teclado numérico)?
bool TeclaNumero(int numero) {
    return IsKeyPressed(KEY_ZERO + numero) || IsKeyPressed(KEY_KP_0 + numero);
}

// Texto corto del marcador para el menú
std::string TextoMarcador(const char* titulo, const char* nombreX, const char* nombreO,
                          const Marcador& m) {
    return std::string(titulo) + ":  " + nombreX + " " + std::to_string(m.ganadasX) +
           "  -  " + nombreO + " " + std::to_string(m.ganadasO) +
           "   (empates: " + std::to_string(m.empates) + ")";
}

// ---------------------------------------------------------------------
// Menú principal
// ---------------------------------------------------------------------
OpcionMenu PantallaMenu(const Font& fuente, const Marcador& pvp, const Marcador& pvm) {
    float s = Escala();
    ClearBackground(COLOR_FONDO_MENU);

    EscribirCentrado(fuente, "GATO 3D", 110.0f * s, 96.0f * s, TEXTO_FUERTE);

    OpcionMenu opcion = OPCION_NINGUNA;
    float y = 270.0f * s;
    if (Boton(fuente, CajaDeBoton(0, y), "1)  Jugador contra jugador")) opcion = OPCION_PVP;
    if (Boton(fuente, CajaDeBoton(1, y), "2)  Jugador contra máquina")) opcion = OPCION_PVM;
    if (Boton(fuente, CajaDeBoton(2, y), "3)  Salir"))                  opcion = OPCION_SALIR;

    if (TeclaNumero(1)) opcion = OPCION_PVP;
    if (TeclaNumero(2)) opcion = OPCION_PVM;
    if (TeclaNumero(3)) opcion = OPCION_SALIR;

    // Marcador de la sesión
    float tamanio = 22.0f * s;
    EscribirCentrado(fuente, "Marcador de esta sesión", 550.0f * s, tamanio, TEXTO_FUERTE);
    EscribirCentrado(fuente, TextoMarcador("Jugador vs jugador", "X", "O", pvp).c_str(),
                     582.0f * s, tamanio, TEXTO_SUAVE);
    EscribirCentrado(fuente, TextoMarcador("Contra máquina", "Tú", "Máquina", pvm).c_str(),
                     610.0f * s, tamanio, TEXTO_SUAVE);

    EscribirCentrado(fuente, "Escoge con clic o con las teclas 1, 2 y 3",
                     GetScreenHeight() - 40.0f * s, 20.0f * s, TEXTO_SUAVE);
    return opcion;
}

// ---------------------------------------------------------------------
// Submenú de niveles del bot
// ---------------------------------------------------------------------
int PantallaNivel(const Font& fuente) {
    float s = Escala();
    ClearBackground(COLOR_FONDO_MENU);

    EscribirCentrado(fuente, "¿Qué tan difícil?", 50.0f * s, 64.0f * s, TEXTO_FUERTE);
    EscribirCentrado(fuente, "Tú juegas con las O (blancas) y la máquina con las X (negras)",
                     128.0f * s, 24.0f * s, TEXTO_SUAVE);

    int nivel = NIVEL_NINGUNO;
    float y = 180.0f * s;
    if (Boton(fuente, CajaDeBoton(0, y), "1)  Fácil"))     nivel = 0;
    if (Boton(fuente, CajaDeBoton(1, y), "2)  Medio"))     nivel = 1;
    if (Boton(fuente, CajaDeBoton(2, y), "3)  Difícil"))   nivel = 2;
    if (Boton(fuente, CajaDeBoton(3, y), "4)  Imposible")) nivel = 3;
    if (Boton(fuente, CajaDeBoton(4, y), "Regresar"))      nivel = NIVEL_VOLVER;

    if (TeclaNumero(1)) nivel = 0;
    if (TeclaNumero(2)) nivel = 1;
    if (TeclaNumero(3)) nivel = 2;
    if (TeclaNumero(4)) nivel = 3;
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) nivel = NIVEL_VOLVER;

    EscribirCentrado(fuente, "En Imposible siempre abre la máquina",
                     GetScreenHeight() - 70.0f * s, 20.0f * s, TEXTO_SUAVE);
    EscribirCentrado(fuente, "Teclas 1 a 4   -   ESC = regresar",
                     GetScreenHeight() - 40.0f * s, 20.0f * s, TEXTO_SUAVE);
    return nivel;
}

// ---------------------------------------------------------------------
// Moneda
// La moneda gira sobre su eje: su ancho es |cos(ángulo)|. Cuando el
// coseno es positivo se ve la cara X y cuando es negativo la cara O.
// El ángulo final se escoge para que se detenga en la cara que salió,
// y gira cada vez más lento (como una moneda de verdad).
// ---------------------------------------------------------------------
void DibujarCaraMoneda(const Font& fuente, Vector2 centro, float radio, float ancho, Ficha cara) {
    Color relleno = (cara == FICHA_X) ? COLOR_MONEDA_X : COLOR_MONEDA_O;
    Color letra   = (cara == FICHA_X) ? COLOR_MONEDA_O : COLOR_MONEDA_X;

    DrawEllipse((int)centro.x, (int)centro.y, radio * ancho + 6.0f, radio + 6.0f, COLOR_CANTO);
    DrawEllipse((int)centro.x, (int)centro.y, radio * ancho, radio, relleno);

    if (ancho > 0.6f) {   // casi de canto no se alcanza a ver la letra
        const char* texto = (cara == FICHA_X) ? "X" : "O";
        float tamanio = radio * 1.2f;
        float x = centro.x - AnchoDeTexto(fuente, texto, tamanio) / 2.0f;
        EscribirTexto(fuente, texto, x, centro.y - tamanio / 2.0f, tamanio, letra);
    }
}

bool PantallaMoneda(const Font& fuente, float tiempo, Ficha resultado,
                    const char* textoQuienAbre) {
    float s = Escala();
    ClearBackground(COLOR_FONDO_MENU);
    EscribirCentrado(fuente, "¿Quién abre?", 80.0f * s, 64.0f * s, TEXTO_FUERTE);

    float avance = tiempo / DURACION_MONEDA;
    if (avance > 1.0f) avance = 1.0f;
    float frenado = 1.0f - (1.0f - avance) * (1.0f - avance) * (1.0f - avance);

    // 6 vueltas completas y, si salió O, media vuelta más
    float anguloFinal = 6.0f * 2.0f * PI_FLOAT + ((resultado == FICHA_O) ? PI_FLOAT : 0.0f);
    float angulo = anguloFinal * frenado;
    float coseno = cosf(angulo);
    Ficha cara = (coseno >= 0.0f) ? FICHA_X : FICHA_O;

    // Brinca hacia arriba y cae
    float salto = sinf(PI_FLOAT * avance) * 90.0f * s;
    Vector2 centro = { CentroX(), 360.0f * s - salto };
    DibujarCaraMoneda(fuente, centro, 95.0f * s, fabsf(coseno), cara);

    bool termino = (tiempo >= DURACION_MONEDA);
    if (termino) {
        EscribirCentrado(fuente, textoQuienAbre, 500.0f * s, 44.0f * s, TEXTO_GANADOR);
        EscribirCentrado(fuente, "Da clic o presiona Enter para empezar", 570.0f * s,
                         24.0f * s, TEXTO_SUAVE);
    }
    bool continuar = IsMouseButtonReleased(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_ENTER) ||
                     IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_KP_ENTER);
    return termino && continuar;
}

// ---------------------------------------------------------------------
// Panel durante la partida
// ---------------------------------------------------------------------
void DibujarPanelJuego(const Font& fuente, const char* modo, const char* textoTurno,
                       int tiradas, const char* textoMarcador) {
    float s = Escala();
    EscribirTexto(fuente, "GATO 3D", 20.0f * s, 14.0f * s, 36.0f * s, TEXTO_FUERTE);
    EscribirTexto(fuente, modo, 22.0f * s, 54.0f * s, 20.0f * s, TEXTO_SUAVE);
    EscribirTexto(fuente, textoTurno, 20.0f * s, 82.0f * s, 28.0f * s, TEXTO_FUERTE);
    std::string cuenta = "Tiradas: " + std::to_string(tiradas) + " / 26";
    EscribirTexto(fuente, cuenta.c_str(), 22.0f * s, 116.0f * s, 20.0f * s, TEXTO_SUAVE);

    // Marcador arriba a la derecha (ahí no hay tableros)
    float tamanio = 22.0f * s;
    float x = GetScreenWidth() - AnchoDeTexto(fuente, textoMarcador, tamanio) - 20.0f * s;
    EscribirTexto(fuente, textoMarcador, x, 20.0f * s, tamanio, TEXTO_FUERTE);

    const char* ayuda = "Clic en una casilla = tirar    Arrastrar = girar    Rueda = zoom    "
                        "N = números    ESC = menú";
    EscribirTexto(fuente, ayuda, 20.0f * s, GetScreenHeight() - 32.0f * s, 18.0f * s, TEXTO_SUAVE);
}

// ---------------------------------------------------------------------
// Ventana de resultado: un panel arriba a la derecha (ahí no hay
// tableros), para que se siga viendo la línea ganadora en dorado.
// ---------------------------------------------------------------------
OpcionResultado PantallaResultado(const Font& fuente, const char* mensaje,
                                  const char* textoLinea, const char* textoMarcador) {
    float s = Escala();
    float ancho = 430.0f * s;
    float alto  = 200.0f * s;
    float margen = 16.0f * s;
    Rectangle panel = { GetScreenWidth() - ancho - 20.0f * s, 20.0f * s, ancho, alto };
    DrawRectangleRounded(panel, 0.12f, 8, COLOR_PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.12f, 8, 3.0f, COLOR_BORDE);

    // Textos centrados dentro del panel
    float centro = panel.x + ancho / 2.0f;
    float t1 = 36.0f * s, t2 = 20.0f * s, t3 = 18.0f * s;
    EscribirTexto(fuente, mensaje, centro - AnchoDeTexto(fuente, mensaje, t1) / 2.0f,
                  panel.y + 12.0f * s, t1, TEXTO_GANADOR);
    EscribirTexto(fuente, textoLinea, centro - AnchoDeTexto(fuente, textoLinea, t2) / 2.0f,
                  panel.y + 56.0f * s, t2, TEXTO_FUERTE);
    EscribirTexto(fuente, textoMarcador, centro - AnchoDeTexto(fuente, textoMarcador, t3) / 2.0f,
                  panel.y + 84.0f * s, t3, TEXTO_SUAVE);

    float anchoBoton = (ancho - 3.0f * margen) / 2.0f;
    float altoBoton  = 56.0f * s;
    float yBoton = panel.y + alto - altoBoton - margen;
    Rectangle otraVez = { panel.x + margen, yBoton, anchoBoton, altoBoton };
    Rectangle menu    = { panel.x + 2.0f * margen + anchoBoton, yBoton, anchoBoton, altoBoton };

    OpcionResultado opcion = RESULTADO_NADA;
    if (Boton(fuente, otraVez, "Otra vez (R)")) opcion = RESULTADO_OTRA_VEZ;
    if (Boton(fuente, menu, "Menú (M)"))        opcion = RESULTADO_MENU;
    if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER)) opcion = RESULTADO_OTRA_VEZ;
    if (IsKeyPressed(KEY_M) || IsKeyPressed(KEY_ESCAPE)) opcion = RESULTADO_MENU;
    return opcion;
}
