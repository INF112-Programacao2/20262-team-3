#ifndef INVENTARIO_H
#define INVENTARIO_H

#include <cstddef>
#include <vector>
#include <memory>
#include "item.h"

class Inventario {
private:
    std::vector<std::unique_ptr<Item>> itens;
    size_t capacidadeMaxima;

public:
    Inventario(size_t capacidade);
    ~Inventario() = default; 
    bool adicionarItem(std::unique_ptr<Item> item);
    void removerItem(Item* itemRawPtr);
    void aplicarModificador();
    std::vector<Item*> getItens() const;
};

#endif