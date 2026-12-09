#include "mapa.h"

#include "item.h"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace {

bool tipoArmadilhaCompativel(Bioma bioma, TipoArmadilha tipo) {
    switch (bioma) {
        case Bioma::Floresta:
            return tipo == TipoArmadilha::BuracoFolhas;
        case Bioma::Ruinas:
            return tipo == TipoArmadilha::AtiradorFlechas;
        case Bioma::Castelo:
            return tipo == TipoArmadilha::PilarSombrio;
        case Bioma::ChefeFinal:
            return tipo == TipoArmadilha::PilarSombrio;
    }
    return false;
}

bool linhaDeTiro(DirecaoArmadilha direcao, long long dx, long long dy) {
    if (dx == 0 && dy == 0) return true;
    switch (direcao) {
        case DirecaoArmadilha::Norte: return dx == 0 && dy < 0;
        case DirecaoArmadilha::Leste: return dx > 0 && dy == 0;
        case DirecaoArmadilha::Sul: return dx == 0 && dy > 0;
        case DirecaoArmadilha::Oeste: return dx < 0 && dy == 0;
    }
    return false;
}

}  // namespace

Mapa::Mapa(int id, const char* nome, Bioma bioma, int largura, int altura)
    : id(id), bioma(bioma), largura(largura), altura(altura),
      obstaculos(nullptr), passagens(nullptr), entidades(nullptr),
      quantidadeObstaculos(0), quantidadePassagens(0), quantidadeEntidades(0),
      capacidadeObstaculos(0), capacidadePassagens(0), capacidadeEntidades(0),
      entradaX(1), entradaY(1) {
    if (largura <= 0 || altura <= 0) {
        throw std::invalid_argument("Dimensoes invalidas para o mapa");
    }

    int indice = 0;
    while (nome != nullptr && nome[indice] != '\0' && indice < 127) {
        this->nome[indice] = nome[indice];
        ++indice;
    }
    this->nome[indice] = '\0';
}

Mapa::~Mapa() {
    delete[] obstaculos;
    delete[] passagens;
    delete[] entidades;
}

int Mapa::obterId() const { return id; }
const char* Mapa::obterNome() const { return nome; }
Bioma Mapa::obterBioma() const { return bioma; }
int Mapa::obterLargura() const { return largura; }
int Mapa::obterAltura() const { return altura; }

bool Mapa::dentroDosLimites(int x, int y) const {
    return x >= 0 && x < largura && y >= 0 && y < altura;
}

void Mapa::adicionarObstaculo(int xmin, int xmax, int ymin, int ymax) {
    const int xInicial = std::min(xmin, xmax);
    const int xFinal = std::max(xmin, xmax);
    const int yInicial = std::min(ymin, ymax);
    const int yFinal = std::max(ymin, ymax);
    if (!dentroDosLimites(xInicial, yInicial) ||
        !dentroDosLimites(xFinal, yFinal)) {
        throw std::invalid_argument("Obstaculo fora dos limites do mapa");
    }

    if (quantidadeObstaculos == capacidadeObstaculos) {
        const int novaCapacidade = capacidadeObstaculos == 0 ? 4 : capacidadeObstaculos * 2;
        Obstaculo* novosObstaculos = new Obstaculo[novaCapacidade];
        for (int indice = 0; indice < quantidadeObstaculos; ++indice) {
            novosObstaculos[indice] = obstaculos[indice];
        }
        delete[] obstaculos;
        obstaculos = novosObstaculos;
        capacidadeObstaculos = novaCapacidade;
    }
    obstaculos[quantidadeObstaculos++] = {
        xInicial, xFinal, yInicial, yFinal};
}

