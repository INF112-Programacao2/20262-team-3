#include "Cultista.h"
#include <stdexcept>

Cultista::Cultista(const std::string& nome, Mapa* mapa, int x, int y, int z,
                   int vida, int ataque, int defesa, int alcance, int raioArea)
    : Mago(nome, mapa, x, y, z, vida, ataque, defesa, alcance, raioArea),
      turnosDesdeInvocacao(0), invocacoesRealizadas(0) {}

std::string Cultista::tipo() const { return "Cultista"; }

bool Cultista::querInvocar() const {
    return estaViva() && turnosDesdeInvocacao >= INTERVALO_INVOCACAO &&
           invocacoesRealizadas < MAX_INVOCACOES;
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

TipoInimigo Cultista::tipoInvocado() const { return TipoInimigo::MortoVivo; }
int Cultista::getInvocacoesRealizadas() const { return invocacoesRealizadas; }
