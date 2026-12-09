#include "JogoEngine.h"
#include "Combate.h"
#include "Cultista.h"
#include "FabricaMonstros.h"
#include "Excecoes.h"
#include "inventario.h"
#include "controladorbot.h"
#include "GerenciadorSave.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <chrono>
#include <random>
#include <utility>

namespace {

const char* nomeArmadilha(TipoArmadilha tipo) {
    switch (tipo) {
        case TipoArmadilha::BuracoFolhas: return "Buraco com folhas";
        case TipoArmadilha::AtiradorFlechas: return "Atirador de flechas";
        case TipoArmadilha::PilarSombrio: return "Pilar sombrio";
    }
    return "Armadilha desconhecida";
}

const char* nomeDirecao(DirecaoArmadilha direcao) {
    switch (direcao) {
        case DirecaoArmadilha::Norte: return "Norte";
        case DirecaoArmadilha::Leste: return "Leste";
        case DirecaoArmadilha::Sul: return "Sul";
        case DirecaoArmadilha::Oeste: return "Oeste";
    }
    return "Desconhecida";
}

}  // namespace

JogoEngine::JogoEngine(Mapa* mapaInicial, Jogador* jogadorInicial,
                       std::vector<std::unique_ptr<Monstro>> monstrosIniciais,
                       const std::string& caminhoLog,
                       int capacidadeInventario)
    : mapaAtual(mapaInicial),
      jogador(jogadorInicial),
      inventarioJogador(std::make_unique<Inventario>(capacidadeInventario)),
      monstros(std::move(monstrosIniciais)),
      log(caminhoLog),
      jogoEmAndamento(false),
      jogadorEntrouEmCelula(false) {
    if (mapaAtual != nullptr) {
        todosMapas.push_back(mapaAtual);
    }
}

JogoEngine::~JogoEngine() = default;

Inventario* JogoEngine::getInventario() {
    return inventarioJogador.get();
}

void JogoEngine::iniciarModoInterativo() {
    if (!jogador || !mapaAtual) {
        log.registrarEvento("ERRO CRITICO: Jogador ou Mapa nulo ao iniciar engine.");
        return;
    }

    auto inicioPartida = std::chrono::steady_clock::now();

    jogoEmAndamento = true;
    log.registrarEvento("Partida iniciada por " + jogador->getNome() +
                        " no mapa: " + std::string(mapaAtual->obterNome()));

    std::string linhaComando;
    while (jogoEmAndamento && !verificarFimDeJogo()) {
        exibirEstadoAtual();

        std::cout << "\nComandos: [W/A/S/D] Mover | [ATACAR] Atacar | [ABRIR] Bau adjacente | [INVENTARIO] Ver Itens | [USAR <nome>] Usar/Equipar | [SAIR] Salvar e Sair\n> ";
        if (!std::getline(std::cin, linhaComando)) {
            break;
        }

        if (linhaComando == "SAIR" || linhaComando == "sair") {
            log.registrarEvento("Jogador encerrou a partida manualmente.");
            salvarPartida("data");
            jogoEmAndamento = false;
            break;
        }

        try {
            processarComandoJogador(linhaComando);
            atualizarTurno();
        } catch (const std::exception& e) {
            // Erros de comando, movimento ou item inválido não consomem o turno
            log.registrarEvento(std::string("Aviso: ") + e.what());
        }
    }

    auto fimPartida = std::chrono::steady_clock::now();
    std::chrono::duration<double> duracao = fimPartida - inicioPartida;
    double segundosTotais = duracao.count();

    int minutos = static_cast<int>(segundosTotais) / 60;
    double segundosRestantes = segundosTotais - (minutos * 60);

    std::ostringstream ossTempo;
    ossTempo << std::fixed << std::setprecision(2)
             << "Tempo total de execucao (Speedrun): "
             << minutos << "m " << segundosRestantes << "s ("
             << segundosTotais << "s)";

    log.registrarEvento(ossTempo.str());
    log.gerarRelatorioFinal();
}

