#ifndef GERENCIADOR_SAVE_H
#define GERENCIADOR_SAVE_H

#include <string>
#include <vector>
#include "mapa.h"
#include "Jogador.h"
#include "inventario.h"

class GerenciadorSave {
public:
    static std::string gerarProximoNomeSave(const std::string& pastaSaves = "data");
    static std::vector<std::string> listarSavesDisponiveis(const std::string& pastaSaves = "data");

    static std::string salvarPartida(const Jogador& jogador,
                                     const Mapa* mapaAtual,
                                     const Inventario& inventario,
                                     const std::string& pastaSaves = "data");

    static Mapa* carregarPartida(const std::string& caminhoArquivo,
                                 Jogador& jogador,
                                 const std::vector<Mapa*>& mapasDisponiveis,
                                 Inventario& inventario);
};

#endif