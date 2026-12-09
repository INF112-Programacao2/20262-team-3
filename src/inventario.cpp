#include "inventario.h"
#include <algorithm>
#include <cstddef>
#include <stdexcept>

Inventario::Inventario(int capacidade) : capacidadeMaxima(capacidade) {
    if (capacidade < 0) {
        throw std::invalid_argument("Capacidade de inventario negativa");
    }
}

bool Inventario::adicionarItem(std::unique_ptr<Item> item) {
    if (item && temEspaco()) {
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
        (void)item; // Evita aviso de variável não utilizada
    }
}

std::vector<Item*> Inventario::getItens() const {
    std::vector<Item*> rawPointers;
    for (const auto& item : itens) {
        rawPointers.push_back(item.get());
    }
    return rawPointers;
}

bool Inventario::temEspaco() const {
    return capacidadeMaxima > 0 &&
           itens.size() < static_cast<std::size_t>(capacidadeMaxima);
}

int Inventario::obterCapacidadeMaxima() const { return capacidadeMaxima; }

void Inventario::limpar() { itens.clear(); }
