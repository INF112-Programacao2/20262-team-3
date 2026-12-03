#include "JogoEngine.h"
#include "Combate.h"
#include "Cultista.h"
#include "FabricaMonstros.h"
#include "Excecoes.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>

JogoEngine::JogoEngine(Mapa* mapaInicial, Jogador* jogadorInicial,
                       std::vector<std::unique_ptr<Monstro>> monstrosIniciais,
                       const std::string& caminhoLog)
    : mapaAtual(mapaInicial),
      jogador(jogadorInicial),
      monstros(std::move(monstrosIniciais)),
      log(caminhoLog),
      jogoEmAndamento(false) {
    if (mapaAtual != nullptr) {
        todosMapas.push_back(mapaAtual);
    }
}

void JogoEngine::iniciarModoInterativo() {
    if (!jogador || !mapaAtual) {
        log.registrarEvento("ERRO CRITICO: Jogador ou Mapa nulo ao iniciar engine.");
        return;
    }

    jogoEmAndamento = true;
    log.registrarEvento("Partida iniciada no mapa: " + std::string(mapaAtual->obterNome()));

    std::string linhaComando;
    while (jogoEmAndamento && !verificarFimDeJogo()) {
        exibirEstadoAtual();

        std::cout << "\nComandos: [W/A/S/D] Mover | [ATACAR] Atacar | [USAR] Usar Pocao | [SAIR] Salvar e Sair\n> ";
        if (!std::getline(std::cin, linhaComando)) {
            break;
        }

        // Converte comando para maiúsculo para facilitar leitura
        std::string cmdUpper = linhaComando;
        std::transform(cmdUpper.begin(), cmdUpper.end(), cmdUpper.begin(), ::toupper);

        if (cmdUpper == "SAIR") {
            log.registrarEvento("Jogador encerrou a partida manualmente.");
            salvarPartida("save_partida.txt");
            jogoEmAndamento = false;
            break;
        }

        try {
            processarComandoJogador(cmdUpper);
            atualizarTurno();
        } catch (const std::exception& e) {
            // Erros de movimento inválido, alvo fora de alcance ou comando inválido
            // são registrados no log e NÃO consomem o turno do jogador
            log.registrarEvento(std::string("Aviso: ") + e.what());
        }
    }

    log.gerarRelatorioFinal();
}

void JogoEngine::exibirEstadoAtual() const {
    Posicao::Dados pos = jogador->getPosicao().obterPosicao();
    std::cout << "\n----------------------------------------\n";
    std::cout << "Mapa: " << (pos.mapa ? pos.mapa->obterNome() : "Desconhecido")
              << " | Posicao: (" << pos.x << ", " << pos.y << ", " << pos.z << ")\n";
    std::cout << "Heroi: " << jogador->getNome()
              << " | HP: " << jogador->getVida() << "/" << jogador->getVidaMaxima()
              << " | ATQ: " << jogador->calcularAtaque()
              << " | DEF: " << jogador->calcularDefesa() << "\n";

    std::cout << "Inimigos vivos na area:\n";
    for (const auto& m : monstros) {
        if (m && m->estaViva()) {
            Posicao::Dados mPos = m->getPosicao().obterPosicao();
            int dist = Combate::distancia(*jogador, *m);
            std::cout << " - [" << m->tipo() << "] " << m->getNome()
                      << " | HP: " << m->getVida() << "/" << m->getVidaMaxima()
                      << " | Pos: (" << mPos.x << "," << mPos.y << ")"
                      << " | Dist: " << dist << "\n";
        }
    }
    std::cout << "----------------------------------------\n";
}

void JogoEngine::processarComandoJogador(const std::string& comando) {
    if (comando.empty()) {
        throw ComandoInvalidoException("Comando vazio.");
    }

    if (comando == "W" || comando == "MOVER N" || comando == "NORTE") {
        processarMovimentoJogador(0, -1);
    } else if (comando == "S" || comando == "MOVER S" || comando == "SUL") {
        processarMovimentoJogador(0, 1);
    } else if (comando == "A" || comando == "MOVER O" || comando == "OESTE") {
        processarMovimentoJogador(-1, 0);
    } else if (comando == "D" || comando == "MOVER L" || comando == "LESTE") {
        processarMovimentoJogador(1, 0);
    } else if (comando == "ATACAR") {
        processarAtaqueJogador();
    } else if (comando == "USAR") {
        // Conectar com Inventario do Jogador quando subir no GitHub
        log.registrarEvento("Comando USAR aguardando integracao do modulo de Inventario.");
    } else {
        throw ComandoInvalidoException(comando);
    }
}

