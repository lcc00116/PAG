#version 410
out vec4 colorFragmento;

in salidaVS
{
    vec3 posicionV;
    vec3 normalV;
    vec2 coordTextura;
} entrada;

//Color difuso del material del modelo que se está dibujando
uniform vec3 uColorDifuso;

uniform vec3 uKa;   //Color de reflexión ambiente del material (Ka)
uniform vec3 uIa;   //Color de la luz ambiente (Ia)

uniform vec3 uKs;             //Color de reflexión especular del material (Ks)
uniform float uNs;            //Exponente especular del material (ns)
uniform vec3 uId;             //Color de la luz para reflexión difusa (Id)
uniform vec3 uIs;             //Color de la luz para reflexión especular (Is)
uniform vec3 uDireccionLuz;   //Dirección d de la luz (de la luz a la escena), en espacio de visión
uniform vec3 uPosicionLuz;   //Posición p de la luz, en espacio de visión
uniform float uApertura;        //Ángulo gamma del cono, en grados
uniform float uExponenteFoco;   //Exponente s para los bordes suaves del cono
uniform sampler2D uTextura;   //Textura del modelo (unidad 0)

//kd: color base del que parte la reflexión difusa (material o textura)
vec3 reflexionDifusaEspecular ( vec3 l, vec3 kd )
{
    vec3 n = normalize ( entrada.normalV );
    vec3 v = normalize ( -entrada.posicionV );
    vec3 r = reflect ( -l, n );
    float nl = dot ( n, l );

    vec3 difusa = uId * kd * max ( nl, 0.0 );
    vec3 especular = uIs * uKs * pow ( max (dot ( r, v ), 0.0 ), uNs ) * step ( 0.0, nl );

    return difusa + especular;
}

//Subrutina 1: de dónde sale el color base
subroutine vec4 fElegirColor();
subroutine uniform fElegirColor uColorBase;

subroutine ( fElegirColor )
vec4 colorMaterial ()
{ return vec4 ( uColorDifuso, 1 ); }

subroutine ( fElegirColor )
vec4 colorTextura ()
{ return texture ( uTextura, entrada.coordTextura ); }

//Subrutina 2: cálculo del color final. Recibe el color base
subroutine vec4 fCalcularColor ( vec4 colorBase );
subroutine uniform fCalcularColor uMetodoColorElegido;

subroutine ( fCalcularColor )
vec4 colorAlambre ( vec4 colorBase )
{ return vec4 ( 1, 0, 0, 1 ); }

subroutine ( fCalcularColor )
vec4 colorSolido ( vec4 colorBase )
{ return colorBase; }

subroutine ( fCalcularColor )
vec4 luzAmbiente ( vec4 colorBase )
{ return vec4 ( uKa * uIa, 1 ); }

subroutine ( fCalcularColor )
vec4 luzDireccional ( vec4 colorBase )
{ return vec4 ( reflexionDifusaEspecular ( normalize ( -uDireccionLuz ), colorBase.rgb ), 1 ); }

subroutine ( fCalcularColor )
vec4 luzPuntual ( vec4 colorBase )
{ return vec4 ( reflexionDifusaEspecular ( normalize ( uPosicionLuz - entrada.posicionV ), colorBase.rgb ), 1 ); }

subroutine ( fCalcularColor )
vec4 luzFoco ( vec4 colorBase )
{
    vec3 l = normalize ( uPosicionLuz - entrada.posicionV );
    vec3 d = normalize ( uDireccionLuz );
    float cosAng = dot ( -l, d );
    float dentro = step ( cos ( radians ( uApertura ) ), cosAng );
    float factor = dentro * pow ( max ( cosAng, 0.0 ), uExponenteFoco );
    return vec4 ( reflexionDifusaEspecular ( l, colorBase.rgb ) * factor, 1 );
}

void main ()
{ colorFragmento = uMetodoColorElegido ( uColorBase () ); }