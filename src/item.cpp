#include "item.h"
#include "Jogador.h"
#include <iostream>
#include <stdexcept>

Pocao::Pocao(std::string n, int cura, bool percentual) {
    this->nome = n;
    this->pontosCura = cura;
    this->eCuraPercentual = percentual;

    // Poções não alteram ataque/defesa permanentemente
    this->modificadorVida = cura;
    this->modificadorAtaque = 0;
    this->modificadorDefesa = 0;
}

void Pocao::usar(Jogador* heroi) {
    if (!heroi) return;
    std::cout << "Usando poção: " << nome << "...\n";

    if (eCuraPercentual) {
        int curaCalculada = (heroi->getVidaMaxima() * pontosCura) / 100;
        heroi->curar(curaCalculada);
        std::cout << "Curou " << pontosCura << "% da vida máxima!\n";
    } else {
        heroi->curar(pontosCura);
        std::cout << "Curou " << pontosCura << " pontos de vida!\n";
    }
}

int Pocao::obterPontosCura() const {
    return pontosCura;
}
bool Pocao::ePercentual() const { return eCuraPercentual; }

Arma::Arma(std::string n, int dano, float critico) {
    this->nome = n;
    this->danoBonus = dano;
    this->chanceCritico = critico;

    // Define os modificadores baseados no diagrama
    this->modificadorVida = 0;
    this->modificadorAtaque = dano;
    this->modificadorDefesa = 0;
}

void Arma::usar(Jogador* heroi) {
    if (!heroi) return;
    std::cout << "Equipando arma: " << nome << " (+ " << danoBonus << " de Ataque)\n";
    heroi->definirBonusAtaque(danoBonus);
    heroi->equiparArma(chanceCritico);
}

int Arma::calcularDanoCritico() const {
    // Retorna o bônus dobrado caso o acerto crítico seja ativado pelo motor de combate
    return danoBonus * 2;
}
int Arma::obterDanoBonus() const { return danoBonus; }
float Arma::obterChanceCritico() const { return chanceCritico; }

Escudo::Escudo(std::string n, int reducao, int durabilidade) {
    this->nome = n;
    this->reducaoDano = reducao;
    this->durabilidade = durabilidade;

    // Define os modificadores baseados no diagrama
    this->modificadorVida = 0;
    this->modificadorAtaque = 0;
    this->modificadorDefesa = reducao;
}

void Escudo::usar(Jogador* heroi) {
    if (!heroi) return;
    std::cout << "Equipando escudo: " << nome << " (+ " << reducaoDano << " de Defesa)\n";
    heroi->definirBonusDefesa(reducaoDano);
    heroi->equiparEscudo(this);
}

int Escudo::bloquearAtaque(int danoEntrada) {
    // O escudo só reduz o dano se ainda tiver durabilidade
    if (durabilidade > 0) {
        durabilidade--; // Desgasta o escudo a cada golpe bloqueado
        int danoReduzido = danoEntrada - reducaoDano;

        // Garante que o dano não fique negativo
        return (danoReduzido > 0) ? danoReduzido : 0;
    }
    std::cout << "O escudo quebrou e não absorveu dano!\n";
    return danoEntrada;
}

int Escudo::obterReducaoDano() const { return reducaoDano; }

int Escudo::obterDurabilidade() const { return durabilidade; }

void Escudo::definirDurabilidade(int valor) {
    if (valor < 0) throw std::invalid_argument("Durabilidade negativa");
    durabilidade = valor;
}
