#include "GerenciadorSave.h"
#include "Excecoes.h"
#include "item.h"
#include "FabricaMonstros.h"
#include "Cultista.h"
#include "Chefe.h"
#include "GerenciadorLog.h"
#include <tuple>
#include <set>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <iostream>
#include <cmath>

namespace fs = std::filesystem;

std::string GerenciadorSave::gerarProximoNomeSave(const std::string& pastaSaves) {
    if (!fs::exists(pastaSaves)) {
        fs::create_directories(pastaSaves);
    }

    int numero = 1;
    while (true) {
        std::string candidato = pastaSaves + "/save" + std::to_string(numero) + ".txt";
        if (!fs::exists(candidato)) {
            return candidato;
        }
        numero++;
    }
}

std::vector<std::string> GerenciadorSave::listarSavesDisponiveis(const std::string& pastaSaves) {
    std::vector<std::string> saves;
    if (!fs::exists(pastaSaves)) {
        return saves;
    }

    for (const auto& entry : fs::directory_iterator(pastaSaves)) {
        if (entry.is_regular_file()) {
            std::string nomeArquivo = entry.path().filename().string();
            if (nomeArquivo.rfind("save", 0) == 0 && entry.path().extension() == ".txt") {
                saves.push_back(entry.path().string());
            }
        }
    }

    std::sort(saves.begin(), saves.end());
    return saves;
}

std::string GerenciadorSave::salvarPartida(const Jogador& jogador,
                                           const Mapa* mapaAtual,
                                           const Inventario& inventario,
                                           const std::string& pastaSaves) {
    std::vector<std::unique_ptr<Monstro>> vazio;
    return salvarPartida(jogador, mapaAtual, inventario, vazio, pastaSaves);
}

Mapa* GerenciadorSave::carregarPartida(const std::string& caminhoArquivo,
                                       Jogador& jogador,
                                       const std::vector<Mapa*>& mapasDisponiveis,
                                       Inventario& inventario) {
    std::vector<std::unique_ptr<Monstro>> ignorarMonstros;
    return carregarPartida(caminhoArquivo, jogador, mapasDisponiveis,
                           inventario, ignorarMonstros, nullptr);
}

std::string GerenciadorSave::salvarPartida(
    const Jogador& jogador, const Mapa* mapaAtual,
    const Inventario& inventario,
    const std::vector<std::unique_ptr<Monstro>>& monstros,
    const std::string& pastaSaves) {
    std::vector<Mapa*> mapas;
    if (mapaAtual) mapas.push_back(const_cast<Mapa*>(mapaAtual));
    return salvarPartida(jogador,mapaAtual,inventario,monstros,mapas,pastaSaves);
}

