#ifndef JOGO_ENGINE_H
#define JOGO_ENGINE_H

#include <vector>
#include <string>
#include <memory>
#include "GerenciadorLog.h"
#include "mapa.h"
#include "Jogador.h"
#include "Monstro.h"
#include "inventario.h"

class JogoEngine {
private:
    Mapa* mapaAtual;
    std::vector<Mapa*> todosMapas;
    Jogador* jogador;
    std::unique_ptr<Inventario> inventarioJogador;
    std::vector<std::unique_ptr<Monstro>> monstros;
    GerenciadorLog log;
    bool jogoEmAndamento;

    // Métodos auxiliares internos
    void exibirEstadoAtual() const;
    void processarComandoJogador(const std::string& comandoOriginal);
    void processarMovimentoJogador(int dx, int dy);
    void processarAtaqueJogador();
    void exibirInventario() const;
    void processarUsoItem(const std::string& nomeItem);
    void executarTurnoMonstros();
    void tentarInvocarAliado(Monstro* invocador);
    Monstro* buscarMonstroMaisProximo(int& distanciaOut) const;

public:
    JogoEngine(Mapa* mapaInicial, Jogador* jogadorInicial,
               std::vector<std::unique_ptr<Monstro>> monstrosIniciais,
               const std::string& caminhoLog = "data/relatorio_partida.txt",
               int capacidadeInventario = 10);

    ~JogoEngine();

    // Getters e Setters para integração com main.cpp e GerenciadorSave
    Inventario* getInventario();
    void definirMapaAtual(Mapa* novoMapa) { mapaAtual = novoMapa; }

    void iniciarModoInterativo();
    void atualizarTurno();
    bool verificarFimDeJogo();
    void salvarPartida(const std::string& pastaSaves = "data") const;
};

#endif