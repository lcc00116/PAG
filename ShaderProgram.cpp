#include "ShaderProgram.h"

#include <stdexcept>
#include <vector>
#include <fstream>
#include <sstream>
#include <glm/gtc/type_ptr.hpp>

namespace PAG {

    ShaderProgram::~ShaderProgram() {
        if (idVS != 0) {
            glDeleteShader(idVS);
        }
        if (idFS != 0) {
            glDeleteShader(idFS);
        }
        if (idSP != 0) {
            glDeleteProgram(idSP);
        }
    }

    ShaderProgram::ShaderProgram(ShaderProgram&& otro) noexcept
    : idVS(std::exchange(otro.idVS, 0)),
      idFS(std::exchange(otro.idFS, 0)),
      idSP(std::exchange(otro.idSP, 0)),
      _implementaciones(std::move(otro._implementaciones)) {}

    ShaderProgram& ShaderProgram::operator=(ShaderProgram&& otro) noexcept {
        if (this != &otro) {
            std::swap(idVS, otro.idVS);
            std::swap(idFS, otro.idFS);
            std::swap(idSP, otro.idSP);
            std::swap(_implementaciones, otro._implementaciones);
        }
        return *this;
    }

    void ShaderProgram::compilarShader(GLuint id, const std::string& etapa) {
        glCompileShader(id);

        GLint ok = GL_FALSE;
        glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
        if (ok == GL_FALSE) {
            GLint longitud = 0;
            glGetShaderiv(id, GL_INFO_LOG_LENGTH, &longitud);
            std::vector<GLchar> log(longitud > 0 ? longitud : 1);
            glGetShaderInfoLog(id, static_cast<GLsizei>(log.size()), nullptr, log.data());
            throw std::runtime_error("Error compilando el " + etapa + ":\n" + log.data());
        }
    }

    void ShaderProgram::enlazarPrograma(GLuint id) {
        glLinkProgram(id);

        GLint ok = GL_FALSE;
        glGetProgramiv(id, GL_LINK_STATUS, &ok);
        if (ok == GL_FALSE) {
            GLint longitud = 0;
            glGetProgramiv(id, GL_INFO_LOG_LENGTH, &longitud);
            std::vector<GLchar> log(longitud > 0 ? longitud : 1);
            glGetProgramInfoLog(id, static_cast<GLsizei>(log.size()), nullptr, log.data());
            throw std::runtime_error("Error enlazando el shader program:\n" + std::string(log.data()));
        }
    }

    std::string ShaderProgram::leeArchivo(const std::string& ruta) {
        std::ifstream archivo(ruta);
        if (!archivo.is_open()) {
            throw std::runtime_error("No se pudo abrir el archivo: " + ruta);
        }

        std::ostringstream contenido;
        contenido << archivo.rdbuf();

        return contenido.str();
    }

    void ShaderProgram::crear(const std::string& nombreBase) {

        // Si ya había un programa cargado, lo liberamos antes de crear uno nuevo
        if (idVS != 0) { glDeleteShader(idVS); idVS = 0; }
        if (idFS != 0) { glDeleteShader(idFS); idFS = 0; }
        if (idSP != 0) { glDeleteProgram(idSP); idSP = 0; }

        std::string miVertexShader = leeArchivo(nombreBase + "-vs.glsl");
        std::string miFragmentShader = leeArchivo(nombreBase + "-fs.glsl");

        idVS = glCreateShader(GL_VERTEX_SHADER);
        const GLchar* fuenteVS = miVertexShader.c_str();
        glShaderSource(idVS, 1, &fuenteVS, nullptr);
        compilarShader(idVS, "vertex shader");

        idFS = glCreateShader(GL_FRAGMENT_SHADER);
        const GLchar* fuenteFS = miFragmentShader.c_str();
        glShaderSource(idFS, 1, &fuenteFS, nullptr);
        compilarShader(idFS, "fragment shader");

        idSP = glCreateProgram();
        glAttachShader(idSP, idVS);
        glAttachShader(idSP, idFS);
        enlazarPrograma(idSP);

        //Cuántas subrutias tiene el fs
        GLint numSubrutinas = 0;
        glGetProgramStageiv(idSP, GL_FRAGMENT_SHADER,
                            GL_ACTIVE_SUBROUTINE_UNIFORMS, &numSubrutinas);
        _implementaciones.assign(static_cast<std::size_t>(numSubrutinas), 0);

        for (GLint i = 0; i < numSubrutinas; ++i) {
            GLint numCompatibles = 0;
            glGetActiveSubroutineUniformiv(idSP, GL_FRAGMENT_SHADER, i,
                                            GL_NUM_COMPATIBLE_SUBROUTINES, &numCompatibles);
            if (numCompatibles > 0) {
                std::vector<GLint> compatibles(static_cast<std::size_t>(numCompatibles));
                glGetActiveSubroutineUniformiv(idSP, GL_FRAGMENT_SHADER, i,GL_COMPATIBLE_SUBROUTINES, compatibles.data());
                _implementaciones[static_cast<std::size_t>(i)] = static_cast<GLuint>(compatibles[0]);
            }
        }
    }

