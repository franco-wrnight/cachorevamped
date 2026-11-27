#include "Jugador.h"
#include <iostream>
#include <vector>

class Tesla : public Jugador {
  public:
    Tesla(std::string nom) : Jugador(nom) {}

    int jugar(const std::vector<int> & /*dados*/, const std::vector<Actuacion> &actuacionesPosibles,
              const std::map<std::string, Marcador> & /*marcadores*/,
              const Anotacion & /*resultadoPrevio*/) override {

        // Estrategia heurística básica:
        // 1. Si existe una victoria inmediata ("dormida"), tomarla inmediatamente.

        for (size_t i = 0; i < actuacionesPosibles.size(); ++i) {
            if (actuacionesPosibles[i].accion == "dormida") {
                std::cout << nombre << " declara DORMIDA y gana!" << std::endl;
                return i;
            }
        }

        // 2. Si hay una opción para anotar una jugada de alto valor (>= 30 pts) de manera directa
        for (size_t i = 0; i < actuacionesPosibles.size(); ++i) {
            if (actuacionesPosibles[i].accion == "anotar" &&
                actuacionesPosibles[i].anotacion.puntos >= 30) {
                return i;
            }
        }

        // 3. De lo contrario, por defecto volver a lanzar dados (generalmente la primera opción de
        // lanzamiento)
        for (size_t i = 0; i < actuacionesPosibles.size(); ++i) {
            if (actuacionesPosibles[i].accion == "lanzar") {
                return i;
            }
        }

        // 4. Retorno de emergencia (último elemento disponible)
        return actuacionesPosibles.size() - 1;

    }

    

};
