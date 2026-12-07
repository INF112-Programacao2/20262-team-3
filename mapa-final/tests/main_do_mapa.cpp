#include <array>
#include <memory>
#include <queue>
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

    if (mapa->verificarColisao(1, 1)) return alcancaveis;
    alcancaveis[1][1] = true;
    fila.push({1, 1});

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

    Mapa flechas(5, "Galeria", Bioma::Ruinas, 12, 12);
    flechas.adicionarArmadilha(TipoArmadilha::AtiradorFlechas, 2, 2, 10,
                               DirecaoArmadilha::Leste);
    flechas.adicionarArmadilha(TipoArmadilha::AtiradorFlechas, 8, 8, 10,
                               DirecaoArmadilha::Oeste);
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
        exigir(alcancaveis[1][1]);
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
            exigir(mapa->verificarPassagens(10, 10, passagem));
            exigir(passagem.mapaDestino == campanha.obterMapa(indice + 1));
            exigir(alcancaveis[10][10]);
        } else {
            exigir(alcancaveis[1][1] && alcancaveis[4][1]);
            exigir(!mapa->verificarPassagens(10, 10, passagem));
        }
        exigir(!mapa->verificarPassagens(1, 1, passagem));
    }

    for (std::size_t primeiro = 0; primeiro < campanha.quantidadeMapas(); ++primeiro) {
        for (std::size_t segundo = primeiro + 1;
             segundo < campanha.quantidadeMapas(); ++segundo) {
            bool terrenoDiferente = false;
            for (int y = 0; y < 12 && !terrenoDiferente; ++y) {
                for (int x = 0; x < 12; ++x) {
                    if (campanha.obterMapa(primeiro)->verificarColisao(x, y) !=
                        campanha.obterMapa(segundo)->verificarColisao(x, y)) {
                        terrenoDiferente = true;
                        break;
                    }
                }
            }
            exigir(terrenoDiferente);
        }
    }

    exigir(FabricaMonstros::doBioma(Bioma::Floresta).size() == 5);
    exigir(FabricaMonstros::doBioma(Bioma::Ruinas).size() == 4);
    exigir(FabricaMonstros::doBioma(Bioma::Castelo).size() == 4);
    exigir(FabricaMonstros::doBioma(Bioma::ChefeFinal).size() == 1);

    auto monstros = campanha.liberarMonstros();
    int arquimagos = 0;
    for (const auto& monstro : monstros) {
        const Posicao::Dados local = monstro->getPosicao().obterPosicao();
        exigir(local.mapa != nullptr);
        if (monstro->getNome() == "Arquimago do Mal") {
            ++arquimagos;
            exigir(local.mapa->obterBioma() == Bioma::ChefeFinal);
        }
    }
    exigir(arquimagos == 1);

    return 0;
}
