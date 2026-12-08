#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <utility>
#include <filesystem>
#include "Campanha.h"
#include "Jogador.h"
#include "JogoEngine.h"
#include "GerenciadorSave.h"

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
        fs::create_directories("data");

        Campanha campanha;
        Mapa* mapaInicial = campanha.mapaInicial();
        auto monstros = campanha.liberarMonstros();

        // Monta a lista com todos os mapas da campanha para que o GerenciadorSave
        // consiga reposicionar o jogador em qualquer sala salva
        std::vector<Mapa*> todosMapas;
        for (std::size_t i = 0; i < campanha.quantidadeMapas(); ++i) {
            todosMapas.push_back(campanha.obterMapa(i));
        }

        bool modoCarregarSave = (argc > 1);
        std::string nomeHeroi;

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

        Jogador heroi(nomeHeroi, mapaInicial, 1, 1, 0);

        JogoEngine engine(mapaInicial, &heroi, std::move(monstros),
                          "data/relatorio_partida.txt",
                          static_cast<int>(Campanha::QUANTIDADE_MAPAS));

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
            std::cout << "Save '" << arquivoSave << "' carregado! Continuando como "
                      << heroi.getNome() << ".\n";
        }

        engine.iniciarModoInterativo();

    } catch (const std::exception& e) {
        std::cerr << "Erro fatal na execucao: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}