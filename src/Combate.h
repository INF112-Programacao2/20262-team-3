#ifndef COMBATE_H
#define COMBATE_H

#include <vector>
#include "Entidade.h"

class Monstro;

struct ResultadoAtaque {
    int danoCausado;
    int vidaRestanteAlvo;
    bool alvoDerrotado;
    bool inimigoDerrotado;
};

// Resultado de um ataque em area: o alvo principal vem primeiro, seguido de
// quem foi atingido pelo respingo.
struct AtingidoEmArea {
    Entidade* alvo;
    ResultadoAtaque resultado;
};

struct ResultadoArea {
    std::vector<AtingidoEmArea> atingidos;
};

class Combate {
public:
    // O respingo (dano em area fora do alvo principal) causa
    // ataque / DIVISOR_RESPINGO, ainda reduzido pela defesa de quem for atingido.
    static constexpr int DIVISOR_RESPINGO = 2;

    // Executa o ataque polimorfico e informa o resultado para a partida.
    // NAO verifica alcance (use as funcoes abaixo para isso).
    static ResultadoAtaque executarAtaque(Entidade& atacante, Entidade& alvo);

    // Distancia de Manhattan (|dx| + |dy|, em celulas; o z nao conta) entre
    // duas entidades. Retorna -1 se nao for possivel comparar: alguma esta
    // sem mapa ou elas estao em mapas diferentes.
    static int distancia(const Entidade& a, const Entidade& b);

    // true se o alvo esta a no maximo `alcance` celulas do atacante.
    // Paredes e obstaculos NAO bloqueiam o alcance (sem linha de visao).
    static bool alvoAoAlcance(const Entidade& atacante, const Entidade& alvo,
                              int alcance);

    // Como executarAtaque, mas lanca std::logic_error se o alvo estiver fora
    // do alcance (e std::invalid_argument se alcance < 0).
    static ResultadoAtaque executarAtaqueComAlcance(Entidade& atacante,
                                                    Entidade& alvo, int alcance);

    // Ataque em area: o alvo principal sofre o ataque normal do atacante
    // (polimorfico) e cada entidade de `possiveisAlvos` que esteja a no maximo
    // `raio` celulas DO ALVO PRINCIPAL sofre o respingo. Passe em
    // `possiveisAlvos` so quem pode ser atingido (ex.: o jogador, se o atacante
    // for um monstro). Mortos, o atacante e o alvo principal sao ignorados.
    // Lanca as mesmas excecoes de executarAtaqueComAlcance.
    static ResultadoArea executarAtaqueEmArea(
        Entidade& atacante, Entidade& alvoPrincipal,
        const std::vector<Entidade*>& possiveisAlvos, int alcance, int raio);

    // Ataque de um monstro usando o proprio alcance e raio de area dele
    // (getAlcance / getRaioArea). Com raio 0 atinge so o alvo. Este e o ponto
    // de entrada para o bot e para a partida.
    static ResultadoArea executarAtaqueDeMonstro(
        Monstro& atacante, Entidade& alvo,
        const std::vector<Entidade*>& possiveisAlvos);
};

#endif