void JogoEngine::exibirEstadoAtual() const {
    Posicao::Dados pos = jogador->getPosicao().obterPosicao();
    std::cout << "\n----------------------------------------\n";
    std::cout << "Mapa: " << (pos.mapa ? pos.mapa->obterNome() : "Desconhecido")
              << (pos.mapa ? " (" + std::to_string(pos.mapa->obterId()) + ")" : "")
              << " | Posicao: (" << pos.x << ", " << pos.y << ", " << pos.z << ")\n";
    std::cout << "Heroi: " << jogador->getNome()
              << " | HP: " << jogador->getVida() << "/" << jogador->getVidaMaxima()
              << " | ATQ: " << jogador->calcularAtaque()
              << " | DEF: " << jogador->calcularDefesa() << "\n";

    if (pos.mapa != nullptr) {
        std::vector<std::string> terreno(
            static_cast<std::size_t>(pos.mapa->obterAltura()),
            std::string(static_cast<std::size_t>(pos.mapa->obterLargura()), '.'));
        for (int y = 0; y < pos.mapa->obterAltura(); ++y) {
            for (int x = 0; x < pos.mapa->obterLargura(); ++x) {
                if (pos.mapa->verificarColisao(x, y)) terreno[y][x] = '#';
                Mapa::Passagem passagem;
                if (pos.mapa->verificarPassagens(x, y, passagem) &&
                    passagem.mapaDestino != nullptr) {
                    terreno[y][x] = '>';
                }
            }
        }
        for (const Mapa::LocalizacaoBau& bau : pos.mapa->bausFechados()) {
            terreno[bau.y][bau.x] = 'B';
        }
        for (const Mapa::Armadilha& armadilha : pos.mapa->armadilhasVisiveis()) {
            const char simbolo = armadilha.tipo == TipoArmadilha::AtiradorFlechas
                                     ? 'A'
                                     : (armadilha.tipo == TipoArmadilha::PilarSombrio
                                            ? 'P' : '^');
            terreno[armadilha.y][armadilha.x] = simbolo;
        }
        for (const auto& monstro : monstros) {
            if (monstro && monstro->estaViva()) {
                const Posicao::Dados posMonstro =
                    monstro->getPosicao().obterPosicao();
                if (posMonstro.mapa == pos.mapa) {
                    terreno[posMonstro.y][posMonstro.x] = 'M';
                }
            }
        }
        terreno[pos.y][pos.x] = '@';

        std::cout << "Terreno (@ voce, M inimigo, # obstaculo, B bau, "
                     "A flecha, P pilar, ^ buraco revelado, > proxima area)\n";
        std::cout << "  ";
        for (int x = 0; x < pos.mapa->obterLargura(); ++x) {
            std::cout << x % 10;
        }
        std::cout << "\n";
        for (int y = 0; y < pos.mapa->obterAltura(); ++y) {
            std::cout << y % 10 << " " << terreno[y] << "\n";
        }
    }

    std::cout << "Inimigos vivos na area:\n";
    for (const auto& m : monstros) {
        if (m && m->estaViva()) {
            Posicao::Dados mPos = m->getPosicao().obterPosicao();
            if (mPos.mapa != pos.mapa) continue;
            int dist = Combate::distancia(*jogador, *m);
            std::cout << " - [" << m->tipo() << "] " << m->getNome()
                      << " | HP: " << m->getVida() << "/" << m->getVidaMaxima()
                      << " | Pos: (" << mPos.x << "," << mPos.y << ")"
                      << " | Dist: " << dist << "\n";
        }
    }
    if (pos.mapa != nullptr) {
        for (const Mapa::LocalizacaoBau& bau : pos.mapa->bausFechados()) {
            std::cout << "Bau com item em (" << bau.x << "," << bau.y
                      << ") - abra de uma celula adjacente\n";
        }
        for (const Mapa::Armadilha& armadilha : pos.mapa->armadilhasVisiveis()) {
            std::cout << nomeArmadilha(armadilha.tipo) << " em ("
                      << armadilha.x << "," << armadilha.y;
            if (armadilha.tipo == TipoArmadilha::AtiradorFlechas) {
                std::cout << "), direcao: " << nomeDirecao(armadilha.direcao);
            } else if (armadilha.tipo == TipoArmadilha::PilarSombrio) {
                std::cout << "), alcance: " << armadilha.alcance;
            } else {
                std::cout << ")";
            }
            std::cout << "\n";
        }
    }
    std::cout << "----------------------------------------\n";
}

