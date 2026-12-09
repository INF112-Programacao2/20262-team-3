#include "Entidade.h"
#include <algorithm>
#include <stdexcept>

Entidade::Entidade(const std::string& nome, Mapa* mapa, int x, int y, int z,
                   int vida, int ataque, int defesa)
    : nome(nome), posicao(mapa, x, y, z), vidaMaxima(vida), vida(vida),
      ataqueBase(ataque), defesaBase(defesa), turnosIncapacitado(0) {
    if (vida <= 0 || ataque < 0 || defesa < 0)
        throw std::invalid_argument("Atributos invalidos para " + nome);
}

int Entidade::calcularAtaque() const { return ataqueBase; }
int Entidade::calcularDefesa() const { return defesaBase; }

int Entidade::receberDano(int danoBruto) {
    if (!estaViva())
        throw std::logic_error(nome + " ja foi derrotado");
    int dano = std::min(vida, std::max(1, danoBruto - calcularDefesa()));
    vida -= dano;
    if (!estaViva()) {
        posicao.liberarCelula();
    }
    return dano;
}

void Entidade::curar(int quantidade) {
    if (quantidade < 0) throw std::invalid_argument("Cura negativa");
    const int novaVida = static_cast<int>(std::min<long long>(
        vidaMaxima, static_cast<long long>(vida) + quantidade));
    if (vida == 0 && novaVida > 0 && !posicao.ocuparCelula()) {
        throw std::logic_error("Nao e possivel reviver em uma celula ocupada");
    }
    vida = novaVida;
}

bool Entidade::estaViva() const { return vida > 0; }
const std::string& Entidade::getNome() const { return nome; }
const Posicao& Entidade::getPosicao() const { return posicao; }
Posicao& Entidade::getPosicao() { return posicao; }
int Entidade::getVida() const { return vida; }
int Entidade::getVidaMaxima() const { return vidaMaxima; }
void Entidade::definirVidaSalva(int vidaSalva) {
    if (vidaSalva < 0 || vidaSalva > vidaMaxima)
        throw std::invalid_argument("Vida salva invalida");
    if (vidaSalva == 0) {
        vida = 0;
        posicao.liberarCelula();
    } else {
        vida = vidaSalva;
    }
}
void Entidade::matar() { definirVidaSalva(0); }
bool Entidade::estaIncapacitada() const { return turnosIncapacitado > 0; }
int Entidade::getTurnosIncapacitado() const { return turnosIncapacitado; }
void Entidade::setIncapacitada(int turnos) {
    if (turnos < 0) throw std::invalid_argument("Duracao de incapacitacao negativa");
    turnosIncapacitado = turnos;
}
void Entidade::atualizarIncapacitado() {
    if (turnosIncapacitado > 0) --turnosIncapacitado;
}