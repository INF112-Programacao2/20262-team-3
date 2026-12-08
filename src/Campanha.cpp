#include "Campanha.h"

#include <array>
#include <stdexcept>
#include <string>
#include <utility>
#include "FabricaMonstros.h"
#include "mapa.h"
#include "item.h"

namespace {

const char* NOMES_MAPAS[Campanha::QUANTIDADE_MAPAS] = {
    "Floresta - Clareira", "Floresta - Trilha", "Floresta - Pantano",
    "Floresta - Covil do Chefe", "Ruinas - Entrada", "Ruinas - Galeria",
    "Ruinas - Alquimia", "Ruinas - Covil do Lider", "Castelo - Patio",
    "Castelo - Alojamento", "Castelo - Capela", "Castelo - Torre",
    "Camara do Arquimago"
};

const Bioma BIOMAS_MAPAS[Campanha::QUANTIDADE_MAPAS] = {
    Bioma::Floresta, Bioma::Floresta, Bioma::Floresta, Bioma::Floresta,
    Bioma::Ruinas, Bioma::Ruinas, Bioma::Ruinas, Bioma::Ruinas,
    Bioma::Castelo, Bioma::Castelo, Bioma::Castelo, Bioma::Castelo,
    Bioma::ChefeFinal
};

struct ConfiguracaoTerreno {
    Mapa::Obstaculo obstaculos[3];
};

const ConfiguracaoTerreno TERRENOS[Campanha::QUANTIDADE_MAPAS] = {
    {{{3, 5, 3, 3}, {7, 8, 6, 6}, {4, 4, 8, 8}}},
    {{{5, 5, 2, 5}, {8, 8, 4, 4}, {2, 3, 7, 7}}},
    {{{3, 3, 2, 4}, {7, 8, 3, 3}, {4, 5, 7, 7}}},
    {{{6, 6, 2, 6}, {8, 9, 4, 4}, {3, 4, 6, 6}}},
    {{{3, 4, 3, 3}, {6, 7, 5, 5}, {2, 2, 8, 9}}},
    {{{5, 5, 2, 5}, {7, 8, 5, 5}, {3, 4, 7, 8}}},
    {{{2, 4, 6, 6}, {6, 6, 2, 4}, {8, 9, 3, 3}}},
    {{{3, 5, 2, 2}, {7, 7, 3, 6}, {4, 4, 8, 8}}},
    {{{3, 5, 4, 4}, {7, 7, 5, 7}, {2, 2, 8, 9}}},
    {{{4, 4, 2, 5}, {6, 8, 5, 5}, {3, 3, 8, 8}}},
    {{{2, 4, 3, 3}, {7, 9, 4, 4}, {5, 5, 7, 8}}},
    {{{6, 6, 2, 5}, {2, 4, 6, 6}, {8, 9, 8, 8}}},
    {{{5, 7, 2, 2}, {2, 2, 4, 6}, {8, 8, 5, 6}}}
};

TipoArmadilha tipoArmadilhaDoBioma(Bioma bioma) {
    switch (bioma) {
        case Bioma::Floresta: return TipoArmadilha::BuracoFolhas;
        case Bioma::Ruinas: return TipoArmadilha::AtiradorFlechas;
        case Bioma::Castelo:
        case Bioma::ChefeFinal: return TipoArmadilha::PilarSombrio;
    }
    throw std::invalid_argument("Bioma sem tipo de armadilha");
}

int curaDoBau(Bioma bioma) {
    switch (bioma) {
        case Bioma::Floresta: return 15;
        case Bioma::Ruinas: return 20;
        case Bioma::Castelo: return 25;
        case Bioma::ChefeFinal: return 40;
    }
    throw std::invalid_argument("Bioma sem recompensa");
}

}  // namespace

Campanha::Campanha() {
    criarMapas();
    configurarMapas();
    criarInimigos();
}

Campanha::~Campanha() = default;

Mapa* Campanha::mapaInicial() const {
    return mapas.front().get();
}

Mapa* Campanha::obterMapa(std::size_t indice) const {
    if (indice >= mapas.size()) {
        throw std::out_of_range("Indice de mapa fora da campanha");
    }
    return mapas[indice].get();
}

std::size_t Campanha::quantidadeMapas() const {
    return mapas.size();
}

std::vector<std::unique_ptr<Monstro>> Campanha::liberarMonstros() {
    return std::move(monstros);
}