void JogoEngine::processarComandoJogador(const std::string& comandoOriginal) {
    if (comandoOriginal.empty()) {
        throw ComandoInvalidoException("Comando vazio.");
    }

    std::istringstream iss(comandoOriginal);
    std::string acao;
    iss >> acao;

    std::string acaoUpper = acao;
    std::transform(acaoUpper.begin(), acaoUpper.end(), acaoUpper.begin(), ::toupper);

    if (acaoUpper == "W" || acaoUpper == "NORTE") {
        processarMovimentoJogador(0, -1);
    } else if (acaoUpper == "S" || acaoUpper == "SUL") {
        processarMovimentoJogador(0, 1);
    } else if (acaoUpper == "A" || acaoUpper == "OESTE") {
        processarMovimentoJogador(-1, 0);
    } else if (acaoUpper == "D" || acaoUpper == "LESTE") {
        processarMovimentoJogador(1, 0);
    } else if (acaoUpper == "ATACAR") {
        processarAtaqueJogador();
    } else if (acaoUpper == "ABRIR" || acaoUpper == "SAQUEAR") {
        processarAberturaBau();
    } else if (acaoUpper == "INVENTARIO" || acaoUpper == "INV") {
        exibirInventario();
        throw std::runtime_error("Inventario consultado.");
    } else if (acaoUpper == "USAR") {
        std::string nomeItem;
        std::getline(iss >> std::ws, nomeItem);
        if (nomeItem.empty()) {
            throw ComandoInvalidoException("Informe o nome do item. Ex: USAR Pocao");
        }
        processarUsoItem(nomeItem);
    } else {
        throw ComandoInvalidoException(comandoOriginal);
    }
}

void JogoEngine::exibirInventario() const {
    std::cout << "\n=== INVENTARIO DE " << jogador->getNome() << " ===\n";
    auto itens = inventarioJogador->getItens();
    if (itens.empty()) {
        std::cout << "(Vazio)\n";
        return;
    }
    for (const Item* item : itens) {
        std::cout << " - " << item->getNome()
                  << " (HP: +" << item->getModificadorVida()
                  << ", ATQ: +" << item->getModificadorAtaque()
                  << ", DEF: +" << item->getModificadorDefesa() << ")\n";
    }
}

void JogoEngine::processarUsoItem(const std::string& nomeItem) {
    auto itens = inventarioJogador->getItens();
    Item* alvo = nullptr;

    for (Item* item : itens) {
        if (item->getNome() == nomeItem) {
            alvo = item;
            break;
        }
    }

    if (!alvo) {
        throw std::logic_error("Item '" + nomeItem + "' nao encontrado no inventario.");
    }

    alvo->usar(jogador);
    log.registrarEvento(jogador->getNome() + " usou/equipou: " + alvo->getNome() + ".");

    if (dynamic_cast<Pocao*>(alvo) != nullptr) {
        inventarioJogador->removerItem(alvo);
    }
}

void JogoEngine::processarAberturaBau() {
    const Posicao::Dados pos = jogador->getPosicao().obterPosicao();
    if (pos.mapa == nullptr || !pos.mapa->possuiBauAdjacente(pos.x, pos.y)) {
        throw std::logic_error("Nao ha bau fechado ao alcance.");
    }
    if (!inventarioJogador->temEspaco()) {
        throw std::logic_error("Inventario cheio; o bau continua fechado.");
    }

    std::unique_ptr<Item> item = pos.mapa->abrirBauAdjacente(pos.x, pos.y);
    if (!item) {
        throw std::logic_error("Nao foi possivel retirar o item do bau.");
    }
    const std::string nomeItem = item->getNome();
    if (!inventarioJogador->adicionarItem(std::move(item))) {
        throw std::logic_error("Inventario cheio; o item nao foi coletado.");
    }

    log.incrementarItensColetados();
    log.registrarEvento(jogador->getNome() + " abriu um bau e coletou: " +
                        nomeItem + ".");
}

void JogoEngine::processarMovimentoJogador(int dx, int dy) {
    const Posicao::Dados posicaoAnterior = jogador->getPosicao().obterPosicao();
    Mapa* mapaAnterior = posicaoAnterior.mapa;
    Mapa::Passagem passagem;
    if (mapaAnterior != nullptr &&
        mapaAnterior->verificarPassagens(posicaoAnterior.x + dx,
                                         posicaoAnterior.y + dy, passagem) &&
        passagem.mapaDestino != nullptr &&
        passagem.mapaDestino->obterId() > mapaAnterior->obterId()) {
        for (const auto& monstro : monstros) {
            if (monstro && monstro->estaViva() &&
                monstro->getPosicao().obterPosicao().mapa == mapaAnterior) {
                throw std::logic_error(
                    "Derrote os inimigos deste mapa antes de avancar.");
            }
        }
    }

    bool moveu = jogador->getPosicao().movimentar(dx, dy, 0);
    if (!moveu) {
        throw ForaDosLimitesException("Caminho bloqueado por obstaculo ou outra entidade.");
    }

    Posicao::Dados novaPos = jogador->getPosicao().obterPosicao();
    mapaAtual = novaPos.mapa;
    log.registrarEvento(jogador->getNome() + " moveu-se para (" +
                        std::to_string(novaPos.x) + ", " + std::to_string(novaPos.y) + ").");

    if (novaPos.mapa != mapaAnterior && novaPos.mapa != nullptr) {
        log.registrarEvento(jogador->getNome() + " atravessou passagem para: " +
                            std::string(novaPos.mapa->obterNome()));
        if (std::find(todosMapas.begin(), todosMapas.end(), novaPos.mapa) ==
            todosMapas.end()) {
            todosMapas.push_back(novaPos.mapa);
        }
    }
    jogadorEntrouEmCelula = true;
}

