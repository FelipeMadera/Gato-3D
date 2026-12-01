// =====================================================================
//  Gato 3D - INTELIGENCIA ARTIFICIAL DEL BOT (ia.cpp)
//  Implementa los tres niveles declarados en ia.h.
// =====================================================================
#include "ia.h"
#include <cstdlib>         // std::rand
#include <unordered_map>   // memoria del nivel Difícil

// Memoria del Minimax: posición del tablero -> puntaje ya calculado
typedef std::unordered_map<unsigned long long, int> MemoriaIA;

// ---------------------------------------------------------------------
// Constantes de la IA
// ---------------------------------------------------------------------
const int INFINITO = 1000;   // mayor que cualquier puntaje posible (-1, 0, 1)

// Orden en que el Minimax revisa las casillas: primero las que están en
// más líneas (la 1 y la 27 están en 5; la 3, 5, 7, 21, 23 y 25 en 4;
// la 9 y la 19 en 3; las demás en 2). Revisar primero las mejores hace
// que la poda alfa-beta descarte mucho más rápido.
// (Índices 0-26; la prueba probar_ia.cpp verifica que el orden es correcto.)
const int ORDEN_CASILLAS[CASILLAS_JUGABLES] = {
     0, 26,                          // casillas 1 y 27
     2,  4,  6, 20, 22, 24,          // casillas 3, 5, 7, 21, 23 y 25
     8, 18,                          // casillas 9 y 19
     1,  3,  5,  7,  9, 10, 11, 12,  // las de 2 líneas
    14, 15, 16, 17, 19, 21, 23, 25
};

// =====================================================================
//  Funciones de apoyo
// =====================================================================

// Marca con true las casillas vacías que le dan la victoria a 'ficha'
// en un tiro: líneas con 2 fichas suyas y 1 casilla vacía.
void MarcarAmenazas(const Tablero& tablero, Ficha ficha, bool amenaza[TOTAL_CASILLAS]) {
    for (int i = 0; i < TOTAL_CASILLAS; i++) amenaza[i] = false;

    for (int l = 0; l < TOTAL_LINEAS; l++) {
        int propias = 0;
        int vacias = 0;
        int casillaVacia = SIN_CASILLA;
        for (int k = 0; k < 3; k++) {
            int indice = IndiceDeCasilla(LINEAS[l][k]);
            if (tablero.casillas[indice] == ficha) propias++;
            if (tablero.casillas[indice] == VACIA) {
                vacias++;
                casillaVacia = indice;
            }
        }
        if (propias == 2 && vacias == 1) amenaza[casillaVacia] = true;
    }
}

int BuscarCasillaGanadora(const Tablero& tablero, Ficha ficha) {
    bool amenaza[TOTAL_CASILLAS];
    MarcarAmenazas(tablero, ficha, amenaza);
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (amenaza[i]) return i;
    }
    return SIN_CASILLA;
}

int ContarAmenazas(const Tablero& tablero, Ficha ficha) {
    bool amenaza[TOTAL_CASILLAS];
    MarcarAmenazas(tablero, ficha, amenaza);
    int cuenta = 0;
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (amenaza[i]) cuenta++;
    }
    return cuenta;
}

int LineasDeCasilla(int indice) {
    int cuenta = 0;
    for (int l = 0; l < TOTAL_LINEAS; l++) {
        for (int k = 0; k < 3; k++) {
            if (IndiceDeCasilla(LINEAS[l][k]) == indice) cuenta++;
        }
    }
    return cuenta;
}

// Escoge al azar una de las 'cantidad' casillas de la lista
int EscogerAlAzar(const int casillas[], int cantidad) {
    if (cantidad == 0) return SIN_CASILLA;
    return casillas[std::rand() % cantidad];
}

// Cualquier casilla libre, al azar
int CasillaAlAzar(const Tablero& tablero) {
    int libres[TOTAL_CASILLAS];
    int cantidad = 0;
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (EsTiradaValida(tablero, i)) libres[cantidad++] = i;
    }
    return EscogerAlAzar(libres, cantidad);
}

// =====================================================================
//  Nivel FÁCIL
// =====================================================================
int JugadaFacil(const Tablero& tablero, Ficha bot) {
    int casilla = BuscarCasillaGanadora(tablero, bot);                  // 1. ganar
    if (casilla != SIN_CASILLA) return casilla;
    casilla = BuscarCasillaGanadora(tablero, FichaContraria(bot));      // 2. bloquear
    if (casilla != SIN_CASILLA) return casilla;
    return CasillaAlAzar(tablero);                                      // 3. al azar
}

// =====================================================================
//  Nivel MEDIO
// =====================================================================

// Casillas donde 'ficha' arma una doble amenaza (2 o más casillas para ganar)
int BuscarDoblesAmenazas(const Tablero& tablero, Ficha ficha, int casillas[]) {
    Tablero copia = tablero;
    int cantidad = 0;
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (!Tirar(copia, i, ficha)) continue;
        if (ContarAmenazas(copia, ficha) >= 2) casillas[cantidad++] = i;
        QuitarFicha(copia, i);
    }
    return cantidad;
}

