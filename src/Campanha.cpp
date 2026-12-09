#include "Campanha.h"

#include <stdexcept>
#include <string>
#include <utility>
#include <random>
#include <queue>
#include <set>
#include <tuple>
#include <cstdlib>
#include <algorithm>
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

TipoArmadilha tipoArmadilhaDoBioma(Bioma bioma) {
    switch (bioma) {
        case Bioma::Floresta: return TipoArmadilha::BuracoFolhas;
        case Bioma::Ruinas: return TipoArmadilha::AtiradorFlechas;
        case Bioma::Castelo:
        case Bioma::ChefeFinal: return TipoArmadilha::PilarSombrio;
    }
    throw std::invalid_argument("Bioma sem tipo de armadilha");
}

int sorteioAleatorio(int minimo, int maximo) {
    std::random_device rd;
    std::uniform_int_distribution<int> distribuicao(minimo, maximo);
    return distribuicao(rd);
}

std::vector<std::pair<int,int>> casasConectadas(
    Mapa& mapa, int entradaX, int entradaY, int bloqueadaX = -1,
    int bloqueadaY = -1) {
    std::vector<std::pair<int,int>> resultado;
    if (entradaX == bloqueadaX && entradaY == bloqueadaY) return resultado;
    std::queue<std::pair<int,int>> fila;
    std::set<std::pair<int,int>> visitadas;
    fila.push({entradaX, entradaY});
    visitadas.insert({entradaX, entradaY});
    while (!fila.empty()) {
        auto atual = fila.front(); fila.pop();
        if (mapa.verificarColisao(atual.first, atual.second)) continue;
        resultado.push_back(atual);
        const int dx[4] = {0,0,-1,1};
        const int dy[4] = {-1,1,0,0};
        for (int i = 0; i < 4; ++i) {
            int nx = atual.first + dx[i], ny = atual.second + dy[i];
            if (!mapa.dentroDosLimites(nx, ny)) continue;
            if (nx == bloqueadaX && ny == bloqueadaY) continue;
            if (mapa.verificarColisao(nx, ny)) continue;
            if (!visitadas.count({nx, ny})) {
                visitadas.insert({nx, ny});
                fila.push({nx, ny});
            }
        }
    }
    return resultado;
}

bool posicaoDisparaArmadilha(const Mapa& mapa, int x, int y, const Mapa::Armadilha& armadilha) {
    if (armadilha.tipo == TipoArmadilha::BuracoFolhas)
        return armadilha.ativa && armadilha.x == x && armadilha.y == y;
    if (armadilha.tipo == TipoArmadilha::PilarSombrio)
        return armadilha.ativa &&
               std::llabs(static_cast<long long>(x) - armadilha.x) +
               std::llabs(static_cast<long long>(y) - armadilha.y) <= armadilha.alcance;
    if (armadilha.tipo == TipoArmadilha::AtiradorFlechas) {
        long long dx = static_cast<long long>(x) - armadilha.x;
        long long dy = static_cast<long long>(y) - armadilha.y;
        if (dx == 0 && dy == 0) return armadilha.ativa;
        bool linha = false;
        switch (armadilha.direcao) {
            case DirecaoArmadilha::Norte: linha = dx == 0 && dy < 0; break;
            case DirecaoArmadilha::Leste: linha = dx > 0 && dy == 0; break;
            case DirecaoArmadilha::Sul: linha = dx == 0 && dy > 0; break;
            case DirecaoArmadilha::Oeste: linha = dx < 0 && dy == 0; break;
        }
        if (!linha) return false;
        long long passos = std::max(std::llabs(dx), std::llabs(dy));
        for (long long passo = 1; passo < passos; ++passo) {
            int ix = armadilha.x + static_cast<int>(dx * passo / passos);
            int iy = armadilha.y + static_cast<int>(dy * passo / passos);
            if (mapa.verificarColisao(ix, iy)) return false;
        }
        return armadilha.ativa;
    }
    return false;
}

