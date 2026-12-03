#include "controladorbot.h"
#include <cmath> 
#include <iostream>


void ControladorBot::executarTurno(Monstro* bot, Jogador* alvo, MapaGrid* mapa) {
    // Identifica o tipo de monstro e reencaminha para a estratégia correta
    // Assumimos que o monstro tem um método getTipo() ou usamos RTTI (dynamic_cast)
    // Exemplo usando dynamic_cast para identificar a classe filha:
    if (dynamic_cast<Guerreiro*>(bot)) {
        estrategiaGuerreiro(bot, alvo, mapa);
    } 
    else if (dynamic_cast<Mago*>(bot)) {
        estrategiaMago(bot, alvo, mapa);
    } 
    else if (dynamic_cast<Chefe*>(bot)) {
        estrategiaChefe(bot, alvo, mapa);
    }
}


void ControladorBot::estrategiaGuerreiro(Monstro* bot, Jogador* alvo, MapaGrid* mapa) {
    // Guerreiro prioriza a aproximação. O seu alcance é sempre 1 (corpo-a-corpo).
    if (estaNoAlcance(bot, alvo, 1)) {
        std::cout << "O Guerreiro está ao alcance e ataca!\n";
        bot->atacar(alvo);
    } else {
        std::cout << "O Guerreiro tenta aproximar-se.\n";
        moverEmDirecaoAoAlvo(bot, alvo, mapa);
    }
}

void ControladorBot::estrategiaMago(Monstro* bot, Jogador* alvo, MapaGrid* mapa) {
    // O Mago tenta respeitar o seu alcance (ex: 3 células de distância).
    int alcance = 3; // Valor de exemplo, substituir por: dynamic_cast<Mago*>(bot)->getAlcanceMagico();
    
    if (estaNoAlcance(bot, alvo, alcance)) {
        std::cout << "O Mago lança um feitiço à distância!\n";
        bot->atacar(alvo);
    } else {
        std::cout << "O Mago move-se para tentar entrar no alcance.\n";
        moverEmDirecaoAoAlvo(bot, alvo, mapa);
    }
}

void ControladorBot::estrategiaChefe(Monstro* bot, Jogador* alvo, MapaGrid* mapa) {
    // O Chefe alterna entre ataque forte e defesa, dependendo da sua fase
    
    bool modoDefesa = false; // Exemplo estático; precisará ler o estado real do Chefe
    
    if (modoDefesa) {
        std::cout << "O Chefe assume uma postura defensiva e invoca esbirros!\n";
        // dynamic_cast<Chefe*>(bot)->invocarEsbirro();
    } else {
        if (estaNoAlcance(bot, alvo, 2)) {
            std::cout << "O Chefe usa um ataque em área!\n";
            bot->atacar(alvo); // Pode ser adaptado para ataqueEmArea()
        } else {
            moverEmDirecaoAoAlvo(bot, alvo, mapa);
        }
    }
}

bool ControladorBot::estaNoAlcance(Monstro* bot, Jogador* alvo, int alcancePermitido) {
    // Cálculo de Distância de Manhattan (Grid)
    int distanciaX = std::abs(bot->getPosicaoX() - alvo->getPosicaoX());
    int distanciaY = std::abs(bot->getPosicaoY() - alvo->getPosicaoY());
    
    int distanciaTotal = distanciaX + distanciaY;
    
    return distanciaTotal <= alcancePermitido;
}

void ControladorBot::moverEmDirecaoAoAlvo(Monstro* bot, Jogador* alvo, MapaGrid* mapa) {
    int posX = bot->getPosicaoX();
    int posY = bot->getPosicaoY();
    int alvoX = alvo->getPosicaoX();
    int alvoY = alvo->getPosicaoY();
    
    int novaPosX = posX;
    int novaPosY = posY;
    
    // Tenta mover no eixo X primeiro
    if (posX < alvoX) {
        novaPosX++;
    } else if (posX > alvoX) {
        novaPosX--;
    }
    // Se o eixo X já estiver alinhado, tenta o eixo Y
    else if (posY < alvoY) {
        novaPosY++;
    } else if (posY > alvoY) {
        novaPosY--;
    }
    
    
    if (mapa->validarMovimento(novaPosX, novaPosY)) {
        bot->setPosicao(novaPosX, novaPosY);
        std::cout << "O monstro moveu-se para a posição (" << novaPosX << ", " << novaPosY << ").\n";
    } else {
        std::cout << "O monstro encontrou um obstáculo e não se conseguiu mover.\n";
        
    }
}