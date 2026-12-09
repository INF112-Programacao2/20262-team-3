#include "Cultista.h"
#include <stdexcept>
#include <random>
#include <algorithm>

Cultista::Cultista(const std::string& nome, Mapa* mapa, int x, int y, int z,
                   int vida, int ataque, int defesa, int alcance, int raioArea)
    : Mago(nome, mapa, x, y, z, vida, ataque, defesa, alcance, raioArea),
      turnosDesdeInvocacao(0), invocacoesRealizadas(0), distanciaDoHeroi(2) {}

std::string Cultista::tipo() const { return "Cultista"; }

bool Cultista::querInvocar() const {
    if (!estaViva()) return false;
    int limite = distanciaDoHeroi < 2 ? distanciaDoHeroi : 2;
    if (limite < 1) limite = 1;
    return turnosDesdeInvocacao >= limite;
}

void Cultista::passarTurno() {
    if (estaViva()) ++turnosDesdeInvocacao;
}

void Cultista::registrarInvocacao() {
    if (!querInvocar())
        throw std::logic_error(nome + " nao pode invocar agora");
    turnosDesdeInvocacao = 0;
    ++invocacoesRealizadas;
}

TipoInimigo Cultista::tipoInvocado() const {
    std::random_device rd;
    std::uniform_int_distribution<int> sorteio(0, 99);
    int r = sorteio(rd);
    if (r < 90) return TipoInimigo::MortoVivo;
    static const TipoInimigo elegiveis[] = {
        TipoInimigo::Goblin, TipoInimigo::GoblinArqueiro,
        TipoInimigo::AlquimistaDeFogo, TipoInimigo::Urso,
        TipoInimigo::Capanga, TipoInimigo::Bandido,
        TipoInimigo::AlquimistaDeVeneno,
        TipoInimigo::GuerreiroDoCastelo, TipoInimigo::ArqueiroDoCastelo,
        TipoInimigo::Cultista
    };
    int indice = (r - 90) % 10;
    return elegiveis[indice];
}
int Cultista::getInvocacoesRealizadas() const { return invocacoesRealizadas; }
int Cultista::getTurnosDesdeInvocacao() const { return turnosDesdeInvocacao; }
void Cultista::definirEstadoInvocacao(int turnos, int invocacoes) {
    if (turnos < 0 || invocacoes < 0) throw std::invalid_argument("Estado do cultista invalido");
    turnosDesdeInvocacao = turnos;
    invocacoesRealizadas = invocacoes;
}
void Cultista::definirDistanciaDoHeroi(int distancia) {
    if (distancia < 0) throw std::invalid_argument("Distancia invalida");
    distanciaDoHeroi = distancia;
}
