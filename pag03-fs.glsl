#version 410
out vec4 colorFragmento;

in salidaVS
{
    vec3 posicionV;
    vec3 normalV;
} entrada;

//Color difuso del material del modelo que se está dibujando
uniform vec3 uColorDifuso;

uniform vec3 uKa;   // Color de reflexión ambiente del material (Ka)
uniform vec3 uIa;   // Color de la luz ambiente (Ia)

subroutine vec4 fCalcularColor();
subroutine uniform fCalcularColor uMetodoColorElegido;

//Modo alambre: color fijo (rojo)
subroutine ( fCalcularColor )
vec4 colorAlambre ()
{ return vec4 ( 1, 0, 0, 1 ); }

//Modo solido: el color difuso del material (el último 1 es la opacidad)
subroutine ( fCalcularColor )
vec4 colorSolido ()
{ return vec4 ( uColorDifuso, 1 ); }

// Luz ambiente: reflexión ambiente = Ka * Ia (producto componente a componente)
subroutine ( fCalcularColor )
vec4 luzAmbiente ()
{ return vec4 ( uKa * uIa, 1 ); }

void main ()
{ colorFragmento = uMetodoColorElegido (); }