bool combinacaoDeRotasValida(const Mapa& mapa, int entradaX, int entradaY,
                             int bauX, int bauY,
                             const Mapa::Armadilha& a1,
                             const Mapa::Armadilha& a2,
                             int passagemX = -1, int passagemY = -1) {
    if (posicaoDisparaArmadilha(mapa, entradaX, entradaY, a1) ||
        posicaoDisparaArmadilha(mapa, entradaX, entradaY, a2))
        return false;

    std::queue<std::tuple<int,int>> segura;
    std::set<std::pair<int,int>> vistaSegura;
    segura.push({entradaX,entradaY});
    vistaSegura.insert({entradaX,entradaY});
    bool chegouSemDisparo=false;
    while(!segura.empty()) {
        auto p=segura.front(); segura.pop();
        int x=std::get<0>(p),y=std::get<1>(p);
        if(std::llabs(static_cast<long long>(x)-bauX)+
           std::llabs(static_cast<long long>(y)-bauY)==1)
            chegouSemDisparo=true;
        const int dx[4]={0,0,-1,1},dy[4]={-1,1,0,0};
        for(int i=0;i<4;++i) {
            int nx=x+dx[i],ny=y+dy[i];
            if(nx==passagemX&&ny==passagemY) continue;
            if(!mapa.dentroDosLimites(nx,ny)||mapa.verificarColisao(nx,ny)) continue;
            if(posicaoDisparaArmadilha(mapa,nx,ny,a1)||
               posicaoDisparaArmadilha(mapa,nx,ny,a2)) continue;
            if(vistaSegura.insert({nx,ny}).second) segura.push({nx,ny});
        }
    }
    if(!chegouSemDisparo) return false;

    std::queue<std::tuple<int,int,int>> ambas;
    std::set<std::tuple<int,int,int>> vistaAmbas;
    ambas.push({entradaX,entradaY,0});
    vistaAmbas.insert({entradaX,entradaY,0});
    while(!ambas.empty()) {
        auto e=ambas.front(); ambas.pop();
        int x=std::get<0>(e),y=std::get<1>(e),mask=std::get<2>(e);
        if(mask==3) return true;
        const int dx[4]={0,0,-1,1},dy[4]={-1,1,0,0};
        for(int i=0;i<4;++i) {
            int nx=x+dx[i],ny=y+dy[i];
            if(nx==passagemX&&ny==passagemY) continue;
            if(!mapa.dentroDosLimites(nx,ny)||mapa.verificarColisao(nx,ny)) continue;
            int novo=mask;
            if(posicaoDisparaArmadilha(mapa,nx,ny,a1)) novo|=1;
            if(posicaoDisparaArmadilha(mapa,nx,ny,a2)) novo|=2;
            if(vistaAmbas.insert({nx,ny,novo}).second) ambas.push({nx,ny,novo});
        }
    }
    return false;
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
        DirecaoArmadilha::Sul, DirecaoArmadilha::Oeste};
    int entradasX[Campanha::QUANTIDADE_MAPAS] = {};
    int entradasY[Campanha::QUANTIDADE_MAPAS] = {};
    int passagensX[Campanha::QUANTIDADE_MAPAS] = {};
    int passagensY[Campanha::QUANTIDADE_MAPAS] = {};
    const int maxTentativasAleatorias = 32;

    for (std::size_t indice = 0; indice < mapas.size(); ++indice) {
        Mapa& mapa = *mapas[indice];
        bool configuracaoValida = false;
        const int quantidade = sorteioAleatorio(2, 5);
        int tentativas = 0;
        while (!configuracaoValida) {
            const bool usarConfiguracaoReserva =
                tentativas++ >= maxTentativasAleatorias;
            mapa.limparConfiguracaoGerada();

            std::vector<Mapa::Obstaculo> retangulos;
            if (usarConfiguracaoReserva) {
                const Mapa::Obstaculo reserva[] = {
                    {0, 3, 0, 3}, {8, 10, 9, 11}, {0, 1, 6, 7},
                    {10, 11, 3, 4}, {5, 6, 10, 11}};
                retangulos.assign(reserva, reserva + quantidade);
            } else {
                std::vector<Mapa::Obstaculo> candidatos;
                for (int altura = 1; altura <= 5; ++altura)
                    for (int largura = 1; largura <= 5; ++largura)
                        if (largura * altura >= 4)
                            for (int ymin = 0; ymin + altura <= 12; ++ymin)
                                for (int xmin = 0; xmin + largura <= 12; ++xmin)
                                    candidatos.push_back({xmin, xmin + largura - 1,
                                                          ymin, ymin + altura - 1});

                for (size_t i = candidatos.size(); i > 1; --i) {
                    size_t j = static_cast<size_t>(
                        sorteioAleatorio(0, static_cast<int>(i - 1)));
                    std::swap(candidatos[i - 1], candidatos[j]);
                }
                std::vector<Mapa::Obstaculo> bidimensionais;
                for (const Mapa::Obstaculo& r : candidatos)
                    if (r.xmax > r.xmin && r.ymax > r.ymin)
                        bidimensionais.push_back(r);
                if (!bidimensionais.empty())
                    retangulos.push_back(bidimensionais.front());
                for (const Mapa::Obstaculo& r : candidatos) {
                    if ((int)retangulos.size() >= quantidade) break;
                    bool sobrepoe = false;
                    for (const Mapa::Obstaculo& existente : retangulos)
                        if (r.xmin <= existente.xmax && r.xmax >= existente.xmin &&
                            r.ymin <= existente.ymax && r.ymax >= existente.ymin)
                            sobrepoe = true;
                    if (!sobrepoe)
                        retangulos.push_back(r);
                }
            }
            if ((int)retangulos.size() != quantidade) continue;

            for (const Mapa::Obstaculo& r : retangulos)
                mapa.adicionarObstaculo(r.xmin, r.xmax, r.ymin, r.ymax);

            std::vector<std::pair<int,int>> livres;
            for (int y = 0; y < 12; ++y)
                for (int x = 0; x < 12; ++x)
                    if (!mapa.verificarColisao(x,y))
                        livres.push_back({x,y});
            for (size_t i = livres.size(); i > 1; --i) {
                size_t j = static_cast<size_t>(sorteioAleatorio(0, static_cast<int>(i - 1)));
                std::swap(livres[i - 1], livres[j]);
            }
            if (livres.empty()) continue;

            bool encontrouConfiguracao = false;
            for (const auto& entrada : livres) {
                mapa.definirEntrada(entrada.first, entrada.second);
                auto restaurarObstaculos = [&]() {
                    mapa.limparConfiguracaoGerada();
                    for (const Mapa::Obstaculo& r : retangulos)
                        mapa.adicionarObstaculo(r.xmin, r.xmax, r.ymin, r.ymax);
                    mapa.definirEntrada(entrada.first, entrada.second);
                };
                auto conectadas = casasConectadas(mapa, entrada.first, entrada.second);
                if (conectadas.size() != livres.size()) continue;

                for (size_t i = conectadas.size(); i > 1; --i) {
                    size_t j = static_cast<size_t>(
                        sorteioAleatorio(0, static_cast<int>(i - 1)));
                    std::swap(conectadas[i - 1], conectadas[j]);
                }
                const TipoArmadilha tipo = tipoArmadilhaDoBioma(mapa.obterBioma());
                const int dano = tipo == TipoArmadilha::BuracoFolhas ? 15 :
                                 (tipo == TipoArmadilha::AtiradorFlechas ? 10 : 20);
                const int alcance = tipo == TipoArmadilha::PilarSombrio ? 3 : 0;

                for (size_t i = 0; i < conectadas.size() && !encontrouConfiguracao; ++i)
                for (size_t j = i + 1; j < conectadas.size() && !encontrouConfiguracao; ++j)
                for (size_t k = j + 1; k < conectadas.size() && !encontrouConfiguracao; ++k) {
                    auto arm1 = conectadas[i];
                    auto arm2 = conectadas[j];
                    auto bau = conectadas[k];
                    if (arm1 == entrada || arm2 == entrada || bau == entrada) continue;

                    Mapa::Armadilha a1 = {tipo, arm1.first, arm1.second, dano,
                                          alcance, direcoes[indice % 4],
                                          tipo != TipoArmadilha::BuracoFolhas, true};
                    Mapa::Armadilha a2 = {tipo, arm2.first, arm2.second, dano,
                                          alcance, direcoes[(indice + 2) % 4],
                                          tipo != TipoArmadilha::BuracoFolhas, true};
                    if (!combinacaoDeRotasValida(mapa, entrada.first, entrada.second,
                                                 bau.first, bau.second, a1, a2))
                        continue;

                    mapa.adicionarArmadilha(tipo, arm1.first, arm1.second, dano,
                                            direcoes[indice % 4], alcance);
                    mapa.adicionarArmadilha(tipo, arm2.first, arm2.second, dano,
                                            direcoes[(indice + 2)%4], alcance);
                    const std::string nome = "Pocao de " + std::string(mapa.obterNome());
                    mapa.adicionarBau(bau.first, bau.second,
                                      std::make_unique<Pocao>(
                                          nome, curaDoBau(mapa.obterBioma()), false));

                    std::set<std::pair<int,int>> ocupadas;
                    for (int y=0;y<12;++y) for(int x=0;x<12;++x)
                        if (mapa.verificarColisao(x,y)) ocupadas.insert({x,y});
                    ocupadas.insert(entrada);
                    ocupadas.insert(arm1);
                    ocupadas.insert(arm2);
                    ocupadas.insert(bau);
                    if (!combinacaoDeRotasValida(
                            mapa, entrada.first, entrada.second,
                            bau.first, bau.second, a1, a2)) {
                        restaurarObstaculos();
                        continue;
                    }

                    int celulasCaminhaveis = 0;
                    for (int y=0;y<12;++y)
                        for (int x=0;x<12;++x)
                            if (!mapa.verificarColisao(x,y)) ++celulasCaminhaveis;
                    auto conectadasFinais = casasConectadas(
                        mapa, entrada.first, entrada.second);
                    if ((int)conectadasFinais.size() != celulasCaminhaveis) {
                        restaurarObstaculos();
                        continue;
                    }

                    std::pair<int,int> passagem{-1,-1};
                    if (indice + 1 < mapas.size()) {
                        for (const auto& candidata : conectadas) {
                            if (candidata != entrada && candidata != arm1 &&
                                candidata != arm2 && candidata != bau) {
                                if (!combinacaoDeRotasValida(
                                        mapa, entrada.first, entrada.second,
                                        bau.first, bau.second, a1, a2,
                                        candidata.first, candidata.second))
                                    continue;
                                auto semPassagem = casasConectadas(
                                    mapa, entrada.first, entrada.second,
                                    candidata.first, candidata.second);
                                if ((int)semPassagem.size() !=
                                    celulasCaminhaveis - 1)
                                    continue;
                                passagem = candidata;
                                break;
                            }
                        }
                        if (passagem.first < 0) {
                            restaurarObstaculos();
                            continue;
                        }
                        ocupadas.insert(passagem);
                    }

                    int inimigos = 0;
                    const int numeroMapa = static_cast<int>(indice) + 1;
                    if (numeroMapa % 2 != 0) {
                        for (TipoInimigo tipoEnemy :
                             FabricaMonstros::doBioma(mapa.obterBioma())) {
                            const DadosInimigo& d = FabricaMonstros::dados(tipoEnemy);
                            if (!d.elite && d.arquetipo != Arquetipo::Chefe &&
                                d.arquetipo != Arquetipo::ChefeMago)
                                ++inimigos;
                        }
                    }
                    if (indice == 3 || indice == 7 || indice == 12) ++inimigos;
                    if (numeroMapa % 2 == 0)
                        inimigos += numeroMapa / 2;

                    int ocupadasTotal = (int)ocupadas.size() + inimigos;
                    int vazias = 144 - ocupadasTotal;
                    if (vazias < 87 || vazias > 115) {
                        restaurarObstaculos();
                        continue;
                    }

                    entradasX[indice] = entrada.first;
                    entradasY[indice] = entrada.second;
                    if (passagem.first >= 0) {
                        passagensX[indice] = passagem.first;
                        passagensY[indice] = passagem.second;
                    }
                    encontrouConfiguracao = true;
                    configuracaoValida = true;
                }
            }
            if (encontrouConfiguracao) break;
            if (usarConfiguracaoReserva)
                throw std::runtime_error(
                    "Nao foi possivel validar a configuracao de reserva do mapa");
        }
    }

    for (std::size_t indice = 0; indice + 1 < mapas.size(); ++indice) {
        Mapa& origem = *mapas[indice];
        origem.adicionarPassagem(passagensX[indice], passagensY[indice],
                                 passagensX[indice], passagensY[indice],
                                 mapas[indice+1].get(),
                                 entradasX[indice+1], entradasY[indice+1], 0);
    }
}

