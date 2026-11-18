//
// Created by lucar on 18/11/2026.
//

#ifndef PAG_PRAC1_LUZ_H
#define PAG_PRAC1_LUZ_H

#include <glm/glm.hpp>

namespace PAG {
    enum class TipoLuz {Ambbiente, Puntual, Direccional, Foco};

    class Luz {
    private:
        TipoLuz _tipo = TipoLuz::Puntual;

        glm::vec3 _colorAmbiente{0.2f, 0.2f, 0.2f};
        glm::vec3 _colorDifuso{0.8f, 0.8f, 0.8f};
        glm::vec3 _colorEspecular{1.0f, 1.0f, 1.0f};

        //Posicion p (Puntual y Foco)
        glm::vec3 _posicion{0.0f, 1.0f, 2.0f};
        //Dirección d (Direccional y Foco): Desde la luz hacia la escena
        glm::vec3 _direccion{0.0f, 0.0f, -1.0f};

        //Solo para el foco: ángulo de apertura del cono y exponente para bordes suaves
        float _apertura = 30.0f;
        float _exponente = 1.0f;

    public:
        Luz() = default;
        explicit Luz(TipoLuz tipo) : _tipo(tipo) {}

        TipoLuz getTipo() const { return _tipo; }
        void setTipo(TipoLuz tipo) { _tipo = tipo; }

        const glm::vec3& getColorAmbiente() const { return _colorAmbiente; }
        void setColorAmbiente(const glm::vec3& c) { _colorAmbiente = c; }

        const glm::vec3& getColorDifuso() const { return _colorDifuso; }
        void setColorDifuso(const glm::vec3& c) { _colorDifuso = c; }

        const glm::vec3& getColorEspecular() const { return _colorEspecular; }
        void setColorEspecular(const glm::vec3& c) { _colorEspecular = c; }

        const glm::vec3& getPosicion() const { return _posicion; }
        void setPosicion(const glm::vec3& p) { _posicion = p; }

        const glm::vec3& getDireccion() const { return _direccion; }
        void setDireccion(const glm::vec3& d) { _direccion = d; }

        float getApertura() const { return _apertura; }
        void setApertura(float grados) { _apertura = grados; }

        float getExponente() const { return _exponente; }
        void setExponente(float s) { _exponente = s; }
    };
}

#endif //PAG_PRAC1_LUZ_H
