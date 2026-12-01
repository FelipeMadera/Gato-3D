// =====================================================================
//  Gato 3D - TEXTOS CON ACENTOS (texto.cpp)
// =====================================================================
#include "texto.h"
#include <string>
#include <vector>

// Tamaño al que se "dibujan" las letras dentro de la fuente. Grande para
// que se vean nítidas; al escribir más chico se reducen suavemente.
const int TAMANIO_BASE = 64;
const int TAMANIO_TITULO = 160;

// Separación extra entre letras
const float ESPACIADO = 1.0f;

// Letras especiales del español (además de las normales del teclado)
const char* LETRAS_ESPANIOL = "áéíóúÁÉÍÓÚñÑüÜ¿¡°";

// Busca assets/<nombre> junto al .exe y, si no, en la carpeta desde
// donde se corrió el juego (así sirve desde VS Code y Dev-C++).
std::string BuscarArchivoFuente(const char* nombre) {
    std::string relativo = std::string("assets/") + nombre;
    std::string junto = std::string(GetApplicationDirectory()) + relativo;
    if (FileExists(junto.c_str())) return junto;
    if (FileExists(relativo.c_str())) return relativo;
    return "";
}

// Lista de "códigos" de cada letra que queremos dentro de la fuente:
// del espacio (32) a la tilde ~ (126) y luego las del español.
std::vector<int> LetrasQueSeOcupan() {
    std::vector<int> codigos;
    for (int c = 32; c <= 126; c++) codigos.push_back(c);

    int cantidad = 0;
    int* especiales = LoadCodepoints(LETRAS_ESPANIOL, &cantidad);
    for (int i = 0; i < cantidad; i++) codigos.push_back(especiales[i]);
    UnloadCodepoints(especiales);
    return codigos;
}

// Carga un archivo de letra con las letras normales y las del español.
// Si no existe o falla, regresa la letra de raylib.
Font CargarArchivoDeLetra(const char* nombre, int tamanio) {
    std::string archivo = BuscarArchivoFuente(nombre);
    if (archivo.empty()) return GetFontDefault();

    std::vector<int> codigos = LetrasQueSeOcupan();
    Font fuente = LoadFontEx(archivo.c_str(), tamanio, codigos.data(), (int)codigos.size());
    if (fuente.texture.id == 0) return GetFontDefault();

    // Filtro suave para que las letras chicas no se vean pixeleadas
    SetTextureFilter(fuente.texture, TEXTURE_FILTER_BILINEAR);
    return fuente;
}

Letras CargarLetras() {
    Letras letras;
    letras.normal = CargarArchivoDeLetra("DejaVuSans.ttf", TAMANIO_BASE);
    letras.titulo = CargarArchivoDeLetra("MaShanZheng.ttf", TAMANIO_TITULO);  // más grande: se ve en pantalla completa
    // Si no está la letra de pincel, el título usa la normal
    if (letras.titulo.texture.id == GetFontDefault().texture.id) letras.titulo = letras.normal;
    return letras;
}

void LiberarUna(Font& fuente) {
    // La letra por defecto la libera raylib sola; no hay que tocarla
    if (fuente.texture.id != GetFontDefault().texture.id) UnloadFont(fuente);
}

void LiberarLetras(Letras& letras) {
    if (letras.titulo.texture.id != letras.normal.texture.id) LiberarUna(letras.titulo);
    LiberarUna(letras.normal);
}

void EscribirTexto(const Font& fuente, const char* texto, float x, float y,
                   float tamanio, Color color) {
    DrawTextEx(fuente, texto, Vector2{ x, y }, tamanio, ESPACIADO, color);
}

float AnchoDeTexto(const Font& fuente, const char* texto, float tamanio) {
    return MeasureTextEx(fuente, texto, tamanio, ESPACIADO).x;
}

void EscribirCentrado(const Font& fuente, const char* texto, float y,
                      float tamanio, Color color) {
    float x = (GetScreenWidth() - AnchoDeTexto(fuente, texto, tamanio)) / 2.0f;
    EscribirTexto(fuente, texto, x, y, tamanio, color);
}