void Campanha::criarInimigos() {
    TipoInimigo eliteMapaDois = TipoInimigo::Goblin;
    bool eliteMapaDoisEscolhido = false;
    for (std::size_t indice = 0; indice < mapas.size(); ++indice) {
        Mapa& mapa = *mapas[indice];
        const int id = static_cast<int>(indice) + 1;
        const bool mapaPar = id % 2 == 0;
        int entradaX, entradaY;
        mapa.obterEntrada(entradaX, entradaY);
        std::vector<std::pair<int,int>> candidatos;
        for (int y = 0; y < 12; ++y) {
            for (int x = 0; x < 12; ++x) {
                if (mapa.verificarColisao(x,y)) continue;
                if (mapa.existeArmadilhaEm(x,y)) continue;
                std::vector<Mapa::LocalizacaoBau> baus = mapa.bausFechados();
                if (!baus.empty() &&
                    std::find_if(baus.begin(),
                                 baus.end(),
                                 [x,y](const Mapa::LocalizacaoBau& b) {
                                     return b.x == x && b.y == y;
                                 }) != baus.end()) continue;
                Mapa::Passagem passagem;
                if (mapa.verificarPassagens(x,y,passagem)) continue;
                if (x == entradaX && y == entradaY) continue;
                candidatos.push_back({x,y});
            }
        }

        auto escolherPosicao = [&]() -> std::pair<int,int> {
            if (candidatos.empty())
                throw std::runtime_error("Mapa sem local valido para inimigo");
            int i = sorteioAleatorio(0,(int)candidatos.size()-1);
            auto pos = candidatos[i];
            candidatos.erase(candidatos.begin()+i);
            return pos;
        };

        for (TipoInimigo tipo : FabricaMonstros::doBioma(mapa.obterBioma())) {
            const DadosInimigo& d = FabricaMonstros::dados(tipo);
            if (mapaPar || d.elite) continue;
            if (d.arquetipo == Arquetipo::Chefe ||
                d.arquetipo == Arquetipo::ChefeMago)
                continue;
            auto pos = escolherPosicao();
            monstros.push_back(FabricaMonstros::criar(tipo,&mapa,pos.first,pos.second,0));
        }

        if (indice == 3) {
            auto pos = escolherPosicao();
            monstros.push_back(FabricaMonstros::criar(
                TipoInimigo::GoblinChefe,&mapa,pos.first,pos.second,0));
        }
        if (indice == 7) {
            auto pos = escolherPosicao();
            monstros.push_back(FabricaMonstros::criar(
                TipoInimigo::LiderDaGangue,&mapa,pos.first,pos.second,0));
        }
        if (indice == 12) {
            auto pos = escolherPosicao();
            monstros.push_back(FabricaMonstros::criar(
                TipoInimigo::ArquimagoDoMal,&mapa,pos.first,pos.second,0));
        }

        if (mapaPar) {
            std::vector<TipoInimigo> elites;
            for (TipoInimigo tipo : FabricaMonstros::doBioma(mapa.obterBioma())) {
                if (FabricaMonstros::dados(tipo).elite)
                    elites.push_back(tipo);
            }
            if (elites.empty())
                throw std::runtime_error("Mapa par sem elite no bioma");

            const int quantidadeElites = id / 2;
            if (id == 2) {
                eliteMapaDois =
                    elites[sorteioAleatorio(0, static_cast<int>(elites.size()) - 1)];
                eliteMapaDoisEscolhido = true;
                auto pos = escolherPosicao();
                monstros.push_back(FabricaMonstros::criar(
                    eliteMapaDois, &mapa, pos.first, pos.second, 0));
            } else {
                if (id == 4) {
                    if (!eliteMapaDoisEscolhido)
                        throw std::logic_error("Elite do mapa 2 nao foi definido");
                    auto obrigatorio = std::find_if(
                        elites.begin(), elites.end(),
                        [eliteMapaDois](TipoInimigo elite) {
                            return elite != eliteMapaDois;
                        });
                    if (obrigatorio == elites.end())
                        throw std::logic_error("Elite obrigatorio do mapa 4 ausente");
                    auto pos = escolherPosicao();
                    monstros.push_back(FabricaMonstros::criar(
                        *obrigatorio, &mapa, pos.first, pos.second, 0));
                    for (int i = 1; i < quantidadeElites; ++i) {
                        TipoInimigo tipo =
                            elites[sorteioAleatorio(0, static_cast<int>(elites.size()) - 1)];
                        pos = escolherPosicao();
                        monstros.push_back(FabricaMonstros::criar(
                            tipo, &mapa, pos.first, pos.second, 0));
                    }
                } else {
                    for (int i = 0; i < quantidadeElites; ++i) {
                        TipoInimigo tipo =
                            elites[sorteioAleatorio(0, static_cast<int>(elites.size()) - 1)];
                        auto pos = escolherPosicao();
                        monstros.push_back(FabricaMonstros::criar(
                            tipo, &mapa, pos.first, pos.second, 0));
                    }
                }
            }
        }
    }
}