// Líneas "vivas" de una casilla: las que la pasan y no tienen ficha rival
// (todavía se pueden ganar). Más líneas vivas = mejor casilla.
int LineasVivas(const Tablero& tablero, int indice, Ficha bot) {
    Ficha rival = FichaContraria(bot);
    int vivas = 0;
    for (int l = 0; l < TOTAL_LINEAS; l++) {
        bool pasaPorCasilla = false;
        bool tieneRival = false;
        for (int k = 0; k < 3; k++) {
            int i = IndiceDeCasilla(LINEAS[l][k]);
            if (i == indice) pasaPorCasilla = true;
            if (tablero.casillas[i] == rival) tieneRival = true;
        }
        if (pasaPorCasilla && !tieneRival) vivas++;
    }
    return vivas;
}

// Entre las casillas libres, las que tienen más líneas vivas
int MejorCasillaPorLineas(const Tablero& tablero, Ficha bot) {
    int mejores[TOTAL_CASILLAS];
    int cantidad = 0;
    int mejorValor = -1;
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (!EsTiradaValida(tablero, i)) continue;
        int valor = LineasVivas(tablero, i, bot);
        if (valor > mejorValor) {
            mejorValor = valor;
            cantidad = 0;
        }
        if (valor == mejorValor) mejores[cantidad++] = i;
    }
    return EscogerAlAzar(mejores, cantidad);
}

int JugadaMedio(const Tablero& tablero, Ficha bot) {
    Ficha rival = FichaContraria(bot);
    int casillas[TOTAL_CASILLAS];

    int casilla = BuscarCasillaGanadora(tablero, bot);           // 1. ganar
    if (casilla != SIN_CASILLA) return casilla;
    casilla = BuscarCasillaGanadora(tablero, rival);             // 2. bloquear
    if (casilla != SIN_CASILLA) return casilla;

    int cantidad = BuscarDoblesAmenazas(tablero, bot, casillas); // 3. armar doble amenaza
    if (cantidad > 0) return EscogerAlAzar(casillas, cantidad);

    cantidad = BuscarDoblesAmenazas(tablero, rival, casillas);   // 4. impedir la del rival
    if (cantidad > 0) return EscogerAlAzar(casillas, cantidad);

    return MejorCasillaPorLineas(tablero, bot);                  // 5. la casilla con más líneas
}

// =====================================================================
//  Nivel DIFÍCIL: Minimax (versión "negamax") con poda alfa-beta
// =====================================================================
// Puntajes: +1 = gana el que tira, -1 = pierde, 0 = empate.
//
// Negamax es Minimax escrito una sola vez: lo que es bueno para mí es
// malo para el rival, así que el puntaje del rival es el mío con el
// signo cambiado.
//
// Tres ideas lo hacen rápido (sin cambiar el resultado):
//   1. Atajos: si puedo ganar en este tiro, gano; si el rival tiene
//      2 amenazas, ya perdí (solo puedo tapar una); si tiene 1, la
//      única jugada que vale la pena es taparla.
//   2. Poda alfa-beta: deja de revisar jugadas en cuanto sabe que el
//      rival nunca permitiría llegar a esa posición.
//   3. Memoria: muchas partidas llegan a la misma posición por caminos
//      distintos (1 y luego 5 = 5 y luego 1). Cada posición analizada
//      se guarda en un mapa y no se vuelve a analizar.

// Convierte el tablero en un número único (base 3: vacía=0, X=1, O=2)
// para usarlo como llave en la memoria.
unsigned long long ClaveDelTablero(const Tablero& tablero) {
    unsigned long long clave = 0;
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        clave = clave * 3 + (unsigned long long)tablero.casillas[i];
    }
    return clave;
}

int Negamax(Tablero& tablero, Ficha turno, int alfa, int beta, MemoriaIA& memoria) {
    Ficha rival = FichaContraria(turno);

    if (BuscarCasillaGanadora(tablero, turno) != SIN_CASILLA) return 1;   // gano ya

    bool amenazaRival[TOTAL_CASILLAS];
    MarcarAmenazas(tablero, rival, amenazaRival);
    int amenazas = 0;
    int casillaAmenazada = SIN_CASILLA;
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (amenazaRival[i]) {
            amenazas++;
            casillaAmenazada = i;
        }
    }
    if (amenazas >= 2) return -1;            // el rival gana en su siguiente tiro

    unsigned long long clave = ClaveDelTablero(tablero);
    MemoriaIA::iterator guardado = memoria.find(clave);
    if (guardado != memoria.end()) return guardado->second;   // ya la conocía

    int mejor = -INFINITO;
    bool huboJugada = false;
    for (int j = 0; j < CASILLAS_JUGABLES; j++) {
        int casilla = ORDEN_CASILLAS[j];
        if (amenazas == 1 && casilla != casillaAmenazada) continue;  // obligado a tapar
        if (!Tirar(tablero, casilla, turno)) continue;

        int valor = -Negamax(tablero, rival, -beta, -alfa, memoria);
        QuitarFicha(tablero, casilla);
        huboJugada = true;

        if (valor > mejor) mejor = valor;
        if (mejor > alfa) alfa = mejor;
        if (alfa >= beta) break;     // PODA
    }
    if (!huboJugada) mejor = 0;      // tablero lleno sin ganador: empate

    memoria[clave] = mejor;
    return mejor;
}

