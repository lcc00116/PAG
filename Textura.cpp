//
// Created by lucar on 02/12/2026.
//

#include "Textura.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>
#include "lodepng.h"

namespace PAG {
    Textura::Textura(const std::string &ruta): _ruta(ruta) {
        //1. Leer el PNG: 'imagen' guarda 4 bytes por pixel (RGBA)
        std::vector<unsigned char> imagen;
        unsigned ancho = 0, alto = 0;
        unsigned error = lodepng::decode(imagen, ancho, alto, ruta);
        if (error) {
            //Aún no hemos creado nada en OpenGL, no hay nada que liberar
            throw std::runtime_error("No se puedo cargar la textura '"+ ruta + "': "
                + lodepng_error_text(error));
        }
        _ancho = static_cast<int>(ancho);
        _alto = static_cast<int>(alto);

        //2. Voltear la imagen: el PNG empieza por la fila de arriba y OpenGL por la de abajo.
        //Se intercambian la primera fila con la última, la segunda con la penúltima, etc
        const std::size_t bytesFila = static_cast<std::size_t>(ancho) * 4;
        for (unsigned i = 0; i < alto/2; i++) {
            auto arriba = imagen.begin() + i * bytesFila;
            auto abajo = imagen.begin() + (alto - 1- i) * bytesFila;
            std::swap_ranges(arriba, arriba + bytesFila, abajo);
        }

        //3. Crear la textura en OpenGL y subirle los pixeles
        glGenTextures(1, &_id);
        glBindTexture(GL_TEXTURE_2D, _id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ancho, alto, 0,
                GL_RGBA, GL_UNSIGNED_BYTE, imagen.data());

        //4. Parámetros de aplicación
        //Qué hacer con coordenadas fuera de [0, 1]: repetir el píxel del borde (clamp)
        //Muchos modelos de juegos antiguos tienen coordenadas fuera de rango y esperan este
        //comportamiento. Con GL_REPEAT la imagen se repetiría por la superficie del modelo
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        //Si la textura se ve más grande que su tamaño real (ampliación): interpolar
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        //Si se ve más pequeña (reducción): interpolar entre mipmaps
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        //Genera las versiones reducidas de la imagen (mipmaps)
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    Textura::~Textura() {
        if (_id != 0) {
            glDeleteTextures(1, &_id);
        }
    }

    //Constructor de movimiento: nos quedamos con la textura de 'otro' y a él se la quitamos
    Textura::Textura(Textura&& otro) noexcept
        : _id(otro._id), _ancho(otro._ancho), _alto(otro._alto), _ruta(std::move(otro._ruta)) {
        otro._id = 0;
    }

    Textura& Textura::operator=(Textura&& otro) noexcept {
        if (this != &otro) {
            if (_id != 0) {
                glDeleteTextures(1, &_id);   //Liberamos la que teníamos
            }
            _id = otro._id;
            _ancho = otro._ancho;
            _alto = otro._alto;
            _ruta = std::move(otro._ruta);
            otro._id = 0;
        }
        return *this;
    }

    void Textura::activar(GLuint unidad) const {
        glActiveTexture(GL_TEXTURE0 + unidad);   //Elige la unidad de textura
        glBindTexture(GL_TEXTURE_2D, _id);       //Y le asocia esta textura
    }
} // PAG