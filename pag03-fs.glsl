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

vec3 reflexionDifusaEspecular ( vec3 l )
{
    vec3 n = normalize ( entrada.normalV ); //normal de la superficie
    vec3 v = normalize ( -entrada.posicionV ); //hacia la cámara situada en el origen
    vec3 r = reflect ( -l, n ); //dirección en la que rebota la luz
    float nl = dot ( n, l); //producto escalar

    //Difusa: Id * Kd * (n*l). La superficie de espaldas a la luz vale 0
    vec3 difusa = uId * uColorDifuso * max ( nl, 0.0 );

    //Especular: Is * Ks * (r*v)^ns
    vec3 especular = uIs * uKs * pow ( max (dot ( r, v ), 0.0 ), uNs ) * step ( 0.0, nl );

    return difusa + especular;
}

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

//Luz direccional: reflexión difusa + reflexión especular
subroutine ( fCalcularColor )
vec4 luzDireccional ()
{ return vec4 ( reflexionDifusaEspecular ( normalize ( -uDireccionLuz ) ), 1); }

//Luz puntual: l apunta desde el fragmento hacia la posición de la luz
subroutine ( fCalcularColor )
vec4 luzPuntual ()
{ return vec4 ( reflexionDifusaEspecular ( normalize (uPosicionLuz - entrada.posicionV ) ), 1 ); }

//Foco de luz: como la puntual, pero solo ilumina dentro de un cono
subroutine ( fCalcularColor )
vec4 luzFoco ()
{
    vec3 l = normalize ( uPosicionLuz - entrada.posicionV );   //del fragmento hacia la luz
    vec3 d = normalize ( uDireccionLuz );                      //eje del cono: de la luz hacia la escena

    //Coseno del ángulo entre el eje del cono y la dirección luz -> fragmento (que es -l)
    float cosAng = dot ( -l, d );

    //Dentro del cono: step vale 1 si cosAng >= cos(gamma) y 0 si no (sin 'if')
    float dentro = step ( cos ( radians ( uApertura ) ), cosAng );

    //Factor de foco: cosAng^s dentro del cono, 0 fuera. El max evita elevar un número negativo
    float factor = dentro * pow ( max ( cosAng, 0.0 ), uExponenteFoco );

    return vec4 ( reflexionDifusaEspecular ( l ) * factor, 1 );
}

void main ()
{ colorFragmento = uMetodoColorElegido (); }