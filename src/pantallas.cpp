// =====================================================================
//  Gato 3D - PANTALLAS 2D (pantallas.cpp)
// =====================================================================
#include "pantallas.h"
#include "decoracion.h"
#include <cmath>     // cosf, sinf, fabsf
#include <string>

// Colores de botones y paneles
const Color COLOR_FONDO_MENU   = { 245, 235, 215, 255 };   // crema
const Color COLOR_BOTON        = { 182, 130, 78, 255 };    // madera
const Color COLOR_BOTON_ENCIMA = { 210, 160, 100, 255 };   // madera clara
const Color COLOR_BORDE        = { 110, 68, 36, 255 };     // madera oscura
const Color COLOR_TEXTO_BOTON  = { 255, 248, 235, 255 };
const Color COLOR_PANEL        = { 255, 248, 235, 225 };   // crema casi opaco
const Color COLOR_MONEDA_X     = { 40, 40, 42, 255 };
const Color COLOR_MONEDA_O     = { 250, 250, 245, 255 };
const Color COLOR_CANTO        = { 205, 160, 40, 255 };    // dorado

const float PI_FLOAT = 3.14159265f;

// Tiempos de la animación de entrada del menú (segundos)
const float ENTRADA_APARECE = 0.35f;   // el título aparece al centro
const float ENTRADA_SUBE    = 0.80f;   // el título sube a su lugar
// (lo que resta hasta DURACION_ENTRADA: aparecen los botones)

// Todo se dibuja pensando en una ventana de 720 de alto. Si la ventana
// es más chica o más grande, se multiplica por esta escala.
float Escala() {
    return GetScreenHeight() / 720.0f;
}

float CentroX() {
    return GetScreenWidth() / 2.0f;
}

// Avance de 0 a 1 de una animación que empieza en 'inicio' y dura 'duracion'
float Avance(float tiempo, float inicio, float duracion) {
    float avance = (tiempo - inicio) / duracion;
    if (avance < 0.0f) return 0.0f;
    if (avance > 1.0f) return 1.0f;
    return avance;
}

