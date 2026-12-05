#include "controladorbot.h"
#include <cmath>
#include <iostream>
#include <string>

void ControladorBot::executarTurno(Monstro* bot, Jogador* alvo, Mapa* mapa) {
    std::string tipoMonstro = bot->tipo();

    if (tipoMonstro == "Guerreiro") {
        estrategiaGuerreiro(bot, alvo, mapa);
    }
    else if (tipoMonstro == "Mago") {
        estrategiaMago(bot, alvo, mapa);
    }
    else if (tipoMonstro == "Chefe") {
        estrategiaChefe(bot, alvo, mapa);
    }
}

void ControladorBot::estrategiaGuerreiro(Monstro* bot, Jogador* alvo, Mapa* mapa) {
    if (estaNoAlcance(bot, alvo, bot->getAlcance())) {
        std::cout << "O Guerreiro está ao alcance e ataca!\n";
        bot->atacar(*alvo);
    } else {
        std::cout << "O Guerreiro tenta aproximar-se.\n";
        moverEmDirecaoAoAlvo(bot, alvo, mapa);
    }
}

void ControladorBot::estrategiaMago(Monstro* bot, Jogador* alvo, Mapa* mapa) {
    if (estaNoAlcance(bot, alvo, bot->getAlcance())) {
        std::cout << "O Mago lança um feitiço à distância!\n";
        bot->atacar(*alvo);
    } else {
        std::cout << "O Mago move-se para tentar entrar no alcance.\n";
        moverEmDirecaoAoAlvo(bot, alvo, mapa);
    }
}

void ControladorBot::estrategiaChefe(Monstro* bot, Jogador* alvo, Mapa* mapa) {
    bool modoDefesa = false;

    if (modoDefesa) {
        std::cout << "O Chefe assume uma postura defensiva!\n";
        bot->defender();
    } else {
        if (estaNoAlcance(bot, alvo, bot->getAlcance())) {
            std::cout << "O Chefe usa um ataque em área!\n";
            bot->atacar(*alvo);
        } else {
            moverEmDirecaoAoAlvo(bot, alvo, mapa);
        }
    }
}

bool ControladorBot::estaNoAlcance(Monstro* bot, Jogador* alvo, int alcancePermitido) {
    Posicao::Dados posBot = bot->getPosicao().obterPosicao();
    Posicao::Dados posAlvo = alvo->getPosicao().obterPosicao();

    int distanciaX = std::abs(posBot.x - posAlvo.x);
    int distanciaY = std::abs(posBot.y - posAlvo.y);

    return (distanciaX + distanciaY) <= alcancePermitido;
}

void ControladorBot::moverEmDirecaoAoAlvo(Monstro* bot, Jogador* alvo, Mapa* mapa) {
    (void)mapa; // A classe Posicao já gere o mapa atual e as colisões

    Posicao::Dados posBot = bot->getPosicao().obterPosicao();
    Posicao::Dados posAlvo = alvo->getPosicao().obterPosicao();

    int deltaX = 0;
    int deltaY = 0;

    if (posBot.x < posAlvo.x) {
        deltaX = 1;
    } else if (posBot.x > posAlvo.x) {
        deltaX = -1;
    } else if (posBot.y < posAlvo.y) {
        deltaY = 1;
    } else if (posBot.y > posAlvo.y) {
        deltaY = -1;
    }

    if (bot->getPosicao().movimentar(deltaX, deltaY, 0)) {
        Posicao::Dados novaPos = bot->getPosicao().obterPosicao();
        std::cout << "O monstro moveu-se para a posição (" << novaPos.x << ", " << novaPos.y << ").\n";
    } else {
        std::cout << "O monstro encontrou um obstáculo e não se conseguiu mover.\n";
    }
}