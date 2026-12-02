// =====================================================================
//  Gato 3D - NIVEL IMPOSIBLE: EL PLAN DE LUIS (ia_luis.cpp)
//  Ver la explicación y la lista de correcciones en ia_luis.h.
//
//  Cómo se pasa del arreglo de Luis a las casillas del profe:
//    gato[piso][fila][columna]  <->  índice = piso*9 + fila*3 + columna
//    (casilla del profe = índice + 1; gato[1][1][1] es la casilla 14)
// =====================================================================
#include "ia_luis.h"
#include "ia.h"
#include <cstdlib>   // std::rand

const int VACIA_LUIS     = 0;
const int BLOQUEADA_LUIS = 5;   // así marcaba Luis la casilla 14

// =====================================================================
//  Conexión entre el plan y el motor
// =====================================================================
void PlanLuis::Reiniciar() {
    player1 = 1;
    player2 = 2;
    x = 0;
    xtem = 0;
    jugada = 0;
    juego = 0;
    ataque1 = false;
    ataque2 = false;
    alternativa = false;
    remate = false;
    play = true;
    fichaBot = FICHA_X;
    ReiniciarTablero(tableroActual);
}

void PlanLuis::PonerEnGato(int indice, int valor) {
    gato[indice / 9][(indice / 3) % 3][indice % 3] = valor;
}

// Pasa el tablero del motor al arreglo de Luis
void PlanLuis::CopiarTablero(const Tablero& tablero) {
    tableroActual = tablero;
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        int valor = VACIA_LUIS;
        if (tablero.casillas[i] == fichaBot) valor = player2;
        else if (tablero.casillas[i] != VACIA) valor = player1;
        PonerEnGato(i, valor);
    }
    PonerEnGato(CASILLA_BLOQUEADA, BLOQUEADA_LUIS);
}

// Compara el arreglo con el tablero para saber dónde tiró el plan.
// Si no tiró en exactamente UNA casilla vacía, regresa SIN_CASILLA.
int PlanLuis::CasillaQuePuso(const Tablero& tablero) {
    int encontrada = SIN_CASILLA;
    int nuevas = 0;
    for (int i = 0; i < TOTAL_CASILLAS; i++) {
        if (i == CASILLA_BLOQUEADA) continue;
        int valor = gato[i / 9][(i / 3) % 3][i % 3];
        bool estabaVacia = (tablero.casillas[i] == VACIA);
        if (estabaVacia && valor == player2) {
            nuevas++;
            encontrada = i;
        }
        if (!estabaVacia && valor == VACIA_LUIS) return SIN_CASILLA;   // borró una ficha
    }
    if (nuevas != 1) return SIN_CASILLA;
    return encontrada;
}

int PlanLuis::Jugar(const Tablero& tablero, Ficha bot) {
    fichaBot = bot;
    CopiarTablero(tablero);
    juego++;
    ia_definitiva();
    return CasillaQuePuso(tablero);
}

int JugadaImposible(const Tablero& tablero, Ficha fichaBot, PlanLuis& plan) {
    int idea = plan.Jugar(tablero, fichaBot);
    // La apertura de Luis (11 o 17) ya está comprobada; desde la segunda
    // jugada, el Minimax revisa que la idea siga asegurando la victoria.
    if (idea != SIN_CASILLA && tablero.tiradas == 0) return idea;
    if (idea != SIN_CASILLA && ConservaLaVictoria(tablero, fichaBot, idea)) return idea;
    return ElegirJugada(tablero, fichaBot, BOT_DIFICIL);   // red de seguridad
}

// =====================================================================
//  CORREGIDO: inspeccion()   (Luis, lee esto)
//  Tu versión comparaba con peligro1, pero esa variable nunca se
//  calculaba, así que NUNCA tapaba; y contaba la casilla 14 como ficha
//  del humano. La dejé haciendo lo que querías, en este orden:
//    1. si el bot puede completar una de las 24 líneas, gana;
//    2. si el humano está a punto de completar una, la tapa;
//    3. si no, play = true para que siga la ruta de tu plan.
// =====================================================================
void PlanLuis::inspeccion() {
    int gana = BuscarCasillaGanadora(tableroActual, fichaBot);
    if (gana != SIN_CASILLA) {
        PonerEnGato(gana, player2);
        play = false;
        return;
    }
    int tapa = BuscarCasillaGanadora(tableroActual, FichaContraria(fichaBot));
    if (tapa != SIN_CASILLA) {
        PonerEnGato(tapa, player2);
        play = false;
        return;
    }
    play = true;
}

// =====================================================================
//  Rutas de tu plan, Luis (tu código; lo que cambié dice CORREGIDO)
// =====================================================================
void PlanLuis::jugada1_centro() {
    jugada=1;
    if (ataque1==false) {
        gato[1][x][x]=player2;
        ataque1=true;
        return;
    }
    else if (ataque2==false) {
        gato[1][1][x]=player2;
        ataque2=true;
        return;
    }
    else {
        gato[x][x][x]=player2;
        return;
    }
}