void Mapa::adicionarPassagem(int xmin, int xmax, int ymin, int ymax,
                             Mapa* mapaDestino, int destinoX, int destinoY,
                             int destinoZ) {
    const int xInicial = std::min(xmin, xmax);
    const int xFinal = std::max(xmin, xmax);
    const int yInicial = std::min(ymin, ymax);
    const int yFinal = std::max(ymin, ymax);
    if (!dentroDosLimites(xInicial, yInicial) ||
        !dentroDosLimites(xFinal, yFinal) ||
        (mapaDestino != nullptr &&
         !mapaDestino->dentroDosLimites(destinoX, destinoY))) {
        throw std::invalid_argument("Passagem fora dos limites de um mapa");
    }

    if (quantidadePassagens == capacidadePassagens) {
        const int novaCapacidade = capacidadePassagens == 0 ? 4 : capacidadePassagens * 2;
        Passagem* novasPassagens = new Passagem[novaCapacidade];
        for (int indice = 0; indice < quantidadePassagens; ++indice) {
            novasPassagens[indice] = passagens[indice];
        }
        delete[] passagens;
        passagens = novasPassagens;
        capacidadePassagens = novaCapacidade;
    }
    passagens[quantidadePassagens++] = {
        xInicial, xFinal, yInicial, yFinal, mapaDestino,
        destinoX, destinoY, destinoZ};
}

int Mapa::registrarEntidade(int x, int y, int z) {
    if (verificarColisao(x, y) || verificarColisaoEntidade(x, y, z, -1)) {
        return -1;
    }

    for (int indice = 0; indice < quantidadeEntidades; ++indice) {
        if (!entidades[indice].ativa) {
            entidades[indice] = {x, y, z, true};
            return indice;
        }
    }

    if (quantidadeEntidades == capacidadeEntidades) {
        const int novaCapacidade = capacidadeEntidades == 0 ? 4 : capacidadeEntidades * 2;
        Ocupacao* novasEntidades = new Ocupacao[novaCapacidade];
        for (int indice = 0; indice < quantidadeEntidades; ++indice) {
            novasEntidades[indice] = entidades[indice];
        }
        delete[] entidades;
        entidades = novasEntidades;
        capacidadeEntidades = novaCapacidade;
    }

    entidades[quantidadeEntidades] = {x, y, z, true};
    return quantidadeEntidades++;
}

void Mapa::atualizarEntidade(int indice, int x, int y, int z) {
    if (indice >= 0 && indice < quantidadeEntidades &&
        entidades[indice].ativa && dentroDosLimites(x, y)) {
        entidades[indice] = {x, y, z, true};
    }
}

void Mapa::removerEntidade(int indice) {
    if (indice >= 0 && indice < quantidadeEntidades) {
        entidades[indice].ativa = false;
    }
}

bool Mapa::verificarColisao(int x, int y) const {
    if (!dentroDosLimites(x, y)) return true;

    for (int indice = 0; indice < quantidadeObstaculos; ++indice) {
        const Obstaculo& obstaculo = obstaculos[indice];
        if (x >= obstaculo.xmin && x <= obstaculo.xmax &&
            y >= obstaculo.ymin && y <= obstaculo.ymax) {
            return true;
        }
    }
    for (const Bau& bau : baus) {
        if (bau.x == x && bau.y == y) return true;
    }
    return false;
}

bool Mapa::verificarColisaoEntidade(int x, int y, int z, int indiceIgnorado) const {
    for (int indice = 0; indice < quantidadeEntidades; ++indice) {
        const Ocupacao& entidade = entidades[indice];
        if (indice != indiceIgnorado && entidade.ativa &&
            entidade.x == x && entidade.y == y && entidade.z == z) {
            return true;
        }
    }
    return false;
}

bool Mapa::verificarPassagens(int x, int y, Passagem& passagemSaida) const {
    for (int indice = 0; indice < quantidadePassagens; ++indice) {
        const Passagem& passagem = passagens[indice];
        if (x >= passagem.xmin && x <= passagem.xmax &&
            y >= passagem.ymin && y <= passagem.ymax) {
            passagemSaida = passagem;
            return true;
        }
    }
    return false;
}

