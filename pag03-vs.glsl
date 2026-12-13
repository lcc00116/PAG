#version 410
layout (location = 0) in vec3 posicion;
layout (location = 1) in vec3 normal;
layout (location = 2) in vec2 coordTextura; //Coordenadas (u, v): el 2 coincide con glVertexAttribPonter(2, ...)

uniform mat4 mModelViewProj;
uniform mat4 mModelView;
uniform mat3 mNormal;

out salidaVS
{
    vec3 posicionV;
    vec3 normalV;
    vec2 coordTextura;
} salida;

void main ()
{
    salida.posicionV = vec3 ( mModelView * vec4 ( posicion, 1 ) );
        salida.normalV   = mNormal * normal;
        salida.coordTextura = coordTextura; //Se pasa tal cual y OpenGL la interpola entre vértices
        gl_Position      = mModelViewProj * vec4 ( posicion, 1 );
}