#include "posicao.h"

#include <iostream>
#include <stdexcept>

static long long valorAbsoluto(long long valor) {
    return valor < 0 ? -valor : valor;
}

Posicao::Posicao(Mapa* mapa, int x, int y, int z)
    : x(x), y(y), z(z), mapaAtual(mapa), indiceEntidadeMapa(-1) {
    if (mapaAtual != nullptr) {
        indiceEntidadeMapa = mapaAtual->registrarEntidade(x, y, z);
        if (indiceEntidadeMapa < 0) {
            throw std::runtime_error("Posicao inicial ocupada ou bloqueada");
        }
    }
}

Posicao::~Posicao() {
    liberarCelula();
}

void Posicao::liberarCelula() {
    if (mapaAtual != nullptr) {
        mapaAtual->removerEntidade(indiceEntidadeMapa);
        indiceEntidadeMapa = -1;
    }
}

bool Posicao::ocuparCelula() {
    if (mapaAtual == nullptr || indiceEntidadeMapa >= 0) return true;
    indiceEntidadeMapa = mapaAtual->registrarEntidade(x, y, z);
    return indiceEntidadeMapa >= 0;
}

bool Posicao::movimentar(int deltaX, int deltaY, int deltaZ,
                         bool ativarPassagem) {
    if (deltaX == 0 && deltaY == 0 && deltaZ == 0) {
        Mapa::Passagem passagemAtiva;
        if (ativarPassagem && mapaAtual != nullptr &&
            mapaAtual->verificarPassagens(x, y, passagemAtiva) &&
            passagemAtiva.mapaDestino != nullptr) {
            if (!definirMapa(passagemAtiva.mapaDestino, passagemAtiva.destinoX,
                             passagemAtiva.destinoY, passagemAtiva.destinoZ)) {
                std::cout << "[Colisao] Passagem bloqueada por obstaculo ou entidade!\n";
                return false;
            }
            std::cout << "[Passagem] Transicao ativada para: "
                      << mapaAtual->obterNome() << "\n";
        }
        return true;
    }

    const long long origemX = x;
    const long long origemY = y;
    const long long origemZ = z;
    const long long deslocamentoX = deltaX;
    const long long deslocamentoY = deltaY;
    const long long deslocamentoZ = deltaZ;
    const long long passosX = valorAbsoluto(deslocamentoX);
    const long long passosY = valorAbsoluto(deslocamentoY);
    const long long passosZ = valorAbsoluto(deslocamentoZ);
    const long long quantidadePassos =
        (passosX > passosY ? (passosX > passosZ ? passosX : passosZ)
                           : (passosY > passosZ ? passosY : passosZ));
    int proximoX = x;
    int proximoY = y;
    int proximoZ = z;

    for (long long passo = 1; passo <= quantidadePassos; ++passo) {
        const long long proximoXLong = origemX + deslocamentoX * passo / quantidadePassos;
        const long long proximoYLong = origemY + deslocamentoY * passo / quantidadePassos;
        const long long proximoZLong = origemZ + deslocamentoZ * passo / quantidadePassos;
        const long long maximo = static_cast<long long>((~0u) >> 1);
        const long long minimo = -maximo - 1;
        if (proximoXLong < minimo || proximoXLong > maximo ||
            proximoYLong < minimo || proximoYLong > maximo ||
            proximoZLong < minimo || proximoZLong > maximo) {
            return false;
        }

        const int candidatoX = static_cast<int>(proximoXLong);
        const int candidatoY = static_cast<int>(proximoYLong);
        const int candidatoZ = static_cast<int>(proximoZLong);
        const bool avancouX = candidatoX != proximoX;
        const bool avancouY = candidatoY != proximoY;
        bool colidiuNaDiagonal = false;

        if (mapaAtual != nullptr && avancouX && avancouY) {
            colidiuNaDiagonal =
                mapaAtual->verificarColisao(candidatoX, proximoY) ||
                mapaAtual->verificarColisao(proximoX, candidatoY) ||
                mapaAtual->verificarColisaoEntidade(candidatoX, proximoY, proximoZ,
                                                    indiceEntidadeMapa) ||
                mapaAtual->verificarColisaoEntidade(proximoX, candidatoY, proximoZ,
                                                    indiceEntidadeMapa);
        }

        if (mapaAtual != nullptr &&
            (colidiuNaDiagonal || mapaAtual->verificarColisao(candidatoX, candidatoY) ||
             mapaAtual->verificarColisaoEntidade(candidatoX, candidatoY, candidatoZ,
                                                 indiceEntidadeMapa))) {
            std::cout << "[Colisao] Movimento bloqueado por obstaculo ou entidade!\n";
            return false;
        }

        Mapa::Passagem passagemAtiva;
        if (!ativarPassagem && mapaAtual != nullptr &&
            mapaAtual->verificarPassagens(candidatoX, candidatoY, passagemAtiva) &&
            passagemAtiva.mapaDestino != nullptr) {
            return false;
        }

        proximoX = candidatoX;
        proximoY = candidatoY;
        proximoZ = candidatoZ;

        if (ativarPassagem && mapaAtual != nullptr &&
            mapaAtual->verificarPassagens(proximoX, proximoY, passagemAtiva) &&
            passagemAtiva.mapaDestino != nullptr) {
            if (!definirMapa(passagemAtiva.mapaDestino, passagemAtiva.destinoX,
                             passagemAtiva.destinoY, passagemAtiva.destinoZ)) {
                std::cout << "[Colisao] Passagem bloqueada por obstaculo ou entidade!\n";
                return false;
            }
            std::cout << "[Passagem] Transicao ativada para: "
                      << mapaAtual->obterNome() << "\n";
            return true;
        }
    }

    x = proximoX;
    y = proximoY;
    z = proximoZ;
    if (mapaAtual != nullptr) {
        mapaAtual->atualizarEntidade(indiceEntidadeMapa, x, y, z);
    }

    return true;
}

bool Posicao::definirMapa(Mapa* novoMapa, int novoX, int novoY, int novoZ) {
    if (novoMapa == mapaAtual) {
        if (novoMapa != nullptr &&
            (novoMapa->verificarColisao(novoX, novoY) ||
             novoMapa->verificarColisaoEntidade(novoX, novoY, novoZ,
                                                indiceEntidadeMapa))) {
            return false;
        }
        x = novoX;
        y = novoY;
        z = novoZ;
        if (mapaAtual != nullptr && indiceEntidadeMapa >= 0) {
            mapaAtual->atualizarEntidade(indiceEntidadeMapa, x, y, z);
        } else if (!ocuparCelula()) {
            return false;
        }
        return true;
    }

    const int novoIndice =
        novoMapa != nullptr ? novoMapa->registrarEntidade(novoX, novoY, novoZ) : -1;
    if (novoMapa != nullptr && novoIndice < 0) return false;

    if (mapaAtual != nullptr) {
        mapaAtual->removerEntidade(indiceEntidadeMapa);
    }
    mapaAtual = novoMapa;
    x = novoX;
    y = novoY;
    z = novoZ;
    indiceEntidadeMapa = novoIndice;
    return true;
}

Posicao::Dados Posicao::obterPosicao() const {
    return {x, y, z, mapaAtual};
}
