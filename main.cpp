#include <iostream>
#include <cstdlib> //para rand()
#include <ctime>   //para time(), que usamos al generar la semilla
#include <sstream>
#include <iomanip>
#include <exception>

//Incluye GLAD siempre ANTES que GLFW
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "GUI.h"
#include "Renderer.h"
#include "Luz.h"
#include "Textura.h"

static bool arrastrando = false;      //Está pulsado el botón izquierdo?
static double ultimoX = 0.0, ultimoY = 0.0;   //Posición del ratón en el evento anterior

//Esta función callback será llamada cuando GLFW produzca algún error
void error_callback(int codigo, const char* desc) {
    std::string aux(desc);
    PAG::GUI::getInstancia().agregarMensaje("Error de GLFW número " + std::to_string(codigo) + ": " + aux);
}

//Esta función callback será llamada cada vez que el área de dibujo
//OpenGL deba ser redibujada
void window_refresh_callback(GLFWwindow* window) {
    PAG::Renderer::getInstancia().refrescar();
    PAG::GUI::getInstancia().refrescar();

    glfwSwapBuffers(window);
    PAG::GUI::getInstancia().agregarMensaje("Refresh callback called");
}

//Esta función callback será llamada cada vez que se cambie el tamaño
//del área de dibujo OpenGL.
void framebuffer_size_callback ( GLFWwindow *window, int width, int height ){
    PAG::Renderer::getInstancia().redimensionar(width, height);
    PAG::GUI::getInstancia().agregarMensaje("Resize callback called");
}

//Esta función callback será llamada cada vez que se pulse una tecla
//dirigida al área de dibujo OpenGL.
void key_callback ( GLFWwindow *window, int key, int scancode, int action, int mods ){
    if ( PAG::GUI::getInstancia().capturaTeclado() ) {
        return;
    }

    if ( key == GLFW_KEY_ESCAPE && action == GLFW_PRESS ){
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    if ( action == GLFW_PRESS || action == GLFW_REPEAT ) {   // REPEAT: al mantener la tecla pulsada
        switch ( key ) {
            case GLFW_KEY_LEFT:  PAG::Renderer::getInstancia().moverPasoCamara(-1,  0); break;
            case GLFW_KEY_RIGHT: PAG::Renderer::getInstancia().moverPasoCamara( 1,  0); break;
            case GLFW_KEY_UP:    PAG::Renderer::getInstancia().moverPasoCamara( 0,  1); break;
            case GLFW_KEY_DOWN:  PAG::Renderer::getInstancia().moverPasoCamara( 0, -1); break;
        }
    }

    if ( action == GLFW_PRESS ) {
        PAG::GUI::getInstancia().agregarMensaje("Tecla pulsada: " + std::to_string(key));
    } else if ( action == GLFW_RELEASE ) {
        PAG::GUI::getInstancia().agregarMensaje("Tecla soltada: " + std::to_string(key));
    }
}

//Esta función callback será llamada cada vez que se pulse algún botón
//del ratón sobre el área de dibujo OpenGL.
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods){
    if ( action == GLFW_PRESS ){
        PAG::GUI::getInstancia().agregarMensaje("Pulsado el botón: " + std::to_string(button));
        PAG::GUI::getInstancia().notificarBotonRaton(button, true);
    }
    else if ( action == GLFW_RELEASE ){
        PAG::GUI::getInstancia().agregarMensaje("Soltado el botón: " + std::to_string(button));
        PAG::GUI::getInstancia().notificarBotonRaton(button, false);
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS && !PAG::GUI::getInstancia().capturaRaton()) {
            arrastrando = true;
            glfwGetCursorPos(window, &ultimoX, &ultimoY);   // graba dónde se pulsó
        } else if (action == GLFW_RELEASE) {
            arrastrando = false;
        }
    }
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    if (arrastrando) {
        PAG::Renderer::getInstancia().arrastrarRaton(static_cast<float>(xpos - ultimoX),
                                                     static_cast<float>(ypos - ultimoY));
        ultimoX = xpos;
        ultimoY = ypos;
    }
}

//Atiende la petición de carga de shader hecha desde la ventana "Shader Program"
void procesarCargaShader() {
    std::string nombre;
    if (PAG::GUI::getInstancia().consumirPeticionShader(nombre)) {
        try {
            PAG::Renderer::getInstancia().creaShaderProgram(nombre);
            PAG::GUI::getInstancia().agregarMensaje("Shader program '" + nombre + "' cargado correctamente");
        } catch (const std::exception& e) {
            PAG::GUI::getInstancia().agregarMensaje(e.what());
        }
    }
}


//Función auxiliar que genera el color de forma aleatoria
float randomColorValue() {
    return static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
}

