#include "GerenciadorSave.h"
#include "Excecoes.h"
#include "item.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <iostream>

namespace fs = std::filesystem;

std::string GerenciadorSave::gerarProximoNomeSave(const std::string& pastaSaves) {
    if (!fs::exists(pastaSaves)) {
        fs::create_directories(pastaSaves);
    }

    int numero = 1;
    while (true) {
        std::string candidato = pastaSaves + "/save" + std::to_string(numero) + ".txt";
        if (!fs::exists(candidato)) {
            return candidato;
        }
        numero++;
    }
}

std::vector<std::string> GerenciadorSave::listarSavesDisponiveis(const std::string& pastaSaves) {
    std::vector<std::string> saves;
    if (!fs::exists(pastaSaves)) {
        return saves;
    }

    for (const auto& entry : fs::directory_iterator(pastaSaves)) {
        if (entry.is_regular_file()) {
            std::string nomeArquivo = entry.path().filename().string();
            if (nomeArquivo.rfind("save", 0) == 0 && entry.path().extension() == ".txt") {
                saves.push_back(entry.path().string());
            }
        }
    }

    std::sort(saves.begin(), saves.end());
    return saves;
}

std::string GerenciadorSave::salvarPartida(const Jogador& jogador,
                                           const Mapa* mapaAtual,
                                           const Inventario& inventario,
                                           const std::string& pastaSaves) {
    std::string caminhoArquivo = gerarProximoNomeSave(pastaSaves);
    std::ofstream arquivo(caminhoArquivo);

    if (!arquivo.is_open()) {
        throw ArquivoNaoEncontradoException(caminhoArquivo);
    }

    Posicao::Dados pos = jogador.getPosicao().obterPosicao();
    int idMapa = mapaAtual ? mapaAtual->obterId() : 1;

    arquivo << "NOME: " << jogador.getNome() << "\n";
    arquivo << "SALA: " << idMapa << "\n";
    arquivo << "POSICAO: " << pos.x << " " << pos.y << " " << pos.z << "\n";
    arquivo << "VIDA: " << jogador.getVida() << "\n";
    arquivo << "BONUS_ATQ: " << jogador.getBonusAtaque() << "\n";
    arquivo << "BONUS_DEF: " << jogador.getBonusDefesa() << "\n";

    for (Item* item : inventario.getItens()) {
        if (!item) continue;

        if (auto* pocao = dynamic_cast<Pocao*>(item)) {
            arquivo << "ITEM_POCAO: " << pocao->obterPontosCura() << " " << pocao->getNome() << "\n";
        } else if (auto* arma = dynamic_cast<Arma*>(item)) {
            arquivo << "ITEM_ARMA: " << arma->getModificadorAtaque() << " " << arma->getNome() << "\n";
        } else if (auto* escudo = dynamic_cast<Escudo*>(item)) {
            arquivo << "ITEM_ESCUDO: " << escudo->getModificadorDefesa() << " " << escudo->getNome() << "\n";
        }
    }

    arquivo.close();
    return caminhoArquivo;
}

Mapa* GerenciadorSave::carregarPartida(const std::string& caminhoArquivo,
                                       Jogador& jogador,
                                       const std::vector<Mapa*>& mapasDisponiveis,
                                       Inventario& inventario) {
    std::string caminhoResolvido = caminhoArquivo;
    if (!fs::exists(caminhoResolvido) && fs::exists("data/" + caminhoArquivo)) {
        caminhoResolvido = "data/" + caminhoArquivo;
    }

    std::ifstream arquivo(caminhoResolvido);
    if (!arquivo.is_open()) {
        throw ArquivoNaoEncontradoException(caminhoResolvido);
    }

    int idMapa = 1;
    int posX = 0, posY = 0, posZ = 0;
    int vidaSalva = jogador.getVidaMaxima();
    int bonusAtq = 0;
    int bonusDef = 0;

    std::string linha;
    while (std::getline(arquivo, linha)) {
        if (linha.empty()) continue;

        std::istringstream iss(linha);
        std::string chave;
        iss >> chave;

        if (chave == "SALA:") {
            iss >> idMapa;
        } else if (chave == "POSICAO:") {
            iss >> posX >> posY >> posZ;
        } else if (chave == "VIDA:") {
            iss >> vidaSalva;
        } else if (chave == "BONUS_ATQ:") {
            iss >> bonusAtq;
        } else if (chave == "BONUS_DEF:") {
            iss >> bonusDef;
        } else if (chave == "ITEM_POCAO:") {
            int cura = 0;
            std::string nomeItem;
            iss >> cura;
            std::getline(iss >> std::ws, nomeItem);
            inventario.adicionarItem(std::make_unique<Pocao>(nomeItem, cura, false));
        } else if (chave == "ITEM_ARMA:") {
            int dano = 0;
            std::string nomeItem;
            iss >> dano;
            std::getline(iss >> std::ws, nomeItem);
            inventario.adicionarItem(std::make_unique<Arma>(nomeItem, dano, 0.1f));
        } else if (chave == "ITEM_ESCUDO:") {
            int defesa = 0;
            std::string nomeItem;
            iss >> defesa;
            std::getline(iss >> std::ws, nomeItem);
            inventario.adicionarItem(std::make_unique<Escudo>(nomeItem, defesa, 100));
        }
    }

    arquivo.close();

    Mapa* mapaDestino = mapasDisponiveis.empty() ? nullptr : mapasDisponiveis[0];
    for (Mapa* m : mapasDisponiveis) {
        if (m && m->obterId() == idMapa) {
            mapaDestino = m;
            break;
        }
    }

    if (mapaDestino) {
        jogador.getPosicao().definirMapa(mapaDestino, posX, posY, posZ);
    }

    int diferencaVida = jogador.getVida() - vidaSalva;
    if (diferencaVida != 0) {
        jogador.curar(-diferencaVida);
    }

    jogador.definirBonusAtaque(bonusAtq);
    jogador.definirBonusDefesa(bonusDef);

    return mapaDestino;
}