// Hace que un movimiento empiece rápido y termine suave
float Suavizar(float avance) {
    float resto = 1.0f - avance;
    return 1.0f - resto * resto * resto;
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
bool BotonConTamanio(const Letras& letras, Rectangle caja, const char* texto, float tamanio) {
    bool encima = CheckCollisionPointRec(GetMousePosition(), caja);
    DrawRectangleRounded(caja, 0.3f, 8, encima ? COLOR_BOTON_ENCIMA : COLOR_BOTON);
    DrawRectangleRoundedLinesEx(caja, 0.3f, 8, 3.0f, COLOR_BORDE);

    // Si el texto no cabe en el botón, se achica la letra
    float espacio = caja.width - 16.0f * Escala();
    float ancho = AnchoDeTexto(letras.normal, texto, tamanio);
    if (ancho > espacio) {
        tamanio = tamanio * espacio / ancho;
        ancho = espacio;
    }
    float x = caja.x + (caja.width - ancho) / 2.0f;
    float y = caja.y + (caja.height - tamanio) / 2.0f;
    EscribirTexto(letras.normal, texto, x, y, tamanio, COLOR_TEXTO_BOTON);

    return encima && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

bool Boton(const Letras& letras, Rectangle caja, const char* texto) {
    return BotonConTamanio(letras, caja, texto, 30.0f * Escala());
}

// Medidas de los botones grandes del menú
const float ANCHO_BOTON  = 500.0f;
const float ALTO_BOTON   = 64.0f;
const float PASO_BOTONES = 84.0f;   // de un botón al siguiente
const float HUECO_BOTONES = 20.0f;  // entre dos botones de media anchura

// Caja del botón número 'fila' de una columna centrada
Rectangle CajaDeBoton(int fila, float yInicial) {
    float s = Escala();
    float ancho = ANCHO_BOTON * s;
    return Rectangle{ CentroX() - ancho / 2.0f, yInicial + fila * PASO_BOTONES * s, ancho, ALTO_BOTON * s };
}

// Parte de una fila dividida en 'partes' botones iguales.
// cual = 0 el de la izquierda, 1 el siguiente, etc.
Rectangle ParteDeBoton(int fila, int cual, int partes, float yInicial) {
    Rectangle completa = CajaDeBoton(fila, yInicial);
    float hueco = HUECO_BOTONES * Escala();
    completa.width = (completa.width - hueco * (partes - 1)) / partes;
    completa.x += cual * (completa.width + hueco);
    return completa;
}

// ¿Se presionó la tecla del número (arriba de las letras o teclado numérico)?
bool TeclaNumero(int numero) {
    return IsKeyPressed(KEY_ZERO + numero) || IsKeyPressed(KEY_KP_0 + numero);
}

// Fondo crema con la decoración china
void FondoDecorado(bool conFaroles) {
    ClearBackground(COLOR_FONDO_MENU);
    DibujarFondoChino(Escala(), conFaroles);
}

// "GATO 3D" con la letra de pincel y una sombra suave, centrado
void DibujarTitulo(const Letras& letras, float y, float tamanio, unsigned char opacidad) {
    const char* texto = "GATO 3D";
    float s = Escala();
    float x = (GetScreenWidth() - AnchoDeTexto(letras.titulo, texto, tamanio)) / 2.0f;
    Color sombra = { 110, 68, 36, (unsigned char)(opacidad * 0.35f) };
    Color tinta  = TEXTO_FUERTE;
    tinta.a = opacidad;
    EscribirTexto(letras.titulo, texto, x + 5.0f * s, y + 5.0f * s, tamanio, sombra);
    EscribirTexto(letras.titulo, texto, x, y, tamanio, tinta);
}

// =====================================================================
//  Menú principal con animación de entrada:
//    1. el título aparece en medio de la pantalla,
//    2. sube a su lugar y se achica un poco,
//    3. aparecen los botones.
//  Mientras dura la animación los botones no responden.
// =====================================================================
OpcionMenu PantallaMenu(const Letras& letras, float tiempoEntrada) {
    float s = Escala();
    FondoDecorado(true);

    // Botones (primero, para que el título quede encima de todo)
    float yBotones = 280.0f * s;
    bool listo = (tiempoEntrada >= DURACION_ENTRADA);
    OpcionMenu opcion = OPCION_NINGUNA;
    float tamanioMedio = 24.0f * s;
    if (Boton(letras, CajaDeBoton(0, yBotones), "1)  Jugador contra jugador")) opcion = OPCION_PVP;
    if (Boton(letras, CajaDeBoton(1, yBotones), "2)  Jugador contra máquina")) opcion = OPCION_PVM;
    if (BotonConTamanio(letras, ParteDeBoton(2, 0, 3, yBotones), "3) Salir", tamanioMedio)) {
        opcion = OPCION_SALIR;
    }
    if (BotonConTamanio(letras, ParteDeBoton(2, 1, 3, yBotones), "4) Estadísticas", tamanioMedio)) {
        opcion = OPCION_ESTADISTICAS;
    }
    if (BotonConTamanio(letras, ParteDeBoton(2, 2, 3, yBotones), "5) Reglas", tamanioMedio)) {
        opcion = OPCION_REGLAS;
    }
    if (TeclaNumero(1)) opcion = OPCION_PVP;
    if (TeclaNumero(2)) opcion = OPCION_PVM;
    if (TeclaNumero(3)) opcion = OPCION_SALIR;
    if (TeclaNumero(4)) opcion = OPCION_ESTADISTICAS;
    if (TeclaNumero(5)) opcion = OPCION_REGLAS;

    // Mientras no termina la animación, los botones se van "destapando":
    // se pinta encima un rectángulo crema cada vez más transparente.
    if (!listo) {
        float aparecen = Avance(tiempoEntrada, ENTRADA_APARECE + ENTRADA_SUBE,
                                DURACION_ENTRADA - ENTRADA_APARECE - ENTRADA_SUBE);
        Rectangle zona = CajaDeBoton(0, yBotones);
        zona.x -= 10.0f * s;
        zona.y -= 10.0f * s;
        zona.width  += 20.0f * s;
        zona.height = (2 * PASO_BOTONES + ALTO_BOTON + 20.0f) * s;
        Color tapa = COLOR_FONDO_MENU;
        tapa.a = (unsigned char)(255 * (1.0f - aparecen));
        DrawRectangleRec(zona, tapa);
        opcion = OPCION_NINGUNA;
    }

    // Título: aparece en medio y sube a su lugar
    float aparece = Avance(tiempoEntrada, 0.0f, ENTRADA_APARECE);
    float sube    = Suavizar(Avance(tiempoEntrada, ENTRADA_APARECE, ENTRADA_SUBE));
    float tamanioFinal = 150.0f * s, tamanioInicial = 200.0f * s;
    float yFinal = 70.0f * s, yInicial = (GetScreenHeight() - tamanioInicial) / 2.0f;
    float tamanio = tamanioInicial + (tamanioFinal - tamanioInicial) * sube;
    float y = yInicial + (yFinal - yInicial) * sube;
    DibujarTitulo(letras, y, tamanio, (unsigned char)(255 * aparece));

    return opcion;
}

// =====================================================================
//  Submenú de niveles del bot
// =====================================================================
int PantallaNivel(const Letras& letras) {
    float s = Escala();
    FondoDecorado(false);

    EscribirCentrado(letras.normal, "¿Qué tan difícil?", 50.0f * s, 64.0f * s, TEXTO_FUERTE);
    EscribirCentrado(letras.normal, "Tú juegas con las O (blancas) y la máquina con las X (negras)",
                     128.0f * s, 24.0f * s, TEXTO_SUAVE);

    int nivel = NIVEL_NINGUNO;
    float y = 180.0f * s;
    if (Boton(letras, CajaDeBoton(0, y), "1)  Fácil"))     nivel = 0;
    if (Boton(letras, CajaDeBoton(1, y), "2)  Medio"))     nivel = 1;
    if (Boton(letras, CajaDeBoton(2, y), "3)  Difícil"))   nivel = 2;
    if (Boton(letras, CajaDeBoton(3, y), "4)  Imposible")) nivel = 3;
    if (Boton(letras, CajaDeBoton(4, y), "Regresar"))      nivel = NIVEL_VOLVER;

    if (TeclaNumero(1)) nivel = 0;
    if (TeclaNumero(2)) nivel = 1;
    if (TeclaNumero(3)) nivel = 2;
    if (TeclaNumero(4)) nivel = 3;
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) nivel = NIVEL_VOLVER;

    EscribirCentrado(letras.normal, "En Imposible siempre abre la máquina",
                     GetScreenHeight() - 70.0f * s, 20.0f * s, TEXTO_SUAVE);
    return nivel;
}

// =====================================================================
//  Estadísticas de la sesión
// =====================================================================
// Escribe un número o texto centrado en una columna de la tabla
void Celda(const Letras& letras, const std::string& texto, float centroColumna, float y,
           float tamanio, Color color) {
    float x = centroColumna - AnchoDeTexto(letras.normal, texto.c_str(), tamanio) / 2.0f;
    EscribirTexto(letras.normal, texto.c_str(), x, y, tamanio, color);
}

// Una fila de la tabla: nombre a la izquierda y tres números
void FilaDeTabla(const Letras& letras, const char* nombre, const Marcador& m, Rectangle panel,
                 float y, Color color) {
    float s = Escala();
    float tamanio = 22.0f * s;
    EscribirTexto(letras.normal, nombre, panel.x + 40.0f * s, y, tamanio, color);
    // En contra máquina: las O son tuyas y las X de la máquina
    Celda(letras, std::to_string(m.ganadasO), panel.x + 300.0f * s, y, tamanio, color);
    Celda(letras, std::to_string(m.ganadasX), panel.x + 420.0f * s, y, tamanio, color);
    Celda(letras, std::to_string(m.empates),  panel.x + 540.0f * s, y, tamanio, color);
}

bool PantallaEstadisticas(const Letras& letras, const Marcador& pvp,
                          const Marcador porNivel[NIVELES_BOT]) {
    float s = Escala();
    FondoDecorado(false);
    EscribirCentrado(letras.normal, "Estadísticas", 50.0f * s, 64.0f * s, TEXTO_FUERTE);
    EscribirCentrado(letras.normal, "Se cuentan mientras el juego esté abierto",
                     128.0f * s, 22.0f * s, TEXTO_SUAVE);

    float ancho = 620.0f * s;
    Rectangle panel = { CentroX() - ancho / 2.0f, 170.0f * s, ancho, 380.0f * s };
    DrawRectangleRounded(panel, 0.08f, 8, COLOR_PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.08f, 8, 3.0f, COLOR_BORDE);

    // Jugador contra jugador
    float y = panel.y + 18.0f * s;
    EscribirTexto(letras.normal, "Jugador contra jugador", panel.x + 40.0f * s, y, 26.0f * s, TEXTO_FUERTE);
    y += 40.0f * s;
    std::string pvpTexto = "Ganó X: " + std::to_string(pvp.ganadasX) + "      Ganó O: " +
                           std::to_string(pvp.ganadasO) + "      Empates: " + std::to_string(pvp.empates);
    EscribirTexto(letras.normal, pvpTexto.c_str(), panel.x + 40.0f * s, y, 22.0f * s, TEXTO_SUAVE);

    // Contra la máquina, por nivel
    y += 50.0f * s;
    EscribirTexto(letras.normal, "Contra la máquina", panel.x + 40.0f * s, y, 26.0f * s, TEXTO_FUERTE);
    y += 40.0f * s;
    float t = 20.0f * s;
    Celda(letras, "Tú",      panel.x + 300.0f * s, y, t, TEXTO_FUERTE);
    Celda(letras, "Máquina", panel.x + 420.0f * s, y, t, TEXTO_FUERTE);
    Celda(letras, "Empates", panel.x + 540.0f * s, y, t, TEXTO_FUERTE);

    const char* nombres[NIVELES_BOT] = { "Fácil", "Medio", "Difícil", "Imposible" };
    Marcador total;
    ReiniciarMarcador(total);
    for (int i = 0; i < NIVELES_BOT; i++) {
        y += 32.0f * s;
        FilaDeTabla(letras, nombres[i], porNivel[i], panel, y, TEXTO_SUAVE);
        total.ganadasX += porNivel[i].ganadasX;
        total.ganadasO += porNivel[i].ganadasO;
        total.empates  += porNivel[i].empates;
    }
    y += 36.0f * s;
    DrawLineEx(Vector2{ panel.x + 40.0f * s, y - 6.0f * s }, Vector2{ panel.x + ancho - 40.0f * s, y - 6.0f * s },
               2.0f, COLOR_BORDE);
    FilaDeTabla(letras, "Total", total, panel, y, TEXTO_FUERTE);

    bool regresar = Boton(letras, CajaDeBoton(0, 580.0f * s), "Regresar");
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_ENTER)) regresar = true;
    return regresar;
}

