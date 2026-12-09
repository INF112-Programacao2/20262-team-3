#include "Jogador.h"
#include "item.h"
#include <stdexcept>
#include <random>

Jogador::Jogador(const std::string& nome, Mapa* mapa, int x, int y, int z,
                 int vida, int ataque, int defesa)
    : Entidade(nome, mapa, x, y, z, vida, ataque, defesa),
      bonusAtaque(0), bonusDefesa(0),
      danoCausado(0), danoSofrido(0), inimigosDerrotados(0),
      chanceCritico(0.0f), reducaoEscudo(0), durabilidadeEscudo(0),
      escudoEquipado(nullptr) {}

int Jogador::calcularAtaque() const { return ataqueBase + bonusAtaque; }
int Jogador::calcularDefesa() const { return defesaBase + bonusDefesa; }

int Jogador::atacar(Entidade& alvo) {
    if (!estaViva())
        throw std::logic_error(nome + " esta derrotado e nao pode atacar");
    if (&alvo == this)
        throw std::invalid_argument(nome + " nao pode atacar a si mesmo");

    // receberDano lanca logic_error se o alvo ja estiver derrotado
    int danoBruto = calcularAtaque();
    if (chanceCritico > 0.0f) {
        std::random_device rd;
        std::uniform_int_distribution<int> sorteio(1, 100000);
        if (static_cast<float>(sorteio(rd)) <= chanceCritico * 100000.0f)
            danoBruto *= 2;
    }
    int dano = alvo.receberDano(danoBruto);
    danoCausado += dano;
    if (!alvo.estaViva())
        ++inimigosDerrotados;
    return dano;
}

int Jogador::receberDano(int danoBruto) {
    int danoAplicado = danoBruto;
    if (durabilidadeEscudo > 0) {
        --durabilidadeEscudo;
        if (escudoEquipado) escudoEquipado->definirDurabilidade(durabilidadeEscudo);
        danoAplicado = danoAplicado > reducaoEscudo
                           ? danoAplicado - reducaoEscudo : 0;
    }
    if (danoAplicado <= 0) return 0;
    int dano = Entidade::receberDano(danoAplicado);
    danoSofrido += dano;
    return dano;
}

void Jogador::definirBonusAtaque(int bonus) {
    if (bonus < 0) throw std::invalid_argument("Bonus de ataque negativo");
    bonusAtaque = bonus;
}

void Jogador::definirBonusDefesa(int bonus) {
    if (bonus < 0) throw std::invalid_argument("Bonus de defesa negativo");
    bonusDefesa = bonus;
}

int Jogador::getBonusAtaque() const { return bonusAtaque; }
int Jogador::getBonusDefesa() const { return bonusDefesa; }
int Jogador::getDanoCausado() const { return danoCausado; }
int Jogador::getDanoSofrido() const { return danoSofrido; }
int Jogador::getInimigosDerrotados() const { return inimigosDerrotados; }
void Jogador::equiparArma(float chance) {
    if (chance < 0.0f || chance > 1.0f) throw std::invalid_argument("Chance critica invalida");
    chanceCritico = chance;
}
void Jogador::equiparEscudo(int reducao, int durabilidade) {
    if (reducao < 0 || durabilidade < 0) throw std::invalid_argument("Escudo invalido");
    reducaoEscudo = reducao;
    durabilidadeEscudo = durabilidade;
    escudoEquipado = nullptr;
}
void Jogador::equiparEscudo(Escudo* escudo) {
    if (!escudo) {
        escudoEquipado = nullptr;
        return;
    }
    equiparEscudo(escudo->obterReducaoDano(), escudo->obterDurabilidade());
    escudoEquipado = escudo;
}
Escudo* Jogador::getEscudoEquipado() const { return escudoEquipado; }
float Jogador::getChanceCritico() const { return chanceCritico; }
int Jogador::getReducaoEscudo() const { return reducaoEscudo; }
int Jogador::getDurabilidadeEscudo() const { return durabilidadeEscudo; }