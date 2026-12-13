//
// Created by lucar on 23/09/2026.
//

#include "GUI.h"
#include "Renderer.h"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <imgui_stdlib.h>
#include <glm/glm.hpp>
#include <exception>

namespace PAG {

    GUI* GUI::instancia = nullptr;

    GUI::GUI() : _bgColor{0.6f, 0.6f, 0.6f} {
    }

    GUI::~GUI() {
    }

    GUI& GUI::getInstancia() {
        if (!instancia) {
            instancia = new GUI();
        }
        return *instancia;
    }

    void GUI::inicializar(GLFWwindow* window) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        _selectorArchivo.SetTitle("Select an OBJ model");
        _selectorArchivo.SetTypeFilters({ ".obj" });
        _selectorTextura.SetTitle("Select a PNG texture");
        _selectorTextura.SetTypeFilters({ ".png" });

        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init();
    }

    void GUI::refrescar() {
        //Inicia un nuevo frame de Dear ImGui
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();


        //---------- Ventana "Fondo": selector de color ----------

        //Posición y tamaño iniciales (solo la primera vez que se abre)
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(280, 380), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(true, ImGuiCond_Once);   //Empieza plegada

        //Crea la ventana; si está contraída, Begin devuelve false y no dibujamos nada dentro
        if (ImGui::Begin("Fondo")) {
            ImGui::SetWindowFontScale(1.5f); //Escala el texto para pantallas de alta resolución

            //Dibuja la rueda de color; devuelve true solo en el frame en que cambia el valor
            if (ImGui::ColorPicker3("Color", _bgColor, ImGuiColorEditFlags_PickerHueWheel)) {
                //Si hubo cambio, se lo comunicamos al Renderer
                Renderer::getInstancia().cambiarColorFondo(_bgColor[0], _bgColor[1], _bgColor[2]);
            }
        }
        ImGui::End(); //Siempre hay que llamarlo


        //---------- Ventana "Mensajes": histórico de mensajes ----------

        ImGui::SetNextWindowPos(ImVec2(10, 446), ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(420, 120), ImGuiCond_Once);

        if (ImGui::Begin("Mensajes")) {
            ImGui::SetWindowFontScale(1.0f);

            //Pinta cada mensaje guardado, uno por línea
            for (const auto& msg : _mensajes) {
                ImGui::TextWrapped("- %s", msg.c_str());
            }

            //Si el usuario ya estaba viendo el final, seguimos bajando con cada mensaje nuevo
            if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
                ImGui::SetScrollHereY(1.0f);
            }
        }
        ImGui::End();


        //---------- Ventana "Shader Program": nombre base de los shaders ----------

        ImGui::SetNextWindowPos(ImVec2(10, 50), ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(280, 110), ImGuiCond_Once);

        if (ImGui::Begin("Shader Program")) {
            ImGui::SetWindowFontScale(1.5f);
            ImGui::InputText("##", &_nombreShader, ImGuiInputTextFlags_AutoSelectAll);

            if (ImGui::Button("Load")) {
                _cargaShaderPendiente = true;   //main.cpp se encargará de cargarlo
            }
        }
        ImGui::End();


        //---------- Ventana "Camera": movimiento de cámara ----------

        ImGui::SetNextWindowPos(ImVec2(714, 390), ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(300, 176), ImGuiCond_Once);

        if (ImGui::Begin("Camera")) {
            ImGui::SetWindowFontScale(1.5f);

            //Mismo orden que el enum MovimientoCamara
            const char* nombres[] = { "Pan", "Tilt", "Dolly", "Crane", "Orbit", "Zoom" };
            int actual = static_cast<int>(Renderer::getInstancia().getMovimiento());

            //Combo devuelve true solo en el frame en que el usuario cambia la opción
            if (ImGui::Combo("Movement", &actual, nombres, IM_ARRAYSIZE(nombres))) {
                Renderer::getInstancia().seleccionarMovimiento(static_cast<MovimientoCamara>(actual));
            }

            Renderer& r = Renderer::getInstancia();
            const float paso = 2.0f;   //Grados por clic
            const float lineal = 0.1f;   //Unidades de escena por clic

            switch (r.getMovimiento()) {
                case MovimientoCamara::Zoom: {
                    //Leemos el ángulo cada frame: así el slider sigue al zoom hecho con el ratón
                    float fov = r.getFovCamara();
                    if (ImGui::SliderFloat("Angle", &fov, 5.0f, 120.0f)) {
                        r.setFovCamara(fov);
                    }
                    break;
                }
                case MovimientoCamara::Pan:
                    ImGui::Text("Direction");
                    if (ImGui::Button("<- Left"))  r.moverCamara(MovimientoCamara::Pan, paso);
                    ImGui::SameLine();
                    if (ImGui::Button("Right ->")) r.moverCamara(MovimientoCamara::Pan, -paso);
                    break;

                case MovimientoCamara::Tilt:
                    ImGui::Text("Direction");
                    if (ImGui::Button("^ Up ^"))   r.moverCamara(MovimientoCamara::Tilt, paso);
                    ImGui::SameLine();
                    if (ImGui::Button("v Down v")) r.moverCamara(MovimientoCamara::Tilt, -paso);
                    break;

                case MovimientoCamara::Dolly:
                    ImGui::Text("Direction");
                    ImGui::SetCursorPosX(ImGui::GetWindowWidth() * 0.3f);
                    if (ImGui::Button("^ Back ^"))  r.moverCamara(MovimientoCamara::Dolly, 0.0f, -lineal);
                    if (ImGui::Button("<- Left"))   r.moverCamara(MovimientoCamara::Dolly, -lineal, 0.0f);
                    ImGui::SameLine();
                    if (ImGui::Button("Right ->"))  r.moverCamara(MovimientoCamara::Dolly, lineal, 0.0f);
                    ImGui::SetCursorPosX(ImGui::GetWindowWidth() * 0.3f);
                    if (ImGui::Button("v Front v")) r.moverCamara(MovimientoCamara::Dolly, 0.0f, lineal);
                    break;

                case MovimientoCamara::Crane:
                    ImGui::Text("Direction");
                    if (ImGui::Button("^ Up ^"))    r.moverCamara(MovimientoCamara::Crane, lineal);
                    ImGui::SameLine();
                    if (ImGui::Button("v Down v"))  r.moverCamara(MovimientoCamara::Crane, -lineal);
                    break;

                case MovimientoCamara::Orbit:
                    ImGui::Text("Latitude");
                    if (ImGui::Button("^ North ^")) r.moverCamara(MovimientoCamara::Orbit, paso, 0.0f);
                    ImGui::SameLine();
                    if (ImGui::Button("v South v")) r.moverCamara(MovimientoCamara::Orbit, -paso, 0.0f);
                    ImGui::Text("Longitude");
                    if (ImGui::Button("<- West"))   r.moverCamara(MovimientoCamara::Orbit, 0.0f, -paso);
                    ImGui::SameLine();
                    if (ImGui::Button("East ->"))   r.moverCamara(MovimientoCamara::Orbit, 0.0f, paso);
                    break;
            }
        }
        ImGui::End();


        //---------- Ventana "Models": añadir y eliminar modelos ----------

        ImGui::SetNextWindowPos(ImVec2(714, 10), ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(300, 160), ImGuiCond_Once);

        if (ImGui::Begin("Models")) {
            ImGui::SetWindowFontScale(1.5f);
            Renderer& r = Renderer::getInstancia();

            if (ImGui::Button("Add triangle")) {
                r.creaModelo();
            }

            //Botón que abre el selector de archivos
            if (ImGui::Button("Load OBJ...")) {
                _selectorArchivo.Open();
            }

            //Desplegable para elegir modos
            //Lista que verá el usuario
            const char* modos[] = {"Wireframe", "Solid", "Textured"};
            //Selección actual (convertida a entero)
            int modoActual = static_cast<int>(r.getModo());
            //Dibujamos el desplegable
            if (ImGui::Combo("Display mode", &modoActual, modos, IM_ARRAYSIZE(modos))) {
                //Cuando cambia de opción, modificamos el modo actual
                r.setModo(static_cast<ModoVisualizacion>(modoActual));
            }

            ImGui::Separator();

            //Una línea por modelo; al hacer clic en ella, queda seleccionado
            for (std::size_t i = 0; i < r.numModelos(); ++i) {
                std::string etiqueta = "Model " + std::to_string(i + 1);
                if (ImGui::Selectable(etiqueta.c_str(), _modeloSeleccionado == static_cast<int>(i))) {
                    _modeloSeleccionado = static_cast<int>(i);
                }
            }

            ImGui::Separator();

            if (ImGui::Button("Delete selected")) {
                //Solo borramos si hay un modelo seleccionado y existe
                if (_modeloSeleccionado >= 0 && _modeloSeleccionado < static_cast<int>(r.numModelos())) {
                    r.eliminarModelo(static_cast<std::size_t>(_modeloSeleccionado));
                    _modeloSeleccionado = -1;   //Ya no queda ninguno seleccionado
                }
            }
        }
        ImGui::End();

        _selectorArchivo.Display();

        if (_selectorArchivo.HasSelected()) {
            std::string ruta = _selectorArchivo.GetSelected().string();
            try {
                Renderer::getInstancia().cargarModelo(ruta);
                agregarMensaje("Modelo cargado: " + ruta);
            } catch (const std::exception& e) {
                agregarMensaje(e.what());
            }
            _selectorArchivo.ClearSelected();   //si no, volvería a cargarlo en cada frame
        }


        //---------- Ventana "Transform": transformar el modelo seleccionado ----------

        ImGui::SetNextWindowPos(ImVec2(714, 180), ImGuiCond_Once);

        if (ImGui::Begin("Transform", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::SetWindowFontScale(1.0f);
            Renderer& r = Renderer::getInstancia();
            const float desplaza = 0.1f;   //Unidades de escena por clic

            //Solo se puede transformar si hay un modelo seleccionado y existe
            if (_modeloSeleccionado < 0 || _modeloSeleccionado >= static_cast<int>(r.numModelos())) {
                ImGui::Text("Select a model first");
            } else {
                std::size_t i = static_cast<std::size_t>(_modeloSeleccionado);
                ImGui::Text("Model %d", _modeloSeleccionado + 1);

                ImGui::Text("Move");
                if (ImGui::Button("- X")) r.trasladarModelo(i, -desplaza, 0.0f, 0.0f);
                ImGui::SameLine();
                if (ImGui::Button("+ X")) r.trasladarModelo(i,  desplaza, 0.0f, 0.0f);
                ImGui::SameLine();
                if (ImGui::Button("- Y")) r.trasladarModelo(i, 0.0f, -desplaza, 0.0f);
                ImGui::SameLine();
                if (ImGui::Button("+ Y")) r.trasladarModelo(i, 0.0f,  desplaza, 0.0f);
                ImGui::SameLine();
                if (ImGui::Button("- Z")) r.trasladarModelo(i, 0.0f, 0.0f, -desplaza);
                ImGui::SameLine();
                if (ImGui::Button("+ Z")) r.trasladarModelo(i, 0.0f, 0.0f,  desplaza);

                const float gira = 10.0f;   //Grados por clic
                ImGui::Text("Rotate");
                if (ImGui::Button("- RX")) r.rotarModelo(i, -gira, glm::vec3(1.0f, 0.0f, 0.0f));
                ImGui::SameLine();
                if (ImGui::Button("+ RX")) r.rotarModelo(i,  gira, glm::vec3(1.0f, 0.0f, 0.0f));
                ImGui::SameLine();
                if (ImGui::Button("- RY")) r.rotarModelo(i, -gira, glm::vec3(0.0f, 1.0f, 0.0f));
                ImGui::SameLine();
                if (ImGui::Button("+ RY")) r.rotarModelo(i,  gira, glm::vec3(0.0f, 1.0f, 0.0f));
                ImGui::SameLine();
                if (ImGui::Button("- RZ")) r.rotarModelo(i, -gira, glm::vec3(0.0f, 0.0f, 1.0f));
                ImGui::SameLine();
                if (ImGui::Button("+ RZ")) r.rotarModelo(i,  gira, glm::vec3(0.0f, 0.0f, 1.0f));

                ImGui::Text("Scale");
                if (ImGui::Button("Smaller")) r.escalarModelo(i, 0.9f);
                ImGui::SameLine();
                if (ImGui::Button("Bigger"))  r.escalarModelo(i, 1.1f);
            }
        }
        ImGui::End();

        //---------- Ventana "Material": editar el material del modelo seleccionado ----------
        ImGui::SetNextWindowPos(ImVec2(440, 10), ImGuiCond_Once);

        if (ImGui::Begin("Material", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::SetWindowFontScale(1.0f);
            Renderer& r = Renderer::getInstancia();

            //Sólo se puede editar si hay un modelo seleccionado y existe
            if (_modeloSeleccionado < 0 || _modeloSeleccionado >= static_cast<int>(r.numModelos())) {
                ImGui::Text("Select a model first");
            } else {
                std::size_t i = static_cast<std::size_t>(_modeloSeleccionado);
                ImGui::Text("Model %d", _modeloSeleccionado + 1);

                //Trabajamos sobre una copia del material y, si cambia algo, se la devolvemos al Renderer
                Material material = r.getMaterialModelo(i);
                bool cambiado = false;

                //Cada control devuelve true solo en el frame en que el usuario lo modifica
                glm::vec3 ambiente = material.getAmbiente();
                if (ImGui::ColorEdit3("Ambient", &ambiente[0])) {
                    material.setAmbiente(ambiente);
                    cambiado = true;
                }

                glm::vec3 difuso = material.getDifuso();
                if (ImGui::ColorEdit3("Diffuse", &difuso[0])) {
                    material.setDifuso(difuso);
                    cambiado = true;
                }

                glm::vec3 especular = material.getEspecular();
                if (ImGui::ColorEdit3("Specular", &especular[0])) {
                    material.setEspecular(especular);
                    cambiado = true;
                }

                float exponente = material.getExponente();
                if (ImGui::SliderFloat("Shininess", &exponente, 1.0f, 256.0f)) {
                    material.setExponente(exponente);
                    cambiado = true;
                }

                //Sólo avisamos al Renderer si el usuario ha tocado algo
                if (cambiado) {
                    r.setMaterialModelo(i, material);
                }
            }
        }
        ImGui::End();

                //---------- Ventana "Textures": cargar texturas y asignarlas al modelo seleccionado ----------
        ImGui::SetNextWindowPos(ImVec2(440, 420), ImGuiCond_Once);

        if (ImGui::Begin("Textures", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::SetWindowFontScale(1.0f);
            Renderer& r = Renderer::getInstancia();

            //Botón que abre el selector de archivos PNG
            if (ImGui::Button("Load PNG...")) {
                _selectorTextura.Open();
            }

            //Biblioteca: una línea por textura cargada
            ImGui::Text("Loaded textures:");
            for (std::size_t t = 0; t < r.numTexturas(); ++t) {
                ImGui::Text("%d: %s", static_cast<int>(t) + 1, r.getRutaTextura(t).c_str());
            }

            ImGui::Separator();

            if (_modeloSeleccionado < 0 || _modeloSeleccionado >= static_cast<int>(r.numModelos())) {
                ImGui::Text("Select a model first");
            } else {
                std::size_t i = static_cast<std::size_t>(_modeloSeleccionado);
                ImGui::Text("Model %d", _modeloSeleccionado + 1);

                int actual = r.getMaterialModelo(i).getIndiceTextura();
                std::string previa = actual < 0 ? "None" : "Texture " + std::to_string(actual + 1);

                //Desplegable con "None" y una entrada por cada textura de la biblioteca
                if (ImGui::BeginCombo("Texture", previa.c_str())) {
                    if (ImGui::Selectable("None", actual == -1)) {
                        r.asignarTexturaModelo(i, -1);
                    }
                    for (std::size_t t = 0; t < r.numTexturas(); ++t) {
                        std::string etiqueta = "Texture " + std::to_string(t + 1);
                        if (ImGui::Selectable(etiqueta.c_str(), actual == static_cast<int>(t))) {
                            r.asignarTexturaModelo(i, static_cast<int>(t));
                        }
                    }
                    ImGui::EndCombo();
                }
            }
        }
        ImGui::End();

        _selectorTextura.Display();

        if (_selectorTextura.HasSelected()) {
            std::string ruta = _selectorTextura.GetSelected().string();
            try {
                Renderer::getInstancia().cargarTextura(ruta);
                agregarMensaje("Textura cargada: " + ruta);
            } catch (const std::exception& e) {
                agregarMensaje(e.what());
            }
            _selectorTextura.ClearSelected();
        }

        //---------- Ventana "Lights": gestionar las luces de la escena ----------
ImGui::SetNextWindowPos(ImVec2(440, 200), ImGuiCond_Once);

if (ImGui::Begin("Lights", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::SetWindowFontScale(1.0f);
    Renderer& r = Renderer::getInstancia();

    //Nombres de los tipos, en el mismo orden que el enum TipoLuz
    const char* tipos[] = { "Ambient", "Point", "Directional", "Spot" };

    //--- Botones para añadir una luz de cada tipo ---
    ImGui::Text("Add:");
    for (int t = 0; t < IM_ARRAYSIZE(tipos); ++t) {
        ImGui::SameLine();
        if (ImGui::Button(tipos[t])) {
            r.anadirLuz(Luz(static_cast<TipoLuz>(t)));
            //La nueva luz queda seleccionada (es la última de la lista)
            _luzSeleccionada = static_cast<int>(r.numLuces()) - 1;
        }
    }

    ImGui::Separator();

    //--- Lista de luces: una línea por luz, con su tipo ---
    for (std::size_t i = 0; i < r.numLuces(); ++i) {
        std::string etiqueta = "Light " + std::to_string(i + 1)
                               + " (" + tipos[static_cast<int>(r.getLuz(i).getTipo())] + ")";
        if (ImGui::Selectable(etiqueta.c_str(), _luzSeleccionada == static_cast<int>(i))) {
            _luzSeleccionada = static_cast<int>(i);
        }
    }

    ImGui::Separator();

    //Solo se puede borrar o editar si hay una luz seleccionada y existe
    if (_luzSeleccionada < 0 || _luzSeleccionada >= static_cast<int>(r.numLuces())) {
        ImGui::Text("Select a light first");
    } else {
        std::size_t i = static_cast<std::size_t>(_luzSeleccionada);

        if (ImGui::Button("Delete selected light")) {
            r.eliminarLuz(i);
            _luzSeleccionada = -1;      //Ya no queda ninguna seleccionada
        } else {
            //Trabajamos sobre una copia de la luz y, si cambia algo, se la devolvemos al Renderer
            Luz luz = r.getLuz(i);
            bool cambiado = false;

            //Cambiar el tipo no pierde ningún dato: Luz guarda todos los atributos a la vez
            int tipoActual = static_cast<int>(luz.getTipo());
            if (ImGui::Combo("Type", &tipoActual, tipos, IM_ARRAYSIZE(tipos))) {
                luz.setTipo(static_cast<TipoLuz>(tipoActual));
                cambiado = true;
            }

            //--- Ambiente: solo usa su color ambiente ---
            if (luz.getTipo() == TipoLuz::Ambiente) {
                glm::vec3 ia = luz.getColorAmbiente();
                if (ImGui::ColorEdit3("Ambient color", &ia[0])) {
                    luz.setColorAmbiente(ia);
                    cambiado = true;
                }
            } else {
                //--- El resto de tipos usan color difuso y especular ---
                glm::vec3 id = luz.getColorDifuso();
                if (ImGui::ColorEdit3("Diffuse", &id[0])) {
                    luz.setColorDifuso(id);
                    cambiado = true;
                }

                glm::vec3 is = luz.getColorEspecular();
                if (ImGui::ColorEdit3("Specular", &is[0])) {
                    luz.setColorEspecular(is);
                    cambiado = true;
                }
            }

            //--- Posición: solo puntual y foco ---
            if (luz.getTipo() == TipoLuz::Puntual || luz.getTipo() == TipoLuz::Foco) {
                glm::vec3 p = luz.getPosicion();
                if (ImGui::DragFloat3("Position", &p[0], 0.05f)) {
                    luz.setPosicion(p);
                    cambiado = true;
                }
            }

            //--- Dirección (desde la luz hacia la escena): solo direccional y foco ---
            if (luz.getTipo() == TipoLuz::Direccional || luz.getTipo() == TipoLuz::Foco) {
                glm::vec3 d = luz.getDireccion();
                if (ImGui::DragFloat3("Direction", &d[0], 0.05f)) {
                    //Un vector nulo no se puede normalizar en el shader, así que lo evitamos
                    if (glm::length(d) > 0.0001f) {
                        luz.setDireccion(d);
                        cambiado = true;
                    }
                }
            }

            //--- Cono: solo foco ---
            if (luz.getTipo() == TipoLuz::Foco) {
                float apertura = luz.getApertura();
                if (ImGui::SliderFloat("Aperture", &apertura, 1.0f, 90.0f)) {
                    luz.setApertura(apertura);
                    cambiado = true;
                }

                float exponente = luz.getExponente();
                if (ImGui::SliderFloat("Exponent", &exponente, 0.0f, 128.0f)) {
                    luz.setExponente(exponente);
                    cambiado = true;
                }
            }

            //Solo avisamos al Renderer si el usuario ha tocado algo
            if (cambiado) {
                r.setLuz(i, luz);
            }
        }
    }
}
ImGui::End();


        //Renderiza todos los controles dibujados en este frame y los manda a OpenGL
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    void GUI::liberar() {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    void GUI::notificarBotonRaton(int boton, bool pulsado) {
        ImGuiIO& io = ImGui::GetIO();
        io.AddMouseButtonEvent(boton, pulsado);
    }

    void GUI::agregarMensaje(const std::string& mensaje) {
        _mensajes.push_back(mensaje);
    }

    bool GUI::capturaTeclado() const {
        return ImGui::GetIO().WantCaptureKeyboard;
    }

    bool GUI::capturaRaton() const {
        return ImGui::GetIO().WantCaptureMouse;
    }

    bool GUI::consumirPeticionShader(std::string& nombre) {
        if (!_cargaShaderPendiente) {
            return false;
        }
        _cargaShaderPendiente = false;
        nombre = _nombreShader;
        return true;
    }

}