// =====================================================================
//  Reglas del juego
//  Página 0: cómo se juega (texto). Página 1: las 24 líneas que ganan,
//  cada una dibujada en un tablerito con sus casillas en dorado.
// =====================================================================
const Color COLOR_MINI_MADERA = { 200, 150, 96, 255 };
const Color COLOR_MINI_DORADO = { 255, 200, 60, 255 };

// ¿La casilla (número 1-27) está en la línea?
bool EstaEnLaLinea(int casilla, const int linea[3]) {
    return casilla == linea[0] || casilla == linea[1] || casilla == linea[2];
}

// Tablerito 3x3 de un piso (0-2), con números y la línea en dorado.
// Si 'linea' es nullptr no se marca nada.
void DibujarMiniTablero(const Letras& letras, float x, float y, float lado, int piso,
                        const int* linea) {
    float casilla = lado / 3.0f;
    DrawRectangleRec(Rectangle{ x - 3, y - 3, lado + 6, lado + 6 }, COLOR_BORDE);
    for (int fila = 0; fila < 3; fila++) {
        for (int columna = 0; columna < 3; columna++) {
            int numero = piso * 9 + fila * 3 + columna + 1;
            Rectangle celda = { x + columna * casilla, y + fila * casilla, casilla, casilla };
            Color fondo = COLOR_MINI_MADERA;
            if (linea != nullptr && EstaEnLaLinea(numero, linea)) fondo = COLOR_MINI_DORADO;
            if (numero == CASILLA_BLOQUEADA + 1) fondo = Color{ 110, 68, 36, 255 };
            DrawRectangleRec(celda, fondo);
            DrawRectangleLinesEx(celda, 1.0f, COLOR_BORDE);

            std::string texto = std::to_string(numero);
            float tamanio = casilla * 0.5f;
            Color tinta = (numero == CASILLA_BLOQUEADA + 1) ? Color{ 230, 80, 60, 255 } : TEXTO_FUERTE;
            float tx = celda.x + (casilla - AnchoDeTexto(letras.normal, texto.c_str(), tamanio)) / 2.0f;
            EscribirTexto(letras.normal, texto.c_str(), tx, celda.y + (casilla - tamanio) / 2.0f, tamanio, tinta);
        }
    }
}