void JogoEngine::processarAtaqueJogador() {
    int distancia = -1;
    Monstro* alvo = buscarMonstroMaisProximo(distancia);

    if (!alvo) {
        throw std::logic_error("Nenhum inimigo vivo no mapa atual para atacar.");
    }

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
    processarArmadilhas();
    jogadorEntrouEmCelula = false;
    if (verificarFimDeJogo()) {
        return;
    }
    executarTurnoMonstros();
    verificarFimDeJogo();
}

void JogoEngine::processarArmadilhas() {
    if (jogador == nullptr || !jogador->estaViva()) return;

    const Posicao::Dados pos = jogador->getPosicao().obterPosicao();
    if (pos.mapa == nullptr) return;

    const std::vector<Mapa::ResultadoArmadilha> resultados =
        pos.mapa->ativarArmadilhas(pos.x, pos.y, jogadorEntrouEmCelula);
    for (const Mapa::ResultadoArmadilha& resultado : resultados) {
        const int dano = jogador->receberDano(resultado.dano);
        log.adicionarDanoSofrido(dano);
        if (resultado.reveladaAgora) {
            log.registrarEvento("O chao cedeu: o buraco com folhas foi revelado e causou " +
                                std::to_string(dano) + " de dano.");
        } else {
            log.registrarEvento(std::string(nomeArmadilha(resultado.tipo)) +
                                " atingiu " + jogador->getNome() + " causando " +
                                std::to_string(dano) + " de dano.");
        }
        if (!jogador->estaViva()) break;
    }
}

