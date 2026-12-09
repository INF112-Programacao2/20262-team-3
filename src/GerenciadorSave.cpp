#include "GerenciadorSave.h"
#include "Excecoes.h"
#include "item.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace {

Mapa* buscarMapaPorId(const std::vector<Mapa*>& mapas, int id) {
    for (Mapa* m : mapas) {
        if (m && m->obterId() == id) {
            return m;
        }
    }
    return nullptr;
}

void ajustarVidaExata(Entidade& entidade, int vidaAlvo) {
    if (vidaAlvo < 0) vidaAlvo = 0;
    if (vidaAlvo > entidade.getVidaMaxima()) vidaAlvo = entidade.getVidaMaxima();

    int atual = entidade.getVida();
    if (vidaAlvo < atual) {
        int danoNecessario = atual - vidaAlvo;
        // Compensa a defesa da entidade para que receberDano subtraia exatamente danoNecessario
        entidade.receberDano(danoNecessario + entidade.calcularDefesa());
    } else if (vidaAlvo > atual) {
        entidade.curar(vidaAlvo - atual);
    }
}

} // namespace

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
                                           const std::vector<Mapa*>& todosMapas,
                                           const std::vector<std::unique_ptr<Monstro>>& monstros,
                                           const Inventario& inventario,
                                           const std::string& pastaSaves) {
    std::string caminhoArquivo = gerarProximoNomeSave(pastaSaves);
    std::ofstream arquivo(caminhoArquivo);

    if (!arquivo.is_open()) {
        throw ArquivoNaoEncontradoException(caminhoArquivo);
    }

    Posicao::Dados pos = jogador.getPosicao().obterPosicao();
    int idMapa = mapaAtual ? mapaAtual->obterId() : 1;

    // Cabeçalho obrigatório em ordem estrita
    arquivo << "NOME: " << jogador.getNome() << "\n";
    arquivo << "SALA: " << idMapa << "\n";
    arquivo << "POSICAO: " << pos.x << " " << pos.y << " " << pos.z << "\n";
    arquivo << "VIDA: " << jogador.getVida() << "\n";
    arquivo << "BONUS_ATQ: " << jogador.getBonusAtaque() << "\n";
    arquivo << "BONUS_DEF: " << jogador.getBonusDefesa() << "\n";

    // Estado de todos os monstros da campanha (indice, idMapa, x, y, z, vida)
    for (std::size_t i = 0; i < monstros.size(); ++i) {
        if (!monstros[i]) continue;
        Posicao::Dados mPos = monstros[i]->getPosicao().obterPosicao();
        int mMapaId = mPos.mapa ? mPos.mapa->obterId() : -1;
        arquivo << "MONSTRO: " << i << " " << mMapaId << " "
                << mPos.x << " " << mPos.y << " " << mPos.z << " "
                << monstros[i]->getVida() << "\n";
    }

    // Estado dos baús fechados em cada mapa
    for (const Mapa* m : todosMapas) {
        if (!m) continue;
        for (const auto& bau : m->bausFechados()) {
            arquivo << "BAU_FECHADO: " << m->obterId() << " " << bau.x << " " << bau.y << "\n";
        }
    }

    // Itens do inventário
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
                                       std::vector<std::unique_ptr<Monstro>>& monstros,
                                       Inventario& inventario) {
    std::string caminhoResolvido = caminhoArquivo;
    if (!fs::exists(caminhoResolvido) && fs::exists("data/" + caminhoArquivo)) {
        caminhoResolvido = "data/" + caminhoArquivo;
    }

    std::ifstream arquivo(caminhoResolvido);
    if (!arquivo.is_open()) {
        throw ArquivoNaoEncontradoException(caminhoResolvido);
    }

    std::vector<std::string> linhas;
    std::string linha;
    while (std::getline(arquivo, linha)) {
        if (!linha.empty()) {
            linhas.push_back(linha);
        }
    }
    arquivo.close();

    // Validação estrita: exige pelo menos as 6 linhas obrigatórias do cabeçalho
    if (linhas.size() < 6) {
        throw std::runtime_error("Arquivo de save invalido ou incompleto (cabecalho ausente).");
    }

    auto exigirPrefixo = [](const std::string& ln, const std::string& prefixo) -> std::string {
        if (ln.rfind(prefixo, 0) != 0) {
            throw std::runtime_error("Arquivo de save fora do padrao esperado. Esperado '" +
                                     prefixo + "', encontrado: '" + ln + "'");
        }
        return ln.substr(prefixo.size());
    };

    // 1. NOME:
    std::string restoNome = exigirPrefixo(linhas[0], "NOME: ");
    if (restoNome.empty()) {
        throw std::runtime_error("Campo NOME vazio no arquivo de save.");
    }

    // 2. SALA:
    int idMapa = 0;
    {
        std::istringstream iss(exigirPrefixo(linhas[1], "SALA: "));
        if (!(iss >> idMapa)) {
            throw std::runtime_error("Valor invalido no campo SALA do save.");
        }
    }

    // 3. POSICAO:
    int posX = 0, posY = 0, posZ = 0;
    {
        std::istringstream iss(exigirPrefixo(linhas[2], "POSICAO: "));
        if (!(iss >> posX >> posY >> posZ)) {
            throw std::runtime_error("Valores invalidos no campo POSICAO do save.");
        }
    }

    // 4. VIDA:
    int vidaSalva = 0;
    {
        std::istringstream iss(exigirPrefixo(linhas[3], "VIDA: "));
        if (!(iss >> vidaSalva) || vidaSalva <= 0) {
            throw std::runtime_error("Valor invalido no campo VIDA do save.");
        }
    }

    // 5. BONUS_ATQ:
    int bonusAtq = 0;
    {
        std::istringstream iss(exigirPrefixo(linhas[4], "BONUS_ATQ: "));
        if (!(iss >> bonusAtq) || bonusAtq < 0) {
            throw std::runtime_error("Valor invalido no campo BONUS_ATQ do save.");
        }
    }

    // 6. BONUS_DEF:
    int bonusDef = 0;
    {
        std::istringstream iss(exigirPrefixo(linhas[5], "BONUS_DEF: "));
        if (!(iss >> bonusDef) || bonusDef < 0) {
            throw std::runtime_error("Valor invalido no campo BONUS_DEF do save.");
        }
    }

    // Estrutura auxiliar para registrar baús que continuam fechados no save
    struct BauSalvo {
        int idMapa;
        int x;
        int y;
    };
    std::vector<BauSalvo> bausQueContinuamFechados;

    // 7. Lê as linhas seguintes (MONSTRO:, BAU_FECHADO:, ITEM_*) rejeitando qualquer tag desconhecida
    for (std::size_t i = 6; i < linhas.size(); ++i) {
        const std::string& ln = linhas[i];

        if (ln.rfind("MONSTRO: ", 0) == 0) {
            std::istringstream iss(ln.substr(9));
            std::size_t idx = 0;
            int mMapaId = 0, mx = 0, my = 0, mz = 0, mVida = 0;
            if (!(iss >> idx >> mMapaId >> mx >> my >> mz >> mVida)) {
                throw std::runtime_error("Linha MONSTRO corrompida no save: " + ln);
            }
            if (idx < monstros.size() && monstros[idx]) {
                if (mVida <= 0) {
                    // Monstro já havia sido derrotado: mata e libera a célula do grid
                    ajustarVidaExata(*monstros[idx], 0);
                    monstros[idx]->getPosicao().liberarCelula();
                } else {
                    Mapa* mMapa = buscarMapaPorId(mapasDisponiveis, mMapaId);
                    if (mMapa) {
                        monstros[idx]->getPosicao().definirMapa(mMapa, mx, my, mz);
                    }
                    ajustarVidaExata(*monstros[idx], mVida);
                }
            }
        } else if (ln.rfind("BAU_FECHADO: ", 0) == 0) {
            std::istringstream iss(ln.substr(13));
            BauSalvo b{};
            if (!(iss >> b.idMapa >> b.x >> b.y)) {
                throw std::runtime_error("Linha BAU_FECHADO corrompida no save: " + ln);
            }
            bausQueContinuamFechados.push_back(b);
        } else if (ln.rfind("ITEM_POCAO: ", 0) == 0) {
            std::istringstream iss(ln.substr(12));
            int cura = 0;
            std::string nomeItem;
            if (!(iss >> cura) || !(std::getline(iss >> std::ws, nomeItem)) || nomeItem.empty()) {
                throw std::runtime_error("Linha ITEM_POCAO corrompida no save: " + ln);
            }
            inventario.adicionarItem(std::make_unique<Pocao>(nomeItem, cura, false));
        } else if (ln.rfind("ITEM_ARMA: ", 0) == 0) {
            std::istringstream iss(ln.substr(11));
            int dano = 0;
            std::string nomeItem;
            if (!(iss >> dano) || !(std::getline(iss >> std::ws, nomeItem)) || nomeItem.empty()) {
                throw std::runtime_error("Linha ITEM_ARMA corrompida no save: " + ln);
            }
            inventario.adicionarItem(std::make_unique<Arma>(nomeItem, dano, 0.1f));
        } else if (ln.rfind("ITEM_ESCUDO: ", 0) == 0) {
            std::istringstream iss(ln.substr(13));
            int defesa = 0;
            std::string nomeItem;
            if (!(iss >> defesa) || !(std::getline(iss >> std::ws, nomeItem)) || nomeItem.empty()) {
                throw std::runtime_error("Linha ITEM_ESCUDO corrompida no save: " + ln);
            }
            inventario.adicionarItem(std::make_unique<Escudo>(nomeItem, defesa, 100));
        } else {
            // Qualquer tag desconhecida (ex: TEST ETC:) invalida o save imediatamente
            throw std::runtime_error("Tag desconhecida no arquivo de save: '" + ln + "'");
        }
    }

    // Marca como abertos os baús da campanha que não estavam na lista de fechados do save
    for (Mapa* m : mapasDisponiveis) {
        if (!m) continue;
        for (const auto& bauAtual : m->bausFechados()) {
            bool estavaFechado = false;
            for (const auto& salvo : bausQueContinuamFechados) {
                if (salvo.idMapa == m->obterId() && salvo.x == bauAtual.x && salvo.y == bauAtual.y) {
                    estavaFechado = true;
                    break;
                }
            }
            if (!estavaFechado) {
                // Abre e descarta o item do baú, pois o jogador já o havia coletado antes de salvar
                m->abrirBauAdjacente(bauAtual.x, bauAtual.y);
            }
        }
    }

    // Reposiciona o jogador e restaura vida (sem cura negativa!) e bônus
    Mapa* mapaDestino = buscarMapaPorId(mapasDisponiveis, idMapa);
    if (!mapaDestino) {
        throw std::runtime_error("ID de sala invalido no arquivo de save: " + std::to_string(idMapa));
    }

    jogador.getPosicao().definirMapa(mapaDestino, posX, posY, posZ);
    ajustarVidaExata(jogador, vidaSalva);
    jogador.definirBonusAtaque(bonusAtq);
    jogador.definirBonusDefesa(bonusDef);

    return mapaDestino;
}