// Texto chico centrado debajo de un tablerito: "1 - 2 - 3"
void EtiquetaDeLinea(const Letras& letras, const int linea[3], float centroX, float y) {
    std::string texto = std::to_string(linea[0]) + "-" + std::to_string(linea[1]) + "-" +
                        std::to_string(linea[2]);
    float tamanio = 15.0f * Escala();
    EscribirTexto(letras.normal, texto.c_str(), centroX - AnchoDeTexto(letras.normal, texto.c_str(), tamanio) / 2.0f,
                  y, tamanio, TEXTO_SUAVE);
}

// Una fila de tableritos con las líneas [desde, desde + cuantas) de LINEAS
void FilaDeLineas(const Letras& letras, const char* titulo, int piso, int desde, int cuantas, float y) {
    float s = Escala();
    float lado = 72.0f * s, hueco = 12.0f * s;
    float anchoFila = cuantas * lado + (cuantas - 1) * hueco;
    float x = CentroX() - anchoFila / 2.0f;
    EscribirTexto(letras.normal, titulo, CentroX() - 330.0f * s, y, 19.0f * s, TEXTO_FUERTE);
    for (int i = 0; i < cuantas; i++) {
        float xi = x + i * (lado + hueco);
        DibujarMiniTablero(letras, xi, y + 26.0f * s, lado, piso, LINEAS[desde + i]);
        EtiquetaDeLinea(letras, LINEAS[desde + i], xi + lado / 2.0f, y + 26.0f * s + lado + 3.0f * s);
    }
}

