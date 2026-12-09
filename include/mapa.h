#ifndef MAPA_H
#define MAPA_H

#include <cstddef>
#include <memory>
#include <vector>
#include "TiposInimigo.h"

class Item;

enum class TipoArmadilha { BuracoFolhas, AtiradorFlechas, PilarSombrio };
enum class DirecaoArmadilha { Norte, Leste, Sul, Oeste };

class Mapa {
public:
    struct Obstaculo {
        int xmin;
        int xmax;
        int ymin;
        int ymax;
    };

    struct Passagem {
        int xmin;
        int xmax;
        int ymin;
        int ymax;
        Mapa* mapaDestino;
        int destinoX;
        int destinoY;
        int destinoZ;
    };

    struct Armadilha {
        TipoArmadilha tipo;
        int x;
        int y;
        int dano;
        int alcance;
        DirecaoArmadilha direcao;
        bool revelada;
        bool ativa;
    };

    struct ResultadoArmadilha {
        TipoArmadilha tipo;
        int dano;
        bool reveladaAgora;
    };

    struct LocalizacaoBau {
        int x;
        int y;
    };

    Mapa(int id, const char* nome, Bioma bioma = Bioma::Floresta,
         int largura = 12, int altura = 12);
    ~Mapa();
    Mapa(const Mapa&) = delete;
    Mapa& operator=(const Mapa&) = delete;

    int obterId() const;
    const char* obterNome() const;
    Bioma obterBioma() const;
    int obterLargura() const;
    int obterAltura() const;
    bool dentroDosLimites(int x, int y) const;

    void adicionarObstaculo(int xmin, int xmax, int ymin, int ymax);
    void adicionarPassagem(int xmin, int xmax, int ymin, int ymax,
                           Mapa* mapaDestino, int destinoX, int destinoY, int destinoZ);
    int registrarEntidade(int x, int y, int z);
    void atualizarEntidade(int indice, int x, int y, int z);
    void removerEntidade(int indice);
    bool verificarColisao(int x, int y) const;
    bool verificarColisaoEntidade(int x, int y, int z, int indiceIgnorado) const;
    bool verificarPassagens(int x, int y, Passagem& passagemSaida) const;
    void adicionarArmadilha(TipoArmadilha tipo, int x, int y, int dano,
                            DirecaoArmadilha direcao = DirecaoArmadilha::Norte,
                            int alcance = 0);
    bool possuiBuracoFolhas(int x, int y) const;
    std::vector<Armadilha> armadilhasVisiveis() const;
    std::vector<ResultadoArmadilha> ativarArmadilhas(int x, int y,
                                                     bool entrouNaCelula);
    std::size_t quantidadeArmadilhas() const;

    void adicionarBau(int x, int y, std::unique_ptr<Item> item);
    bool possuiBauAdjacente(int x, int y) const;
    std::unique_ptr<Item> abrirBauAdjacente(int x, int y);
    std::vector<LocalizacaoBau> bausFechados() const;
    void definirEntrada(int x, int y);
    void obterEntrada(int& x, int& y) const;
    void definirEstadoArmadilha(std::size_t indice, bool revelada, bool ativa);
    void definirBauAberto(int x, int y, bool aberto);
    bool existeArmadilhaEm(int x, int y) const;
    void limparConfiguracaoGerada();
    std::vector<Armadilha> todasArmadilhas() const;
    std::vector<LocalizacaoBau> bausAbertos() const;
    std::vector<Obstaculo> todosObstaculos() const;
    std::vector<Passagem> todasPassagens() const;
    void limparConteudoReconstruivel();
    struct EstadoBauCompleto { int x,y; bool aberto; Item* item; };
    std::vector<EstadoBauCompleto> todosBaus() const;

private:
    struct Ocupacao {
        int x;
        int y;
        int z;
        bool ativa;
    };

    int id;
    char nome[128];
    Bioma bioma;
    int largura;
    int altura;
    Obstaculo* obstaculos;
    Passagem* passagens;
    Ocupacao* entidades;
    int quantidadeObstaculos;
    int quantidadePassagens;
    int quantidadeEntidades;
    int capacidadeObstaculos;
    int capacidadePassagens;
    int capacidadeEntidades;
    std::vector<Armadilha> armadilhas;

    struct Bau {
        int x;
        int y;
        bool aberto;
        std::unique_ptr<Item> item;
    };

    std::vector<Bau> baus;
    int entradaX;
    int entradaY;
};

#endif