void JogoEngine::processarMovimentoJogador(int dx, int dy) {
    // Posicao::movimentar ja valida colisao com obstaculos e outras entidades no Mapa
    bool moveu = jogador->getPosicao().movimentar(dx, dy, 0);
    if (!moveu) {
        throw ForaDosLimitesException("Caminho bloqueado por obstaculo ou outra entidade.");
    }

    Posicao::Dados novaPos = jogador->getPosicao().obterPosicao();
    log.registrarEvento(jogador->getNome() + " moveu-se para (" +
                        std::to_string(novaPos.x) + ", " + std::to_string(novaPos.y) + ").");

    // Verifica se o jogador pisou em uma passagem para outra sala/mapa
    Mapa::Passagem passagem;
    if (novaPos.mapa && novaPos.mapa->verificarPassagens(novaPos.x, novaPos.y, passagem)) {
        if (passagem.mapaDestino != nullptr) {
            jogador->getPosicao().definirMapa(passagem.mapaDestino,
                                              passagem.destinoX,
                                              passagem.destinoY,
                                              passagem.destinoZ);
            mapaAtual = passagem.mapaDestino;
            log.registrarEvento(jogador->getNome() + " atravessou passagem para: " +
                                std::string(mapaAtual->obterNome()));
        }
    }

    // TODO (Integrante 3): Verificar se ha item coletavel na novaPos e adicionar ao inventario
}

void JogoEngine::processarAtaqueJogador() {
    int distancia = -1;
    Monstro* alvo = buscarMonstroMaisProximo(distancia);

    if (!alvo) {
        throw std::logic_error("Nenhum inimigo vivo no mapa atual para atacar.");
    }

    // Alcance padrao corpo a corpo = 1 (pode ser ajustado se o Integrante 3 adicionar armas de alcance)
    int alcanceJogador = 1;
    ResultadoAtaque res = Combate::executarAtaqueComAlcance(*jogador, *alvo, alcanceJogador);

    log.adicionarDanoCausado(res.danoCausado);
    log.registrarEvento(jogador->getNome() + " atacou " + alvo->getNome() +
                        " causando " + std::to_string(res.danoCausado) + " de dano!");

    if (res.inimigoDerrotado || !alvo->estaViva()) {
        log.incrementarMonstrosDerrotados();
        log.registrarEvento(alvo->getNome() + " (" + alvo->tipo() + ") foi derrotado!");
    }
}

Monstro* JogoEngine::buscarMonstroMaisProximo(int& distanciaOut) const {
    Monstro* maisProximo = nullptr;
    int menorDist = 999999;

    for (const auto& m : monstros) {
        if (m && m->estaViva()) {
            int d = Combate::distancia(*jogador, *m);
            // d >= 0 garante que estao no mesmo mapa
            if (d >= 0 && d < menorDist) {
                menorDist = d;
                maisProximo = m.get();
            }
        }
    }

    distanciaOut = (maisProximo != nullptr) ? menorDist : -1;
    return maisProximo;
}

void JogoEngine::atualizarTurno() {
    if (verificarFimDeJogo()) {
        return;
    }

    log.incrementarTurnos();
    executarTurnoMonstros();
    verificarFimDeJogo();
}

