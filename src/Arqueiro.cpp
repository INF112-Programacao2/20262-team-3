#include "Arqueiro.h"

Arqueiro::Arqueiro(const std::string& nome, Mapa* mapa, int x, int y, int z,
                   int vida, int ataque, int defesa, int alcance)
    : Monstro(nome, mapa, x, y, z, vida, ataque, defesa, alcance) {}

std::string Arqueiro::tipo() const { return "Arqueiro"; }
