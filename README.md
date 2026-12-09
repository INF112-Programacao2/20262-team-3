# ⚔️ 2026/2-Grupo-3 — RPG em Grid (C++)

![C++](https://img.shields.io/badge/C%2B%2B-17-blue?logo=cplusplus)
![UFV](https://img.shields.io/badge/UFV-INF%20112%20Programação%20II-red)
![Build](https://img.shields.io/badge/Build-Makefile-brightgreen)


O sistema é um **RPG em Grid** desenvolvido em C++17 com foco nos pilares da Programação Orientada a Objetos (POO), gerenciamento moderno de memória (`std::unique_ptr`), modularidade e tratamento de exceções. O jogo conta com exploração entre múltiplos mapas interconectados, sistema de combate, inventário com itens polimórficos, persistência de partidas (save/load) e geração automática de relatórios.

---

## 📋 Funcionalidades

| Módulo | Funcionalidade | Descrição |
| :--- | :--- | :--- |
| **Motor do Jogo (`JogoEngine`)** | Loop Principal | Gerencia o estado da partida, transição entre mapas, interações do modo interativo (`iniciarModoInterativo`) e integração com o bot (`ControladorBot`). |
| **Exploração (`Mapa` e `Posicao`)** | Navegação em Grid | Suporte a múltiplos mapas conectados por passagens (**Floresta Sombria** ↔ **Masmorra Antiga**) e bloqueio por obstáculos. |
| **Sistema de Combate (`Combate`)** | Batalhas por Turnos | Resolução de encontros entre o jogador e os monstros posicionados no mapa. |
| **Inimigos (`FabricaMonstros`)** | Geração de Criaturas | Criação dinâmica de inimigos via padrão Factory (`Goblin`, `GoblinArqueiro`, `Cultista`, `Chefe`), gerenciados com ponteiros inteligentes (`std::unique_ptr`). |
| **Inventário e Itens** | Gestão de Equipamentos | Armazenamento e uso de itens distintos: **Poções** (cura), **Armas** (dano e chance de crítico) e **Escudos** (defesa e durabilidade). |
| **Persistência (`GerenciadorSave`)** | Salvar e Carregar | Detecção automática de saves na pasta `data/`, permitindo retomar partidas (posição, mapa atual, atributos e inventário) ou iniciar um Novo Jogo. |
| **Relatórios (`GerenciadorLog`)** | Log de Partida | Registro automático dos eventos e resultados da partida exportados para `data/relatorio_partida.txt`. |

---

## Regras de Negócio e Fluxo Principal

1. **Inicialização e Carregamento de Partida:**
   - Ao iniciar, o programa garante a existência do diretório `data/` e instancia a `Campanha` completa (mapas, obstáculos, armadilhas, baús e inimigos).
   - **Carregar Save:** Caso o executável receba o caminho de um arquivo como argumento via linha de comando (`argc > 1`), o jogo lê o nome do herói e restaura o estado da partida (jogador, mapa atual e inventário) via `GerenciadorSave::carregarPartida`, buscando o arquivo no caminho informado ou dentro de `data/`.
   - **Novo Jogo:** Sem argumentos, o jogo solicita o nome do personagem (padrão `"Aventureiro"` caso fique vazio) e posiciona o herói no mapa inicial (`Floresta - Clareira`) na coordenada `(1, 1, 0)`.

2. **Inventário, Baús e Itens:**
   - O herói inicia com o **inventário vazio**, com capacidade máxima igual à quantidade de mapas da campanha (`13` espaços).
   - Cada mapa contém um **baú fechado** na coordenada `(6, 9)` (que também funciona como obstáculo), podendo ser aberto a partir de uma célula adjacente com os comandos `ABRIR` ou `SAQUEAR`.
   - Cada baú guarda uma poção (`Pocao de <Nome do Mapa>`) cujo valor de cura escala conforme o bioma: **15** na Floresta, **20** nas Ruínas, **25** no Castelo e **40** na Câmara do Chefe Final.

3. **Campanha, Mapas, Armadilhas e Inimigos:**
   - A campanha é composta por **13 mapas** de dimensões `12x12` (IDs de `1` a `13`), divididos em **4 biomas**: *Floresta* (IDs 1–4), *Ruínas* (IDs 5–8), *Castelo* (IDs 9–12) e *Chefe Final* (ID 13 – `Camara do Arquimago`).
   - **Progressão e Passagens:** Os mapas 1 a 12 possuem uma passagem na coordenada `(10, 10)` que leva ao mapa seguinte em `(1, 1, 0)`. O avanço para um mapa de ID superior só é liberado após derrotar todos os inimigos vivos da área atual.
   - **Obstáculos e Armadilhas:** Cada mapa possui 3 blocos de obstáculos e **2 armadilhas** específicas do seu bioma (limite máximo de 2 por mapa):
     - *Floresta:* `BuracoFolhas` (dano `15`; oculta até o jogador pisar, sendo revelada e desativada após o acionamento).
     - *Ruínas:* `AtiradorFlechas` (dano `10`; dispara em linha reta na direção configurada, bloqueado por obstáculos).
     - *Castelo e Chefe Final:* `PilarSombrio` (dano `20`; atinge em área com alcance `3` em distância de Manhattan).
   - **Distribuição de Inimigos:** Os 12 primeiros mapas abrigam 2 inimigos cada (em `(4, 1)` e `(9, 6)`), incluindo *Goblin*, *GoblinArqueiro*, *Urso*, *AlquimistaDeFogo*, *GoblinChefe*, *Capanga*, *Bandido*, *AlquimistaDeVeneno*, *LiderDaGangue*, *GuerreiroDoCastelo*, *MortoVivo*, *ArqueiroDoCastelo* e *Cultista* (capaz de invocar aliados). O 13º mapa contém o chefe final, *ArquimagoDoMal*, em `(4, 1)`.

4. **Sistema de Save, Fim de Jogo e Relatório:**
   - Durante o modo interativo, o comando `SAIR` salva automaticamente o progresso (jogador, mapa atual e inventário) na pasta `data/` por meio do `GerenciadorSave` e encerra a execução.
   - A partida termina em **derrota** se o herói morrer, ou em **vitória** quando todos os monstros da campanha forem derrotados. Ao encerrar, a engine contabiliza o tempo total de execução (*Speedrun*) e gera o relatório completo em `data/relatorio_partida.txt`.

5. **Tratamento de Exceções:**
   - O projeto define três exceções customizadas herdadas de `std::runtime_error` (`Excecoes.h`): `ArquivoNaoEncontradoException`, `ComandoInvalidoException` e `ForaDosLimitesException`.
   - **Loop de Turnos (`JogoEngine`):** Um bloco `try-catch` captura erros de comandos inválidos, colisões, tentativa de avançar com inimigos vivos ou problemas com baús/inventário, registrando o aviso no log **sem consumir o turno do jogador**.
   - **Global (`main.cpp`):** Todo o fluxo principal é encapsulado por um `try-catch` global para `std::exception`, exibindo a mensagem de erro fatal em `std::cerr` e encerrando o programa de forma segura com código `1`.

---

## 📐 Diagrama de Classes

```mermaid
classDiagram
    direction TB

    %% ==========================================
    %% HIERARQUIA DE ENTIDADES
    %% ==========================================
    class Entidade {
        <<abstract>>
        #string nome
        #Posicao posicao
        #int vidaMaxima
        #int vida
        #int ataqueBase
        #int defesaBase
        +Entidade(nome, mapa, x, y, z, vida, ataque, defesa)
        +calcularAtaque() int
        +calcularDefesa() int
        +atacar(alvo : Entidade)* int
        +receberDano(danoBruto : int) int
        +curar(quantidade : int) void
        +estaViva() bool
        +getNome() string
        +getPosicao() Posicao
        +getVida() int
        +getVidaMaxima() int
    }

    class Jogador {
        -int bonusAtaque
        -int bonusDefesa
        -int danoCausado
        -int danoSofrido
        -int inimigosDerrotados
        +VIDA_PADRAO : int$
        +ATAQUE_PADRAO : int$
        +DEFESA_PADRAO : int$
        +calcularAtaque() int
        +calcularDefesa() int
        +atacar(alvo : Entidade) int
        +receberDano(danoBruto : int) int
        +definirBonusAtaque(bonus : int) void
        +definirBonusDefesa(bonus : int) void
        +getBonusAtaque() int
        +getBonusDefesa() int
        +getDanoCausado() int
        +getDanoSofrido() int
        +getInimigosDerrotados() int
    }

    class Monstro {
        <<abstract>>
        -int alcanceBase
        -int raioAreaBase
        +ALCANCE_PADRAO : int$
        +tipo()* string
        +getAlcance() int
        +getRaioArea() int
        +atacar(alvo : Entidade) int
        +defender() void
        +querInvocar() bool
        +passarTurno() void
    }

    class Guerreiro {
        +VIDA_PADRAO : int$
        +ATAQUE_PADRAO : int$
        +DEFESA_PADRAO : int$
        +ALCANCE_GUERREIRO : int$
        +tipo() string
    }

    class Arqueiro {
        +VIDA_PADRAO : int$
        +ATAQUE_PADRAO : int$
        +DEFESA_PADRAO : int$
        +ALCANCE_ARQUEIRO : int$
        +tipo() string
    }

    class Mago {
        +VIDA_PADRAO : int$
        +ATAQUE_PADRAO : int$
        +DEFESA_PADRAO : int$
        +ALCANCE_MAGO : int$
        +tipo() string
        +atacar(alvo : Entidade) int
    }

    class Cultista {
        -int turnosDesdeInvocacao
        -int invocacoesRealizadas
        +INTERVALO_INVOCACAO : int$
        +MAX_INVOCACOES : int$
        +tipo() string
        +querInvocar() bool
        +passarTurno() void
        +registrarInvocacao() void
        +tipoInvocado() TipoInimigo
        +getInvocacoesRealizadas() int
    }

    class Chefe {
        -int ataquesRealizados
        -bool posturaDefensiva
        -bool ataqueMagico
        +ATAQUES_ATE_FORTE : int$
        +MULTIPLICADOR_FORTE : int$
        +MULTIPLICADOR_DEFESA : int$
        +tipo() string
        +calcularDefesa() int
        +atacar(alvo : Entidade) int
        +defender() void
        +emPosturaDefensiva() bool
        +proximoAtaqueEForte() bool
        +getAtaquesRealizados() int
    }

    Entidade <|-- Jogador
    Entidade <|-- Monstro
    Monstro <|-- Guerreiro
    Monstro <|-- Arqueiro
    Monstro <|-- Mago
    Mago <|-- Cultista
    Monstro <|-- Chefe

    %% ==========================================
    %% ITENS E INVENTÁRIO
    %% ==========================================
    class Item {
        <<abstract>>
        #string nome
        #int modificadorVida
        #int modificadorAtaque
        #int modificadorDefesa
        +usar(heroi : Jogador*)* void
        +getNome() string
        +getModificadorVida() int
        +getModificadorAtaque() int
        +getModificadorDefesa() int
    }

    class Pocao {
        -int pontosCura
        -bool eCuraPercentual
        +usar(heroi : Jogador*) void
        +obterPontosCura() int
    }

    class Arma {
        -int danoBonus
        -float chanceCritico
        +usar(heroi : Jogador*) void
        +calcularDanoCritico() int
    }

    class Escudo {
        -int reducaoDano
        -int durabilidade
        +usar(heroi : Jogador*) void
        +bloquearAtaque(danoEntrada : int) int
    }

    class Inventario {
        -vector~unique_ptr~Item~~ itens
        -int capacidadeMaxima
        +adicionarItem(item : unique_ptr~Item~) bool
        +removerItem(itemRawPtr : Item*) void
        +aplicarModificador() void
        +getItens() vector~Item*~
        +temEspaco() bool
    }

    Item <|-- Pocao
    Item <|-- Arma
    Item <|-- Escudo
    Inventario *-- "0..*" Item : possui
    Item ..> Jogador : usa em

    %% ==========================================
    %% MAPA E POSIÇÃO
    %% ==========================================
    class Mapa {
        -int id
        -char nome[128]
        -Bioma bioma
        -int largura
        -int altura
        -Obstaculo* obstaculos
        -Passagem* passagens
        -Ocupacao* entidades
        -vector~Armadilha~ armadilhas
        -vector~Bau~ baus
        +dentroDosLimites(x, y) bool
        +adicionarObstaculo(...) void
        +adicionarPassagem(...) void
        +registrarEntidade(x, y, z) int
        +atualizarEntidade(indice, x, y, z) void
        +removerEntidade(indice) void
        +verificarColisao(x, y) bool
        +verificarColisaoEntidade(x, y, z, idx) bool
        +verificarPassagens(x, y, saida) bool
        +adicionarArmadilha(...) void
        +ativarArmadilhas(x, y, entrou) vector~ResultadoArmadilha~
        +adicionarBau(x, y, item) void
        +abrirBauAdjacente(x, y) unique_ptr~Item~
    }

    class Posicao {
        -int x
        -int y
        -int z
        -Mapa* mapaAtual
        -int indiceEntidadeMapa
        +movimentar(dx, dy, dz, ativarPassagem) bool
        +definirMapa(novoMapa, x, y, z) bool
        +ocuparCelula() bool
        +liberarCelula() void
        +obterPosicao() Dados
    }

    Entidade *-- "1" Posicao : possui
    Posicao --> "0..1" Mapa : referencia
    Mapa *-- "0..*" Item : guarda em baus

    %% ==========================================
    %% MOTOR, CAMPANHA E GERENCIADORES
    %% ==========================================
    class JogoEngine {
        -Mapa* mapaAtual
        -vector~Mapa*~ todosMapas
        -Jogador* jogador
        -unique_ptr~Inventario~ inventarioJogador
        -vector~unique_ptr~Monstro~~ monstros
        -GerenciadorLog log
        -bool jogoEmAndamento
        -bool jogadorEntrouEmCelula
        +getInventario() Inventario*
        +definirMapaAtual(novoMapa : Mapa*) void
        +iniciarModoInterativo() void
        +atualizarTurno() void
        +verificarFimDeJogo() bool
        +salvarPartida(pastaSaves : string) void
    }

    class Campanha {
        +QUANTIDADE_MAPAS : size_t$
        -vector~unique_ptr~Mapa~~ mapas
        -vector~unique_ptr~Monstro~~ monstros
        +mapaInicial() Mapa*
        +obterMapa(indice : size_t) Mapa*
        +quantidadeMapas() size_t
        +liberarMonstros() vector~unique_ptr~Monstro~~
    }

    class GerenciadorLog {
        -string arquivoSaida
        -vector~string~ historicoEventos
        -int turnosJogados
        -int danoCausado
        -int danoSofrido
        -int monstrosDerrotados
        -int itensColetados
        +registrarEvento(evento : string) void
        +gerarRelatorioFinal() void
        +incrementarTurnos() void
        +adicionarDanoCausado(dano : int) void
        +adicionarDanoSofrido(dano : int) void
        +incrementarMonstrosDerrotados() void
        +incrementarItensColetados() void
    }

    class GerenciadorSave {
        <<utility>>
        +gerarProximoNomeSave(pasta : string)$ string
        +listarSavesDisponiveis(pasta : string)$ vector~string~
        +salvarPartida(jogador, mapa, inv, pasta)$ string
        +carregarPartida(caminho, jogador, mapas, inv)$ Mapa*
    }

    JogoEngine *-- "1" Inventario : possui
    JogoEngine *-- "0..*" Monstro : gerencia
    JogoEngine *-- "1" GerenciadorLog : possui
    JogoEngine --> "1" Jogador : controla
    JogoEngine --> "1..*" Mapa : gerencia
    Campanha *-- "13" Mapa : cria e possui
    Campanha o-- "0..*" Monstro : cria e libera
    GerenciadorSave ..> Jogador : salva/carrega
    GerenciadorSave ..> Mapa : salva/carrega
    GerenciadorSave ..> Inventario : salva/carrega

    %% ==========================================
    %% COMBATE, IA E FÁBRICA
    %% ==========================================
    class Combate {
        <<utility>>
        +DIVISOR_RESPINGO : int$
        +executarAtaque(atacante, alvo)$ ResultadoAtaque
        +distancia(a, b)$ int
        +alvoAoAlcance(atacante, alvo, alcance)$ bool
        +executarAtaqueComAlcance(atacante, alvo, alcance)$ ResultadoAtaque
        +executarAtaqueEmArea(...)$ ResultadoArea
        +executarAtaqueDeMonstro(...)$ ResultadoArea
    }

    class ControladorBot {
        <<utility>>
        +executarTurno(bot : Monstro*, alvo : Jogador*, mapa : Mapa*)$ void
        -estrategiaGuerreiro(bot, alvo, mapa)$ void
        -estrategiaMago(bot, alvo, mapa)$ void
        -estrategiaChefe(bot, alvo, mapa)$ void
        -estaNoAlcance(bot, alvo, alcance)$ bool
        -moverEmDirecaoAoAlvo(bot, alvo, mapa)$ void
    }

    class FabricaMonstros {
        <<factory>>
        +dados(tipo : TipoInimigo)$ DadosInimigo
        +doBioma(bioma : Bioma)$ vector~TipoInimigo~
        +criar(tipo, mapa, x, y, z)$ unique_ptr~Monstro~
    }

    Combate ..> Entidade : calcula dano
    Combate ..> Monstro : ataque com alcance/area
    ControladorBot ..> Monstro : comanda
    ControladorBot ..> Jogador : mira
    ControladorBot ..> Mapa : navega
    FabricaMonstros ..> Monstro : instancia
    FabricaMonstros ..> Mapa : posiciona em

    %% ==========================================
    %% ENUMS E EXCEÇÕES
    %% ==========================================
    class Bioma {
        <<enumeration>>
        Floresta
        Ruinas
        Castelo
        ChefeFinal
    }

    class TipoInimigo {
        <<enumeration>>
        Goblin
        GoblinArqueiro
        AlquimistaDeFogo
        GoblinChefe
        Urso
        Capanga
        Bandido
        AlquimistaDeVeneno
        LiderDaGangue
        GuerreiroDoCastelo
        ArqueiroDoCastelo
        MortoVivo
        Cultista
        ArquimagoDoMal
    }

    class Arquetipo {
        <<enumeration>>
        Guerreiro
        Arqueiro
        Mago
        Cultista
        Chefe
        ChefeMago
    }

    class runtime_error {
        <<std>>
    }
    class ArquivoNaoEncontradoException
    class ComandoInvalidoException
    class ForaDosLimitesException

    runtime_error <|-- ArquivoNaoEncontradoException
    runtime_error <|-- ComandoInvalidoException
    runtime_error <|-- ForaDosLimitesException

    Mapa --> Bioma
    FabricaMonstros ..> TipoInimigo
    FabricaMonstros ..> Arquetipo
    FabricaMonstros ..> Bioma
    Cultista ..> TipoInimigo

```

## 🧱 Conceitos de POO Aplicados

| Conceito | Aplicação no Projeto | Exemplo no Código |
| :--- | :--- | :--- |
| **Abstração** | A classe `Entidade` atua como classe abstrata, definindo o contrato base para personagens e inimigos. | `virtual int atacar(Entidade& alvo) = 0;` |
| **Encapsulamento** | Aplicado na separação entre interface (`.h`) e implementação (`.cpp`), mantendo a organização e o controle de acesso dos módulos. | `include/*.h` e `src/*.cpp` |
| **Herança** | A classe `Jogador` herda diretamente da classe base `Entidade` (assim como `Monstro` e suas especializações). | `class Jogador : public Entidade { ... };` |
| **Polimorfismo** | Cada tipo de entidade ataca do seu próprio jeito, sobrescrevendo o método virtual puro definido em `Entidade`. | `Entidade`: `virtual int atacar(Entidade& alvo) = 0;`<br>`Monstro`: `int atacar(Entidade& alvo) override;` |
| **Tratamento de Exceções** | Uso de classes de exceção próprias herdando de `std::runtime_error` para tratar erros de forma segura. | `class ArquivoNaoEncontradoException : public std::runtime_error { ... };` |
| **Componentes Reutilizáveis** | `GerenciadorLog` e `GerenciadorSave` atuam como serviços reutilizáveis para registro de eventos e persistência de estado. | `relatorio_partida.txt`, `save1.txt`, `save2.txt` |
```
---

## 📂 Estrutura de Pastas

```text
20262-team-3/
├── data/
│   ├── relatorio_partida.txt   # Relatório gerado ao final das partidas
│   └── save1.txt               # Arquivo de save do progresso do jogador
├── include/                    # Cabeçalhos (.h)
│   ├── Arqueiro.h
│   ├── Chefe.h
│   ├── Combate.h
│   ├── Cultista.h
│   ├── Entidade.h
│   ├── Excecoes.h
│   ├── FabricaMonstros.h
│   ├── GerenciadorLog.h
│   ├── GerenciadorSave.h
│   ├── Guerreiro.h
│   ├── Jogador.h
│   ├── JogoEngine.h
│   ├── Mago.h
│   ├── Monstro.h
│   ├── TiposInimigo.h
│   ├── controladorbot.h
│   ├── inventario.h
│   ├── item.h
│   ├── mapa.h
│   └── posicao.h
├── src/                        # Implementações (.cpp) e ponto de entrada
│   ├── Arqueiro.cpp
│   ├── Chefe.cpp
│   ├── Combate.cpp
│   ├── Cultista.cpp
│   ├── Entidade.cpp
│   ├── FabricaMonstros.cpp
│   ├── GerenciadorLog.cpp
│   ├── GerenciadorSave.cpp
│   ├── Guerreiro.cpp
│   ├── Jogador.cpp
│   ├── JogoEngine.cpp
│   ├── Mago.cpp
│   ├── Monstro.cpp
│   ├── controladorbot.cpp
│   ├── inventario.cpp
│   ├── item.cpp
│   ├── main.cpp
│   ├── mapa.cpp
│   └── posicao.cpp
├── tests/
│   └── main_do_mapa.cpp        # Teste isolado do módulo de mapa
├── .gitignore
├── Makefile                    # Automação de compilação (g++ -std=c++17)
└── README.md

```

## ⚙️ Guia de Compilação e Execução

### Pré-requisitos
* **Compilador C++:** `g++` com suporte a **C++17** (ou superior)
* **Ferramenta de build:** `make` (GNU Make)

### 1. Clonar o repositório
```bash
git clone [https://github.com/SEU-USUARIO/20262-team-3.git](https://github.com/SEU-USUARIO/20262-team-3.git)
cd 20262-team-3
```
### 2. Compilar o projeto
Na raiz do projeto, execute:
```bash
make
```
### 3. Executar o jogo
```bash
./jogo_rpg
```
## 👥 Equipe

| Nome | Matrícula |
| :--- | :---: |
| **Samuel** | `124668` |
| **Marcos** | `120581` |
| **João** | `124698` |
| **Fagner** | `124695` |

---

<p align="center">
  <em>Projeto desenvolvido para a disciplina INF 112 — Programação II | UFV — 2026/2</em>
</p>
