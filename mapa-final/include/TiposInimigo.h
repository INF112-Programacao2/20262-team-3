#ifndef TIPOS_INIMIGO_H
#define TIPOS_INIMIGO_H

// Mapas (biomas) do jogo e todos os tipos de inimigo que existem neles.
enum class Bioma { Floresta, Ruinas, Castelo, ChefeFinal };

enum class TipoInimigo {
    // Floresta
    Goblin, GoblinArqueiro, AlquimistaDeFogo, GoblinChefe, Urso,
    // Ruinas
    Capanga, Bandido, AlquimistaDeVeneno, LiderDaGangue,
    // Castelo
    GuerreiroDoCastelo, ArqueiroDoCastelo, MortoVivo, Cultista, ArquimagoDoMal
};

#endif
