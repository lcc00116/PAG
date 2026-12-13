#include "Renderer.h"

#include <cstdlib>
#include <utility>
#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>
#include "glad/glad.h"

namespace PAG {
    Renderer* Renderer::instancia = nullptr;

    namespace {
        //Devuelve un número aleatorio entre min y max
        float aleatorio(float min, float max) {
            return min + (max - min) * static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
        }
    }

    //Constructor por defecto
    Renderer::Renderer() {
    }

    //Destructor
    Renderer::~Renderer() {

    }

    //Consulta el objeto único de la clase y devuelve su dirección de memoria
    Renderer& Renderer::getInstancia() {
        if (!instancia) {
            instancia = new Renderer;
        }
        return *instancia;
    }

    void Renderer::destruyeInstancia() {
        delete instancia;
        instancia = nullptr;
    }

    //Refresco de la escena
    void Renderer::refrescar() {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (_shaderProgram.getId() == 0 || _modelos.empty()) {
            return;
        }

        glPolygonMode(GL_FRONT_AND_BACK, _modo == ModoVisualizacion::Alambre ? GL_LINE : GL_FILL);

        _shaderProgram.usar();

        //Primera pasada (o única): el resultado sustituye a lo que había en el buffer
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        if (_modo == ModoVisualizacion::Alambre) {
            _shaderProgram.seleccionarSubrutina("uMetodoColorElegido", "colorAlambre");
            dibujarModelos();
        } else {
            //Una pasada de rendering por cada luz. Sin luces no hay pasadas: solo se ve el fondo
            for (std::size_t i = 0; i < _luces.size(); ++i) {
                if (i == 1) {
                    //A partir de la segunda luz, el resultado se SUMA al anterior
                    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
                }
                aplicarLuz(_luces[i]);
                dibujarModelos();
            }
        }
    }

    //Lo común a cada pasada: recorre los modelos y envía sus matrices y su material
    void Renderer::dibujarModelos() const {
        //Lo común a todos los modelos: proyección y visión de la cámara
        glm::mat4 vision = _camera.matrizVision();
        glm::mat4 proyeccionVision = _camera.matrizProyeccion() * vision;

        for (const Modelo& modelo : _modelos) {
            //Cada modelo tiene su propia transformación de modelado
            _shaderProgram.setUniform("mModelViewProj",
                                  proyeccionVision * modelo.getMatrizModelado());

            //Modelado y visión (sin proyección): para pasar la posición al espacio de visión
            glm::mat4 modeladoVision = vision * modelo.getMatrizModelado();
            _shaderProgram.setUniform("mModelView", modeladoVision);

            //Matriz de normales: inversa de la traspuesta de la parte 3x3 de modeladoVision
            _shaderProgram.setUniform("mNormal",
                                      glm::transpose(glm::inverse(glm::mat3(modeladoVision))));

            //Y su propio material: enviamos sus colores y el exponente especular
            _shaderProgram.setUniform("uColorDifuso", modelo.getMaterial().getDifuso());
            _shaderProgram.setUniform("uKa", modelo.getMaterial().getAmbiente());
            _shaderProgram.setUniform("uKs", modelo.getMaterial().getEspecular());
            _shaderProgram.setUniform("uNs", modelo.getMaterial().getExponente());

            //Textura: solo si el modelo tiene una y no estamos en alambre
            const Material& material = modelo.getMaterial();
            bool conTextura = _modo == ModoVisualizacion::Textura && material.tieneTextura();
            if (conTextura) {
                _texturas.at(static_cast<std::size_t>(material.getIndiceTextura())).activar(0);
                _shaderProgram.setUniform("uTextura", 0);
            }
            _shaderProgram.seleccionarSubrutina("uColorBase",
                                                conTextura ? "colorTextura" : "colorMaterial");

            //Dibuja el modelo con todo lo que se ha configurado en el shader
            modelo.dibujar();
        }
    }

    //Cambio del tamaño de la ventana
    void Renderer::redimensionar(int width, int height) {
        glViewport(0, 0, width, height);
        _camera.setViewport(width, height);
    }

    //Cambia el color de la ventana
    void Renderer::cambiarColorFondo(float r, float g, float b) {
        _bgRed = r;
        _bgGreen = g;
        _bgBlue = b;
        glClearColor(_bgRed, _bgGreen, _bgBlue, 1.0f);
    }