std::string GerenciadorSave::salvarPartida(
    const Jogador& jogador, const Mapa* mapaAtual,
    const Inventario& inventario,
    const std::vector<std::unique_ptr<Monstro>>& monstros,
    const std::vector<Mapa*>& mapas, const std::string& pastaSaves,
    const GerenciadorLog* log) {
    std::string caminhoFinal = gerarProximoNomeSave(pastaSaves);
    std::string caminhoTmp = caminhoFinal + ".tmp";
    std::ofstream arquivo(caminhoTmp, std::ios::trunc);
    if (!arquivo.is_open()) throw ArquivoNaoEncontradoException(caminhoTmp);

    Posicao::Dados pos = jogador.getPosicao().obterPosicao();
    arquivo << "SAVE_VERSION: 2\n";
    arquivo << "NOME: " << jogador.getNome() << "\n";
    arquivo << "SALA: " << (mapaAtual ? mapaAtual->obterId() : 1) << "\n";
    arquivo << "POSICAO: " << pos.x << " " << pos.y << " " << pos.z << "\n";
    arquivo << "VIDA: " << jogador.getVida() << "\n";
    arquivo << "VIDA_MAXIMA: " << jogador.getVidaMaxima() << "\n";
    arquivo << "BONUS_ATQ: " << jogador.getBonusAtaque() << "\n";
    arquivo << "BONUS_DEF: " << jogador.getBonusDefesa() << "\n";
    arquivo << "CHANCE_CRITICO: " << jogador.getChanceCritico() << "\n";
    arquivo << "ESCUDO: " << jogador.getReducaoEscudo() << " "
            << jogador.getDurabilidadeEscudo() << "\n";

    const std::vector<Item*> itensInventario = inventario.getItens();
    int indiceEscudoEquipado = -1;
    for (std::size_t i = 0; i < itensInventario.size(); ++i) {
        if (itensInventario[i] == jogador.getEscudoEquipado())
            indiceEscudoEquipado = static_cast<int>(i);
    }
    arquivo << "ESCUDO_EQUIPADO: " << indiceEscudoEquipado << "\n";

    if (log) {
        const GerenciadorLog::Estado estado = log->obterEstado();
        arquivo << "LOG_METRICAS: " << estado.turnosJogados << " "
                << estado.danoCausado << " " << estado.danoSofrido << " "
                << estado.monstrosDerrotados << " " << estado.itensColetados
                << "\n";
        for (const std::string& evento : estado.eventos)
            arquivo << "LOG_EVENTO: " << evento << "\n";
    }

    for (Item* item : itensInventario) {
        if (!item) continue;
        if (Pocao* p = dynamic_cast<Pocao*>(item))
            arquivo << "ITEM_POCAO: " << p->obterPontosCura() << " "
                    << (p->ePercentual() ? 1 : 0) << " " << p->getNome() << "\n";
        else if (Arma* a = dynamic_cast<Arma*>(item))
            arquivo << "ITEM_ARMA: " << a->obterDanoBonus() << " "
                    << a->obterChanceCritico() << " " << a->getNome() << "\n";
        else if (Escudo* e = dynamic_cast<Escudo*>(item))
            arquivo << "ITEM_ESCUDO: " << e->obterReducaoDano() << " "
                    << e->obterDurabilidade() << " " << e->getNome() << "\n";
    }

    for (Mapa* mapa : mapas) {
        if (!mapa) continue;
        int entradaX,entradaY; mapa->obterEntrada(entradaX,entradaY);
        arquivo << "MAPA: " << mapa->obterId() << " "
                << mapa->obterLargura() << " " << mapa->obterAltura()
                << " " << entradaX << " " << entradaY << "\n";
        for (const Mapa::Obstaculo& o : mapa->todosObstaculos()) {
            arquivo << "OBSTACULO: " << mapa->obterId() << " "
                    << o.xmin << " " << o.xmax << " " << o.ymin << " " << o.ymax << "\n";
        }
        std::size_t i = 0;
        for (const Mapa::Armadilha& a : mapa->todasArmadilhas())
            arquivo << "ARMADILHA: " << mapa->obterId() << " " << i++ << " "
                    << static_cast<int>(a.tipo) << " " << a.x << " " << a.y
                    << " " << a.dano << " " << a.alcance
                    << " " << static_cast<int>(a.direcao) << " "
                    << a.revelada << " " << a.ativa << "\n";
        for (const Mapa::EstadoBauCompleto& bau : mapa->todosBaus()) {
            arquivo << "BAU: " << mapa->obterId() << " " << bau.x << " " << bau.y
                    << " " << bau.aberto << " ";
            if (Pocao* p=dynamic_cast<Pocao*>(bau.item))
                arquivo << "POCAO " << p->obterPontosCura() << " "
                        << (p->ePercentual()?1:0) << " " << p->getNome();
            else if (Arma* a=dynamic_cast<Arma*>(bau.item))
                arquivo << "ARMA " << a->obterDanoBonus() << " "
                        << a->obterChanceCritico() << " " << a->getNome();
            else if (Escudo* e=dynamic_cast<Escudo*>(bau.item))
                arquivo << "ESCUDO " << e->obterReducaoDano() << " "
                        << e->obterDurabilidade() << " " << e->getNome();
            else arquivo << "DESCONHECIDO";
            arquivo << "\n";
        }
        for (const Mapa::Passagem& p : mapa->todasPassagens())
            arquivo << "PASSAGEM: " << mapa->obterId() << " "
                    << p.xmin << " " << p.ymin << " "
                    << (p.mapaDestino ? p.mapaDestino->obterId() : 0) << " "
                    << p.destinoX << " " << p.destinoY << " " << p.destinoZ << "\n";
    }

    for (const auto& monstro : monstros) {
        if (!monstro || !monstro->estaViva()) continue;
        Posicao::Dados mp = monstro->getPosicao().obterPosicao();
        if (!mp.mapa ||
            std::find(mapas.begin(), mapas.end(), mp.mapa) == mapas.end())
            continue;
        arquivo << "MONSTRO: " << (mp.mapa ? mp.mapa->obterId() : 0)
                << " " << mp.x << " " << mp.y << " " << mp.z << " "
                << monstro->getVida() << " "
                << monstro->getTurnosIncapacitado() << " "
                << (monstro->estaViva() ? 1 : 0) << " "
                << monstro->getNome() << "\n";
        if (Cultista* cultista = dynamic_cast<Cultista*>(monstro.get()))
            arquivo << "CULTISTA: " << mp.mapa->obterId() << " " << mp.x << " " << mp.y << " "
                    << cultista->getTurnosDesdeInvocacao() << " "
                    << cultista->getInvocacoesRealizadas() << "\n";
        if (Chefe* chefe = dynamic_cast<Chefe*>(monstro.get()))
            arquivo << "CHEFE: " << mp.mapa->obterId() << " " << mp.x << " " << mp.y << " "
                    << chefe->getAtaquesRealizados() << " "
                    << chefe->emPosturaDefensiva() << "\n";
    }
    arquivo.close();
    if (!arquivo) {
        fs::remove(caminhoTmp);
        throw std::runtime_error("Falha ao gravar arquivo de save");
    }
    fs::remove(caminhoFinal);
    fs::rename(caminhoTmp, caminhoFinal);
    return caminhoFinal;
}

