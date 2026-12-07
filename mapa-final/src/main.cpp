#include <iostream>
#include <utility>
#include "Campanha.h"
#include "Jogador.h"
#include "JogoEngine.h"

int main() {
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