// Las 4 líneas entre pisos: cada una son 3 tableritos (piso 1, 2 y 3)
void FilaEntrePisos(const Letras& letras, float y) {
    float s = Escala();
    float lado = 52.0f * s, hueco = 4.0f * s, separacion = 18.0f * s;
    float anchoGrupo = 3 * lado + 2 * hueco;
    float anchoFila = 4 * anchoGrupo + 3 * separacion;
    float x = CentroX() - anchoFila / 2.0f;
    EscribirTexto(letras.normal, "Entre pisos (una casilla en cada piso): 4 líneas", CentroX() - 330.0f * s, y,
                  19.0f * s, TEXTO_FUERTE);
    for (int i = 0; i < 4; i++) {
        const int* linea = LINEAS[20 + i];
        float xg = x + i * (anchoGrupo + separacion);
        for (int piso = 0; piso < 3; piso++) {
            DibujarMiniTablero(letras, xg + piso * (lado + hueco), y + 26.0f * s, lado, piso, linea);
        }
        EtiquetaDeLinea(letras, linea, xg + anchoGrupo / 2.0f, y + 26.0f * s + lado + 4.0f * s);
    }
}

void PaginaComoSeJuega(const Letras& letras) {
    float s = Escala();
    const char* renglones[] = {
        "Objetivo: poner 3 fichas tuyas en una de las 24 líneas que ganan.",
        "El tablero tiene 3 pisos de 3 x 3 = 27 casillas, numeradas del 1 al 27.",
        "La casilla 14 (el centro del piso 2) está cancelada: no se puede tirar ahí.",
        "Juegan X (negras) contra O (blancas), una ficha por turno.",
        "Una moneda decide quién abre. Contra la máquina tú eres O;",
        "     en el nivel Imposible siempre abre la máquina.",
        "Empate: se llenan las 26 casillas y nadie completó una línea.",
        "OJO: no todo \"tres en raya\" gana. Solo valen las 24 líneas del profe",
        "     (ve la página siguiente). Por ejemplo 8-17-26 o 4-13-22 NO ganan.",
        "",
        "Controles: clic en una casilla = tirar.  Al apuntar a un piso, se acerca.",
        "Arrastrar o flechas = girar.  Rueda = zoom.  N = ver números de casilla.",
        "D = ocultar / mostrar datos.  ESC = regresar al menú.",
    };
    const int CANTIDAD = sizeof(renglones) / sizeof(renglones[0]);
    float x = CentroX() - 350.0f * s;
    float y = 158.0f * s;
    for (int i = 0; i < CANTIDAD; i++) {
        Color color = (i == 7 || i == 8) ? Color{ 170, 50, 35, 255 } : TEXTO_FUERTE;
        EscribirTexto(letras.normal, renglones[i], x, y, 21.0f * s, color);
        y += 33.0f * s;
    }
}