    void Renderer::inicializarOpenGL() {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);   //Las pasadas siguientes dibujan a la misma profundidad que la primera, así que deben pasar con "menor o igual"
        glEnable(GL_BLEND);       //Necesario para sumar el resultado de cada luz
        glEnable(GL_MULTISAMPLE);
    }

    std::string Renderer::consultarOpenGL() {
        std::string info;
        info += reinterpret_cast<const char*>(glGetString(GL_RENDERER));
        info += "\n";
        info += reinterpret_cast<const char*>(glGetString(GL_VENDOR));
        info += "\n";
        info += reinterpret_cast<const char*>(glGetString(GL_VERSION));
        info += "\n";
        info += reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION));

        return info;
    }

    void Renderer::creaShaderProgram(const std::string& nombreBase) {
        ShaderProgram nuevo;
        nuevo.crear(nombreBase);            // si falla, lanza excepción y _shaderProgram no se toca
        nuevo.usar();
        nuevo.seleccionarSubrutina("uMetodoColorElegido", "colorSolido");
        nuevo.seleccionarSubrutina("uColorBase", "colorMaterial");
        _shaderProgram = std::move(nuevo);  // solo llega aquí si todo ha ido bien
    }

    void Renderer::anadirModelo(Modelo nuevo) {
        // El primer modelo se queda en el centro; los demás se reparten por la escena
        if (!_modelos.empty()) {
            glm::vec3 posicion(aleatorio(-1.0f, 1.0f),    // x
                               aleatorio(-0.2f, 0.2f),    // y
                               aleatorio(-1.0f, 0.0f));   // z
            nuevo.setMatrizModelado(glm::translate(glm::mat4(1.0f), posicion));
        }

        _modelos.push_back(std::move(nuevo));
    }

    void Renderer::creaModelo() {
        anadirModelo(Modelo::triangulo());
    }

    void Renderer::cargarModelo(const std::string& ruta) {
        // Si la carga falla, desdeArchivo lanza una excepción y no se añade nada
        anadirModelo(Modelo::desdeArchivo(ruta));
    }

    void Renderer::moverCamara(MovimientoCamara tipo, float a, float b) {
        switch (tipo) {
            case MovimientoCamara::Pan:   _camera.pan(a); break;
            case MovimientoCamara::Tilt:  _camera.tilt(a); break;
            case MovimientoCamara::Dolly: _camera.dolly(a, b); break;  // a = derecha, b = adelante
            case MovimientoCamara::Crane: _camera.crane(a); break;
            case MovimientoCamara::Orbit: _camera.orbit(a, b); break;  // a = latitud, b = longitud
            case MovimientoCamara::Zoom:  _camera.zoom(a); break;
        }
    }

    // Convierte el arrastre del ratón (en píxeles) según el movimiento seleccionado
    void Renderer::arrastrarRaton(float dx, float dy) {
        const float g = 0.2f;    // grados por píxel
        const float u = 0.01f;   // unidades de escena por píxel
        switch (_movimiento) {
            case MovimientoCamara::Pan:   moverCamara(_movimiento, dx * g); break;
            case MovimientoCamara::Tilt:  moverCamara(_movimiento, dy * g); break;
            case MovimientoCamara::Dolly: moverCamara(_movimiento, -dx * u, dy * u); break;
            case MovimientoCamara::Crane: moverCamara(_movimiento, dy * u); break;
            case MovimientoCamara::Orbit: moverCamara(_movimiento, dy * g, -dx * g); break;
            case MovimientoCamara::Zoom:  moverCamara(_movimiento, dy * g); break;
        }
    }

    // dirX: -1 = izquierda, +1 = derecha; dirY: +1 = arriba, -1 = abajo
    void Renderer::moverPasoCamara(int dirX, int dirY) {
        const float paso = 2.0f;     // grados por pulsación
        const float lineal = 0.1f;   // unidades de escena por pulsación
        switch (_movimiento) {
            case MovimientoCamara::Pan:   moverCamara(_movimiento, -dirX * paso); break;
            case MovimientoCamara::Tilt:  moverCamara(_movimiento, dirY * paso); break;
            case MovimientoCamara::Dolly: moverCamara(_movimiento, dirX * lineal, dirY * lineal); break;
            case MovimientoCamara::Crane: moverCamara(_movimiento, dirY * lineal); break;
            case MovimientoCamara::Orbit: moverCamara(_movimiento, dirY * paso, dirX * paso); break;
            case MovimientoCamara::Zoom:  moverCamara(_movimiento, -dirY * paso); break;
        }
    }

    void Renderer::eliminarModelo(std::size_t indice) {
        if (indice >= _modelos.size()) {
            throw std::out_of_range("No existe ese modelo");
        }
        _modelos.erase(_modelos.begin() + indice);
    }

    void Renderer::trasladarModelo(std::size_t indice, float x, float y, float z) {
        Modelo& modelo = _modelos.at(indice);   //Lanza std::out_of_range si no existe

        //La traslación va a la IZQUIERDA de la matriz actual, así que se mueve
        //según los ejes de la escena, y no según los del modelo
        modelo.setMatrizModelado(glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z))
                                 * modelo.getMatrizModelado());
    }

    void Renderer::rotarModelo(std::size_t indice, float grados, const glm::vec3& eje) {
        Modelo& modelo = _modelos.at(indice);

        //glm::rotate(m, ...) calcula m * rotación: la rotación se aplica ANTES de
        //colocar el modelo, así que gira sobre sí mismo y no alrededor del origen
        modelo.setMatrizModelado(glm::rotate(modelo.getMatrizModelado(),
                                             glm::radians(grados), eje));
    }

    void Renderer::escalarModelo(std::size_t indice, float factor) {
        Modelo& modelo = _modelos.at(indice);

        //Igual que la rotación: m * escalado, así que crece o encoge sobre su propio centro
        modelo.setMatrizModelado(glm::scale(modelo.getMatrizModelado(), glm::vec3(factor)));
    }

    //Devuelve una copia del material del modelo 'indice'
    Material Renderer::getMaterialModelo(std::size_t indice) const {
        //'at' lanza out_of_range si el modelo no existe
        return _modelos.at(indice).getMaterial();
    }

    //Sustituye el material del modelo 'indice' por el que recibe
    void Renderer::setMaterialModelo(std::size_t indice, Material& material) {
        _modelos.at(indice).setMaterial(material);
    }

    //Prepara el shader para dibujar con la luz seleccionada
    void Renderer::aplicarLuz(const Luz &luz) const {
        switch (luz.getTipo()) {
            case TipoLuz::Ambiente:
                _shaderProgram.seleccionarSubrutina("uMetodoColorElegido", "luzAmbiente");
                _shaderProgram.setUniform("uIa", luz.getColorAmbiente());
                break;

            case TipoLuz::Direccional: {
                _shaderProgram.seleccionarSubrutina("uMetodoColorElegido", "luzDireccional");

                //La dirección de la luz está en coordenadas, los cálculos se hacen en espacio de visión
                //Sólo le afecta la parte 3x3 de la matriz de visión (la rotación)
                glm::vec3 direccionV = glm::mat3(_camera.matrizVision()) * luz.getDireccion();

                _shaderProgram.setUniform("uDireccionLuz", direccionV);
                _shaderProgram.setUniform("uId", luz.getColorDifuso());
                _shaderProgram.setUniform("uIs", luz.getColorEspecular());
                break;
            }

            case TipoLuz::Puntual: {
                _shaderProgram.seleccionarSubrutina("uMetodoColorElegido", "luzPuntual");

                glm::vec3 posicionV = glm::vec3(_camera.matrizVision() * glm::vec4(luz.getPosicion(), 1.0f));

                _shaderProgram.setUniform("uPosicionLuz", posicionV);
                _shaderProgram.setUniform("uId", luz.getColorDifuso());
                _shaderProgram.setUniform("uIs", luz.getColorEspecular());
                break;
            }

            case TipoLuz::Foco: {
                _shaderProgram.seleccionarSubrutina("uMetodoColorElegido", "luzFoco");

                glm::mat4 vision = _camera.matrizVision();

                //La posición es un punto: matriz de visión completa, con w = 1
                glm::vec3 posicionV = glm::vec3(vision * glm::vec4(luz.getPosicion(), 1.0f));
                //La dirección es un vector: solo la parte 3x3 (rotación)
                glm::vec3 direccionV = glm::mat3(vision) * luz.getDireccion();

                _shaderProgram.setUniform("uPosicionLuz", posicionV);
                _shaderProgram.setUniform("uDireccionLuz", direccionV);
                _shaderProgram.setUniform("uId", luz.getColorDifuso());
                _shaderProgram.setUniform("uIs", luz.getColorEspecular());
                _shaderProgram.setUniform("uApertura", luz.getApertura());
                _shaderProgram.setUniform("uExponenteFoco", luz.getExponente());
                break;
            }
        }
    }

    //Devuelve una copia de la luz 'indice'
    Luz Renderer::getLuz(std::size_t indice) const {
        //'at' lanza out_of_range si la luz no existe
        return _luces.at(indice);
    }

    //Sustituye la luz 'indice' por la que recibe
    void Renderer::setLuz(std::size_t indice, const Luz& luz) {
        _luces.at(indice) = luz;
    }

    //Elimina la luz 'indice'
    void Renderer::eliminarLuz(std::size_t indice) {
        if (indice >= _luces.size()) {
            throw std::out_of_range("No existe esa luz");
        }
        _luces.erase(_luces.begin() + indice);
    }

    //Carga un png, lo guarda en la biblioteca y devuelve su posición
    std::size_t Renderer::cargarTextura(const std::string &ruta) {
        //Si la carga falla, el constructor de Textura lanza una excepción y no se añade nada
        _texturas.emplace_back(ruta);
        return _texturas.size() - 1;
    }

    //Ruta del archivo a la textura 'indice' (para mostrarla en la interfaz)
    const std::string& Renderer::getRutaTextura(std::size_t indice) const {
        //'at' lanza out_of_range si la textura no existe
        return _texturas.at(indice).getRuta();
    }

    //Asigna al modelo 'indiceModelo' la textura 'indiceTextura' (-1 = ninguna)
    void Renderer::asignarTexturaModelo(std::size_t indiceModelo, int indiceTextura) {
        //Comprobamos que la textura existe ANTES de tocar el material
        if (indiceTextura < -1 || indiceTextura >= static_cast<int>(_texturas.size())) {
            throw std::out_of_range("No existe esa textura");
        }
        //Mismo patrón que en la GUI: copia del material, se modifica y se devuelve
        Material material = getMaterialModelo(indiceModelo);   //Lanza out_of_range si el modelo no existe
        material.setIndiceTextura(indiceTextura);
        setMaterialModelo(indiceModelo, material);
    }
} // PAG