void Mapa::adicionarArmadilha(TipoArmadilha tipo, int x, int y, int dano,
                              DirecaoArmadilha direcao, int alcance) {
    if (!dentroDosLimites(x, y) || verificarColisao(x, y) || dano <= 0 ||
        !tipoArmadilhaCompativel(bioma, tipo)) {
        throw std::invalid_argument("Armadilha invalida para este mapa");
    }
    if (armadilhas.size() >= 2) {
        throw std::logic_error("Um mapa pode conter no maximo duas armadilhas");
    }
    if (tipo == TipoArmadilha::PilarSombrio && alcance <= 0) {
        throw std::invalid_argument("Pilar sombrio exige alcance positivo");
    }
    if (tipo != TipoArmadilha::PilarSombrio && alcance < 0) {
        throw std::invalid_argument("Alcance de armadilha negativo");
    }
    for (const Armadilha& existente : armadilhas) {
        if (existente.x == x && existente.y == y) {
            throw std::invalid_argument("Duas armadilhas nao podem ocupar a mesma celula");
        }
    }

    const bool revelada = tipo != TipoArmadilha::BuracoFolhas;
    armadilhas.push_back(
        {tipo, x, y, dano, alcance, direcao, revelada, true});
}

bool Mapa::possuiBuracoFolhas(int x, int y) const {
    for (const Armadilha& armadilha : armadilhas) {
        if (armadilha.tipo == TipoArmadilha::BuracoFolhas &&
            armadilha.x == x && armadilha.y == y) {
            return true;
        }
    }
    return false;
}

std::vector<Mapa::Armadilha> Mapa::armadilhasVisiveis() const {
    std::vector<Armadilha> visiveis;
    for (const Armadilha& armadilha : armadilhas) {
        if (armadilha.revelada) visiveis.push_back(armadilha);
    }
    return visiveis;
}

std::vector<Mapa::ResultadoArmadilha> Mapa::ativarArmadilhas(
    int x, int y, bool entrouNaCelula) {
    std::vector<ResultadoArmadilha> resultados;

    for (Armadilha& armadilha : armadilhas) {
        if (!armadilha.ativa) continue;

        if (armadilha.tipo == TipoArmadilha::BuracoFolhas) {
            if (entrouNaCelula && armadilha.x == x && armadilha.y == y) {
                armadilha.revelada = true;
                armadilha.ativa = false;
                resultados.push_back({armadilha.tipo, armadilha.dano, true});
            }
            continue;
        }

        const long long dx = static_cast<long long>(x) - armadilha.x;
        const long long dy = static_cast<long long>(y) - armadilha.y;
        bool atingido = false;

        if (armadilha.tipo == TipoArmadilha::AtiradorFlechas &&
            linhaDeTiro(armadilha.direcao, dx, dy)) {
            const long long passos = std::max(std::llabs(dx), std::llabs(dy));
            atingido = true;
            for (long long passo = 1; passo < passos; ++passo) {
                const int xIntermediario = static_cast<int>(armadilha.x + dx * passo / passos);
                const int yIntermediario = static_cast<int>(armadilha.y + dy * passo / passos);
                if (verificarColisao(xIntermediario, yIntermediario)) {
                    atingido = false;
                    break;
                }
            }
        } else if (armadilha.tipo == TipoArmadilha::PilarSombrio) {
            atingido = std::llabs(dx) + std::llabs(dy) <= armadilha.alcance;
        }

        if (atingido) {
            resultados.push_back({armadilha.tipo, armadilha.dano, false});
        }
    }

    return resultados;
}

std::size_t Mapa::quantidadeArmadilhas() const {
    return armadilhas.size();
}

void Mapa::adicionarBau(int x, int y, std::unique_ptr<Item> item) {
    if (!item || verificarColisao(x, y)) {
        throw std::invalid_argument("Bau invalido ou sem item");
    }
    for (const Armadilha& armadilha : armadilhas) {
        if (armadilha.x == x && armadilha.y == y) {
            throw std::invalid_argument("Bau nao pode ocupar a celula de uma armadilha");
        }
    }
    for (const Bau& bau : baus) {
        if (bau.x == x && bau.y == y) {
            throw std::invalid_argument("Ja existe um bau nesta celula");
        }
    }

    baus.reserve(baus.size() + 1);
    baus.push_back({x, y, false, std::move(item)});
}

