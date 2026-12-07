#include <iostream>
#include <vector>
#include <memory>
#include <limits>
#include "mapa.h"
#include "Jogador.h"
#include "Monstro.h"
#include "FabricaMonstros.h"
#include "JogoEngine.h"
#include "GerenciadorSave.h"
#include "inventario.h"
#include "item.h"

int main() {
    try {
        Mapa floresta(1, "Floresta Sombria");
        Mapa masmorra(2, "Masmorra Antiga");

        floresta.adicionarObstaculo(3, 3, 2, 4);
        floresta.adicionarPassagem(9, 9, 9, 9, &masmorra, 0, 0, 0);
        masmorra.adicionarPassagem(0, 0, 0, 0, &floresta, 8, 9, 0);

        std::vector<Mapa*> todosMapas = { &floresta, &masmorra };

        Jogador heroi("Heroi", &floresta, 1, 1, 0);

        std::vector<std::unique_ptr<Monstro>> monstros;
        monstros.push_back(FabricaMonstros::criar(TipoInimigo::Goblin, &floresta, 2, 1, 0));
        monstros.push_back(FabricaMonstros::criar(TipoInimigo::GoblinArqueiro, &floresta, 5, 2, 0));
        monstros.push_back(FabricaMonstros::criar(TipoInimigo::Cultista, &masmorra, 4, 4, 0));

        JogoEngine engine(&floresta, &heroi, std::move(monstros), "data/relatorio_partida.txt");

        bool jogoCarregado = false;
        auto saves = GerenciadorSave::listarSavesDisponiveis("data");

        if (!saves.empty()) {
            std::cout << "=== BEM-VINDO AO RPG ===\n";
            std::cout << "Saves encontrados:\n";
            for (size_t i = 0; i < saves.size(); ++i) {
                std::cout << " [" << (i + 1) << "] " << saves[i] << "\n";
            }
            std::cout << "Digite o numero do save para carregar (ou 0 para Novo Jogo): ";

            int escolha = 0;
            if (std::cin >> escolha) {
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

                if (escolha > 0 && escolha <= static_cast<int>(saves.size())) {
                    Mapa* mapaCarregado = GerenciadorSave::carregarPartida(
                        saves[escolha - 1],
                        heroi,
                        todosMapas,
                        *engine.getInventario()
                    );
                    if (mapaCarregado != nullptr) {
                        engine.definirMapaAtual(mapaCarregado);
                    }
                    std::cout << "Save carregado com sucesso!\n";
                    jogoCarregado = true;
                }
            } else {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }

        if (!jogoCarregado) {
            Inventario* inv = engine.getInventario();
            if (inv != nullptr) {
                inv->adicionarItem(std::make_unique<Pocao>("Pocao de Vida", 30, false));
                inv->adicionarItem(std::make_unique<Arma>("Espada Longa", 5, 0.15f));
                inv->adicionarItem(std::make_unique<Escudo>("Escudo de Madeira", 3, 50));
            }
        }

        engine.iniciarModoInterativo();

    } catch (const std::exception& e) {
        std::cerr << "Erro fatal na execucao: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}