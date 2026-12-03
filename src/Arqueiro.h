#ifndef ARQUEIRO_H
#define ARQUEIRO_H

#include <string>
#include "Monstro.h"

// Inimigo de ataque a distancia fisico: alcance maior que o do Mago, mas
// pouca vida e defesa e sem efeito de area. O ataque e o padrao do Monstro;
// a diferenca esta no alcance (que o bot e o Combate consultam).
// Os valores padrao sao provisorios: o grupo ainda nao os definiu.
class Arqueiro : public Monstro {
public:
    static constexpr int VIDA_PADRAO = 25;
    static constexpr int ATAQUE_PADRAO = 13;
    static constexpr int DEFESA_PADRAO = 2;
    static constexpr int ALCANCE_ARQUEIRO = 4;

    Arqueiro(const std::string& nome, Mapa* mapa, int x, int y, int z,
             int vida = VIDA_PADRAO, int ataque = ATAQUE_PADRAO,
             int defesa = DEFESA_PADRAO, int alcance = ALCANCE_ARQUEIRO);

    std::string tipo() const override;
};

#endif