void JogoEngine::executarTurnoMonstros() {
    // Guarda quantos monstros existem antes do loop para que recem-invocados nao ajam no mesmo turno
    size_t qtdMonstrosNoTurno = monstros.size();

    for (size_t i = 0; i < qtdMonstrosNoTurno; ++i) {
        Monstro* m = monstros[i].get();
        if (!m || !m->estaViva()) {
            continue;
        }

        // Ignora monstros que estao em outras salas/mapas diferentes do jogador
        int dist = Combate::distancia(*m, *jogador);
        if (dist < 0) {
            continue;
        }

        // Contrato do Cultista.h: atualiza recarga e verifica invocacao
        m->passarTurno();
        if (m->querInvocar()) {
            tentarInvocarAliado(m);
            continue;
        }

        // TODO (Integrante 3): Substituir esta logica basica pela classe Bot quando estiver pronta
        if (Combate::alvoAoAlcance(*m, *jogador, m->getAlcance())) {
            std::vector<Entidade*> alvosPossiveis = { jogador };
            ResultadoArea resArea = Combate::executarAtaqueDeMonstro(*m, *jogador, alvosPossiveis);

            for (const auto& atingido : resArea.atingidos) {
                if (atingido.alvo == jogador) {
                    log.adicionarDanoSofrido(atingido.resultado.danoCausado);
                    log.registrarEvento(m->getNome() + " (" + m->tipo() + ") atacou " +
                                        jogador->getNome() + " causando " +
                                        std::to_string(atingido.resultado.danoCausado) + " de dano!");
                }
            }
        } else {
            // Aproximacao simples (placeholder ate o Bot do Integrante 3 entrar)
            Posicao::Dados pMonstro = m->getPosicao().obterPosicao();
            Posicao::Dados pJogador = jogador->getPosicao().obterPosicao();

            int dx = (pJogador.x > pMonstro.x) ? 1 : (pJogador.x < pMonstro.x ? -1 : 0);
            int dy = (pJogador.y > pMonstro.y) ? 1 : (pJogador.y < pMonstro.y ? -1 : 0);

            // Tenta mover no eixo X primeiro; se bloqueado, tenta no eixo Y
            if (dx != 0 && m->getPosicao().movimentar(dx, 0, 0)) {
                log.registrarEvento(m->getNome() + " aproximou-se do jogador.");
            } else if (dy != 0 && m->getPosicao().movimentar(0, dy, 0)) {
                log.registrarEvento(m->getNome() + " aproximou-se do jogador.");
            }
        }

        if (!jogador->estaViva()) {
            break;
        }
    }
}

void JogoEngine::tentarInvocarAliado(Monstro* invocador) {
    Cultista* cultista = dynamic_cast<Cultista*>(invocador);
    if (!cultista) {
        return;
    }

    Posicao::Dados pos = cultista->getPosicao().obterPosicao();
    // Tenta celulas adjacentes (Norte, Sul, Leste, Oeste) para invocar o aliado
    const int deltas[4][2] = {{0, -1}, {0, 1}, {1, 0}, {-1, 0}};

    for (const auto& d : deltas) {
        int nx = pos.x + d[0];
        int ny = pos.y + d[1];
        try {
            auto novoMonstro = FabricaMonstros::criar(cultista->tipoInvocado(), pos.mapa, nx, ny, pos.z);
            cultista->registrarInvocacao();
            log.registrarEvento(cultista->getNome() + " invocou um " + novoMonstro->getNome() + "!");
            monstros.push_back(std::move(novoMonstro));
            return;
        } catch (const std::exception&) {
            // Celula ocupada ou obstaculo: tenta a proxima direcao
        }
    }
}

bool JogoEngine::verificarFimDeJogo() {
    if (!jogador->estaViva()) {
        log.registrarEvento("DERROTA! " + jogador->getNome() + " caiu em combate.");
        jogoEmAndamento = false;
        return true;
    }

    bool algumMonstroVivo = false;
    for (const auto& m : monstros) {
        if (m && m->estaViva()) {
            algumMonstroVivo = true;
            break;
        }
    }

    if (!algumMonstroVivo) {
        log.registrarEvento("VITORIA! Todos os inimigos foram derrotados.");
        jogoEmAndamento = false;
        return true;
    }

    return false;
}

void JogoEngine::salvarPartida(const std::string& caminhoSave) const {
    // TODO (Proximo passo): Implementar serializacao do mapaAtual e inventario em caminhoSave
    std::cout << "[Save] Estrutura pronta para salvar estado em: " << caminhoSave << std::endl;
}