Mapa* GerenciadorSave::carregarPartida(
    const std::string& caminhoArquivo, Jogador& jogador,
    const std::vector<Mapa*>& mapasDisponiveis, Inventario& inventario,
    std::vector<std::unique_ptr<Monstro>>& monstros, GerenciadorLog* log) {
    std::string caminhoResolvido = caminhoArquivo;
    if (!fs::exists(caminhoResolvido) && fs::exists("data/" + caminhoArquivo))
        caminhoResolvido = "data/" + caminhoArquivo;
    std::ifstream arquivo(caminhoResolvido);
    if (!arquivo.is_open()) throw ArquivoNaoEncontradoException(caminhoResolvido);

    std::vector<std::string> linhas;
    for (std::string linha; std::getline(arquivo, linha); )
        if (!linha.empty()) linhas.push_back(linha);
    arquivo.close();
    if (linhas.empty()) throw std::runtime_error("Arquivo de save vazio");

    int idMapa = -1, posX = -1, posY = -1, posZ = 0;
    int vidaSalva = -1, bonusAtq = 0, bonusDef = 0;
    int vidaMaximaSalva = -1;
    bool versionado = false;
    bool bonusAtqLido = false, bonusDefLido = false;
    bool chanceCriticoLida = false, escudoLido = false;
    bool metricasLogLidas = false, eventoLogLido = false;
    GerenciadorLog::Estado estadoLog;
    float chanceCritico = 0.0f;
    int reducaoEscudo = 0, durabilidadeEscudo = 0;
    int indiceEscudoEquipado = -1;
    struct EstadoMonstro { int mapa,x,y,z,vida,incap,vivo; std::string nome; };
    std::vector<EstadoMonstro> estadosMonstro;
    std::vector<std::tuple<int,int,bool,bool>> estadosArmadilha;
    std::vector<std::tuple<int,int,int,bool>> estadosBau;
    std::vector<std::tuple<int,std::string,std::vector<std::string>>> itens;
    std::vector<std::tuple<int,int,int,int,int>> estadosCultista;
    std::vector<std::tuple<int,int,int,int,bool>> estadosChefe;
    struct EstadoMapaLayout {
        int id, largura, altura, entradaX, entradaY;
        std::vector<std::tuple<int,int,int,int>> obstaculos;
        std::vector<std::tuple<int,TipoArmadilha,int,int,int,int,DirecaoArmadilha,bool,bool>> armadilhas;
        std::vector<std::tuple<int,int,bool,std::string,std::vector<std::string>>> baus;
        std::vector<std::tuple<int,int,int,int,int,int,int>> passagens;
    };
    std::vector<EstadoMapaLayout> layouts;

    for (const std::string& linha : linhas) {
        std::istringstream iss(linha);
        std::string chave; iss >> chave;
        if (chave == "SAVE_VERSION:") { int v; if (!(iss >> v) || v != 2) throw std::runtime_error("Versao de save nao suportada"); versionado = true; }
        else if (chave == "MAPA:") {
            EstadoMapaLayout e{}; if (!(iss >> e.id >> e.largura >> e.altura >> e.entradaX >> e.entradaY)) throw std::runtime_error("Mapa malformado");
            layouts.push_back(e);
        } else if (chave == "OBSTACULO:") {
            int id,x1,x2,y1,y2; if (!(iss>>id>>x1>>x2>>y1>>y2)) throw std::runtime_error("Obstaculo malformado");
            if(layouts.empty()) throw std::runtime_error("Obstaculo sem mapa");
            for(auto& l:layouts) if(l.id==id) l.obstaculos.push_back({x1,x2,y1,y2});
        } else if (chave == "PASSAGEM:") {
            int id,x,y,destino,destX,destY,destZ; if (!(iss>>id>>x>>y>>destino>>destX>>destY>>destZ)) throw std::runtime_error("Passagem malformada");
            if(layouts.empty()) throw std::runtime_error("Passagem sem mapa");
            for(auto& l:layouts) if(l.id==id) l.passagens.push_back({id,x,y,destino,destX,destY,destZ});
        }
        else if (chave == "SALA:") { if (!(iss >> idMapa)) throw std::runtime_error("SALA invalida"); }
        else if (chave == "POSICAO:") { if (!(iss >> posX >> posY >> posZ)) throw std::runtime_error("POSICAO invalida"); }
        else if (chave == "VIDA:") { if (!(iss >> vidaSalva)) throw std::runtime_error("VIDA invalida"); }
        else if (chave == "VIDA_MAXIMA:") { if (!(iss >> vidaMaximaSalva)) throw std::runtime_error("VIDA_MAXIMA invalida"); }
        else if (chave == "BONUS_ATQ:") {
            if (!(iss >> bonusAtq)) throw std::runtime_error("Bonus de ataque invalido");
            bonusAtqLido = true;
        }
        else if (chave == "BONUS_DEF:") {
            if (!(iss >> bonusDef)) throw std::runtime_error("Bonus de defesa invalido");
            bonusDefLido = true;
        }
        else if (chave == "CHANCE_CRITICO:") {
            if (!(iss >> chanceCritico)) throw std::runtime_error("Chance critica invalida");
            chanceCriticoLida = true;
        }
        else if (chave == "ESCUDO:") {
            if (!(iss >> reducaoEscudo >> durabilidadeEscudo))
                throw std::runtime_error("Estado do escudo invalido");
            escudoLido = true;
        }
        else if (chave == "ESCUDO_EQUIPADO:") {
            if (!(iss >> indiceEscudoEquipado) || indiceEscudoEquipado < -1)
                throw std::runtime_error("Indice do escudo equipado invalido");
        }
        else if (chave == "LOG_METRICAS:") {
            if (metricasLogLidas ||
                !(iss >> estadoLog.turnosJogados >> estadoLog.danoCausado >>
                  estadoLog.danoSofrido >> estadoLog.monstrosDerrotados >>
                  estadoLog.itensColetados))
                throw std::runtime_error("Metricas de log malformadas");
            metricasLogLidas = true;
        }
        else if (chave == "LOG_EVENTO:") {
            std::string evento;
            std::getline(iss, evento);
            if (!evento.empty() && evento.front() == ' ') evento.erase(0, 1);
            estadoLog.eventos.push_back(std::move(evento));
            eventoLogLido = true;
        }
        else if (chave == "ITEM_POCAO:" || chave == "ITEM_ARMA:" || chave == "ITEM_ESCUDO:") {
            std::string tipo = chave;
            std::string restante; std::getline(iss >> std::ws, restante);
            std::istringstream partes(restante);
            std::vector<std::string> args;
            std::string token;
            while (partes >> token) args.push_back(token);
            itens.push_back({0,tipo,args});
        } else if (chave == "ARMADILHA:") {
            int mapa,i,tipo,x,y,dano,alcance,direcao,revelada,ativa;
            if (!(iss >> mapa >> i >> tipo >> x >> y >> dano >> alcance >> direcao >> revelada >> ativa))
                throw std::runtime_error("Armadilha malformada");
            if (i < 0 || i >= 2 || (revelada != 0 && revelada != 1) ||
                (ativa != 0 && ativa != 1))
                throw std::runtime_error("Estado de armadilha invalido");
            for(auto& l:layouts) if(l.id==mapa)
                l.armadilhas.push_back({i,static_cast<TipoArmadilha>(tipo),x,y,dano,alcance,
                                        static_cast<DirecaoArmadilha>(direcao),revelada!=0,ativa!=0});
            estadosArmadilha.push_back({mapa,i,revelada!=0,ativa!=0});
        } else if (chave == "BAU:") {
            int mapa,x,y,aberto; if (!(iss >> mapa >> x >> y >> aberto) ||
                                      (aberto != 0 && aberto != 1))
                throw std::runtime_error("Bau malformado");
            std::string restante; std::getline(iss >> std::ws,restante);
            std::istringstream partes(restante);
            std::string tipo; partes >> tipo;
            std::vector<std::string> args; std::string token; while(partes>>token) args.push_back(token);
            for(auto& l:layouts) if(l.id==mapa)
                l.baus.push_back({x,y,aberto!=0,tipo,args});
            estadosBau.push_back({mapa,x,y,aberto != 0});
        } else if (chave == "MONSTRO:") {
            EstadoMonstro e{};
            int vivo; if (!(iss >> e.mapa >> e.x >> e.y >> e.z >> e.vida >> e.incap >> vivo)) throw std::runtime_error("Monstro malformado");
            if (vivo != 0 && vivo != 1)
                throw std::runtime_error("Estado de monstro invalido");
            std::getline(iss >> std::ws,e.nome);
            e.vivo = vivo;
            if (e.vivo) estadosMonstro.push_back(e);
        } else if (chave == "CULTISTA:") {
            int mapa,x,y,turnos,invocacoes;
            if (!(iss >> mapa >> x >> y >> turnos >> invocacoes)) throw std::runtime_error("Cultista malformado");
            if (turnos < 0 || invocacoes < 0)
                throw std::runtime_error("Estado do cultista invalido");
            estadosCultista.push_back({mapa,x,y,turnos,invocacoes});
        } else if (chave == "CHEFE:") {
            int mapa,x,y,ataques,postura;
            if (!(iss >> mapa >> x >> y >> ataques >> postura) ||
                ataques < 0 || (postura != 0 && postura != 1))
                throw std::runtime_error("Estado do chefe invalido");
            estadosChefe.push_back({mapa,x,y,ataques,postura != 0});
        }
    }
    if (!versionado) throw std::runtime_error("Save sem versao suportada");
    if (layouts.empty())
        throw std::runtime_error("Save nao contem layout de mapa");
    if (layouts.size() > mapasDisponiveis.size())
        throw std::runtime_error("Save contem mais mapas que a campanha");
    if (!bonusAtqLido || !bonusDefLido || !chanceCriticoLida || !escudoLido)
        throw std::runtime_error("Save sem atributos completos do jogador");
    if ((eventoLogLido && !metricasLogLidas) ||
        estadoLog.turnosJogados < 0 || estadoLog.danoCausado < 0 ||
        estadoLog.danoSofrido < 0 || estadoLog.monstrosDerrotados < 0 ||
        estadoLog.itensColetados < 0)
        throw std::runtime_error("Estado do relatorio invalido no save");
    if (indiceEscudoEquipado >= static_cast<int>(itens.size()) ||
        (indiceEscudoEquipado >= 0 &&
         std::get<1>(itens[static_cast<std::size_t>(indiceEscudoEquipado)]) !=
             "ITEM_ESCUDO:"))
        throw std::runtime_error("Indice do escudo equipado nao corresponde ao inventario");
    if (itens.size() > static_cast<std::size_t>(inventario.obterCapacidadeMaxima()))
        throw std::runtime_error("Inventario do save excede a capacidade");

    std::set<int> idsLayouts;
    for (const EstadoMapaLayout& l : layouts) {
        if (!idsLayouts.insert(l.id).second)
            throw std::runtime_error("ID de mapa duplicado no save");
        Mapa* mapa = nullptr;
        for (Mapa* disponivel : mapasDisponiveis)
            if (disponivel && disponivel->obterId() == l.id)
                mapa = disponivel;
        if (!mapa)
            throw std::runtime_error("Mapa inexistente no save");
        if (l.largura != 12 || l.altura != 12 ||
            l.entradaX < 0 || l.entradaX >= 12 ||
            l.entradaY < 0 || l.entradaY >= 12)
            throw std::runtime_error("Layout de mapa invalido");
        if (l.obstaculos.size() < 2 || l.obstaculos.size() > 5)
            throw std::runtime_error("Quantidade de obstaculos invalida");
        if (l.baus.size() != 1 ||
            l.passagens.size() != mapa->todasPassagens().size())
            throw std::runtime_error("Bau ou passagem ausente no layout");
        std::set<std::pair<int,int>> ocupadas;
        bool retanguloBidimensional = false;
        for(const auto& o: l.obstaculos) {
            int x1=std::get<0>(o),x2=std::get<1>(o),y1=std::get<2>(o),y2=std::get<3>(o);
            if(x1<0||x2>=12||y1<0||y2>=12||x1>x2||y1>y2)
                throw std::runtime_error("Obstaculo fora dos limites");
            int largura = x2 - x1 + 1, altura = y2 - y1 + 1;
            if (largura > 5 || altura > 5 || largura * altura < 4)
                throw std::runtime_error("Dimensoes de obstaculo invalidas");
            if (largura > 1 && altura > 1) retanguloBidimensional = true;
            for(int y=y1;y<=y2;++y) for(int x=x1;x<=x2;++x) {
                if(!ocupadas.insert({x,y}).second) throw std::runtime_error("Obstaculos duplicados");
            }
        }
        if (!retanguloBidimensional)
            throw std::runtime_error("Save sem obstaculo bidimensional");
        if(ocupadas.count({l.entradaX,l.entradaY}))
            throw std::runtime_error("Entrada sobre obstaculo");
        if(l.armadilhas.size()!=2) throw std::runtime_error("Mapa sem duas armadilhas");
        std::set<int> indicesArmadilha;
        for(const auto& a:l.armadilhas) {
            int indiceArmadilha = std::get<0>(a);
            int x=std::get<2>(a),y=std::get<3>(a);
            int dano=std::get<4>(a),alcance=std::get<5>(a);
            TipoArmadilha tipo=std::get<1>(a);
            DirecaoArmadilha direcao=std::get<6>(a);
            if(indiceArmadilha < 0 || indiceArmadilha >= 2 ||
               !indicesArmadilha.insert(indiceArmadilha).second ||
               dano<=0 ||
               (tipo==TipoArmadilha::PilarSombrio && alcance<=0) ||
               (tipo==TipoArmadilha::AtiradorFlechas && alcance!=0) ||
               static_cast<int>(tipo)<0 || static_cast<int>(tipo)>2 ||
               static_cast<int>(direcao)<0 || static_cast<int>(direcao)>3)
                throw std::runtime_error("Armadilha possui valores invalidos");
            if(x<0||x>=12||y<0||y>=12||ocupadas.count({x,y}))
                throw std::runtime_error("Armadilha invalida");
            if(!ocupadas.insert({x,y}).second)
                throw std::runtime_error("Armadilha duplicada");
        }
        for(const auto& b:l.baus) {
            int x=std::get<0>(b),y=std::get<1>(b);
            if(x<0||x>=12||y<0||y>=12||ocupadas.count({x,y}))
                throw std::runtime_error("Bau invalido");
            if(!ocupadas.insert({x,y}).second)
                throw std::runtime_error("Bau duplicado");
        }
        for(const auto& p:l.passagens) {
            int x=std::get<1>(p),y=std::get<2>(p);
            if(x<0||x>=12||y<0||y>=12||ocupadas.count({x,y}))
                throw std::runtime_error("Passagem invalida");
            if(!ocupadas.insert({x,y}).second)
                throw std::runtime_error("Passagem duplicada");
        }
        std::set<std::pair<int,int>> bloqueadasParaConectividade = ocupadas;
        for (const auto& a : l.armadilhas)
            bloqueadasParaConectividade.erase({std::get<2>(a), std::get<3>(a)});
        std::set<std::pair<int,int>> visitadas;
        std::vector<std::pair<int,int>> fila;
        fila.push_back({l.entradaX,l.entradaY});
        visitadas.insert({l.entradaX,l.entradaY});
        for(size_t qi=0;qi<fila.size();++qi) {
            int x=fila[qi].first,y=fila[qi].second;
            const int dx[4]={0,0,-1,1},dy[4]={-1,1,0,0};
            for(int d=0;d<4;++d) {
                int nx=x+dx[d],ny=y+dy[d];
                if(nx<0||nx>=12||ny<0||ny>=12||
                   bloqueadasParaConectividade.count({nx,ny})) continue;
                if(visitadas.insert({nx,ny}).second) fila.push_back({nx,ny});
            }
        }
        for(int y=0;y<12;++y) for(int x=0;x<12;++x)
            if(!bloqueadasParaConectividade.count({x,y}) &&
               !visitadas.count({x,y}))
                throw std::runtime_error("Save contem casas caminhaveis inalacancaveis");
    }

    Mapa* mapaDestino = nullptr;
    for (Mapa* m : mapasDisponiveis)
        if (m && m->obterId() == idMapa) mapaDestino = m;
    const EstadoMapaLayout* layoutDestino = nullptr;
    for (const EstadoMapaLayout& l : layouts)
        if (l.id == idMapa) layoutDestino = &l;
    if (!mapaDestino || !layoutDestino || posX < 0 || posY < 0 ||
        posX >= layoutDestino->largura || posY >= layoutDestino->altura ||
        vidaMaximaSalva < 1 ||
        vidaSalva < 0 ||
        vidaSalva > vidaMaximaSalva ||
        vidaMaximaSalva != jogador.getVidaMaxima())
        throw std::runtime_error("Save contem mapa, posicao ou vida invalida");
    std::set<std::pair<int,int>> ocupacaoPosicao;
    for (const auto& o : layoutDestino->obstaculos)
        for (int y=std::get<2>(o); y<=std::get<3>(o); ++y)
            for (int x=std::get<0>(o); x<=std::get<1>(o); ++x)
                ocupacaoPosicao.insert({x,y});
    for (const auto& a : layoutDestino->armadilhas)
        ocupacaoPosicao.insert({std::get<2>(a),std::get<3>(a)});
    for (const auto& b : layoutDestino->baus)
        ocupacaoPosicao.insert({std::get<0>(b),std::get<1>(b)});
    for (const auto& p : layoutDestino->passagens)
        ocupacaoPosicao.insert({std::get<1>(p),std::get<2>(p)});
    if (ocupacaoPosicao.count({posX,posY}))
        throw std::runtime_error("Save contem posicao do jogador ocupada");

    std::set<std::tuple<int,int,int>> entidadesSalvas;
    if (layoutDestino) entidadesSalvas.insert({idMapa,posX,posY});
    for (const EstadoMonstro& e : estadosMonstro) {
        const EstadoMapaLayout* layout=nullptr;
        for(const EstadoMapaLayout& l:layouts) if(l.id==e.mapa) layout=&l;
        if (!layout || e.x<0 || e.x>=layout->largura ||
            e.y<0 || e.y>=layout->altura ||
            e.vida < 0 || e.incap < 0)
            throw std::runtime_error("Save contem estado de monstro invalido");
        std::set<std::pair<int,int>> ocupadas;
        for(const auto& o:layout->obstaculos)
            for(int y=std::get<2>(o);y<=std::get<3>(o);++y)
                for(int x=std::get<0>(o);x<=std::get<1>(o);++x)
                    ocupadas.insert({x,y});
        for(const auto& a:layout->armadilhas)
            ocupadas.insert({std::get<2>(a),std::get<3>(a)});
        for(const auto& b:layout->baus)
            ocupadas.insert({std::get<0>(b),std::get<1>(b)});
        for(const auto& p:layout->passagens)
            ocupadas.insert({std::get<1>(p),std::get<2>(p)});
        if(ocupadas.count({e.x,e.y}))
            throw std::runtime_error("Save contem monstro sobre celula ocupada");
        if(!entidadesSalvas.insert({e.mapa,e.x,e.y}).second)
            throw std::runtime_error("Save contem entidades duplicadas");
        bool conhecido = false;
        int vidaMaximaTipo = 0;
        for (TipoInimigo t : {TipoInimigo::Goblin,TipoInimigo::GoblinArqueiro,TipoInimigo::AlquimistaDeFogo,
            TipoInimigo::GoblinChefe,TipoInimigo::Urso,TipoInimigo::Capanga,TipoInimigo::Bandido,
            TipoInimigo::AlquimistaDeVeneno,TipoInimigo::LiderDaGangue,TipoInimigo::GuerreiroDoCastelo,
            TipoInimigo::ArqueiroDoCastelo,TipoInimigo::MortoVivo,TipoInimigo::Cultista,TipoInimigo::ArquimagoDoMal}) {
            if (FabricaMonstros::dados(t).nome == e.nome) {
                conhecido=true;
                vidaMaximaTipo=FabricaMonstros::dados(t).vida;
            }
        }
        if (!conhecido || e.vida > vidaMaximaTipo)
            throw std::runtime_error("Tipo ou vida de monstro invalida");
    }

    std::vector<std::unique_ptr<Mapa>> mapasTemporarios;

    for (EstadoMapaLayout& l : layouts) {
        auto temporario = std::make_unique<Mapa>(l.id, "Temporario",
                                                 mapasDisponiveis.front()->obterBioma(),
                                                 l.largura, l.altura);
        for (Mapa* original : mapasDisponiveis)
            if (original && original->obterId() == l.id)
                temporario = std::make_unique<Mapa>(l.id, original->obterNome(),
                                                    original->obterBioma(),
                                                    l.largura, l.altura);
        Mapa* mapaTemp = temporario.get();
        mapasTemporarios.push_back(std::move(temporario));
        for (const auto& o : l.obstaculos)
            mapaTemp->adicionarObstaculo(std::get<0>(o), std::get<1>(o),
                                         std::get<2>(o), std::get<3>(o));
        mapaTemp->definirEntrada(l.entradaX, l.entradaY);
        for (const auto& a : l.armadilhas)
            mapaTemp->adicionarArmadilha(std::get<1>(a), std::get<2>(a),
                                         std::get<3>(a), std::get<4>(a),
                                         std::get<6>(a), std::get<5>(a));
        for (const auto& b : l.baus) {
            int x = std::get<0>(b), y = std::get<1>(b);
            std::string tipo = std::get<3>(b);
            const auto& args = std::get<4>(b);
            std::unique_ptr<Item> item;
            if (tipo == "POCAO" && args.size() >= 3) {
                int cura = std::stoi(args[0]);
                int percentual = std::stoi(args[1]);
                if (cura < 0 || (percentual != 0 && percentual != 1))
                    throw std::runtime_error("Pocao de bau malformada");
                std::string nome = args[2];
                for (size_t i=3;i<args.size();++i) nome += " " + args[i];
                item = std::make_unique<Pocao>(nome, cura, percentual == 1);
            } else if (tipo == "ARMA" && args.size() >= 3) {
                int dano = std::stoi(args[0]);
                float crit = std::stof(args[1]);
                if (dano < 0 || !std::isfinite(crit) || crit < 0.0f || crit > 1.0f)
                    throw std::runtime_error("Arma de bau malformada");
                std::string nome = args[2];
                for (size_t i=3;i<args.size();++i) nome += " " + args[i];
                item = std::make_unique<Arma>(nome, dano, crit);
            } else if (tipo == "ESCUDO" && args.size() >= 3) {
                int defesa = std::stoi(args[0]);
                int durabilidade = std::stoi(args[1]);
                if (defesa < 0 || durabilidade < 0)
                    throw std::runtime_error("Escudo de bau malformado");
                std::string nome = args[2];
                for (size_t i=3;i<args.size();++i) nome += " " + args[i];
                item = std::make_unique<Escudo>(nome, defesa, durabilidade);
            } else if (tipo == "DESCONHECIDO" && std::get<2>(b)) {
                item = std::make_unique<Pocao>("Bau vazio", 0, false);
            }
            if (!item) throw std::runtime_error("Item de bau invalido no layout temporario");
            mapaTemp->adicionarBau(x, y, std::move(item));
            mapaTemp->definirBauAberto(x, y, std::get<2>(b));
        }
    }
    for (EstadoMapaLayout& l : layouts) {
        Mapa* mapaTemp = nullptr;
        for (auto& m : mapasTemporarios)
            if (m->obterId() == l.id) mapaTemp = m.get();
        for (const auto& p : l.passagens) {
            Mapa* destino = nullptr;
            for (auto& m : mapasTemporarios)
                if (m->obterId() == std::get<3>(p)) destino = m.get();
            if (!destino) {
                for (Mapa* m : mapasDisponiveis)
                    if (m && m->obterId() == std::get<3>(p)) destino = m;
            }
            if (!destino) {
                for (Mapa* original : mapasDisponiveis) {
                    if (!original || original->obterId() != l.id) continue;
                    for (const Mapa::Passagem& passagemOriginal :
                         original->todasPassagens()) {
                        if (passagemOriginal.mapaDestino &&
                            passagemOriginal.mapaDestino->obterId() ==
                                std::get<3>(p)) {
                            destino = passagemOriginal.mapaDestino;
                            break;
                        }
                    }
                }
            }
            if (!destino) throw std::runtime_error("Destino temporario invalido");
            mapaTemp->adicionarPassagem(std::get<1>(p), std::get<1>(p),
                                        std::get<2>(p), std::get<2>(p),
                                        destino, std::get<4>(p),
                                        std::get<5>(p), std::get<6>(p));
        }
    }

    std::vector<std::unique_ptr<Monstro>> representacoesTemporarias;
    for (const EstadoMonstro& e : estadosMonstro) {
        Mapa* mapaTemp = nullptr;
        for (auto& m : mapasTemporarios)
            if (m->obterId() == e.mapa) mapaTemp = m.get();
        if (!mapaTemp) throw std::runtime_error("Mapa temporario inexistente");
        TipoInimigo tipo = TipoInimigo::Goblin;
        bool encontrado = false;
        for (TipoInimigo t : {TipoInimigo::Goblin,TipoInimigo::GoblinArqueiro,TipoInimigo::AlquimistaDeFogo,
            TipoInimigo::GoblinChefe,TipoInimigo::Urso,TipoInimigo::Capanga,TipoInimigo::Bandido,
            TipoInimigo::AlquimistaDeVeneno,TipoInimigo::LiderDaGangue,TipoInimigo::GuerreiroDoCastelo,
            TipoInimigo::ArqueiroDoCastelo,TipoInimigo::MortoVivo,TipoInimigo::Cultista,TipoInimigo::ArquimagoDoMal}) {
            if (FabricaMonstros::dados(t).nome == e.nome) { tipo=t; encontrado=true; break; }
        }
        if (!encontrado) throw std::runtime_error("Tipo temporario desconhecido");
        auto novo = FabricaMonstros::criar(tipo, mapaTemp, e.x, e.y, e.z, true);
        novo->definirVidaSalva(e.vida);
        novo->setIncapacitada(e.incap);
        if (!e.vivo) novo->matar();
        representacoesTemporarias.push_back(std::move(novo));
    }

    std::vector<std::unique_ptr<Item>> itensTemporarios;
    for (const auto& item : itens) {
        const std::string& tipo = std::get<1>(item);
        const auto& args = std::get<2>(item);
        if (tipo == "ITEM_POCAO:" && args.size() >= 3) {
            int cura = std::stoi(args[0]);
            int percentual = std::stoi(args[1]);
            if (cura < 0 || (percentual != 0 && percentual != 1))
                throw std::runtime_error("Item pocao malformado");
            std::string nome;
            for (size_t i=2;i<args.size();++i) nome += (i>2?" ":"")+args[i];
            if (nome.empty()) throw std::runtime_error("Item sem nome");
            itensTemporarios.push_back(std::make_unique<Pocao>(nome,cura,percentual==1));
        } else if (tipo == "ITEM_ARMA:" && args.size() >= 3) {
            int dano = std::stoi(args[0]);
            float crit = std::stof(args[1]);
            if (dano < 0 || !std::isfinite(crit) || crit < 0.0f || crit > 1.0f)
                throw std::runtime_error("Item arma malformado");
            std::string nome;
            for (size_t i=2;i<args.size();++i) nome += (i>2?" ":"")+args[i];
            if (nome.empty()) throw std::runtime_error("Item sem nome");
            itensTemporarios.push_back(std::make_unique<Arma>(nome,dano,crit));
        } else if (tipo == "ITEM_ESCUDO:" && args.size() >= 3) {
            int defesa = std::stoi(args[0]), dur = std::stoi(args[1]);
            if (defesa < 0 || dur < 0)
                throw std::runtime_error("Item escudo malformado");
            std::string nome;
            for (size_t i=2;i<args.size();++i) nome += (i>2?" ":"")+args[i];
            if (nome.empty()) throw std::runtime_error("Item sem nome");
            itensTemporarios.push_back(std::make_unique<Escudo>(nome,defesa,dur));
        } else {
            throw std::runtime_error("Item malformado no save");
        }
    }

    if (bonusAtq < 0 || bonusDef < 0 ||
        !std::isfinite(chanceCritico) || chanceCritico < 0.0f ||
        chanceCritico > 1.0f || reducaoEscudo < 0 || durabilidadeEscudo < 0)
        throw std::runtime_error("Atributos do jogador invalidos no save");

    std::set<int> idsMapasSalvos;
    for (const EstadoMapaLayout& l : layouts)
        idsMapasSalvos.insert(l.id);
    std::vector<std::unique_ptr<Monstro>> monstrosPreservados;
    for (auto& antigo : monstros) {
        if (!antigo) continue;
        Posicao::Dados posicao = antigo->getPosicao().obterPosicao();
        if (posicao.mapa && idsMapasSalvos.count(posicao.mapa->obterId())) {
            antigo->getPosicao().liberarCelula();
        } else {
            monstrosPreservados.push_back(std::move(antigo));
        }
    }

    for (EstadoMapaLayout& l : layouts) {
        Mapa* mapa=nullptr;
        for(Mapa* m:mapasDisponiveis) if(m&&m->obterId()==l.id) mapa=m;
        if(!mapa) throw std::runtime_error("Mapa inexistente durante aplicacao");
        mapa->limparConteudoReconstruivel();
        std::set<std::pair<int,int>> celulasBau;
        for(const auto& b:l.baus)
            celulasBau.insert({std::get<0>(b),std::get<1>(b)});
        for(const auto& o:l.obstaculos) {
            int x1=std::get<0>(o),x2=std::get<1>(o),y1=std::get<2>(o),y2=std::get<3>(o);
            if (x1==x2 && y1==y2 && celulasBau.count({x1,y1}))
                continue;
            mapa->adicionarObstaculo(x1,x2,y1,y2);
        }
        mapa->definirEntrada(l.entradaX,l.entradaY);
        for(const auto& a:l.armadilhas)
            mapa->adicionarArmadilha(std::get<1>(a),std::get<2>(a),std::get<3>(a),
                                     std::get<4>(a),std::get<6>(a),std::get<5>(a));
        for(const auto& b:l.baus) {
            int x=std::get<0>(b), y=std::get<1>(b);
            std::string tipo=std::get<3>(b);
            const auto& args=std::get<4>(b);
            std::unique_ptr<Item> item;
            if(tipo=="POCAO"&&args.size()>=3) {
                int percentual=std::stoi(args[1]);
                if(percentual!=0&&percentual!=1) throw std::runtime_error("Tipo percentual invalido");
                std::string nome=args[2]; for(size_t i=3;i<args.size();++i) nome+=" "+args[i];
                item=std::make_unique<Pocao>(nome,std::stoi(args[0]),percentual==1);
            } else if(tipo=="ARMA"&&args.size()>=3) {
                std::string nome=args[2]; for(size_t i=3;i<args.size();++i) nome+=" "+args[i];
                item=std::make_unique<Arma>(nome,std::stoi(args[0]),std::stof(args[1]));
            } else if(tipo=="ESCUDO"&&args.size()>=3) {
                std::string nome=args[2]; for(size_t i=3;i<args.size();++i) nome+=" "+args[i];
                item=std::make_unique<Escudo>(nome,std::stoi(args[0]),std::stoi(args[1]));
            } else if(tipo=="DESCONHECIDO" && std::get<2>(b)) {
                item=std::make_unique<Pocao>("Bau vazio",0,false);
            }
            if(!item) {
                if(tipo=="DESCONHECIDO") continue;
                throw std::runtime_error("Item de bau invalido");
            }
            mapa->adicionarBau(x,y,std::move(item));
            mapa->definirBauAberto(x,y,std::get<2>(b));
        }
    }
    for (EstadoMapaLayout& l : layouts) {
        Mapa* mapa=nullptr;
        for(Mapa* m:mapasDisponiveis) if(m&&m->obterId()==l.id) mapa=m;
        for(const auto& p:l.passagens) {
            Mapa* destino=nullptr;
            for(Mapa* m:mapasDisponiveis) if(m&&m->obterId()==std::get<3>(p)) destino=m;
            if(!destino) {
                for(auto& original:mapasTemporarios) {
                    if(original->obterId()!=l.id) continue;
                    for(const Mapa::Passagem& passagemOriginal:
                        original->todasPassagens()) {
                        if(passagemOriginal.mapaDestino &&
                           passagemOriginal.mapaDestino->obterId()==std::get<3>(p)) {
                            destino=passagemOriginal.mapaDestino;
                            break;
                        }
                    }
                }
            }
            if(!destino) throw std::runtime_error("Destino de passagem invalido");
            mapa->adicionarPassagem(std::get<1>(p),std::get<1>(p),
                                    std::get<2>(p),std::get<2>(p),
                                    destino,std::get<4>(p),std::get<5>(p),std::get<6>(p));
        }
    }

    if (!jogador.getPosicao().definirMapa(mapaDestino,posX,posY,posZ))
        throw std::runtime_error("Nao foi possivel aplicar posicao do save");
    jogador.definirVidaSalva(vidaSalva);
    jogador.definirBonusAtaque(bonusAtq);
    jogador.definirBonusDefesa(bonusDef);
    jogador.equiparArma(chanceCritico);
    jogador.equiparEscudo(reducaoEscudo,durabilidadeEscudo);

    for (const auto& e : estadosArmadilha) {
        Mapa* m = nullptr; for (Mapa* c : mapasDisponiveis) if (c && c->obterId()==std::get<0>(e)) m=c;
        if (m) m->definirEstadoArmadilha(std::get<1>(e),std::get<2>(e),std::get<3>(e));
    }
    for (const auto& b : estadosBau) {
        Mapa* m = nullptr; for (Mapa* c : mapasDisponiveis) if (c && c->obterId()==std::get<0>(b)) m=c;
        if (m) m->definirBauAberto(std::get<1>(b),std::get<2>(b),std::get<3>(b));
    }

    std::vector<std::unique_ptr<Monstro>> monstrosTemporarios;
    for (const EstadoMonstro& e : estadosMonstro) {
        Mapa* m = nullptr; for (Mapa* c : mapasDisponiveis) if (c && c->obterId()==e.mapa) m=c;
        if (!m || m->verificarColisao(e.x,e.y)) throw std::runtime_error("Posicao de monstro invalida");
        TipoInimigo tipo = TipoInimigo::Goblin;
        bool encontrado = false;
        for (TipoInimigo t : {TipoInimigo::Goblin,TipoInimigo::GoblinArqueiro,TipoInimigo::AlquimistaDeFogo,
            TipoInimigo::GoblinChefe,TipoInimigo::Urso,TipoInimigo::Capanga,TipoInimigo::Bandido,
            TipoInimigo::AlquimistaDeVeneno,TipoInimigo::LiderDaGangue,TipoInimigo::GuerreiroDoCastelo,
            TipoInimigo::ArqueiroDoCastelo,TipoInimigo::MortoVivo,TipoInimigo::Cultista,TipoInimigo::ArquimagoDoMal}) {
            if (FabricaMonstros::dados(t).nome == e.nome) { tipo=t; encontrado=true; break; }
        }
        if (!encontrado) throw std::runtime_error("Tipo de monstro desconhecido");
        auto novo = FabricaMonstros::criar(tipo,m,e.x,e.y,e.z,true);
        novo->definirVidaSalva(e.vida);
        novo->setIncapacitada(e.incap);
        if (!e.vivo) novo->matar();
        if (Cultista* c = dynamic_cast<Cultista*>(novo.get())) {
            for (const auto& ce : estadosCultista) {
                if (std::get<0>(ce)==e.mapa && std::get<1>(ce)==e.x && std::get<2>(ce)==e.y) {
                    c->definirEstadoInvocacao(std::get<3>(ce),std::get<4>(ce));
                }
            }
        }
        if (Chefe* chefe = dynamic_cast<Chefe*>(novo.get())) {
            for (const auto& ce : estadosChefe) {
                if (std::get<0>(ce)==e.mapa && std::get<1>(ce)==e.x && std::get<2>(ce)==e.y) {
                    chefe->definirEstadoCombate(std::get<3>(ce),std::get<4>(ce));
                }
            }
        }
        monstrosTemporarios.push_back(std::move(novo));
    }
    for (auto& preservado : monstrosPreservados)
        monstrosTemporarios.push_back(std::move(preservado));
    monstros = std::move(monstrosTemporarios);
    inventario.limpar();
    Escudo* escudoEquipado = nullptr;
    for (std::size_t i = 0; i < itensTemporarios.size(); ++i) {
        if (static_cast<int>(i) == indiceEscudoEquipado) {
            escudoEquipado = dynamic_cast<Escudo*>(itensTemporarios[i].get());
            break;
        }
    }
    for (auto& item : itensTemporarios) {
        if (!inventario.adicionarItem(std::move(item)))
            throw std::runtime_error("Nao foi possivel restaurar o inventario");
    }
    if (escudoEquipado)
        jogador.equiparEscudo(escudoEquipado);
    if (log && metricasLogLidas)
        log->restaurarEstado(estadoLog);
    return mapaDestino;
}