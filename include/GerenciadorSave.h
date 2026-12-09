#ifndef GERENCIADOR_SAVE_H
#define GERENCIADOR_SAVE_H

#include <string>
#include <vector>
#include <memory>
#include "mapa.h"
#include "Jogador.h"
#include "Monstro.h"
#include "inventario.h"

class GerenciadorSave {
public:
    static std::string gerarProximoNomeSave(const std::string& pastaSaves = "data");
    static std::vector<std::string> listarSavesDisponiveis(const std::string& pastaSaves = "data");

    static std::string salvarPartida(const Jogador& jogador,
                                     const Mapa* mapaAtual,
                                     const std::vector<Mapa*>& todosMapas,
                                     const std::vector<std::unique_ptr<Monstro>>& monstros,
                                     const Inventario& inventario,
                                     const std::string& pastaSaves = "data");

    static Mapa* carregarPartida(const std::string& caminhoArquivo,
                                 Jogador& jogador,
                                 const std::vector<Mapa*>& mapasDisponiveis,
                                 std::vector<std::unique_ptr<Monstro>>& monstros,
                                 Inventario& inventario);
};

#endif