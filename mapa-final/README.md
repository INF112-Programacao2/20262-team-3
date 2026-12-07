# RPG

## Campanha

A campanha tem 13 mapas quadrados de 12 x 12 celulas, ligados em uma sequencia
de mao unica, sem retorno a mapas anteriores:

1. Quatro mapas da Floresta.
2. Quatro mapas das Ruinas.
3. Quatro mapas do Castelo.
4. Uma sala final exclusiva para o Arquimago do Mal.

Cada mapa tem um terreno fixo, desenhado de forma diferente dos demais. Para
avancar, todos os inimigos do mapa atual precisam ser derrotados. Os tipos de
inimigos sao definidos por bioma; o Arquimago pertence somente ao mapa final.
A grade mostra o terreno e as entidades: `@` jogador, `M` inimigo, `#`
obstaculo, `B` bau, `A` flecha, `P` pilar, `^` buraco revelado e `>` saida.

Cada mapa tem um bau com uma pocao, duas armadilhas e uma passagem para o
proximo mapa (exceto a sala final). O bau ocupa uma celula bloqueada, mas pode
ser aberto com `ABRIR` ou `SAQUEAR` estando em uma celula adjacente. Inimigos
ocupando outras celulas nao impedem a abertura. O inventario comporta os 13
itens da campanha.

## Armadilhas

- **Floresta — buraco com folhas:** escondido; ao pisar, revela-se e causa 15
  de dano uma vez. Monstros evitam todas as celulas com buracos.
- **Ruinas — atirador de flechas:** cada armadilha aponta para uma das quatro
  direcoes cardeais, dispara em linha reta sem limite de alcance ate ser
  bloqueada por um obstaculo e causa 10 de dano a cada turno em que o jogador
  permanecer na linha de tiro.
- **Castelo e sala final — pilar sombrio:** causa 20 de dano a cada turno em
  que o jogador estiver a ate 3 celulas de distancia Manhattan, em qualquer
  direcao.

Armadilhas de flecha e pilares afetam somente o jogador, nunca os inimigos.
As armadilhas visiveis aparecem no estado do mapa; os buracos so aparecem
depois de serem revelados.

## Comandos

`W/A/S/D` move, `ATACAR` ataca, `ABRIR` ou `SAQUEAR` coleta um item de um bau
adjacente, `INVENTARIO` mostra os itens, `USAR <nome>` usa/equipa um item e
`SAIR` encerra a partida.