void Campanha::criarMapas() {
    mapas.reserve(QUANTIDADE_MAPAS);
    for (std::size_t indice = 0; indice < QUANTIDADE_MAPAS; ++indice) {
        mapas.push_back(std::make_unique<Mapa>(
            static_cast<int>(indice + 1), NOMES_MAPAS[indice],
            BIOMAS_MAPAS[indice], 12, 12));
    }
}

void Campanha::configurarMapas() {
    const DirecaoArmadilha direcoes[] = {
        DirecaoArmadilha::Norte, DirecaoArmadilha::Leste,
        DirecaoArmadilha::Sul, DirecaoArmadilha::Oeste
    };

    for (std::size_t indice = 0; indice < mapas.size(); ++indice) {
        Mapa& mapa = *mapas[indice];
        for (const Mapa::Obstaculo& obstaculo : TERRENOS[indice].obstaculos) {
            mapa.adicionarObstaculo(obstaculo.xmin, obstaculo.xmax,
                                    obstaculo.ymin, obstaculo.ymax);
        }

        const TipoArmadilha tipo = tipoArmadilhaDoBioma(mapa.obterBioma());
        int x1 = 2;
        int y1 = 4;
        int x2 = 8;
        int y2 = 5;
        if (tipo == TipoArmadilha::AtiradorFlechas) {
            y2 = 7;
        } else if (tipo == TipoArmadilha::PilarSombrio) {
            x1 = 3;
            y1 = 7;
            y2 = 3;
        }

        const int alcance = tipo == TipoArmadilha::PilarSombrio ? 3 : 0;
        const int dano = tipo == TipoArmadilha::BuracoFolhas ? 15 :
                         (tipo == TipoArmadilha::AtiradorFlechas ? 10 : 20);
        mapa.adicionarArmadilha(tipo, x1, y1, dano,
                                direcoes[indice % 4], alcance);
        mapa.adicionarArmadilha(tipo, x2, y2, dano,
                                direcoes[(indice + 2) % 4], alcance);

        const std::string nomeBau =
            std::string("Pocao de ") + mapa.obterNome();
        mapa.adicionarBau(6, 9, std::make_unique<Pocao>(
            nomeBau, curaDoBau(mapa.obterBioma()), false));
    }

    for (std::size_t indice = 0; indice + 1 < mapas.size(); ++indice) {
        mapas[indice]->adicionarPassagem(10, 10, 10, 10,
                                         mapas[indice + 1].get(), 1, 1, 0);
    }
}

void Campanha::criarInimigos() {
    const std::array<std::array<TipoInimigo, 2>, 12> tiposPorMapa = {{
        {{TipoInimigo::Goblin, TipoInimigo::GoblinArqueiro}},
        {{TipoInimigo::Goblin, TipoInimigo::Urso}},
        {{TipoInimigo::AlquimistaDeFogo, TipoInimigo::GoblinArqueiro}},
        {{TipoInimigo::Urso, TipoInimigo::GoblinChefe}},
        {{TipoInimigo::Capanga, TipoInimigo::Bandido}},
        {{TipoInimigo::Bandido, TipoInimigo::AlquimistaDeVeneno}},
        {{TipoInimigo::Capanga, TipoInimigo::AlquimistaDeVeneno}},
        {{TipoInimigo::Bandido, TipoInimigo::LiderDaGangue}},
        {{TipoInimigo::GuerreiroDoCastelo, TipoInimigo::MortoVivo}},
        {{TipoInimigo::GuerreiroDoCastelo, TipoInimigo::ArqueiroDoCastelo}},
        {{TipoInimigo::MortoVivo, TipoInimigo::Cultista}},
        {{TipoInimigo::ArqueiroDoCastelo, TipoInimigo::Cultista}}
    }};
    const int posicoes[2][2] = {{4, 1}, {9, 6}};

    for (std::size_t indice = 0; indice < tiposPorMapa.size(); ++indice) {
        for (std::size_t inimigo = 0; inimigo < tiposPorMapa[indice].size(); ++inimigo) {
            monstros.push_back(FabricaMonstros::criar(
                tiposPorMapa[indice][inimigo], mapas[indice].get(),
                posicoes[inimigo][0], posicoes[inimigo][1], 0));
        }
    }

    monstros.push_back(FabricaMonstros::criar(
        TipoInimigo::ArquimagoDoMal, mapas.back().get(), 4, 1, 0));
}
