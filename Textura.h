//
// Created by lucar on 02/12/2026.
//

#ifndef PAG_PRAC1_TEXTURA_H
#define PAG_PRAC1_TEXTURA_H

#include <string>
#include <glad/glad.h>

namespace PAG {
    class Textura {
        GLuint _id = 0; //Identificador de la textura en OpenGL
        int _ancho = 0;
        int _alto = 0;
        std::string _ruta; //De dónde se cargó, para mostrarla en la interfaz

    public:
        //Carga el PNG y crea la textura, lanzando runtime_error si falla
        explicit Textura(const std::string& ruta);
        ~Textura();

        //La textura no se copia, pero sí se mueve
        Textura(const Textura&) = delete;
        Textura& operator=(const Textura&) = delete;
        Textura(Textura&& otro) noexcept;
        Textura& operator=(Textura&& otro) noexcept;

        //Asocia la textura a una unidad de textura de la GPU
        void activar(GLuint unidad = 0) const;

        GLuint getId() const { return _id; }
        int getAncho() const { return _ancho; }
        int getAlto() const { return _alto; }
        const std::string& getRuta() const { return _ruta; }
    };
} // PAG

#endif //PAG_PRAC1_TEXTURA_H
