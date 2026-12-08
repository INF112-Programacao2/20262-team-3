#include "controladorbot.h"
#include <cstdlib>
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

    if (posBot.mapa == nullptr || posBot.mapa != posAlvo.mapa) {
        return false;
    }

    const long long distanciaX =
        std::llabs(static_cast<long long>(posBot.x) - posAlvo.x);
    const long long distanciaY =
        std::llabs(static_cast<long long>(posBot.y) - posAlvo.y);
    return distanciaX + distanciaY <= alcancePermitido;
}

void ControladorBot::moverEmDirecaoAoAlvo(Monstro* bot, Jogador* alvo, Mapa* mapa) {
    Posicao::Dados posBot = bot->getPosicao().obterPosicao();
    Posicao::Dados posAlvo = alvo->getPosicao().obterPosicao();
    if (posBot.mapa == nullptr || posBot.mapa != posAlvo.mapa ||
        (mapa != nullptr && mapa != posBot.mapa)) return;
    Mapa* mapaDaPosicao = posBot.mapa;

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

    if (mapaDaPosicao->possuiBuracoFolhas(posBot.x + deltaX, posBot.y + deltaY)) {
        if (deltaX != 0 && posBot.y != posAlvo.y) {
            deltaX = 0;
            deltaY = posAlvo.y > posBot.y ? 1 : -1;
        } else if (deltaY != 0 && posBot.x != posAlvo.x) {
            deltaY = 0;
            deltaX = posAlvo.x > posBot.x ? 1 : -1;
        } else {
            std::cout << "O monstro evita um buraco e aguarda.\n";
            return;
        }
    }

    if (mapaDaPosicao->possuiBuracoFolhas(posBot.x + deltaX, posBot.y + deltaY)) {
        std::cout << "O monstro evita um buraco e aguarda.\n";
        return;
    }

    if (bot->getPosicao().movimentar(deltaX, deltaY, 0, false)) {
        Posicao::Dados novaPos = bot->getPosicao().obterPosicao();
        std::cout << "O monstro moveu-se para a posição (" << novaPos.x << ", " << novaPos.y << ").\n";
    } else {
        std::cout << "O monstro encontrou um obstáculo e não se conseguiu mover.\n";
    }
}