void PaginaFormasDeGanar(const Letras& letras) {
    float s = Escala();
    // En LINEAS: 0-7 piso 1, 8-11 piso 2, 12-19 piso 3, 20-23 entre pisos
    FilaDeLineas(letras, "Piso 1 (casillas 1 a 9): 8 líneas", 0, 0, 8, 148.0f * s);
    FilaDeLineas(letras, "Piso 2 (10 a 18): solo 4 líneas, porque la 14 está cancelada", 1, 8, 4, 266.0f * s);
    FilaDeLineas(letras, "Piso 3 (19 a 27): 8 líneas", 2, 12, 8, 384.0f * s);
    FilaEntrePisos(letras, 502.0f * s);
}

bool PantallaReglas(const Letras& letras, int& pagina) {
    float s = Escala();
    FondoDecorado(false);
    EscribirCentrado(letras.normal, "Reglas del juego", 34.0f * s, 52.0f * s, TEXTO_FUERTE);

    // Pestañas
    Rectangle pestana0 = { CentroX() - 250.0f * s, 96.0f * s, 240.0f * s, 44.0f * s };
    Rectangle pestana1 = { CentroX() + 10.0f * s, 96.0f * s, 240.0f * s, 44.0f * s };
    if (BotonConTamanio(letras, pestana0, pagina == 0 ? "> Cómo se juega <" : "Cómo se juega", 22.0f * s)) pagina = 0;
    if (BotonConTamanio(letras, pestana1, pagina == 1 ? "> Formas de ganar <" : "Formas de ganar", 22.0f * s)) pagina = 1;
    if (IsKeyPressed(KEY_RIGHT) && pagina < PAGINAS_REGLAS - 1) pagina++;
    if (IsKeyPressed(KEY_LEFT) && pagina > 0) pagina--;

    if (pagina == 0) PaginaComoSeJuega(letras);
    else             PaginaFormasDeGanar(letras);

    Rectangle regresar = { CentroX() - 150.0f * s, GetScreenHeight() - 78.0f * s, 300.0f * s, 52.0f * s };
    bool salir = Boton(letras, regresar, "Regresar");
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) salir = true;
    return salir;
}

