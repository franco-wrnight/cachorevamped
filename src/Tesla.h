#ifndef TESLA_H
#define TESLA_H

#include "Jugador.h"
#include <algorithm>
#include <map>
#include <string>
#include <vector>

class Tesla : public Jugador {
  public:
    Tesla(std::string nom = "Tesla") : Jugador(nom) {}

    virtual int jugar(const std::vector<int> &dados,
                      const std::vector<Actuacion> &actuacionesPosibles,
                      const std::map<std::string, Marcador> &marcadores,
                      const Anotacion &resultadoPrevio) override {
        leerMarcador(marcadores.at(nombre));

        respaldo = 0;
        if (resultadoPrevio.puntos != -1)
            respaldo = valorAnotar(buscarJuego(resultadoPrevio.juego), resultadoPrevio.puntos);
        memoria.assign(46656, sinCalcular);

        int mejorIndice = 0;
        double mejorValor = -10000;
        for (size_t i = 0; i < actuacionesPosibles.size(); i++) {
            double valor = valorAccion(actuacionesPosibles[i], dados);
            if (valor > mejorValor) {
                mejorValor = valor;
                mejorIndice = i;
            }
        }
        return mejorIndice;
    }

  private:
    const double sinCalcular = -5000;
    const int bono = Marcador::PUNTOS_BONO_CHICAS;

    const std::vector<std::string> juegos = {"balas", "tontos",   "trenes", "cuadras", "quinas",
                                             "senas", "escalera", "full",   "poker",   "grande"};
                                             
    /*aclaracion, los valores inferiormente calculados los obtuve refinando partidas y ajustando,
    notar tambien que implementé codificacion en base 6 y memoizacion, el semestre pasado utilicé
    una estrategia binomial*/

    const std::vector<double> promedios = {3.2, 6.5, 9.8, 14.1, 17.5, 21.1, 19.8, 29.7, 40.1, 28.5};
    const double factorSobre = 0.55;
    const std::vector<int> potencias = {1, 6, 36, 216, 1296, 7776};

    std::vector<bool> abierto;
    std::vector<double> memoria;
    bool bonoPosible = true;
    double respaldo = 0;

    void leerMarcador(const Marcador &marcador) {
        abierto.clear();
        for (const std::string &juego : juegos)
            abierto.push_back(!marcador.yaAnotado(juego));
        if (!marcador.yaAnotado("grande2"))
            abierto[9] = true;

        bonoPosible = true;
        for (int i = 0; i < 6; i++) {
            if (!abierto[i] && marcador.puntajes.at(juegos[i]) < 3 * (i + 1))
                bonoPosible = false;
        }
    }

    int buscarJuego(const std::string &juego) const {
        std::string limpio = juego.substr(0, juego.find(" ("));
        return std::find(juegos.begin(), juegos.end(), limpio) - juegos.begin();
    }

    double valorAnotar(int juego, int puntos) const {
        double valor = puntos - promedios[juego];
        if (juego < 6 && bonoPosible && puntos < 3 * (juego + 1))
            valor -= bono;
        return valor;
    }

    double valorAccion(const Actuacion &actuacion, const std::vector<int> &dados) {
        if (actuacion.accion == "dormida")
            return 10000;
        if (actuacion.accion == "nada")
            return 0;
        if (actuacion.accion == "lanzar") {
            if (actuacion.seRespeta)
                return 1000;
            return valorRelanzar(dados, actuacion.indiceDados);
        }
        int juego = buscarJuego(actuacion.anotacion.juego);
        double valor = valorAnotar(juego, actuacion.anotacion.puntos);
        if (actuacion.accion == "sobre") {
            if (valor < 0)
                return valor * factorSobre;
            return valor - 0.01;
        }
        return valor;
    }

    double valorRelanzar(const std::vector<int> &dados, const std::vector<int> &relanzados) {
        int mano = 0;
        for (int dado : dados)
            mano += potencias[dado - 1];
        for (int indice : relanzados)
            mano -= potencias[dados[indice] - 1];
        return esperado(mano, 5 - relanzados.size());
    }

    double esperado(int mano, int cantidad) {
        if (memoria[mano] != sinCalcular)
            return memoria[mano];
        double valor = 0;
        if (cantidad == 5) {
            valor = valorMano(mano);
        } else {
            for (int potencia : potencias)
                valor += esperado(mano + potencia, cantidad + 1) / 6;
        }
        memoria[mano] = valor;
        return valor;
    }

    double valorMano(int mano) const {
        std::vector<int> puntos = puntosMano(mano);
        double mejor = -10000;
        double mejorTachar = -10000;
        for (int i = 0; i < 10; i++) {
            if (!abierto[i])
                continue;
            mejorTachar = std::max(mejorTachar, valorAnotar(i, 0));
            if (puntos[i] > 0)
                mejor = std::max(mejor, valorAnotar(i, puntos[i]));
        }
        if (mejor == -10000)
            mejor = mejorTachar;

        if (intento == 2)
            return std::max(mejor, respaldo);
        if (mejor < 0)
            return mejor * factorSobre;
        return mejor;
    }

    std::vector<int> puntosMano(int mano) const {
        std::vector<int> cuenta;
        for (int potencia : potencias)
            cuenta.push_back(mano / potencia % 6);

        std::vector<int> puntos(10, 0);
        bool cincoIguales = false;
        for (int i = 0; i < 6; i++) {
            puntos[i] = (i + 1) * (cuenta[i] + std::min(2, cuenta[5 - i]));
            if (cuenta[i] == 5) {
                puntos[i] = 4 * (i + 1);
                cincoIguales = true;
            }
        }

        std::vector<int> pares = {cuenta[0] + cuenta[5], cuenta[1] + cuenta[4],
                                  cuenta[2] + cuenta[3]};

        bool muchosVuelques = (cuenta[2] == 0 || cuenta[3] == 0) &&
                              (cuenta[0] == 2 || cuenta[5] == 2) && cuenta[1] == 1;
        if (pares[2] == 2 && pares[0] > 0 && pares[0] < 3 && !muchosVuelques)
            puntos[6] = 20;

        std::sort(pares.begin(), pares.end());
        if (pares[2] == 5 || (pares[2] == 3 && pares[1] == 2))
            puntos[7] = 30;
        if (pares[2] >= 4)
            puntos[8] = 40;
        if (pares[2] == 5 && !cincoIguales)
            puntos[9] = 50;
        return puntos;
    }
};

#endif
