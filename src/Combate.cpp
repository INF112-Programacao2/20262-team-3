#include "Combate.h"

#include <stdexcept>
#include "Monstro.h"

namespace {

ResultadoAtaque montarResultado(int dano, const Entidade& alvo) {
    const bool alvoDerrotado = !alvo.estaViva();
    const bool inimigoDerrotado =
        alvoDerrotado && dynamic_cast<const Monstro*>(&alvo) != nullptr;
    return {dano, alvo.getVida(), alvoDerrotado, inimigoDerrotado};
}

long long modulo(long long valor) { return valor < 0 ? -valor : valor; }

}  // namespace

ResultadoAtaque Combate::executarAtaque(Entidade& atacante, Entidade& alvo) {
    const int danoCausado = atacante.atacar(alvo);
    return montarResultado(danoCausado, alvo);
}

int Combate::distancia(const Entidade& a, const Entidade& b) {
    const Posicao::Dados pa = a.getPosicao().obterPosicao();
    const Posicao::Dados pb = b.getPosicao().obterPosicao();
    if (pa.mapa == nullptr || pa.mapa != pb.mapa) return -1;

    const long long d = modulo(static_cast<long long>(pa.x) - pb.x) +
                        modulo(static_cast<long long>(pa.y) - pb.y);
    const long long maximo = static_cast<long long>((~0u) >> 1);
    return static_cast<int>(d > maximo ? maximo : d);
}

bool Combate::alvoAoAlcance(const Entidade& atacante, const Entidade& alvo,
                            int alcance) {
    const int d = distancia(atacante, alvo);
    return d >= 0 && d <= alcance;
}

ResultadoAtaque Combate::executarAtaqueComAlcance(Entidade& atacante,
                                                  Entidade& alvo, int alcance) {
    if (alcance < 0) throw std::invalid_argument("Alcance negativo");
    if (!alvoAoAlcance(atacante, alvo, alcance))
        throw std::logic_error(alvo.getNome() + " esta fora do alcance de " +
                               atacante.getNome());
    return executarAtaque(atacante, alvo);
}

ResultadoArea Combate::executarAtaqueEmArea(
    Entidade& atacante, Entidade& alvoPrincipal,
    const std::vector<Entidade*>& possiveisAlvos, int alcance, int raio) {
    if (raio < 0) throw std::invalid_argument("Raio de area negativo");

    // Lido antes do ataque: o respingo usa o ataque do atacante naquele turno.
    const int danoRespingo = atacante.calcularAtaque() / DIVISOR_RESPINGO;

    ResultadoArea resultado;
    resultado.atingidos.push_back(
        {&alvoPrincipal,
         executarAtaqueComAlcance(atacante, alvoPrincipal, alcance)});

    for (Entidade* candidato : possiveisAlvos) {
        if (candidato == nullptr || candidato == &atacante ||
            candidato == &alvoPrincipal || !candidato->estaViva())
            continue;
        const int d = distancia(alvoPrincipal, *candidato);
        if (d < 0 || d > raio) continue;

        const int dano = candidato->receberDano(danoRespingo);
        resultado.atingidos.push_back({candidato, montarResultado(dano, *candidato)});
    }
    return resultado;
}

ResultadoArea Combate::executarAtaqueDeMonstro(
    Monstro& atacante, Entidade& alvo,
    const std::vector<Entidade*>& possiveisAlvos) {
    if (atacante.getRaioArea() > 0)
        return executarAtaqueEmArea(atacante, alvo, possiveisAlvos,
                                    atacante.getAlcance(), atacante.getRaioArea());

    ResultadoArea resultado;
    resultado.atingidos.push_back(
        {&alvo, executarAtaqueComAlcance(atacante, alvo, atacante.getAlcance())});
    return resultado;
}
