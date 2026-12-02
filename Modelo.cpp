//
// Created by lucar on 14/10/2026.
//

#include <stdexcept>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <algorithm>
#include "Modelo.h"

namespace PAG {
    namespace {
        //Recorre un nodo y todos sus hijos, y añade la geometría de sus mallas
        //a los vectores 'posiciones', 'normales', 'coordTextura' e 'indices'
        void procesarNodo(const aiNode* nodo, const aiScene* escena,
                          std::vector<glm::vec3>& posiciones,
                          std::vector<glm::vec3>& normales,
                          std::vector<glm::vec2>& coordTextura,
                          std::vector<GLuint>& indices) {
            for (unsigned int i = 0; i < nodo->mNumMeshes; ++i) {
                //El nodo solo guarda números; las mallas están en la escena
                const aiMesh* malla = escena->mMeshes[nodo->mMeshes[i]];

                //Sin normales no se puede iluminar
                if (!malla->HasNormals()) {
                    throw std::runtime_error("El modelo tiene una malla sin normales");
                }

                //Una malla puede tener varios juegos de coordenadas de textura; usamos el 0.
                //Si no tiene ninguno, el modelo se puede dibujar igualmente (con (0,0) en todos los vértices)
                bool tieneCoord = malla->HasTextureCoords(0);

                //Los índices de esta malla empiezan en 0, pero sus vértices se añaden
                //detrás de los que ya había, así que hay que desplazarlos
                GLuint desplazamiento = static_cast<GLuint>(posiciones.size());

                // Un vértice = posición, normal y coordenada de textura, en el MISMO bucle
                for (unsigned int v = 0; v < malla->mNumVertices; ++v) {
                    posiciones.emplace_back(malla->mVertices[v].x,
                                            malla->mVertices[v].y,
                                            malla->mVertices[v].z);
                    normales.emplace_back(malla->mNormals[v].x,
                                          malla->mNormals[v].y,
                                          malla->mNormals[v].z);
                    //Assimp guarda las coordenadas como vec3; solo nos interesan u y v
                    if (tieneCoord) {
                        coordTextura.emplace_back(malla->mTextureCoords[0][v].x,
                                                  malla->mTextureCoords[0][v].y);
                    } else {
                        coordTextura.emplace_back(0.0f, 0.0f);
                    }
                }

                for (unsigned int c = 0; c < malla->mNumFaces; ++c) {
                    const aiFace& cara = malla->mFaces[c];   // Triángulo (ya triangulado)
                    for (unsigned int k = 0; k < cara.mNumIndices; ++k) {
                        indices.push_back(desplazamiento + cara.mIndices[k]);
                    }
                }
            }

            //Repetimos lo mismo con cada hijo del nodo
            for (unsigned int i = 0; i < nodo->mNumChildren; ++i) {
                procesarNodo(nodo->mChildren[i], escena, posiciones, normales, coordTextura, indices);
            }
        }
    }