// =====================================================================
//  Moneda
//  La moneda gira sobre su eje: su ancho es |cos(ángulo)|. Cuando el
//  coseno es positivo se ve la cara X y cuando es negativo la cara O.
//  El ángulo final se escoge para que se detenga en la cara que salió,
//  y gira cada vez más lento (como una moneda de verdad).
// =====================================================================
void DibujarCaraMoneda(const Letras& letras, Vector2 centro, float radio, float ancho, Ficha cara) {
    Color relleno = (cara == FICHA_X) ? COLOR_MONEDA_X : COLOR_MONEDA_O;
    Color letra   = (cara == FICHA_X) ? COLOR_MONEDA_O : COLOR_MONEDA_X;

    DrawEllipse((int)centro.x, (int)centro.y, radio * ancho + 6.0f, radio + 6.0f, COLOR_CANTO);
    DrawEllipse((int)centro.x, (int)centro.y, radio * ancho, radio, relleno);

    if (ancho > 0.6f) {   // casi de canto no se alcanza a ver la letra
        const char* texto = (cara == FICHA_X) ? "X" : "O";
        float tamanio = radio * 1.2f;
        float x = centro.x - AnchoDeTexto(letras.normal, texto, tamanio) / 2.0f;
        EscribirTexto(letras.normal, texto, x, centro.y - tamanio / 2.0f, tamanio, letra);
    }
}

bool PantallaMoneda(const Letras& letras, float tiempo, Ficha resultado,
                    const char* textoQuienAbre) {
    float s = Escala();
    FondoDecorado(false);
    EscribirCentrado(letras.normal, "¿Quién abre?", 80.0f * s, 64.0f * s, TEXTO_FUERTE);

    float frenado = Suavizar(Avance(tiempo, 0.0f, DURACION_MONEDA));

    // 6 vueltas completas y, si salió O, media vuelta más
    float anguloFinal = 6.0f * 2.0f * PI_FLOAT + ((resultado == FICHA_O) ? PI_FLOAT : 0.0f);
    float coseno = cosf(anguloFinal * frenado);
    Ficha cara = (coseno >= 0.0f) ? FICHA_X : FICHA_O;

    // Brinca hacia arriba y cae
    float salto = sinf(PI_FLOAT * Avance(tiempo, 0.0f, DURACION_MONEDA)) * 90.0f * s;
    Vector2 centro = { CentroX(), 340.0f * s - salto };
    DibujarCaraMoneda(letras, centro, 95.0f * s, fabsf(coseno), cara);

    bool termino = (tiempo >= DURACION_MONEDA);
    if (termino) {
        EscribirCentrado(letras.normal, textoQuienAbre, 480.0f * s, 44.0f * s, TEXTO_GANADOR);
        EscribirCentrado(letras.normal, "Da clic o presiona Enter para empezar", 545.0f * s,
                         24.0f * s, TEXTO_SUAVE);
    }
    bool continuar = IsMouseButtonReleased(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_ENTER) ||
                     IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_KP_ENTER);
    return termino && continuar;
}