// Revuelve una lista (algoritmo de Fisher-Yates) para que el bot no
// juegue siempre igual cuando varias jugadas son igual de buenas.
void Revolver(int lista[], int cantidad) {
    for (int i = cantidad - 1; i > 0; i--) {
        int j = std::rand() % (i + 1);
        int temporal = lista[i];
        lista[i] = lista[j];
        lista[j] = temporal;
    }
}

// Jugadas candidatas en el orden en que se van a revisar:
// primero las que arman doble amenaza (ganan más rápido) y luego las
// demás, cada grupo revuelto al azar.
int OrdenarCandidatas(const Tablero& tablero, Ficha bot, int candidatas[]) {
    int dobles[TOTAL_CASILLAS], otras[TOTAL_CASILLAS];
    int cuantasDobles = 0, cuantasOtras = 0;
    Tablero copia = tablero;
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (!Tirar(copia, i, bot)) continue;
        if (ContarAmenazas(copia, bot) >= 2) dobles[cuantasDobles++] = i;
        else otras[cuantasOtras++] = i;
        QuitarFicha(copia, i);
    }
    Revolver(dobles, cuantasDobles);
    Revolver(otras, cuantasOtras);

    int cantidad = 0;
    for (int i = 0; i < cuantasDobles; i++) candidatas[cantidad++] = dobles[i];
    for (int i = 0; i < cuantasOtras; i++)  candidatas[cantidad++] = otras[i];
    return cantidad;
}

int JugadaDificil(const Tablero& tablero, Ficha bot) {
    Ficha rival = FichaContraria(bot);

    // Ganar o tapar no necesita pensar más
    int casilla = BuscarCasillaGanadora(tablero, bot);
    if (casilla != SIN_CASILLA) return casilla;
    casilla = BuscarCasillaGanadora(tablero, rival);
    if (casilla != SIN_CASILLA) return casilla;

    int candidatas[TOTAL_CASILLAS];
    int cantidad = OrdenarCandidatas(tablero, bot, candidatas);

    // Imaginar la partida hasta el final con cada candidata.
    // La primera que gane se juega de inmediato.
    Tablero copia = tablero;
    MemoriaIA memoria;
    int empates[TOTAL_CASILLAS];
    int cuantosEmpates = 0;
    for (int c = 0; c < cantidad; c++) {
        casilla = candidatas[c];
        Tirar(copia, casilla, bot);
        // Ventana -1..1: el puntaje que regresa siempre es exacto
        int valor = -Negamax(copia, rival, -1, 1, memoria);
        QuitarFicha(copia, casilla);

        if (valor == 1) return casilla;                    // jugada ganadora
        if (valor == 0) empates[cuantosEmpates++] = casilla;
    }

    // Personalidad cuando no puede ganar:
    //  - busca el empate;
    //  - si pierde con cualquier jugada (el rival jugó perfecto), resiste
    //    como el nivel Medio: tapa, evita dobles amenazas y alarga la partida.
    if (cuantosEmpates > 0) return EscogerAlAzar(empates, cuantosEmpates);
    return JugadaMedio(tablero, bot);
}

// =====================================================================
//  Punto de entrada
// =====================================================================
int ElegirJugada(const Tablero& tablero, Ficha fichaBot, NivelBot nivel) {
    if (nivel == BOT_FACIL) return JugadaFacil(tablero, fichaBot);
    if (nivel == BOT_MEDIO) return JugadaMedio(tablero, fichaBot);
    return JugadaDificil(tablero, fichaBot);
}

bool ConservaLaVictoria(const Tablero& tablero, Ficha fichaBot, int casilla) {
    Tablero copia = tablero;
    if (!Tirar(copia, casilla, fichaBot)) return false;
    // Si con esa tirada se acaba la partida, solo sirve si el bot ganó
    int linea;
    Resultado resultado = EstadoDelJuego(copia, linea);
    if (resultado != EN_JUEGO) return resultado == ((fichaBot == FICHA_X) ? GANA_X : GANA_O);
    MemoriaIA memoria;
    // Turno del rival: si para él vale -1, para el bot vale +1 (gana)
    return Negamax(copia, FichaContraria(fichaBot), -1, 1, memoria) == -1;
}
