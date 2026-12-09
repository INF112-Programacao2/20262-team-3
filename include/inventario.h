#ifndef INVENTARIO_H
#define INVENTARIO_H

#include <vector>
#include <memory>
#include "item.h"

class Inventario {
private:
    std::vector<std::unique_ptr<Item>> itens;
    int capacidadeMaxima;

public:
    Inventario(int capacidade);
    ~Inventario() = default; 
    bool adicionarItem(std::unique_ptr<Item> item);
    void removerItem(Item* itemRawPtr);
    void aplicarModificador();
    std::vector<Item*> getItens() const;
    bool temEspaco() const;
    int obterCapacidadeMaxima() const;
    void limpar();
};

#endif