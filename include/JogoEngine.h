#ifndef JOGO_ENGINE_H
#define JOGO_ENGINE_H

#include <vector>
#include <string>
#include <memory>
#include "GerenciadorLog.h"
#include "mapa.h"
#include "Jogador.h"
#include "Monstro.h"

class JogoEngine {
private:
    Mapa* mapaAtual;
    std::vector<Mapa*> todosMapas; // Para gerenciar troca de salas/passagens
    Jogador* jogador;
    std::vector<std::unique_ptr<Monstro>> monstros;
    GerenciadorLog log;
    bool jogoEmAndamento;

    // Métodos auxiliares internos
    void exibirEstadoAtual() const;
    void processarComandoJogador(const std::string& comando);
    void processarMovimentoJogador(int dx, int dy);
    void processarAtaqueJogador();
    void executarTurnoMonstros();
    void tentarInvocarAliado(Monstro* invocador);
    Monstro* buscarMonstroMaisProximo(int& distanciaOut) const;

public:
    JogoEngine(Mapa* mapaInicial, Jogador* jogadorInicial,
               std::vector<std::unique_ptr<Monstro>> monstrosIniciais,
               const std::string& caminhoLog = "relatorio_partida.txt");

    ~JogoEngine() = default;

    // Loop principal da partida (Modo Interativo)
    void iniciarModoInterativo();

    // Avança o turno (ação dos monstros + verificação de fim de jogo)
    void atualizarTurno();

    // Verifica vitória (todos os monstros derrotados) ou derrota (jogador morreu)
    bool verificarFimDeJogo();

    // Gancho futuro para o sistema de Save/Load combinado com o grupo
    void salvarPartida(const std::string& caminhoSave) const;
};

#endif