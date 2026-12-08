#ifndef CAMPANHA_H
#define CAMPANHA_H

#include <cstddef>
#include <memory>
#include <vector>
#include "TiposInimigo.h"

class Mapa;
class Monstro;

class Campanha {
public:
    static constexpr std::size_t QUANTIDADE_MAPAS = 13;

    Campanha();
    ~Campanha();

    Mapa* mapaInicial() const;
    Mapa* obterMapa(std::size_t indice) const;
    std::size_t quantidadeMapas() const;
    std::vector<std::unique_ptr<Monstro>> liberarMonstros();

private:
    std::vector<std::unique_ptr<Mapa>> mapas;
    std::vector<std::unique_ptr<Monstro>> monstros;

    void criarMapas();
    void configurarMapas();
    void criarInimigos();
};

#endif
