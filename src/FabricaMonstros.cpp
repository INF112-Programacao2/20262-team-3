#include "FabricaMonstros.h"

#include <stdexcept>
#include "Arqueiro.h"
#include "Chefe.h"
#include "Cultista.h"
#include "Guerreiro.h"
#include "Mago.h"

namespace {

// tipo, nome, bioma, arquetipo, vida, ataque, defesa, alcance, raio, elite
const DadosInimigo TABELA[] = {
    // ---- Floresta ----
    {TipoInimigo::Goblin,             "Goblin",              Bioma::Floresta, Arquetipo::Guerreiro,  30, 10, 3, 1, 0, false},
    {TipoInimigo::GoblinArqueiro,     "Goblin Arqueiro",     Bioma::Floresta, Arquetipo::Arqueiro,   20, 11, 1, 4, 0, false},
    {TipoInimigo::AlquimistaDeFogo,   "Alquimista de Fogo",  Bioma::Floresta, Arquetipo::Mago,       35, 16, 2, 3, 1, true},
    {TipoInimigo::GoblinChefe,        "Goblin Chefe",        Bioma::Floresta, Arquetipo::Chefe,     120, 18, 6, 1, 0, false},
    {TipoInimigo::Urso,               "Urso",                Bioma::Floresta, Arquetipo::Guerreiro,  60, 33, 4, 1, 0, true},
    // ---- Ruinas ----
    {TipoInimigo::Capanga,            "Capanga",             Bioma::Ruinas,   Arquetipo::Guerreiro,  40, 12, 4, 1, 0, false},
    {TipoInimigo::Bandido,            "Bandido",             Bioma::Ruinas,   Arquetipo::Arqueiro,   25, 13, 2, 4, 0, false},
    {TipoInimigo::AlquimistaDeVeneno, "Alquimista de Veneno", Bioma::Ruinas,  Arquetipo::Mago,       28, 17, 1, 3, 1, true},
    {TipoInimigo::LiderDaGangue,      "Lider da Gangue",     Bioma::Ruinas,   Arquetipo::Chefe,     150, 20, 8, 2, 0, false},
    // ---- Castelo ----
    {TipoInimigo::GuerreiroDoCastelo, "Guarda do Culto", Bioma::Castelo, Arquetipo::Guerreiro,  50, 15, 6, 1, 0, false},
    {TipoInimigo::ArqueiroDoCastelo,  "Aprendiz do Culto", Bioma::Castelo,  Arquetipo::Arqueiro,   30, 16, 2, 4, 0, false},
    {TipoInimigo::MortoVivo,          "Morto-vivo",          Bioma::Castelo,  Arquetipo::Guerreiro,  25, 11, 2, 1, 0, false},
    {TipoInimigo::Cultista,           "Cultista",            Bioma::Castelo,  Arquetipo::Cultista,   30, 20, 2, 3, 0, true},
    {TipoInimigo::ArquimagoDoMal,     "Arquimago do Mal",    Bioma::ChefeFinal, Arquetipo::ChefeMago, 220, 24, 6, 4, 1, false},
};

const int TOTAL = static_cast<int>(sizeof(TABELA) / sizeof(TABELA[0]));

}  // namespace

const DadosInimigo& FabricaMonstros::dados(TipoInimigo tipo) {
    for (int i = 0; i < TOTAL; ++i)
        if (TABELA[i].tipo == tipo) return TABELA[i];
    throw std::invalid_argument("Tipo de inimigo desconhecido");
}

std::vector<TipoInimigo> FabricaMonstros::doBioma(Bioma bioma) {
    std::vector<TipoInimigo> tipos;
    for (int i = 0; i < TOTAL; ++i)
        if (TABELA[i].bioma == bioma) tipos.push_back(TABELA[i].tipo);
    return tipos;
}

std::unique_ptr<Monstro> FabricaMonstros::criar(TipoInimigo tipo, Mapa* mapa,
                                                int x, int y, int z,
                                                bool permitirOutroBioma) {
    const DadosInimigo& d = dados(tipo);
    if (mapa != nullptr && mapa->obterBioma() != d.bioma &&
        !permitirOutroBioma) {
        throw std::invalid_argument(std::string(d.nome) +
                                    " nao pertence ao bioma do mapa");
    }
    if (mapa != nullptr && mapa->possuiBuracoFolhas(x, y)) {
        throw std::invalid_argument(std::string(d.nome) +
                                    " nao pode surgir sobre um buraco");
    }
    Mapa::Passagem passagem;
    if (mapa != nullptr && mapa->verificarPassagens(x, y, passagem) &&
        passagem.mapaDestino != nullptr) {
        throw std::invalid_argument(std::string(d.nome) +
                                    " nao pode surgir sobre uma passagem");
    }
    std::unique_ptr<Monstro> monstro;

    switch (d.arquetipo) {
        case Arquetipo::Guerreiro:
            monstro.reset(new Guerreiro(d.nome, mapa, x, y, z, d.vida, d.ataque, d.defesa));
            break;
        case Arquetipo::Arqueiro:
            monstro.reset(new Arqueiro(d.nome, mapa, x, y, z, d.vida, d.ataque, d.defesa, d.alcance));
            break;
        case Arquetipo::Mago:
            monstro.reset(new Mago(d.nome, mapa, x, y, z, d.vida, d.ataque, d.defesa, d.alcance, d.raioArea));
            break;
        case Arquetipo::Cultista:
            monstro.reset(new Cultista(d.nome, mapa, x, y, z, d.vida, d.ataque, d.defesa, d.alcance, d.raioArea));
            break;
        case Arquetipo::Chefe:
            monstro.reset(new Chefe(d.nome, mapa, x, y, z, d.vida, d.ataque, d.defesa, d.alcance, d.raioArea, false));
            break;
        case Arquetipo::ChefeMago:
            monstro.reset(new Chefe(d.nome, mapa, x, y, z, d.vida, d.ataque, d.defesa, d.alcance, d.raioArea, true));
            break;
    }

    return monstro;
}
