#ifndef CULTISTA_H
#define CULTISTA_H

#include <string>
#include "Mago.h"
#include "TiposInimigo.h"

// Mago invocador de mortos-vivos. Ele NAO cria o morto-vivo: so avisa que
// quer invocar (querInvocar()). Quem controla a partida (JogoEngine) cria o
// monstro em uma celula livre, usando tipoInvocado() com a FabricaMonstros, e
// depois chama registrarInvocacao() para iniciar a recarga.
//
// Contrato com a partida, a cada turno do cultista:
//   cultista->passarTurno();
//   if (cultista->querInvocar()) { criar monstro; cultista->registrarInvocacao(); }
//
// Os valores padrao sao provisorios: o grupo ainda nao os definiu.
class Cultista : public Mago {
private:
    int turnosDesdeInvocacao;
    int invocacoesRealizadas;
    int distanciaDoHeroi;

public:
    static constexpr int VIDA_PADRAO = 30;
    static constexpr int ATAQUE_PADRAO = 12;
    static constexpr int DEFESA_PADRAO = 2;
    static constexpr int ALCANCE_CULTISTA = 3;
    static constexpr int INTERVALO_INVOCACAO = 3;

    Cultista(const std::string& nome, Mapa* mapa, int x, int y, int z,
             int vida = VIDA_PADRAO, int ataque = ATAQUE_PADRAO,
             int defesa = DEFESA_PADRAO, int alcance = ALCANCE_CULTISTA,
             int raioArea = 0);

    std::string tipo() const override;

    // Vivo, recarga cumprida e ainda abaixo do limite de invocacoes
    bool querInvocar() const override;
    void passarTurno() override;

    // Chamar depois que a partida criou o monstro invocado.
    // Lanca logic_error se a invocacao nao era permitida.
    void registrarInvocacao();

    TipoInimigo tipoInvocado() const;
    int getInvocacoesRealizadas() const;
    int getTurnosDesdeInvocacao() const;
    void definirEstadoInvocacao(int turnos, int invocacoes);
    void definirDistanciaDoHeroi(int distancia);
};

#endif