// =====================================================================
//  Panel durante la partida
// =====================================================================
void DibujarPanelJuego(const Letras& letras, const char* modo, const char* textoTurno,
                       int tiradas, const char* textoMarcador, bool soloTurno) {
    float s = Escala();
    if (soloTurno) {
        EscribirTexto(letras.normal, textoTurno, 20.0f * s, 16.0f * s, 28.0f * s, TEXTO_FUERTE);
        // Recordatorio casi transparente para volver a ver los datos
        Color tenue = TEXTO_FUERTE;
        tenue.a = 150;
        EscribirTexto(letras.normal, "D = mostrar datos", 20.0f * s, GetScreenHeight() - 28.0f * s,
                      15.0f * s, tenue);
        return;
    }
    EscribirTexto(letras.titulo, "GATO 3D", 20.0f * s, 8.0f * s, 44.0f * s, TEXTO_FUERTE);
    EscribirTexto(letras.normal, modo, 22.0f * s, 56.0f * s, 20.0f * s, TEXTO_SUAVE);
    EscribirTexto(letras.normal, textoTurno, 20.0f * s, 82.0f * s, 28.0f * s, TEXTO_FUERTE);
    std::string cuenta = "Tiradas: " + std::to_string(tiradas) + " / 26";
    EscribirTexto(letras.normal, cuenta.c_str(), 22.0f * s, 116.0f * s, 20.0f * s, TEXTO_SUAVE);

    // Marcador arriba a la derecha (ahí no hay tableros)
    float tamanio = 22.0f * s;
    float x = GetScreenWidth() - AnchoDeTexto(letras.normal, textoMarcador, tamanio) - 20.0f * s;
    EscribirTexto(letras.normal, textoMarcador, x, 20.0f * s, tamanio, TEXTO_FUERTE);

    const char* ayuda = "Clic en una casilla = tirar    Arrastrar = girar    Rueda = zoom    "
                        "N = números    D = ocultar datos    ESC = menú";
    // Franja crema detrás de la ayuda para que se lea sobre las montañas
    DrawRectangle(0, (int)(GetScreenHeight() - 40.0f * s), GetScreenWidth(), (int)(40.0f * s),
                  Color{ 245, 235, 215, 190 });
    EscribirTexto(letras.normal, ayuda, 20.0f * s, GetScreenHeight() - 32.0f * s, 18.0f * s, TEXTO_FUERTE);
}

// =====================================================================
//  Ventana de resultado: un panel arriba a la derecha (ahí no hay
//  tableros), para que se siga viendo la línea ganadora en dorado.
// =====================================================================
OpcionResultado PantallaResultado(const Letras& letras, const char* mensaje,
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
    EscribirTexto(letras.normal, mensaje, centro - AnchoDeTexto(letras.normal, mensaje, t1) / 2.0f,
                  panel.y + 12.0f * s, t1, TEXTO_GANADOR);
    EscribirTexto(letras.normal, textoLinea, centro - AnchoDeTexto(letras.normal, textoLinea, t2) / 2.0f,
                  panel.y + 56.0f * s, t2, TEXTO_FUERTE);
    EscribirTexto(letras.normal, textoMarcador, centro - AnchoDeTexto(letras.normal, textoMarcador, t3) / 2.0f,
                  panel.y + 84.0f * s, t3, TEXTO_SUAVE);

    float anchoBoton = (ancho - 3.0f * margen) / 2.0f;
    float altoBoton  = 56.0f * s;
    float yBoton = panel.y + alto - altoBoton - margen;
    Rectangle otraVez = { panel.x + margen, yBoton, anchoBoton, altoBoton };
    Rectangle menu    = { panel.x + 2.0f * margen + anchoBoton, yBoton, anchoBoton, altoBoton };

    OpcionResultado opcion = RESULTADO_NADA;
    if (Boton(letras, otraVez, "Otra vez (R)")) opcion = RESULTADO_OTRA_VEZ;
    if (Boton(letras, menu, "Menú (M)"))        opcion = RESULTADO_MENU;
    if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER)) opcion = RESULTADO_OTRA_VEZ;
    if (IsKeyPressed(KEY_M) || IsKeyPressed(KEY_ESCAPE)) opcion = RESULTADO_MENU;
    return opcion;
}