bool Mapa::possuiBauAdjacente(int x, int y) const {
    for (const Bau& bau : baus) {
        const long long distancia =
            std::llabs(static_cast<long long>(x) - bau.x) +
            std::llabs(static_cast<long long>(y) - bau.y);
        if (!bau.aberto && bau.item && distancia == 1) return true;
    }
    return false;
}

std::unique_ptr<Item> Mapa::abrirBauAdjacente(int x, int y) {
    for (Bau& bau : baus) {
        const long long distancia =
            std::llabs(static_cast<long long>(x) - bau.x) +
            std::llabs(static_cast<long long>(y) - bau.y);
        if (!bau.aberto && bau.item && distancia == 1) {
            bau.aberto = true;
            return std::move(bau.item);
        }
    }
    return nullptr;
}

std::vector<Mapa::LocalizacaoBau> Mapa::bausFechados() const {
    std::vector<LocalizacaoBau> fechados;
    for (const Bau& bau : baus) {
        if (!bau.aberto && bau.item) fechados.push_back({bau.x, bau.y});
    }
    return fechados;
}

void Mapa::definirEntrada(int x, int y) {
    if (!dentroDosLimites(x, y) || verificarColisao(x, y))
        throw std::invalid_argument("Entrada invalida");
    entradaX = x;
    entradaY = y;
}

void Mapa::obterEntrada(int& x, int& y) const {
    x = entradaX;
    y = entradaY;
}

void Mapa::definirEstadoArmadilha(std::size_t indice, bool revelada, bool ativa) {
    if (indice >= armadilhas.size())
        throw std::invalid_argument("Indice de armadilha invalido");
    armadilhas[indice].revelada = revelada;
    armadilhas[indice].ativa = ativa;
}

void Mapa::definirBauAberto(int x, int y, bool aberto) {
    for (Bau& bau : baus) {
        if (bau.x == x && bau.y == y) {
            bau.aberto = aberto;
            if (aberto) bau.item.reset();
            return;
        }
    }
    throw std::invalid_argument("Bau inexistente");
}

bool Mapa::existeArmadilhaEm(int x, int y) const {
    for (const Armadilha& armadilha : armadilhas)
        if (armadilha.x == x && armadilha.y == y) return true;
    return false;
}

void Mapa::limparConfiguracaoGerada() {
    delete[] obstaculos; obstaculos = nullptr;
    delete[] passagens; passagens = nullptr;
    quantidadeObstaculos = quantidadePassagens = 0;
    capacidadeObstaculos = capacidadePassagens = 0;
    armadilhas.clear();
    baus.clear();
}

std::vector<Mapa::Obstaculo> Mapa::todosObstaculos() const {
    std::vector<Obstaculo> resultado;
    for (int i=0;i<quantidadeObstaculos;++i) resultado.push_back(obstaculos[i]);
    return resultado;
}

std::vector<Mapa::Passagem> Mapa::todasPassagens() const {
    std::vector<Passagem> resultado;
    for (int i=0;i<quantidadePassagens;++i) resultado.push_back(passagens[i]);
    return resultado;
}

std::vector<Mapa::EstadoBauCompleto> Mapa::todosBaus() const {
    std::vector<EstadoBauCompleto> resultado;
    for (const Bau& bau : baus)
        resultado.push_back({bau.x,bau.y,bau.aberto,bau.item.get()});
    return resultado;
}

void Mapa::limparConteudoReconstruivel() {
    limparConfiguracaoGerada();
    entradaX=1; entradaY=1;
}

std::vector<Mapa::Armadilha> Mapa::todasArmadilhas() const {
    return armadilhas;
}

std::vector<Mapa::LocalizacaoBau> Mapa::bausAbertos() const {
    std::vector<LocalizacaoBau> abertos;
    for (const Bau& bau : baus)
        if (bau.aberto) abertos.push_back({bau.x,bau.y});
    return abertos;
}