    void ShaderProgram::usar() const {
        glUseProgram(idSP);
    }
    void ShaderProgram::setUniform(const std::string& nombre, const glm::mat4& m) const {
        GLint loc = glGetUniformLocation(idSP, nombre.c_str());
        if (loc != -1) {
            glUniformMatrix4fv(loc, 1, GL_FALSE, &m[0][0]);
        }
    }

    //Envía un vector de 3 componentes al uniform 'nombre'
    void ShaderProgram::setUniform(const std::string& nombre, const glm::vec3& v) const {
        //Obtenemos la posición del uniform dentro del shader
        GLint loc = glGetUniformLocation(idSP, nombre.c_str());

        //Si no existe, no hacemos nada
        if (loc != -1) {
            glUniform3fv(loc, 1, &v[0]);
        }
    }

    //Envía una matriz de 3x3 al uniform 'nombre'
    void ShaderProgram::setUniform(const std::string& nombre, const glm::mat3& m) const {
        GLint loc = glGetUniformLocation(idSP, nombre.c_str());
        if (loc != -1) {
            //Una matriz, sin trasponer; la función cambia a la versión 3x3
            glUniformMatrix3fv(loc, 1, GL_FALSE, &m[0][0]);
        }
    }

    void ShaderProgram::setUniform(const std::string &nombre, float valor) const {
        GLint loc = glGetUniformLocation(idSP, nombre.c_str());
        if (loc != -1) {
            glUniform1f(loc, valor);
        }
    }

    void ShaderProgram::setUniform(const std::string &nombre, int valor) const {
        GLint loc = glGetUniformLocation(idSP, nombre.c_str());
        if (loc != -1) {
            glUniform1i(loc, valor);
        }
    }

    void ShaderProgram::seleccionarSubrutina(const std::string &nombre) const {
        //Obtenemos el índice de la subrutina
        GLuint indice = glGetSubroutineIndex(idSP, GL_FRAGMENT_SHADER, nombre.c_str());
        //Manejamos el error si la subrutina no existe
        if (indice == GL_INVALID_INDEX) {
            throw std::runtime_error("No existe la subrutina: " + nombre);
        }
        //Activamos la subrutina (vemos que existe, así que todo bien)
        glUniformSubroutinesuiv(GL_FRAGMENT_SHADER, 1, &indice);
    }

    void ShaderProgram::seleccionarSubrutina(const std::string& nombreUniform,
                                         const std::string& nombreImplementacion) const {
        //Posición de la subrutina uniform dentro del vector
        GLint posUniform = glGetSubroutineUniformLocation(idSP, GL_FRAGMENT_SHADER,
                                                          nombreUniform.c_str());
        if (posUniform == -1) {
            throw std::runtime_error("No existe el uniform de subrutina: " + nombreUniform);
        }

        //Identificador de la implementación que queremos activar
        GLuint indice = glGetSubroutineIndex(idSP, GL_FRAGMENT_SHADER,
                                             nombreImplementacion.c_str());
        if (indice == GL_INVALID_INDEX) {
            throw std::runtime_error("No existe la subrutina: " + nombreImplementacion);
        }

        //Actualizamos solo su posición y enviamos TODAS las elecciones juntas
        _implementaciones.at(static_cast<std::size_t>(posUniform)) = indice;
        glUniformSubroutinesuiv(GL_FRAGMENT_SHADER,
                                static_cast<GLsizei>(_implementaciones.size()),
                                _implementaciones.data());
    }


}
