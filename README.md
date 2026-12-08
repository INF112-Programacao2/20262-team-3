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
    class JogoEngine {
        -MapaGrid mapa
        -Jogador jogador
        -List~Monstro~ monstros
        +iniciarModoInterativo()
        +iniciarModoHeadless()
        +atualizarTurno()
        +verificarFimDeJogo() bool
    }

    class MapaGrid {
        -int n
        -int m
        -Matriz posicoes
        +validarMovimento(Posicao pos) bool
        +rastrearEntidade(Entidade e)
    }

    class SimuladorLote {
        -String arquivoEntrada
        +lerArquivoComandos(String caminho)
        +interpretarComandos()
    }

    class GerenciadorLog {
        -String arquivoSaida
        +registrarEvento(String evento)
        +gerarRelatorioFinal()
    }

    class Exception {
        <<Exception>>
    }
    class ForaDosLimitesException
    class ComandoInvalidoException
    class ArquivoNaoEncontradoException

    class Posicao {
        +int x
        +int y
    }

    class Entidade {
        <<abstract>>
        -Posicao posicao
        -int vida
        -int ataqueBase
        -int defesaBase
        +atacar(Entidade alvo)*
        +receberDano(int dano)
        +estaVivo() bool
    }

    class Jogador {
        -int experiencia
        -int nivel
        -Inventario inventario
        +atacar(Entidade alvo)
        +receberDano(int dano)
        +ganharExperiencia(int exp)
        +equiparItem(Item item)
        +consumirPocao(Item pocao)
    }

    class Monstro {
        <<abstract>>
        +atacar(Entidade alvo)
        +receberDano(int dano)
        +movimentar()
        +droparLoot() Item
    }

    class Guerreiro {
        -int armaduraExtra
        -bool emFuria
        +golpePesado(Entidade alvo)
        +ativarFuria()
    }

    class Mago {
        -int mana
        -int alcanceMagico
        +lancarBolaDeFogo(Entidade alvo)
        +regenerarMana()
    }

    class Chefe {
        -int faseAtual
        -int cooldownHabilidade
        +invocarEsbirro()
        +ataqueEmArea(List~Entidade~ alvos)
    }

    class Inventario {
        -List~Item~ itens
        -int capacidadeMaxima
        +adicionarItem(Item item)
        +removerItem(Item item)
        +aplicarModificador()
    }

    class Item {
        <<abstract>>
        -String nome
        -int modificadorVida
        -int modificadorAtaque
        -int modificadorDefesa
        +usar(Jogador heroi)*
    }

    class Pocao {
        -int pontosCura
        -bool eCuraPercentual
        +usar(Jogador heroi)
        +obterPontosCura()
    }

    class Arma {
        -int danoBonus
        -float chanceCritico
        +usar(Jogador heroi)
        +calcularDanoCritico() int
    }

    class Escudo {
        -int reducaoDano
        -int durabilidade
        +usar(Jogador heroi)
        +bloquearAtaque(int danoEntrada) int
    }

    JogoEngine --> MapaGrid : Utiliza
    JogoEngine --> SimuladorLote : Coordena
    JogoEngine --> GerenciadorLog : Registra
    JogoEngine --> Jogador : Controla
    JogoEngine --> Monstro : Gerencia

    MapaGrid --> Entidade : Rastreia
    Entidade *-- Posicao : Possui

    Entidade <|-- Jogador
    Entidade <|-- Monstro
    Jogador <|-- Guerreiro
    Jogador <|-- Mago
    Monstro <|-- Chefe

    Jogador "1" *-- "1" Inventario : Possui
    Inventario "1" o-- "*" Item : Armazena
    Item <|-- Pocao
    Item <|-- Arma
    Item <|-- Escudo

    Exception <|-- ForaDosLimitesException
    Exception <|-- ComandoInvalidoException
    Exception <|-- ArquivoNaoEncontradoException
    MapaGrid ..> ForaDosLimitesException : Lança
    SimuladorLote ..> ComandoInvalidoException : Lança
    GerenciadorLog ..> ArquivoNaoEncontradoException : Lança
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
| **Fagner** | `124695` |
| **Marcos** | `120581` |
| **João** | `A definir` |
| **Samuel** | `124668` |

---

<p align="center">
  <em>Projeto desenvolvido para a disciplina INF 112 — Programação II | UFV — 2026/2</em>
</p>
