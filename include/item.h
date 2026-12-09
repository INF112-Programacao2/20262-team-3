#ifndef ITEM_H
#define ITEM_H
#include <string>
class Jogador; 

class Item {
protected:
    std::string nome;
    int modificadorVida;
    int modificadorAtaque;
    int modificadorDefesa;

public:
    virtual ~Item() = default;

    // Método virtual puro que torna a classe abstrata
    virtual void usar(Jogador* heroi) = 0;

    // Getters
    std::string getNome() const { return nome; }
    int getModificadorVida() const { return modificadorVida; }
    int getModificadorAtaque() const { return modificadorAtaque; }
    int getModificadorDefesa() const { return modificadorDefesa; }
};

class Pocao : public Item {
private:
    int pontosCura;
    bool eCuraPercentual;
public:
    Pocao(std::string n, int cura, bool percentual);
    void usar(Jogador* heroi) override;
    int obterPontosCura() const;
    bool ePercentual() const;
};

class Arma : public Item {
private:
    int danoBonus;
    float chanceCritico;
public:
    Arma(std::string n, int dano, float critico);
    void usar(Jogador* heroi) override;
    int calcularDanoCritico() const;
    int obterDanoBonus() const;
    float obterChanceCritico() const;
};

class Escudo : public Item {
private:
    int reducaoDano;
    int durabilidade;
public:
    Escudo(std::string n, int reducao, int durabilidade);
    void usar(Jogador* heroi) override;
    int bloquearAtaque(int danoEntrada);
    int obterReducaoDano() const;
    int obterDurabilidade() const;
    void definirDurabilidade(int valor);
};

#endif