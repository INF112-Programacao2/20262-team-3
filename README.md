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

## 📜 Regras de Negócio

1. **Mundo e Transição de Mapas:**
   * O jogo inicia na **Floresta Sombria** (ID `1`), na posição `(1, 1, 0)`, com obstáculos configurados no grid.
   * Ao alcançar a passagem em `(9, 9)` da Floresta Sombria, o jogador é transportado para a entrada `(0, 0)` da **Masmorra Antiga** (ID `2`), podendo retornar pelo caminho inverso para `(8, 9)`.
2. **Equipamento Inicial (Novo Jogo):**
   * Ao iniciar uma nova partida, o herói recebe automaticamente no inventário:
     * **Poção de Vida** (cura `30` de HP)
     * **Espada Longa** (`5` de ataque, `15%` de chance de crítico)
     * **Escudo de Madeira** (`3` de defesa, `50` de durabilidade)
3. **Distribuição de Inimigos:**
   * **Floresta Sombria:** `Goblin` em `(2, 1, 0)` e `GoblinArqueiro` em `(5, 2, 0)`.
   * **Masmorra Antiga:** `Cultista` em `(4, 4, 0)`.
4. **Carregamento de Saves:**
   * Na inicialização, o sistema varre o diretório `data/`. Se houver arquivos de save (ex.: `data/save1.txt`), exibe um menu numérico para carregamento ou opção `0` para iniciar um Novo Jogo.
5. **Segurança e Exceções:**
   * Toda a execução principal é protegida por tratamento de exceções (`std::exception` e exceções customizadas em `Excecoes.h`), evitando encerramentos abruptos.
  
   * 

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