void PlanLuis::jugada4_arista() {
    jugada=4;
    // CORREGIDO: quité tu srand de aquí; ahora va una sola vez en main.cpp
    int random , tem1=0 , tem2=0;
    if (alternativa==false) {
        for (int i=0; i<3; i++) {
            for (int j=0; j<3; j++) {
                for (int z=0; z<3; z++) {
                    if (gato[i][j][z]==player1) {
                        if (i==1) {
                            ataque1=true;
                            xtem=(std::rand()%2)*2;
                        }
                        else if ((j+z)%2==0) {
                            ataque1=true;
                            xtem=i;
                        }
                        else {
                            ataque2=true;
                            xtem=i;
                        }
                        gato[xtem][x][xtem]=player2;
                        alternativa=true;
                        return;
                    }
                }
            }
        }
    }
    else if (remate==false) {
        if (ataque1==true) {
            random=(std::rand()%2)*2;
            for (int i=0; i<3; i+=2) {   // CORREGIDO: tenías i<2 y solo revisaba la esquina 0
                if (gato[xtem][random][i]==0) {
                    gato[xtem][random][i]=player2;
                    remate=true;
                    return;
                }
            }
            if (random==0) {
                random=2;
            }
            else {
                random=0;
            }
            for (int i=0; i<3; i+=2) {   // CORREGIDO: tenías i<2 y solo revisaba la esquina 0
                if (gato[xtem][random][i]==0) {
                    gato[xtem][random][i]=player2;
                    remate=true;
                    return;
                }
            }
        }
        else if (ataque2==true) {
            for (int i=0; i<3; i+=2) {
                if (gato[xtem][i][1]==player1) {
                    if (xtem==0) {
                        if (x==0) {
                            gato[xtem][2-x][x]=player2;
                            remate=true;
                            return;
                        }
                        else {
                            gato[xtem][2-x][2-x]=player2;
                            remate=true;
                            return;
                        }
                    }
                    else {
                        gato[xtem][xtem][xtem]=player2;
                        remate=true;
                        return;
                    }
                }
                else if (gato[xtem][1][i]==player1) {
                    if (xtem==0) {
                        if (x==0) {
                            gato[xtem][x][2-x]=player2;
                            remate=true;
                            return;
                        }
                        else {
                            gato[xtem][x][x]=player2;
                            remate=true;
                            return;
                        }
                    }
                    else {
                        gato[xtem][x][x]=player2;
                        remate=true;
                        return;
                    }
                }
            }
        }
    }
    else {
        if (ataque1==true) {
            for (int i=0; i<3; i+=2) {
                for (int j=0; j<3; j+=2) {
                    if (gato[xtem][i][j]==0) {
                        gato[xtem][i][j]=player2;
                        return;
                    }
                }
            }
        }
        else if (ataque2==true) {
            for (int j=0; j<3; j+=2) {
                if (gato[xtem][j][1]==0) {
                    tem1=j;
                }
                if (gato[xtem][1][j]==0) {
                    tem2=j;
                }
            }
            gato[xtem][tem1][tem2]=player2;
            return;
        }
    }
}

void PlanLuis::jugada3_esquinado() {
    jugada=3;
    // CORREGIDO: quité tu srand de aquí; ahora va una sola vez en main.cpp
    int random;
    if (gato[2-x][2-x][x]==player1 && ataque1==false) {
        gato[1][x][x]=player2;
        ataque1=true;
        return;
    }
    else if (ataque1==false) {
        jugada4_arista();
    }
    else if (ataque1==true && alternativa==false) {
        gato[1][1][x]=player2;
        alternativa=true;
        return;
    }
    else if (alternativa==true && remate==false) {
        if (ataque1==true) {
            gato[2-x][x][2-x]=player2;
            remate=true;
            xtem=1;
            return;
        }
    }
    else if (remate==true && xtem==1) {
        if (ataque1==true ) {
            random=(std::rand()%2)*2;
            xtem=2-random;
            gato[2-x][random][random]=player2;
            return;
        }
    }
    else {
        gato[2-x][xtem][xtem]=player2;
        return;
    }
}

void PlanLuis::jugada2_esquina() {
    jugada=2;
    if (alternativa==false) {
        for (int i=0; i<3; i+=2) {
            if (gato[i][x][i]==player1) {
                xtem=i;
                gato[1][x][2-x]=player2;
                alternativa=true;
                return;
            }
        }
        jugada3_esquinado();
    }
    else if (ataque1==false) {
        gato[1][1][2-x]=player2;
        ataque1=true;
        return;
    }
    else if (ataque2==false) {
        gato[xtem][xtem][2-x]=player2;
        ataque2=true;
        return;
    }
    else if (remate==false) {
        gato[xtem][2-xtem][x]=player2;
        remate=true;
        return;
    }
    else {
        gato[xtem][2-x][2-xtem]=player2;
        return;
    }
}

void PlanLuis::ia_definitiva() {
    // CORREGIDO: quité tu srand de aquí; ahora va una sola vez en main.cpp
    if (juego==1) {
        x=(std::rand()%2)*2;
        gato[1][x][1]=player2;
        return;
    }
    else if (juego==2) {
        if (gato[0][1][1]==player1 || gato[2][1][1]==player1) {
            jugada1_centro();
            jugada=1;
            return;
        }
        else {
            for (int i=0; i<3; i+=2) {
                for (int j=0; j<3; j+=2) {
                    for (int z=0; z<3; z+=2) {
                        if (gato[i][j][z]==player1) {
                            jugada2_esquina();
                            return;
                        }
                    }
                }
            }
            jugada4_arista();
            return;
        }
    }
    else {
        inspeccion();
        if (play==true) {
            switch (jugada) {
                case 1 : jugada1_centro(); break;
                case 2 : jugada2_esquina(); break;
                case 3 : jugada3_esquinado(); break;
                case 4 : jugada4_arista(); break;
            }
        }
    }
    return;
}
