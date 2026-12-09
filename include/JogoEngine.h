#ifndef JOGO_ENGINE_H
#define JOGO_ENGINE_H

#include <vector>
#include <string>
#include <memory>
#include "GerenciadorLog.h"
#include "mapa.h"
#include "Jogador.h"
#include "Monstro.h"

class Inventario; // Forward declaration do módulo do Integrante 3

class JogoEngine {
private:
    Mapa* mapaAtual;
    std::vector<Mapa*> todosMapas;
    Jogador* jogador;
    std::unique_ptr<Inventario> inventarioJogador;
    std::vector<std::unique_ptr<Monstro>> monstros;
    GerenciadorLog log;
    bool jogoEmAndamento;
    bool jogadorEntrouEmCelula;

    // Métodos auxiliares internos
    void exibirEstadoAtual() const;
    void processarComandoJogador(const std::string& comandoOriginal);
    void processarMovimentoJogador(int dx, int dy);
    void processarAtaqueJogador();
    void exibirInventario() const;
    void processarUsoItem(const std::string& nomeItem);
    void processarAberturaBau();
    void processarArmadilhas();
    void executarTurnoMonstros();
    void tentarInvocarAliado(Monstro* invocador);
    Monstro* buscarMonstroMaisProximo(int& distanciaOut) const;

public:
    JogoEngine(Mapa* mapaInicial, Jogador* jogadorInicial,
               std::vector<std::unique_ptr<Monstro>> monstrosIniciais,
               const std::string& caminhoLog = "data/relatorio_partida.txt",
               int capacidadeInventario = 10);

    ~JogoEngine();

    // Acesso ao inventário e mapa para o main.cpp / GerenciadorSave
    Inventario* getInventario();
    void definirMapaAtual(Mapa* novoMapa) { mapaAtual = novoMapa; }

    void iniciarModoInterativo();
    void atualizarTurno();
    bool verificarFimDeJogo();
    void salvarPartida(const std::string& pastaSaves = "data") const;
    void carregarPartida(const std::string& caminhoArquivo);
    void registrarMapas(const std::vector<Mapa*>& mapas);
};

#endif