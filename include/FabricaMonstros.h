#ifndef FABRICA_MONSTROS_H
#define FABRICA_MONSTROS_H

#include <memory>
#include <vector>
#include "Monstro.h"
#include "TiposInimigo.h"

// Qual classe de comportamento implementa cada inimigo.
enum class Arquetipo {
    Guerreiro,   // corpo a corpo
    Arqueiro,    // a distancia, fisico
    Mago,        // a distancia, magico (ignora metade da defesa), area opcional
    Cultista,    // mago que invoca mortos-vivos
    Chefe,       // ataque forte + postura defensiva
    ChefeMago    // Chefe com ataque magico, alcance e area (Arquimago do Mal)
};

// Uma linha da tabela de inimigos. Para ajustar o equilibrio do jogo basta
// mudar os numeros em FabricaMonstros.cpp. Valores provisorios.
struct DadosInimigo {
    TipoInimigo tipo;
    const char* nome;
    Bioma bioma;
    Arquetipo arquetipo;
    int vida;
    int ataque;
    int defesa;
    int alcance;
    int raioArea;
    bool elite;   // subchefe: informacao para a partida/log
};

class FabricaMonstros {
public:
    // Dados do inimigo. Lanca std::invalid_argument se o tipo nao estiver na tabela.
    static const DadosInimigo& dados(TipoInimigo tipo);

    // Todos os tipos de inimigo que aparecem em um mapa.
    static std::vector<TipoInimigo> doBioma(Bioma bioma);

    // Cria o inimigo ja posicionado no mapa. O chamador e o dono do objeto
    // (unique_ptr); a Posicao do monstro libera a celula quando ele e destruido.
    // Lanca std::runtime_error se a celula estiver ocupada ou for obstaculo.
    static std::unique_ptr<Monstro> criar(TipoInimigo tipo, Mapa* mapa,
                                          int x, int y, int z,
                                          bool permitirOutroBioma = false);
};

#endif
