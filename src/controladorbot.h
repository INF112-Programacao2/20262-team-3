#ifndef CONTROLADOR_BOT_H
#define CONTROLADOR_BOT_H

#include "Monstro.h"
#include "Jogador.h"
#include "MapaGrid.h"

class ControladorBot {
public:
    // Avalia o estado e comanda o monstro a agir no turno
    static void executarTurno(Monstro* bot, Jogador* alvo, MapaGrid* mapa);

private:
    // Comportamentos específicos definidos no escopo do trabalho
    static void estrategiaGuerreiro(Monstro* bot, Jogador* alvo, MapaGrid* mapa);
    static void estrategiaMago(Monstro* bot, Jogador* alvo, MapaGrid* mapa);
    static void estrategiaChefe(Monstro* bot, Jogador* alvo, MapaGrid* mapa);

    // Funções utilitárias de auxílio
    static bool estaNoAlcance(Monstro* bot, Jogador* alvo);
    static void moverEmDirecaoAoAlvo(Monstro* bot, Jogador* alvo, MapaGrid* mapa);
};

#endif