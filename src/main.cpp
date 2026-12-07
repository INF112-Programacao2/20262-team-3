#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <memory>
#include <filesystem>
#include "mapa.h"
#include "Jogador.h"
#include "Monstro.h"
#include "FabricaMonstros.h"
#include "JogoEngine.h"
#include "GerenciadorSave.h"
#include "inventario.h"
#include "item.h"

namespace fs = std::filesystem;

static std::string lerNomeDoSave(const std::string& caminhoArquivo) {
    std::string caminhoResolvido = caminhoArquivo;
    if (!fs::exists(caminhoResolvido) && fs::exists("data/" + caminhoArquivo)) {
        caminhoResolvido = "data/" + caminhoArquivo;
    }

    std::ifstream arq(caminhoResolvido);
    std::string linha;
    while (std::getline(arq, linha)) {
        if (linha.rfind("NOME:", 0) == 0) {
            std::istringstream iss(linha.substr(5));
            std::string nome;
            std::getline(iss >> std::ws, nome);
            if (!nome.empty()) {
                return nome;
            }
        }
    }
    return "Heroi";
}

int main(int argc, char* argv[]) {
    try {
        // 1. Criação dos mapas e configurações
        Mapa floresta(1, "Floresta Sombria");
        Mapa masmorra(2, "Masmorra Antiga");

        floresta.adicionarObstaculo(3, 3, 2, 4);
        floresta.adicionarPassagem(9, 9, 9, 9, &masmorra, 0, 0, 0);
        masmorra.adicionarPassagem(0, 0, 0, 0, &floresta, 8, 9, 0);

        std::vector<Mapa*> todosMapas = { &floresta, &masmorra };

        bool modoCarregarSave = (argc > 1);
        std::string nomeHeroi;

        // 2. Define o nome do personagem: lê do save (se passado via CLI) ou pergunta ao jogador
        if (modoCarregarSave) {
            nomeHeroi = lerNomeDoSave(argv[1]);
        } else {
            std::cout << "=== BEM-VINDO AO RPG ===\n";
            std::cout << "Digite o nome do seu personagem: ";
            std::getline(std::cin, nomeHeroi);
            if (nomeHeroi.empty()) {
                nomeHeroi = "Aventureiro";
            }
        }

        // 3. Instancia o herói e os monstros
        Jogador heroi(nomeHeroi, &floresta, 1, 1, 0);

        std::vector<std::unique_ptr<Monstro>> monstros;
        monstros.push_back(FabricaMonstros::criar(TipoInimigo::Goblin, &floresta, 2, 1, 0));
        monstros.push_back(FabricaMonstros::criar(TipoInimigo::GoblinArqueiro, &floresta, 5, 2, 0));
        monstros.push_back(FabricaMonstros::criar(TipoInimigo::Cultista, &masmorra, 4, 4, 0));

        // 4. Inicializa a Engine
        JogoEngine engine(&floresta, &heroi, std::move(monstros), "data/relatorio_partida.txt");

        // 5. Carrega save se passado por argumento (ex: ./jogo_rpg save1.txt) ou cria itens iniciais
        if (modoCarregarSave) {
            std::string arquivoSave = argv[1];
            Mapa* mapaCarregado = GerenciadorSave::carregarPartida(
                arquivoSave,
                heroi,
                todosMapas,
                *engine.getInventario()
            );
            if (mapaCarregado != nullptr) {
                engine.definirMapaAtual(mapaCarregado);
            }
            std::cout << "Save '" << arquivoSave << "' carregado! Continuando como " << heroi.getNome() << ".\n";
        } else {
            Inventario* inv = engine.getInventario();
            if (inv != nullptr) {
                inv->adicionarItem(std::make_unique<Pocao>("Pocao de Vida", 30, false));
                inv->adicionarItem(std::make_unique<Arma>("Espada Longa", 5, 0.15f));
                inv->adicionarItem(std::make_unique<Escudo>("Escudo de Madeira", 3, 50));
            }
        }

        // 6. Inicia a partida
        engine.iniciarModoInterativo();

    } catch (const std::exception& e) {
        std::cerr << "Erro fatal na execucao: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}