#include <array>
#include <memory>
#include <queue>
#include <set>
#include <tuple>
#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <utility>
#include "Campanha.h"
#include "controladorbot.h"
#include "FabricaMonstros.h"
#include "item.h"
#include "Jogador.h"
#include "mapa.h"
#include "Monstro.h"
#include "posicao.h"

void exigir(bool condicao) {
    if (!condicao) {
        throw std::runtime_error("Falha em teste de campanha/mapa/armadilhas");
    }
}

std::array<std::array<bool, 12>, 12> celulasAlcancaveis(Mapa* mapa) {
    std::array<std::array<bool, 12>, 12> alcancaveis = {};
    const int deltas[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
    std::queue<std::pair<int, int>> fila;

    int entradaX, entradaY;
    mapa->obterEntrada(entradaX, entradaY);
    if (mapa->verificarColisao(entradaX, entradaY)) return alcancaveis;
    alcancaveis[entradaY][entradaX] = true;
    fila.push({entradaX, entradaY});

    while (!fila.empty()) {
        const std::pair<int, int> atual = fila.front();
        fila.pop();
        for (const auto& delta : deltas) {
            const int x = atual.first + delta[0];
            const int y = atual.second + delta[1];
            if (mapa->dentroDosLimites(x, y) && !alcancaveis[y][x] &&
                !mapa->verificarColisao(x, y)) {
                alcancaveis[y][x] = true;
                fila.push({x, y});
            }
        }
    }
    return alcancaveis;
}

int main() {
    Mapa floresta(1, "Floresta", Bioma::Floresta, 12, 12);
    Mapa masmorra(2, "Masmorra", Bioma::Floresta, 12, 12);
    floresta.adicionarObstaculo(7, 7, 1, 1);
    floresta.adicionarObstaculo(4, 4, 2, 2);
    floresta.adicionarPassagem(10, 10, 10, 10, &masmorra, 1, 1, 0);
    masmorra.adicionarPassagem(1, 1, 1, 1, &floresta, 10, 10, 0);

    Posicao entidade(&floresta, 0, 0, 0);
    Posicao inimigo(&floresta, 6, 0, 0);
    exigir(entidade.movimentar(5, 0, 0));
    exigir(!entidade.movimentar(1, 0, 0));
    Posicao::Dados pos = entidade.obterPosicao();
    exigir(pos.mapa == &floresta && pos.x == 5 && pos.y == 0);

    exigir(entidade.definirMapa(&floresta, 3, 2, 0));
    exigir(!entidade.movimentar(1, 1, 0));
    pos = entidade.obterPosicao();
    exigir(pos.x == 3 && pos.y == 2);

    exigir(entidade.definirMapa(&floresta, 1, 1, 0));
    exigir(!entidade.movimentar(8, 0, 0));
    pos = entidade.obterPosicao();
    exigir(pos.x == 1 && pos.y == 1);

    exigir(inimigo.definirMapa(&floresta, 9, 10, 0));
    exigir(!inimigo.movimentar(1, 0, 0, false));
    pos = inimigo.obterPosicao();
    exigir(pos.mapa == &floresta && pos.x == 9 && pos.y == 10);
    exigir(inimigo.definirMapa(&masmorra, 2, 2, 0));
    exigir(entidade.definirMapa(&floresta, 9, 10, 0));
    exigir(entidade.movimentar(1, 0, 0));
    pos = entidade.obterPosicao();
    exigir(pos.mapa == &masmorra && pos.x == 1 && pos.y == 1);

    bool posicaoInvalidaRejeitada = false;
    try {
        Posicao invalida(&floresta, 7, 1, 0);
    } catch (const std::runtime_error&) {
        posicaoInvalidaRejeitada = true;
    }
    exigir(posicaoInvalidaRejeitada);
    exigir(!floresta.dentroDosLimites(-1, 0));
    exigir(floresta.verificarColisao(12, 0));

    Mapa comBau(3, "Deposito", Bioma::Floresta, 12, 12);
    comBau.adicionarBau(6, 6, std::make_unique<Pocao>("Pocao", 20, false));
    Posicao jogadorBau(&comBau, 5, 6, 0);
    Posicao inimigoBau(&comBau, 6, 5, 0);
    exigir(comBau.possuiBauAdjacente(5, 6));
    exigir(comBau.abrirBauAdjacente(5, 6) != nullptr);
    exigir(!comBau.possuiBauAdjacente(5, 6));

    Mapa buracos(4, "Bosque", Bioma::Floresta, 12, 12);
    buracos.adicionarArmadilha(TipoArmadilha::BuracoFolhas, 2, 2, 15);
    buracos.adicionarArmadilha(TipoArmadilha::BuracoFolhas, 8, 8, 15);
    exigir(buracos.possuiBuracoFolhas(2, 2));
    exigir(buracos.ativarArmadilhas(2, 2, false).empty());
    const auto danoBuraco = buracos.ativarArmadilhas(2, 2, true);
    exigir(danoBuraco.size() == 1 && danoBuraco[0].dano == 15 &&
           danoBuraco[0].reveladaAgora);
    exigir(buracos.armadilhasVisiveis().size() == 1);
    exigir(buracos.ativarArmadilhas(2, 2, true).empty());
    auto monstroPertoDoBuraco =
        FabricaMonstros::criar(TipoInimigo::Goblin, &buracos, 1, 2, 0);
    Jogador alvo("Heroi", &buracos, 4, 2, 0);
    ControladorBot::executarTurno(monstroPertoDoBuraco.get(), &alvo, &buracos);
    Posicao::Dados posMonstro = monstroPertoDoBuraco->getPosicao().obterPosicao();
    exigir(posMonstro.x == 1 && posMonstro.y == 2);
    exigir(monstroPertoDoBuraco->receberDano(100) > 0);
    Posicao celulaLiberada(&buracos, 1, 2, 0);
    auto monstroAdjacenteAoPortal =
        FabricaMonstros::criar(TipoInimigo::Goblin, &floresta, 9, 10, 0);
    exigir(monstroAdjacenteAoPortal != nullptr);
    bool spawnNaPassagemRejeitado = false;
    try {
        FabricaMonstros::criar(TipoInimigo::Goblin, &floresta, 10, 10, 0);
    } catch (const std::invalid_argument&) {
        spawnNaPassagemRejeitado = true;
    }
    exigir(spawnNaPassagemRejeitado);

    bool spawnNoBuracoRejeitado = false;
    try {
        FabricaMonstros::criar(TipoInimigo::Goblin, &buracos, 2, 2, 0);
    } catch (const std::invalid_argument&) {
        spawnNoBuracoRejeitado = true;
    }
    exigir(spawnNoBuracoRejeitado);

    Mapa biomaDiferente(7, "Ruinas", Bioma::Ruinas, 12, 12);
    bool tipoDeOutroBiomaRejeitado = false;
    try {
        FabricaMonstros::criar(TipoInimigo::Goblin, &biomaDiferente, 1, 1, 0);
    } catch (const std::invalid_argument&) {
        tipoDeOutroBiomaRejeitado = true;
    }
    exigir(tipoDeOutroBiomaRejeitado);
    auto invocadoDeOutroBioma = FabricaMonstros::criar(
        TipoInimigo::Goblin, &biomaDiferente, 1, 1, 0, true);
    exigir(invocadoDeOutroBioma != nullptr);

    Mapa flechas(5, "Galeria", Bioma::Ruinas, 12, 12);
    flechas.adicionarArmadilha(TipoArmadilha::AtiradorFlechas, 2, 2, 10,
                               DirecaoArmadilha::Leste);
    flechas.adicionarArmadilha(TipoArmadilha::AtiradorFlechas, 8, 8, 10,
                               DirecaoArmadilha::Oeste);
    exigir(flechas.ativarArmadilhas(2, 2, false).size() == 1);
    exigir(flechas.ativarArmadilhas(5, 2, false).size() == 1);
    exigir(flechas.ativarArmadilhas(5, 2, false).size() == 1);
    exigir(flechas.ativarArmadilhas(1, 2, false).empty());

    Mapa pilares(6, "Castelo", Bioma::Castelo, 12, 12);
    pilares.adicionarArmadilha(TipoArmadilha::PilarSombrio, 2, 2, 20,
                               DirecaoArmadilha::Norte, 3);
    pilares.adicionarArmadilha(TipoArmadilha::PilarSombrio, 8, 8, 20,
                               DirecaoArmadilha::Sul, 3);
    exigir(pilares.ativarArmadilhas(4, 3, false).size() == 1);
    exigir(pilares.ativarArmadilhas(6, 2, false).empty());

    Campanha campanha;
    const Bioma biomasEsperados[Campanha::QUANTIDADE_MAPAS] = {
        Bioma::Floresta, Bioma::Floresta, Bioma::Floresta, Bioma::Floresta,
        Bioma::Ruinas, Bioma::Ruinas, Bioma::Ruinas, Bioma::Ruinas,
        Bioma::Castelo, Bioma::Castelo, Bioma::Castelo, Bioma::Castelo,
        Bioma::ChefeFinal
    };
    exigir(campanha.quantidadeMapas() == Campanha::QUANTIDADE_MAPAS);
    for (std::size_t indice = 0; indice < campanha.quantidadeMapas(); ++indice) {
        Mapa* mapa = campanha.obterMapa(indice);
        exigir(mapa->obterBioma() == biomasEsperados[indice]);
        exigir(mapa->quantidadeArmadilhas() == 2);
        exigir(mapa->obterLargura() == 12 && mapa->obterAltura() == 12);
        exigir(mapa->bausFechados().size() == 1);
        const auto alcancaveis = celulasAlcancaveis(mapa);
        int entradaX, entradaY;
        mapa->obterEntrada(entradaX, entradaY);
        exigir(alcancaveis[entradaY][entradaX]);
        bool bauAcessivel = false;
        const int adjacenciasBau[4][2] = {
            {0, -1}, {0, 1}, {-1, 0}, {1, 0}
        };
        for (const Mapa::LocalizacaoBau& bau : mapa->bausFechados()) {
            for (const auto& delta : adjacenciasBau) {
                const int x = bau.x + delta[0];
                const int y = bau.y + delta[1];
                if (mapa->dentroDosLimites(x, y) && alcancaveis[y][x]) {
                    bauAcessivel = true;
                }
            }
        }
        exigir(bauAcessivel);

        Mapa::Passagem passagem;
        if (indice + 1 < campanha.quantidadeMapas()) {
            bool passagemEncontrada = false;
            for (int y = 0; y < 12 && !passagemEncontrada; ++y) {
                for (int x = 0; x < 12 && !passagemEncontrada; ++x) {
                    if (mapa->verificarPassagens(x, y, passagem)) {
                        passagemEncontrada = true;
                        exigir(passagem.mapaDestino == campanha.obterMapa(indice + 1));
                        exigir(alcancaveis[y][x]);
                    }
                }
            }
            exigir(passagemEncontrada);
        } else {
            exigir(alcancaveis[entradaY][entradaX]);
        }
    }

    for (std::size_t indice = 0; indice < campanha.quantidadeMapas(); ++indice) {
        Mapa* mapa = campanha.obterMapa(indice);
        int passagemX = -1, passagemY = -1;
        if (indice + 1 < campanha.quantidadeMapas()) {
            Mapa::Passagem passagem;
            bool encontrada = false;
            for (int y=0;y<12 && !encontrada;++y) {
                for (int x=0;x<12 && !encontrada;++x) {
                    if (mapa->verificarPassagens(x,y,passagem)) {
                        passagemX=x;
                        passagemY=y;
                        encontrada=true;
                    }
                }
            }
            exigir(encontrada);
        }
        exigir(mapa->todosObstaculos().size() >= 2 &&
               mapa->todosObstaculos().size() <= 5);
        bool retanguloBidimensional = false;
        for (const Mapa::Obstaculo& r : mapa->todosObstaculos()) {
            exigir(r.xmin <= r.xmax && r.ymin <= r.ymax);
            int largura = r.xmax - r.xmin + 1;
            int altura = r.ymax - r.ymin + 1;
            exigir(largura >= 1 && largura <= 5);
            exigir(altura >= 1 && altura <= 5);
            exigir(largura * altura >= 4);
            if (largura > 1 && altura > 1) retanguloBidimensional = true;
        }
        exigir(retanguloBidimensional);

        std::array<std::array<bool,12>,12> bfs = {};
        int entradaX, entradaY;
        mapa->obterEntrada(entradaX, entradaY);
        exigir(mapa->dentroDosLimites(entradaX, entradaY));
        exigir(!mapa->verificarColisao(entradaX, entradaY));
        std::queue<std::pair<int,int>> fila;
        bfs[entradaY][entradaX] = true;
        fila.push({entradaX, entradaY});
        while (!fila.empty()) {
            auto p = fila.front(); fila.pop();
            const int dx[4]={0,0,-1,1}, dy[4]={-1,1,0,0};
            for (int i=0;i<4;++i) {
                int nx=p.first+dx[i], ny=p.second+dy[i];
                if (mapa->dentroDosLimites(nx,ny) &&
                    !bfs[ny][nx] && !mapa->verificarColisao(nx,ny)) {
                    bfs[ny][nx]=true; fila.push({nx,ny});
                }
            }
        }
        for (int y=0;y<12;++y) for(int x=0;x<12;++x)
            if(!mapa->verificarColisao(x,y)) exigir(bfs[y][x]);
        if (passagemX >= 0) {
            std::array<std::array<bool,12>,12> semPassagem = {};
            std::queue<std::pair<int,int>> filaSemPassagem;
            semPassagem[entradaY][entradaX]=true;
            filaSemPassagem.push({entradaX,entradaY});
            while (!filaSemPassagem.empty()) {
                auto p=filaSemPassagem.front(); filaSemPassagem.pop();
                const int dx[4]={0,0,-1,1}, dy[4]={-1,1,0,0};
                for(int d=0;d<4;++d) {
                    int nx=p.first+dx[d], ny=p.second+dy[d];
                    if(nx==passagemX&&ny==passagemY) continue;
                    if(mapa->dentroDosLimites(nx,ny)&&!semPassagem[ny][nx]&&
                       !mapa->verificarColisao(nx,ny)) {
                        semPassagem[ny][nx]=true;
                        filaSemPassagem.push({nx,ny});
                    }
                }
            }
            int livresSemPassagem=0;
            for(int y=0;y<12;++y) for(int x=0;x<12;++x)
                if(!mapa->verificarColisao(x,y)&&
                   !(x==passagemX&&y==passagemY)) {
                    ++livresSemPassagem;
                    exigir(semPassagem[y][x]);
                }
            exigir(livresSemPassagem > 0);
        }

        std::set<std::pair<int,int>> ocupadas;
        for (int y=0;y<12;++y) for(int x=0;x<12;++x)
            if (mapa->verificarColisao(x,y)) ocupadas.insert({x,y});
        ocupadas.insert({entradaX,entradaY});
        for(const Mapa::Armadilha& a:mapa->todasArmadilhas())
            ocupadas.insert({a.x,a.y});
        for(const Mapa::LocalizacaoBau& b:mapa->bausFechados())
            ocupadas.insert({b.x,b.y});
        Mapa::Passagem passagem;
        if(indice+1<campanha.quantidadeMapas()) {
            for(int y=0;y<12;++y) for(int x=0;x<12;++x)
                if(mapa->verificarPassagens(x,y,passagem)) ocupadas.insert({x,y});
        }
        int inimigosEsperados = 0;
        const int numeroMapa = static_cast<int>(indice) + 1;
        if (numeroMapa % 2 != 0) {
            for (TipoInimigo tipo : FabricaMonstros::doBioma(mapa->obterBioma())) {
                const DadosInimigo& d = FabricaMonstros::dados(tipo);
                if (!d.elite && d.arquetipo != Arquetipo::Chefe &&
                    d.arquetipo != Arquetipo::ChefeMago)
                    ++inimigosEsperados;
            }
        }
        if ((int)indice == 3 || (int)indice == 7 || (int)indice == 12)
            ++inimigosEsperados;
        if (numeroMapa % 2 == 0)
            inimigosEsperados += numeroMapa / 2;
        int vazias = 144 - (int)ocupadas.size() - inimigosEsperados;
        exigir(vazias >= 87 && vazias <= 115);

        // Rota ao bau sem disparar armadilhas: BFS real pelas celulas caminhaveis.
        const auto traps = mapa->todasArmadilhas();
        auto dispara = [&](int x, int y, const Mapa::Armadilha& a) {
            if (a.tipo == TipoArmadilha::BuracoFolhas)
                return a.ativa && a.x == x && a.y == y;
            if (a.tipo == TipoArmadilha::PilarSombrio)
                return std::llabs((long long)x-a.x)+std::llabs((long long)y-a.y)<=a.alcance;
            long long dx=(long long)x-a.x, dy=(long long)y-a.y;
            bool linha=false;
            if(a.direcao==DirecaoArmadilha::Norte) linha=dx==0&&dy<0;
            if(a.direcao==DirecaoArmadilha::Leste) linha=dx>0&&dy==0;
            if(a.direcao==DirecaoArmadilha::Sul) linha=dx==0&&dy>0;
            if(a.direcao==DirecaoArmadilha::Oeste) linha=dx<0&&dy==0;
            if(dx==0&&dy==0) return a.ativa;
            if(!linha) return false;
            long long passos=std::max(std::llabs(dx),std::llabs(dy));
            for(long long p=1;p<passos;++p) {
                int ix=a.x+(int)(dx*p/passos), iy=a.y+(int)(dy*p/passos);
                if(mapa->verificarColisao(ix,iy)) return false;
            }
            return a.ativa;
        };
        if (!traps.empty()) {
            for (const Mapa::Armadilha& a : traps)
                exigir(!dispara(entradaX, entradaY, a));
            std::array<std::array<bool,12>,12> segura={};
            std::queue<std::pair<int,int>> rota;
            segura[entradaY][entradaX]=true;
            rota.push({entradaX,entradaY});
            bool bauSemTrap=false;
            for (const Mapa::LocalizacaoBau& bau : mapa->bausFechados()) {
                while(!rota.empty()) rota.pop();
                rota.push({entradaX,entradaY});
                segura={};
                segura[entradaY][entradaX]=true;
                while(!rota.empty()) {
                    auto p=rota.front(); rota.pop();
                    if(std::llabs(static_cast<long long>(p.first-bau.x)) +
                       std::llabs(static_cast<long long>(p.second-bau.y)) == 1 &&
                       !mapa->verificarColisao(p.first,p.second)) {
                        bauSemTrap=true; break;
                    }
                    for(int d=0;d<4;++d) {
                        int nx=p.first+(d==2?-1:(d==3?1:0));
                        int ny=p.second+(d==0?-1:(d==1?1:0));
                        if(nx==passagemX&&ny==passagemY) continue;
                        if(!mapa->dentroDosLimites(nx,ny)||segura[ny][nx]||
                           mapa->verificarColisao(nx,ny)) continue;
                        bool gatilho=false;
                        for(const Mapa::Armadilha& a:traps)
                            if(dispara(nx,ny,a)) gatilho=true;
                        if(gatilho) continue;
                        segura[ny][nx]=true; rota.push({nx,ny});
                    }
                }
            }
            exigir(bauSemTrap);
        }

        if (traps.size() == 2) {
            std::set<std::tuple<int,int,int>> vistos;
            std::queue<std::tuple<int,int,int>> rota;
            rota.push({entradaX,entradaY,0});
            vistos.insert({entradaX,entradaY,0});
            bool ambas=false;
            while(!rota.empty()) {
                auto e=rota.front(); rota.pop();
                int x=std::get<0>(e), y=std::get<1>(e), mask=std::get<2>(e);
                if(mask==3) { ambas=true; break; }
                for(int d=0;d<4;++d) {
                    int nx=x+(d==2?-1:(d==3?1:0));
                    int ny=y+(d==0?-1:(d==1?1:0));
                    if(nx==passagemX&&ny==passagemY) continue;
                    if(!mapa->dentroDosLimites(nx,ny)||mapa->verificarColisao(nx,ny)) continue;
                    int novo=mask;
                    if(dispara(nx,ny,traps[0])) novo|=1;
                    if(dispara(nx,ny,traps[1])) novo|=2;
                    if(vistos.insert({nx,ny,novo}).second) rota.push({nx,ny,novo});
                }
            }
            exigir(ambas);
        }
    }

    exigir(FabricaMonstros::doBioma(Bioma::Floresta).size() == 5);
    exigir(FabricaMonstros::doBioma(Bioma::Ruinas).size() == 4);
    exigir(FabricaMonstros::doBioma(Bioma::Castelo).size() == 4);
    exigir(FabricaMonstros::doBioma(Bioma::ChefeFinal).size() == 1);

    auto monstros = campanha.liberarMonstros();
    int arquimagos = 0;
    std::set<TipoInimigo> elitesMapaDois;
    std::set<TipoInimigo> elitesMapaQuatro;
    std::vector<int> elitesPorMapa(Campanha::QUANTIDADE_MAPAS + 1, 0);
    std::vector<int> inimigosComunsPorMapa(Campanha::QUANTIDADE_MAPAS + 1, 0);
    std::vector<int> chefesPorMapa(Campanha::QUANTIDADE_MAPAS + 1, 0);
    for (const auto& monstro : monstros) {
        const Posicao::Dados local = monstro->getPosicao().obterPosicao();
        exigir(local.mapa != nullptr);
        const int idMapa = local.mapa->obterId();
        bool classificado = false;
        for (TipoInimigo tipo : FabricaMonstros::doBioma(local.mapa->obterBioma())) {
            const DadosInimigo& dados = FabricaMonstros::dados(tipo);
            if (dados.nome != monstro->getNome()) continue;
            classificado = true;
            if (dados.elite) {
                ++elitesPorMapa[idMapa];
                if (idMapa == 2) elitesMapaDois.insert(tipo);
                if (idMapa == 4) elitesMapaQuatro.insert(tipo);
            } else if (dados.arquetipo == Arquetipo::Chefe ||
                       dados.arquetipo == Arquetipo::ChefeMago) {
                ++chefesPorMapa[idMapa];
            } else {
                ++inimigosComunsPorMapa[idMapa];
            }
            break;
        }
        exigir(classificado);
        if (monstro->getNome() == "Arquimago do Mal") {
            ++arquimagos;
            exigir(local.mapa->obterBioma() == Bioma::ChefeFinal);
        }
    }
    exigir(arquimagos == 1);
    exigir(elitesMapaDois.size() == 1);
    exigir(elitesPorMapa[2] == 1);
    exigir(elitesPorMapa[4] == 2);
    exigir(elitesMapaQuatro.count(
               elitesMapaDois.count(TipoInimigo::AlquimistaDeFogo)
                   ? TipoInimigo::Urso
                   : TipoInimigo::AlquimistaDeFogo) == 1);
    for (int idMapa = 1; idMapa <= Campanha::QUANTIDADE_MAPAS; ++idMapa) {
        if (idMapa % 2 == 0) {
            exigir(inimigosComunsPorMapa[idMapa] == 0);
            exigir(elitesPorMapa[idMapa] == idMapa / 2);
        } else {
            Mapa* mapa = campanha.obterMapa(static_cast<std::size_t>(idMapa - 1));
            const std::vector<TipoInimigo> tipos =
                FabricaMonstros::doBioma(mapa->obterBioma());
            const int comunsEsperados = static_cast<int>(std::count_if(
                tipos.begin(), tipos.end(), [](TipoInimigo tipo) {
                    const DadosInimigo& d = FabricaMonstros::dados(tipo);
                    return !d.elite && d.arquetipo != Arquetipo::Chefe &&
                           d.arquetipo != Arquetipo::ChefeMago;
                }));
            exigir(inimigosComunsPorMapa[idMapa] == comunsEsperados);
        }
        exigir(chefesPorMapa[idMapa] ==
               ((idMapa == 4 || idMapa == 8 || idMapa == 13) ? 1 : 0));
    }

    return 0;
}