//Esta función callback será llamada cada vez que se mueva la rueda
//del ratón sobre el área de dibujo OpenGL
void scroll_callback ( GLFWwindow *window, double xoffset, double yoffset ) {
    if ( PAG::GUI::getInstancia().capturaRaton() ) {
        return;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "Movida la rueda del ratón " << xoffset
        << " unidades en horizontal y " << yoffset
        << " unidades en vertical";

    PAG::GUI::getInstancia().agregarMensaje(oss.str());

    if (yoffset != 0.0) {
        float r = randomColorValue();
        float g = randomColorValue();
        float b = randomColorValue();

        PAG::Renderer::getInstancia().cambiarColorFondo(r, g, b);
    }
}



int main() {
    // Este mensaje se guarda como el primero en la ventana de "Mensajes"
    PAG::GUI::getInstancia().agregarMensaje("Starting Application PAG");

    // Sembramos el generador de números aleatorios una única vez (TRABAJO AUTÓNOMO)
    srand(static_cast<unsigned int>(time(nullptr)));

    //Este callback hay que registrarlo ANTES de llamar a glfwInit
    glfwSetErrorCallback(error_callback);

    //Inicializamos GLFW. Es un proceso que sólo debe realizarse una vez en la aplicación
    if (glfwInit() != GLFW_TRUE) {
        std::cout << "Failed to initialize GLFW" << std::endl; // No hay ventana aún, no se puede mostrar en ImGui
        return -1;
    }

    //Definimos las características que queremos que tenga el contexto gráfico
    //OpenGL de la ventana que vamos a crear. Por ejemplo, el número de muestras
    //o el modo Core Profile

    glfwWindowHint(GLFW_SAMPLES, 4); //Activa antialising con 4 muestras

    //Estas 3 líneas activan un contexto OpenGL Core Profile 4.3
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    //Definimos el puntero para guardar la dirección de la ventana
    //de la aplicación y la creamos
    GLFWwindow* window;

    //Tamaño, título de la ventana, en ventana y no en pantalla completa,
    //sin compartir recursos con otras ventanas
    window = glfwCreateWindow(1024, 576, "PAG Introduction", nullptr, nullptr);

    //Comprobamos si la creación de la ventana ha ido bien
    if (window == nullptr) {
        std::cout << "Failed to open GLFW window" << std::endl; // Aún sin ventana, tampoco puede ir a ImGui
        glfwTerminate(); //Liberamos los recursos que ocupaba GLFW
        return -2;
    }

    //EL contexto OpenGL asociado a la ventana que acabamos de crear pasa a
    //ser el contexto actual de OpenGL para las siguientes llamadas a la biblioteca
    glfwMakeContextCurrent(window);

    //Ahora inicializamos GLAD
    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress)) {
        std::cout << "GLAD inicialization failed" << std::endl; // Falla antes de tener ImGui listo
        glfwDestroyWindow(window); //Liberamos los recursos que ocupaba GLFW
        window = nullptr;
        glfwTerminate();
        return -3;
    }

    //Interrogamos a OpenGL para que nos informe de las propiedades del contexto
    //3D construido. Ahora este mensaje va a la ventana de Mensajes, no a la consola
    PAG::GUI::getInstancia().agregarMensaje(PAG::Renderer::getInstancia().consultarOpenGL());

    //Registramos los callbacks que responderán a los eventos principales
    glfwSetWindowRefreshCallback ( window, window_refresh_callback );
    glfwSetFramebufferSizeCallback ( window, framebuffer_size_callback );
    glfwSetKeyCallback ( window, key_callback );
    glfwSetMouseButtonCallback ( window, mouse_button_callback );
    glfwSetCursorPosCallback ( window, cursor_position_callback );
    glfwSetScrollCallback ( window, scroll_callback );

    //Inicializamos Dear ImGui
    PAG::GUI::getInstancia().inicializar(window);

    //Establecemos un gris medio como color con el que se borrará el frame buffer
    //No tiene por qué ejecutarse en cada paso por el ciclo de eventos
    PAG::Renderer::getInstancia().cambiarColorFondo(0.6f, 0.6f, 0.6f);

    //Le decimos a OpenGL que tenga en cuenta la profundidad a la hora de dibujar
    //No tiene por qué ejecutarse en cada paso por el ciclo de eventos
    PAG::Renderer::getInstancia().inicializarOpenGL();

    //TEMPORAL: comprobar que se carga la textura
    try {
        PAG::Textura prueba("texturas/spot_texture.png");
        PAG::GUI::getInstancia().agregarMensaje("Textura cargada: " + std::to_string(prueba.getAncho())
                                                + "x" + std::to_string(prueba.getAlto()));
    } catch (const std::exception& e) {
        PAG::GUI::getInstancia().agregarMensaje(e.what());
    }

    //Sincronizamos viewport y cámara con el tamaño real del framebuffer desde el principio
    int anchoFB, altoFB;
    glfwGetFramebufferSize(window, &anchoFB, &altoFB);
    PAG::Renderer::getInstancia().redimensionar(anchoFB, altoFB);

    //Creamos el modelo (una sola vez, antes del ciclo de eventos).
    //El shader program lo carga el usuario desde la ventana "Shader Program"
    PAG::Renderer::getInstancia().creaModelo();

    //TEMPORAL: comprobar la biblioteca de texturas
    try {
        std::size_t t = PAG::Renderer::getInstancia().cargarTextura("texturas/spot_texture.png");
        PAG::Renderer::getInstancia().asignarTexturaModelo(0, static_cast<int>(t));
        PAG::GUI::getInstancia().agregarMensaje("Textura " + std::to_string(t)
            + " asignada al modelo 1; el material guarda el índice "
            + std::to_string(PAG::Renderer::getInstancia().getMaterialModelo(0).getIndiceTextura()));
    } catch (const std::exception& e) {
        PAG::GUI::getInstancia().agregarMensaje(e.what());
    }

    //Ciclo de eventos de la aplicación. La condición de parada es que la
    //ventana principal deba cerrarse. Por ejemplo, si el usuario pulsa el
    //botón de cerrar la ventana
    while (!glfwWindowShouldClose(window)) {
        procesarCargaShader();
        PAG::Renderer::getInstancia().refrescar();
        PAG::GUI::getInstancia().refrescar();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    //Una vez terminado el ciclo de eventos, liberar recursos, etc
    //Este mensaje se queda en consola: la ventana ya no se va a redibujar, no se vería
    std::cout << "Finishing application pag prueba" << std::endl;

    PAG::GUI::getInstancia().liberar();
    PAG::Renderer::destruyeInstancia();

    glfwDestroyWindow(window); //Cerramos y destruimos la ventana de la aplicación
    window = nullptr;
    glfwTerminate();

    return 0;
}