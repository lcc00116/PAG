//
// Created by lucar on 23/09/2026.
//

#ifndef PAG_PRAC1_GUI_H
#define PAG_PRAC1_GUI_H

#include <string>
#include <vector>
#include <imgui.h>
#include "imfilebrowser.h"

struct GLFWwindow;

namespace PAG {

    class GUI {
    private:
        static GUI* instancia;
        float _bgColor[3];
        std::vector<std::string> _mensajes;
        std::string _nombreShader = "pag03";
        ImGui::FileBrowser _selectorArchivo; //Ruta del OBJ que se quiere cargar
        ImGui::FileBrowser _selectorTextura;   //Ruta del PNG que se quiere cargar
        int _modeloSeleccionado = -1;   //Posición en la lista; -1 = ninguno
        bool _cargaShaderPendiente = false;
        int _luzSeleccionada = -1;      //Posición en la lista de luces; -1 = ninguna

        GUI();

    public:
        virtual ~GUI();

        static GUI& getInstancia();

        void inicializar(GLFWwindow* window);
        void refrescar();
        void liberar();
        void notificarBotonRaton(int boton, bool pulsado);
        void agregarMensaje(const std::string& mensaje);
        bool capturaTeclado() const;
        bool capturaRaton() const;
        bool consumirPeticionShader(std::string& nombre);
    };

}

#endif //PAG_PRAC1_GUI_H