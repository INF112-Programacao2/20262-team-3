#include <iostream>
#include <vector>
#include <memory>
#include "mapa.h"
#include "Jogador.h"
#include "Monstro.h"
#include "FabricaMonstros.h"
#include "JogoEngine.h"

int main() {
    try {
        // 1. Cria o mapa inicial e um obstáculo de teste
        Mapa floresta(1, "Floresta Sombria");
        floresta.adicionarObstaculo(3, 3, 2, 4);

        // 2. Cria o jogador na posição (1, 1, 0)
        Jogador heroi("Heroi", &floresta, 1, 1, 0);

        // 3. Cria alguns monstros usando a FabricaMonstros do Integrante 1
        std::vector<std::unique_ptr<Monstro>> monstros;
        monstros.push_back(FabricaMonstros::criar(TipoInimigo::Goblin, &floresta, 2, 1, 0));
        monstros.push_back(FabricaMonstros::criar(TipoInimigo::GoblinArqueiro, &floresta, 5, 2, 0));

        // 4. Inicia a Engine e roda o modo interativo
        JogoEngine engine(&floresta, &heroi, std::move(monstros), "relatorio_partida.txt");
        engine.iniciarModoInterativo();

    } catch (const std::exception& e) {
        std::cerr << "Erro fatal na execucao: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}