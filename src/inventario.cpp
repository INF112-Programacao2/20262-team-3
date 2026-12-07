#include "inventario.h"
#include <iostream>
#include <algorithm>

Inventario::Inventario(size_t capacidade) : capacidadeMaxima(capacidade) {}

bool Inventario::adicionarItem(std::unique_ptr<Item> item) {
    if (itens.size() < capacidadeMaxima) {
        itens.push_back(std::move(item)); // Transfere a propriedade para o vetor
        return true;
    }
    return false;
}

void Inventario::removerItem(Item* itemRawPtr) {
    auto it = std::remove_if(itens.begin(), itens.end(),
        [itemRawPtr](const std::unique_ptr<Item>& ptr) {
            return ptr.get() == itemRawPtr;
        }); 
        
    if (it != itens.end()) {
        itens.erase(it, itens.end()); // A memória é liberada automaticamente aqui
    }
}

void Inventario::aplicarModificador() {
    for (const auto& item : itens) {
        (void)item; // Silencia o aviso até que a lógica de bônus seja ativada
        // Lógica de bônus, ex: jogador->aumentarAtaque(item->getModificadorAtaque());
    }
}

std::vector<Item*> Inventario::getItens() const {
    std::vector<Item*> rawPointers;
    for (const auto& item : itens) {
        rawPointers.push_back(item.get());
    }
    return rawPointers;
}