void JogoEngine::executarTurnoMonstros() {
    size_t qtdMonstrosNoTurno = monstros.size();

    for (size_t i = 0; i < qtdMonstrosNoTurno; ++i) {
        Monstro* m = monstros[i].get();
        if (!m || !m->estaViva()) {
            continue;
        }
        if (m->estaIncapacitada()) {
            m->atualizarIncapacitado();
            continue;
        }

        int dist = Combate::distancia(*m, *jogador);
        if (dist < 0) {
            continue;
        }

        m->passarTurno();
        if (Cultista* cultista = dynamic_cast<Cultista*>(m)) {
            cultista->definirDistanciaDoHeroi(dist);
        }
        if (m->querInvocar()) {
            tentarInvocarAliado(m);
            if (!jogador->estaViva()) break;
            continue;
        }

        int vidaAntes = jogador->getVida();

        if (Combate::alvoAoAlcance(*m, *jogador, m->getAlcance())) {
            std::vector<Entidade*> alvosPossiveis = { jogador };
            ResultadoArea resArea = Combate::executarAtaqueDeMonstro(*m, *jogador, alvosPossiveis);

            for (const auto& atingido : resArea.atingidos) {
                if (atingido.alvo == jogador) {
                    log.registrarEvento(m->getNome() + " (" + m->tipo() + ") atacou " +
                                        jogador->getNome() + " causando " +
                                        std::to_string(atingido.resultado.danoCausado) + " de dano!");
                }
            }
        } else {
            Posicao::Dados pMonstro = m->getPosicao().obterPosicao();
            Posicao::Dados pJogador = jogador->getPosicao().obterPosicao();

            int dx = (pJogador.x > pMonstro.x) ? 1 : (pJogador.x < pMonstro.x ? -1 : 0);
            int dy = (pJogador.y > pMonstro.y) ? 1 : (pJogador.y < pMonstro.y ? -1 : 0);

            Mapa* mapaMonstro = pMonstro.mapa;
            bool moveu = false;
            if (dx != 0 &&
                (mapaMonstro == nullptr ||
                 !mapaMonstro->possuiBuracoFolhas(pMonstro.x + dx, pMonstro.y))) {
                moveu = m->getPosicao().movimentar(dx, 0, 0, false);
            }
            if (!moveu && dy != 0 &&
                (mapaMonstro == nullptr ||
                 !mapaMonstro->possuiBuracoFolhas(pMonstro.x, pMonstro.y + dy))) {
                moveu = m->getPosicao().movimentar(0, dy, 0, false);
            }
            if (moveu) {
                log.registrarEvento(m->getNome() + " aproximou-se do jogador.");
            }
        }

        int danoSofridoNoTurno = vidaAntes - jogador->getVida();
        if (danoSofridoNoTurno > 0) {
            log.adicionarDanoSofrido(danoSofridoNoTurno);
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
    const int offsets[20][2] = {
        {-2,-1},{-2,0},{-2,1},{-1,-2},{-1,-1},{-1,0},{-1,1},{-1,2},
        {0,-2},{0,-1},{0,1},{0,2},
        {1,-2},{1,-1},{1,0},{1,1},{1,2},
        {2,-1},{2,0},{2,1}
    };

    TipoInimigo tipoInvocado = cultista->tipoInvocado();
    std::vector<std::pair<int, int>> casasValidas;
    if (pos.mapa != nullptr) {
        auto adicionarCasaSeValida = [&](int x, int y) {
            Mapa::Passagem passagem;
            if (!pos.mapa->dentroDosLimites(x, y) ||
                pos.mapa->verificarColisao(x, y) ||
                pos.mapa->verificarColisaoEntidade(x, y, pos.z, -1) ||
                pos.mapa->existeArmadilhaEm(x, y) ||
                pos.mapa->verificarPassagens(x, y, passagem)) {
                return;
            }
            casasValidas.push_back({x, y});
        };
        for (const auto& d : offsets)
            adicionarCasaSeValida(pos.x + d[0], pos.y + d[1]);

        if (casasValidas.empty()) {
            for (int y = 0; y < pos.mapa->obterAltura(); ++y)
                for (int x = 0; x < pos.mapa->obterLargura(); ++x)
                    adicionarCasaSeValida(x, y);
        }
    }

    if (!casasValidas.empty()) {
       std::random_device fonteAleatoria;
       std::uniform_int_distribution<std::size_t> escolherCasa(
           0, casasValidas.size() - 1);
       const auto& casa = casasValidas[escolherCasa(fonteAleatoria)];
       auto novoMonstro = FabricaMonstros::criar(
           tipoInvocado, pos.mapa, casa.first, casa.second, pos.z, true);
       novoMonstro->setIncapacitada(2);
       cultista->registrarInvocacao();
       log.registrarEvento(cultista->getNome() + " invocou um " +
                           novoMonstro->getNome() + "!");
       monstros.push_back(std::move(novoMonstro));
       return;
    }

    log.registrarEvento("o herói sufocou na horda");
    std::cout << "o herói sufocou na horda\n";
    jogador->matar();
}

bool JogoEngine::verificarFimDeJogo() {
    if (jogador && jogador->estaViva()) {
        Posicao::Dados hp = jogador->getPosicao().obterPosicao();
        if (hp.mapa) {
            int ocupados = 0, inimigos = 0;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dy == 0) continue;
                    int nx = hp.x + dx, ny = hp.y + dy;
                    if (!hp.mapa->dentroDosLimites(nx,ny) ||
                        hp.mapa->verificarColisao(nx,ny)) { ++ocupados; continue; }
                    bool ocupadaPorInimigo = false;
                    for (const auto& m : monstros) {
                        if (!m || !m->estaViva()) continue;
                        Posicao::Dados mp = m->getPosicao().obterPosicao();
                        if (mp.mapa == hp.mapa && mp.x == nx && mp.y == ny) {
                            ocupadaPorInimigo = true; break;
                        }
                    }
                    if (ocupadaPorInimigo) { ++ocupados; ++inimigos; }
                }
            }
            if (ocupados == 8 && inimigos >= 4) {
                log.registrarEvento("o herói sufocou na horda");
                std::cout << "o herói sufocou na horda\n";
                jogador->matar();
            }
        }
    }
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

void JogoEngine::salvarPartida(const std::string& pastaSaves) const {
    try {
        std::string arquivoCriado = GerenciadorSave::salvarPartida(
            *jogador, mapaAtual, *inventarioJogador, monstros, todosMapas,
            pastaSaves, &log
        );
        std::cout << "[Save] Partida salva automaticamente em: " << arquivoCriado << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[Erro ao salvar] " << e.what() << "\n";
    }
}

void JogoEngine::carregarPartida(const std::string& caminhoArquivo) {
    std::vector<Mapa*> mapas;
    for (Mapa* mapa : todosMapas) if (mapa) mapas.push_back(mapa);
    Mapa* carregado = GerenciadorSave::carregarPartida(
        caminhoArquivo, *jogador, mapas, *inventarioJogador, monstros, &log);
    if (carregado) mapaAtual = carregado;
}

void JogoEngine::registrarMapas(const std::vector<Mapa*>& mapas) {
    todosMapas = mapas;
}