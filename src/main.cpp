#include <iostream>
#include <utility>
#include "Campanha.h"
#include "Jogador.h"
#include "JogoEngine.h"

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
        Campanha campanha;
        Mapa* mapaInicial = campanha.mapaInicial();
        Jogador heroi("Heroi", mapaInicial, 1, 1, 0);
        auto monstros = campanha.liberarMonstros();

        JogoEngine engine(mapaInicial, &heroi, std::move(monstros),
                          "relatorio_partida.txt",
                          static_cast<int>(Campanha::QUANTIDADE_MAPAS));
        engine.iniciarModoInterativo();

    } catch (const std::exception& e) {
        std::cerr << "Erro fatal na execucao: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}