        Modelo::Modelo(const std::vector<glm::vec3>& posiciones,
                   const std::vector<glm::vec3>& normales,
                   const std::vector<glm::vec2>& coordTextura,
                   const std::vector<GLuint>& indices) {
        //1) Comprobamos los datos ANTES de tocar OpenGL
        if (posiciones.empty() || indices.empty()) {
            throw std::invalid_argument("Modelo sin vértices o sin índices");
        }
        //Normales y coordenadas de textura: una por cada vértice
        if (normales.size() != posiciones.size()) {
            throw std::invalid_argument("Debe haber una normal por cada vértice");
        }
        if (coordTextura.size() != posiciones.size()) {
            throw std::invalid_argument("Debe haber una coordenada de textura por cada vértice");
        }

        numIndices = static_cast<GLsizei>(indices.size());

        //2) Creamos y activamos el VAO
        glGenVertexArrays(1, &idVAO);
        glBindVertexArray(idVAO);

        //3) VBO de posiciones: atributo 0, 3 floats por vértice
        glGenBuffers(1, &idVBO);
        glBindBuffer(GL_ARRAY_BUFFER, idVBO);
        glBufferData(GL_ARRAY_BUFFER, posiciones.size() * sizeof(glm::vec3),
                     posiciones.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
        glEnableVertexAttribArray(0);

        //4) VBO de normales: atributo 1, 3 floats por vértice
        glGenBuffers(1, &idVBONormales);
        glBindBuffer(GL_ARRAY_BUFFER, idVBONormales);
        glBufferData(GL_ARRAY_BUFFER, normales.size() * sizeof(glm::vec3),
                     normales.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
        glEnableVertexAttribArray(1);

        //5) VBO de coordenadas de textura: atributo 2, 2 floats (u, v) por vértice
        glGenBuffers(1, &idVBOCoordTextura);
        glBindBuffer(GL_ARRAY_BUFFER, idVBOCoordTextura);
        glBufferData(GL_ARRAY_BUFFER, coordTextura.size() * sizeof(glm::vec2),
                     coordTextura.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr);
        glEnableVertexAttribArray(2);

        //6) IBO con los índices (qué vértices forman cada triángulo)
        glGenBuffers(1, &idIBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idIBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint),
                     indices.data(), GL_STATIC_DRAW);
    }

    Modelo::~Modelo() {
        // Solo borramos lo que se llegó a crear (un id distinto de 0)
        if (idVBO != 0) {
            glDeleteBuffers(1, &idVBO);
        }
        if (idVBONormales != 0) {
            glDeleteBuffers(1, &idVBONormales);
        }
        if (idIBO != 0) {
            glDeleteBuffers(1, &idIBO);
        }
        if (idVAO != 0) {
            glDeleteVertexArrays(1, &idVAO);
        }
        if (idVBOCoordTextura != 0) {
            glDeleteBuffers(1, &idVBOCoordTextura);
        }
    }

    Modelo::Modelo(Modelo&& otro) noexcept
    : idVAO(std::exchange(otro.idVAO, 0)),
      idVBO(std::exchange(otro.idVBO, 0)),
      idVBONormales(std::exchange(otro.idVBONormales, 0)),
    idVBOCoordTextura(std::exchange(otro.idVBOCoordTextura, 0)),
      idIBO(std::exchange(otro.idIBO, 0)),
      numIndices(std::exchange(otro.numIndices, 0)),
      _matrizModelado(otro._matrizModelado),
      _material(otro._material){}

    Modelo& Modelo::operator=(Modelo&& otro) noexcept {
        if (this != &otro) {
            // Intercambiamos: lo que tenía este objeto lo liberará 'otro' al destruirse
            std::swap(idVAO, otro.idVAO);
            std::swap(idVBO, otro.idVBO);
            std::swap(idVBONormales, otro.idVBONormales);
            std::swap(idVBOCoordTextura, otro.idVBOCoordTextura);
            std::swap(idIBO, otro.idIBO);
            std::swap(numIndices, otro.numIndices);
            std::swap(_matrizModelado, otro._matrizModelado);
            std::swap(_material, otro._material);
        }
        return *this;
    }
    void Modelo::dibujar() const {
        // El IBO está guardado dentro del VAO, así que basta con activar el VAO
        glBindVertexArray(idVAO);
        glDrawElements(GL_TRIANGLES, numIndices, GL_UNSIGNED_INT, nullptr);
    }

    Modelo Modelo::triangulo() {
        std::vector<glm::vec3> posiciones = { {-0.5f, -0.5f, 0.0f},
                                              { 0.5f, -0.5f, 0.0f},
                                              { 0.0f,  0.5f, 0.0f} };

        std::vector<glm::vec3> normales = { {0.0f, 0.0f, 1.0f},
                                    {0.0f, 0.0f, 1.0f},
                                    {0.0f, 0.0f, 1.0f} };

        std::vector<glm::vec2> coordTextura = { {0.0f, 0.0f},
                                        {1.0f, 0.0f},
                                        {0.5f, 1.0f} };

        std::vector<GLuint> indices = { 0, 1, 2 };

        return Modelo(posiciones, normales, coordTextura, indices);
    }

    Modelo Modelo::desdeArchivo(const std::string& ruta) {
        Assimp::Importer importador;

        //Unir vértices idénticos, convertir todo a triángulos y calcular normales
        //si el archivo no las trae
        const aiScene* escena = importador.ReadFile(ruta,
                aiProcess_JoinIdenticalVertices | aiProcess_Triangulate
                | aiProcess_GenSmoothNormals);

        //Si algo ha ido mal, Assimp devuelve nullptr o una escena incompleta
        if (escena == nullptr || (escena->mFlags & AI_SCENE_FLAGS_INCOMPLETE)
            || escena->mRootNode == nullptr) {
            throw std::runtime_error("No se pudo cargar el modelo '" + ruta + "': "
                                     + importador.GetErrorString());
            }

                std::vector<glm::vec3> posiciones;
        std::vector<glm::vec3> normales;
        std::vector<glm::vec2> coordTextura;
        std::vector<GLuint> indices;
        procesarNodo(escena->mRootNode, escena, posiciones, normales, coordTextura, indices);

        if (posiciones.empty()) {
            throw std::runtime_error("El archivo '" + ruta + "' no contiene geometría");
        }

        //Normalización: buscamos la caja que encierra al modelo (mínimo y máximo en cada eje)
        glm::vec3 minimo = posiciones[0];
        glm::vec3 maximo = posiciones[0];
        for (const glm::vec3& p : posiciones) {
            minimo = glm::min(minimo, p);
            maximo = glm::max(maximo, p);
        }

        //Lo centramos en el origen y lo escalamos para que su dimensión mayor mida 1.
        //Los modelos descargados vienen en escalas muy distintas.
        glm::vec3 centro = (minimo + maximo) * 0.5f;
        glm::vec3 tamano = maximo - minimo;
        float mayor = std::max({tamano.x, tamano.y, tamano.z});
        if (mayor > 0.0f) {
            for (glm::vec3& p : posiciones) {
                p = (p - centro) / mayor;
            }
        }
        
        return Modelo(posiciones, normales, coordTextura, indices);
    }
} // PAG