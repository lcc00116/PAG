//
// Created by lucar on 28/10/2026.
//

#ifndef PAG_PRAC1_MATERIAL_H
#define PAG_PRAC1_MATERIAL_H

#include <glm/glm.hpp>

namespace PAG {
    class Material {
    private:
        glm::vec3 _ambiente{0.1f, 0.1f, 0.2f}; //azul oscuro (no recibe luz directa)
        glm::vec3 _difuso{0.2f, 0.5f, 0.9f}; //azul (el color "de verdad")
        glm::vec3 _especular{1.0f, 1.0f, 1.0f}; //blanco (es el brillo)
        float _exponente = 32.0f; //brillo medio
        int _indiceTextura = -1; //posición de textura en el renderer. -1 = sin textura

    public:
        const glm::vec3& getAmbiente() const { return _ambiente; }
        void setAmbiente(const glm::vec3& c) { _ambiente = c; }

        const glm::vec3& getDifuso() const { return _difuso; }
        void setDifuso(const glm::vec3& c) { _difuso = c; }

        const glm::vec3& getEspecular() const { return _especular; }
        void setEspecular(const glm::vec3& c) { _especular = c; }

        float getExponente() const { return _exponente; }
        void setExponente(float e) { _exponente = e; }

        int getIndiceTextura() const { return _indiceTextura; }
        void setIndiceTextura(int indice) { _indiceTextura = indice; }
        bool tieneTextura() const { return _indiceTextura >= 0; }
    };
}
#endif //PAG_PRAC1_MATERIAL_H
