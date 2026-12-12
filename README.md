
# Práctica 2 - Lucía Cano Cubillo

## Explicación de los cambios realizados

### PAG::Renderer (patrón Singleton)

Toda la lógica que antes llamaba directamente a funciones de OpenGL desde
`main.cpp` (`glClear`, `glClearColor`, `glViewport`, `glEnable`,
`glGetString`) se ha movido a una clase `PAG::Renderer`, implementada
como Singleton (atributo estático privado, constructor privado, acceso
único mediante `getInstancia()` con inicialización perezosa).

Como resultado, `main.cpp` ya no contiene ninguna llamada directa a
funciones de OpenGL: solo llama a GLFW, GLAD, y a los métodos públicos de
`PAG::Renderer` y `PAG::GUI`.

### PAG::GUI (patrón Singleton)

Siguiendo la Figura 4 del guion, se ha creado una segunda clase
Singleton, `PAG::GUI`, que encapsula toda la comunicación con Dear ImGui.
Ni `main.cpp` ni `PAG::Renderer` incluyen ninguna cabecera de ImGui.
Cuando el usuario cambia el color en el selector, `GUI` delega en
`Renderer::cambiarColorFondo(...)` en vez de tocar OpenGL directamente.

### Controles de Dear ImGui

- **Ventana "Fondo"**: un `ColorPicker3` con rueda de tono para cambiar
  el color de fondo de la escena de forma interactiva.
- **Ventana "Mensajes"**: sustituye la consola como salida de mensajes
  de la aplicación (arranque, info de OpenGL, teclas, botones del ratón,
  scroll, errores de GLFW).

### Reenvío de eventos de ratón a Dear ImGui

Como GLFW solo permite un callback por tipo de evento y ventana, al
registrar `mouse_button_callback` propio se sobrescribía el callback que
Dear ImGui instala automáticamente. Se soluciona notificando el evento
manualmente a `PAG::GUI`, que reenvía el evento a Dear ImGui.

## Diagrama de clases

![Diagrama de clases](img/diagrama-clases.png)

`main.cpp` inicializa y usa tanto `PAG::Renderer` como `PAG::GUI` (ambos
Singleton). `PAG::GUI` depende de `PAG::Renderer` únicamente para
comunicarle el nuevo color de fondo; ninguna de las dos clases conoce la
biblioteca de la otra por dentro.

## Nota sobre dependencias

Dear ImGui no se incluye en el repositorio (ver `.gitignore`); es
necesario descargarlo desde https://github.com/ocornut/imgui.


# Práctica 3 - Lucía Cano Cubillo

## Explicación de los cambios

Partiendo de la práctica 2, en esta sesión se ha añadido el renderizado de un triángulo:

- **Geometría y shaders en `PAG::Renderer`**: se han añadido los atributos para los identificadores de VAO, VBO, IBO y shaders, junto con los métodos `creaShaderProgram()` y `creaModelo()` para crearlos.

- **Comprobación de errores con excepciones**: tanto la compilación de cada shader (`compilarShader`) como el enlazado del shader program (`enlazarPrograma`) comprueban su resultado y, si falla, lanzan una `std::runtime_error` con el log que devuelve OpenGL. Estas excepciones se capturan en `main.cpp` y el mensaje de error se muestra en la ventana de Mensajes de la interfaz, en vez de cerrar la aplicación.

- **Shaders en archivos externos**: el código GLSL ya no está embebido como texto en `Renderer.cpp`, sino en los archivos `pag03-vs.glsl` y `pag03-fs.glsl`, que se leen con el método `leeArchivo()`. El CMakeLists.txt copia estos archivos al directorio de ejecución.

- **Color por vértice**: se ha añadido un segundo atributo (color) a la geometría, interpolado entre los tres vértices del triángulo (rojo, verde y azul). Se ha implementado con un único VBO entrelazado (posición y color en el mismo array); la versión alternativa con dos VBOs separados se ha dejado comentada en el código, en `creaModelo()`.

- **Limpieza de `main.cpp`**: los callbacks de refresco y redimensionado ya no escriben en consola, sino que envían sus mensajes a la ventana de Mensajes de la GUI, y se ha corregido el nombre del parámetro `errno` del callback de errores por conflicto con la macro del mismo nombre.

## ¿Por qué se deforma el triángulo al redimensionar la ventana?

El triángulo lo dibujamos con unas coordenadas fijas, entre -1 y 1, y el shader no hace nada más que colocarlas tal cual están, sin ningún cálculo extra.

El problema es que, para pintar esas coordenadas en la ventana, OpenGL las estira hasta ocupar todo el área de dibujo, es decir, todo el ancho y todo el alto que tenga la ventana en ese momento (esto lo hacemos con `glViewport`, que llamamos cada vez que la ventana cambia de tamaño).

Si la ventana no es cuadrada, esa transformación escala el eje X y el eje Y en proporciones distintas, así que el triángulo se ensancha o se estrecha según la relación de aspecto de la ventana en cada momento. Por eso el triángulo se ve estirado o aplastado según la forma que tenga la ventana en cada momento.


# Práctica 4 - Lucía Cano Cubillo

En esta práctica se ha sacado la gestión de los shaders de `PAG::Renderer`
y se ha añadido a la interfaz un control para cargarlos.

![Diagrama de clases](img/pag04.svg)

## Cambios realizados

- **Nueva clase `PAG::ShaderProgram`:** se encarga de leer, compilar y
  enlazar los shaders, y de liberarlos al terminar. Antes todo esto
  estaba dentro de `Renderer`.
- **`PAG::Renderer`:** ahora tiene un `ShaderProgram` y le delega todo lo
  relacionado con los shaders.
- **`PAG::GUI`:** nueva ventana "Shader Program" con una caja de texto
  para el nombre base de los shaders (por ejemplo `pag03`) y un botón
  "Load". Si la carga falla, el error aparece en la ventana de mensajes.
- **`main.cpp`:** ya no carga ningún shader ni contiene nombres de
  archivo. El usuario los carga desde la interfaz.
- **Teclado y ratón:** si Dear ImGui está usando un evento (por ejemplo,
  al escribir en la caja de texto), nuestros callbacks lo ignoran.

## Decisiones de diseño

- **`ShaderProgram` no es un Singleton:** en futuras prácticas puede
  hacer falta más de un shader program, y un Singleton lo impediría.
- **Si la carga falla, no se pierde el shader anterior:** el nuevo
  shader program solo sustituye al actual si se ha creado sin errores,
  así que el triángulo sigue visible.
- **Cada clase tiene una única responsabilidad:** `Renderer` dibuja,
  `ShaderProgram` gestiona los shaders y `GUI` se ocupa de la
  interfaz. `GUI` solo usa `Renderer` para avisarle del color de fondo
  y de la carga de shaders.


# Práctica 5 - Lucía Cano Cubillo

En esta práctica se ha añadido una cámara virtual cuyos movimientos se
controlan con el ratón, el teclado y una ventana de ImGui.

![Diagrama de clases](img/pag05.svg)

## Cambios realizados

- **Nueva clase `PAG::Camera`:** guarda la posición de la cámara, el punto
  al que mira, el ángulo de visión horizontal, los planos near y far y el
  tamaño del viewport. Con ellos calcula la matriz de visión
  (`glm::lookAt`) y la de proyección (`glm::perspective`). También
  implementa los movimientos pan, tilt, dolly, crane, orbit y zoom.
- **Nuevo enumerado `MovimientoCamara`:** identifica el movimiento que
  está seleccionado.
- **`PAG::Renderer`:** tiene una `Camera`. En cada refresco multiplica
  las matrices de proyección y de visión y se las pasa al vertex shader
  como uniform (`mModelViewProj`). También convierte el ratón, las teclas
  y los botones en movimientos de cámara.
- **`PAG::ShaderProgram`:** nuevo método `setUniform` para enviar una
  matriz al shader.
- **`PAG::GUI`:** nueva ventana "Camera" con un desplegable para elegir
  el movimiento y botones que cambian según el movimiento elegido.
- **`main.cpp`:** nuevos callbacks para arrastrar con el ratón y para las
  teclas de flecha. Además, ahora es `main.cpp` quien carga el shader
  cuando se pulsa "Load" y quien escribe el mensaje de éxito o de error
  (la `GUI` solo avisa de que se ha pulsado el botón).
- **Vertex shader:** ahora multiplica la posición de cada vértice por
  `mModelViewProj`.

## Decisiones de diseño

- **La cámara guarda el ángulo horizontal**, como pide el enunciado, y
  calcula el vertical que necesita `glm::perspective`.
- **Pan y tilt** giran el punto al que mira la cámara sin mover la
  cámara. **Dolly y crane** mueven a la vez la cámara y el punto al que
  mira (dolly en el plano XZ y crane en el eje Y). **Orbit** mueve la
  cámara alrededor del punto al que mira.
- **Límite de 89 grados** en tilt y orbit, para evitar la situación
  anómala de mirar justo hacia arriba o hacia abajo.
- **El zoom** cambia el ángulo de visión, que se limita entre 5 y 120
  grados.
- **El `Renderer` coordina todo:** ratón, teclas y botones llaman al
  `Renderer`, y este mueve la cámara. Así hay un único sitio donde se
  decide qué hace cada movimiento.
- **Los mensajes solo se escriben desde `main.cpp`**, como pide el
  enunciado. Por eso la carga del shader se hace en `main.cpp`.

## Instrucciones de uso

1. Pulsa "Load" en la ventana "Shader Program" para cargar los shaders
   (por ejemplo `pag03`).
2. En la ventana "Camera", elige el movimiento en el desplegable
   "Movement".
3. Mueve la cámara de una de estas formas:
  - Arrastrando con el botón izquierdo del ratón sobre la escena.
  - Con los botones de la ventana "Camera".
  - Con las flechas del teclado:

   | Movimiento | Izquierda / Derecha | Arriba / Abajo |
      |------------|---------------------|----------------|
   | Pan        | gira a izquierda / derecha | - |
   | Tilt       | - | mira arriba / abajo |
   | Dolly      | se desplaza a izquierda / derecha | avanza / retrocede |
   | Crane      | - | sube / baja |
   | Orbit      | gira en longitud | gira en latitud |
   | Zoom       | - | acerca / aleja |

4. La rueda del ratón sigue cambiando el color de fondo.


# Práctica 6 - Lucía Cano Cubillo
En esta práctica se ha sacado la geometría de `PAG::Renderer` a una nueva
clase `PAG::Modelo`, para tener varios modelos en la escena, cada uno con su
transformación de modelado, y cargar archivos OBJ con Assimp.

![Diagrama UML](img/pag06.svg)

## Cambios realizados

- **Nueva clase `PAG::Modelo`:** guarda la geometría y la topología de un
  objeto, crea y libera su VAO, y se dibuja a sí misma. Guarda su matriz de
  modelado. `Modelo::desdeArchivo(ruta)` carga un OBJ con Assimp.
- **`PAG::Renderer`:** guarda un `std::vector<Modelo>`. Para cada modelo envía
  al shader `proyección * visión * modelado` (uniform `mModelViewProj`) y lo
  dibuja. Permite cargar, eliminar y transformar modelos.
- **`PAG::GUI`:** ventana "Models" (añadir triángulo, cargar OBJ con un
  selector de archivos, modo alambre, lista y eliminación de modelos) y
  ventana "Transform" (trasladar, rotar y escalar el modelo seleccionado).
  El selector es `ImGui::FileBrowser` (`imfilebrowser.h`), filtrado a `.obj`.
- **`CMakeLists.txt`:** se añade Assimp y se copia la carpeta `modelos`.

## Decisiones de diseño

- **`Modelo` no se copia, solo se mueve**, para no liberar dos veces los
  buffers de OpenGL. Es necesario porque se guardan en un `std::vector`.
- **Un único VAO por modelo, sin clase `Malla`:** se recorren los nodos de
  Assimp y se juntan todas las mallas, desplazando sus índices.
- **Flags de Assimp:** `JoinIdenticalVertices`, `Triangulate` y
  `GenSmoothNormals`. Los materiales se ignoran.
- **Normalización:** cada modelo se centra en el origen y se escala para que
  su dimensión mayor mida 1.
- **Errores con excepciones:** `Modelo` y `Renderer` las lanzan y solo `GUI`
  las muestra en la ventana de Mensajes. Si la carga falla, no se añade nada.
- **Transformaciones:** la traslación se aplica según los ejes de la escena;
  la rotación y el escalado, sobre el propio modelo.
- **Colocación:** el primer modelo va al origen y los demás en posiciones
  aleatorias dentro de un intervalo visible.
- **Alambre:** sin luces, los OBJ se verían planos, así que se puede activar
  `GL_LINE`.
- **Liberación:** `Renderer::destruyeInstancia()` se llama antes de destruir
  la ventana, con el contexto OpenGL aún vivo.

## Instrucciones de uso

1. Pulsa "Load" en "Shader Program" (en nuestro caso, el Shader Program es `pag03`).
2. En "Models", pulsa "Add triangle" o "Load OBJ...". En el caso de la segunda opción, elige un `.obj` (hay algunos en `modelos`). Haz clic en un modelo de la lista para seleccionarlo. "Delete selected" lo elimina.
3. En "Transform", mueve, rota o escala el modelo seleccionado.

**Nota**: Algunos de los modelos no están presentes en Platea. Estos han sido descargados de la página `open3dmodels.com/es`

## Nota sobre dependencias

Assimp no se incluye en el repositorio: hay que instalarlo (vcpkg en
Windows; `libassimp-dev` o similar en GNU/Linux y MacOS). La cabecera
`imfilebrowser.h` sí se incluye.

# Práctica 7: Lucía Cano Cubillo

En esta práctica, cada modelo tiene un meterial y la aplicación tiene dos modos de visualización (alambre y sólido), cuyo color se elige en el fragment shader con una subrutina GLSL.

![Diagrama UML](img/pag07.svg)

## Cambios realizados

- **Nueva clase `PAG::Material`:** contiene el color ambiente, difuso y especular; y exponente para calcular los brillos. Cada atributo tiene su propio getter y setter.
- **Nuevo Enum `ModoVisualizacion`:** (`Alambre` y `Plano`), que sustituye al `bool` usado en `Renderer`.
- **`PAG::Modelo`:** tiene un `Material` que se puede consultar y cambiar.
- **`PAG::ShaderProgram`:** nuevo método `SeleccionarSubrutina` y nueva versión de `setUniform` para `vec3`.
- **`PAG::Renderer`:** guarda el modo de visualización, elige la subrutina y envía al shader el color difuso de cada modelo antes de dibujarlo. Se han añadido nuevos métodos para consultar y cambiar el material de un modelo.
- **`PAG::GUI`:** desplegable "Display mode" en la ventana de modelos ("Models") y nueva ventana "Material".
- **Fragment shader:** subrutina `fCalcularColor` con dos implementaciones: `colorAlambre` (rojo) y `colorSolido` (color difuso del material).

## Decisiones de diseño

- **Subrutinas en lugar de condicionales:** el modo se elige desde C++ antes de
  dibujar, y el shader no tiene ningún `if`.
- **La subrutina se selecciona en cada frame,** justo después de `usar()`, porque
  `glUseProgram` borra la selección anterior.
- **Se comprueba que las subrutinas existen al cargar el shader,** no al dibujar. Si
  faltan, se lanza una excepción, se conserva el shader anterior y el error aparece
  en la ventana de mensajes. Así `refrescar` nunca lanza una excepción en cada frame.
- **El `Renderer` decide el modo:** según él, configura a la vez `glPolygonMode` y la
  subrutina. La GUI solo le avisa del cambio.
- **Cada `Modelo` guarda su propio `Material` por valor,** así que se pueden editar
  de forma independiente. Al ser una clase aparte, compartirlos entre modelos sería
  fácil de añadir más adelante. El material se incluye en el constructor y en la
  asignación por movimiento de `Modelo`, para no perderlo al mover o eliminar modelos.
- **La GUI edita una copia del material** y se la devuelve al `Renderer`, sin tocar
  nunca el `Modelo`.
- **Solo se envía al shader el color difuso,** que es lo único que se usa por ahora.
  El resto del material se guarda, pero se usará cuando haya luces.
- **En modo plano, el triángulo pierde su degradado** de colores por vértice, porque
  se usa el color difuso de su material.
- **Los únicos mensajes por consola** son los de los errores de arranque y el del
  cierre de la aplicación, porque en esos momentos la GUI no existe.

## Manual de usuario

1. **Shader:** en la ventana "Shader Program", escribe el nombre base de los shaders
   (por ejemplo `pag03`) y pulsa "Load".
2. **Modelos:** en la ventana "Models":
  - "Add triangle" añade un triángulo.
  - "Load OBJ..." abre el selector de archivos: elige un `.obj` de la carpeta `modelos` y pulsa "ok".
  - "Display mode" cambia entre alambre ("Wireframe") y sólido ("Solid").
  - Haz clic en un modelo de la lista para seleccionarlo, y "Delete selected" lo
    elimina.
3. **Transformaciones:** con un modelo seleccionado, la ventana "Transform" permite
   trasladarlo, rotarlo y escalarlo.
4. **Material:** con un modelo seleccionado, la ventana "Material" permite cambiar
   sus colores ambiente, difuso y especular y el exponente especular. De momento,
   solo el color difuso es visible, y solo en modo sólido.
5. **Cámara:** elige el movimiento en el desplegable de la ventana "Camera" y mueve
   la cámara con sus botones, con las flechas del teclado o arrastrando con el
   botón izquierdo del ratón sobre la escena.
6. **Fondo:** la ventana "Fondo" tiene un selector de color, y la rueda del ratón
   también cambia el color de fondo.
7. **Mensajes:** la ventana "Mensajes" muestra los eventos y los errores. La tecla
   Esc cierra la aplicación.


# Práctica 8: Lucía Cano Cubillo

En esta práctica se han añadido luces a la escena: ambiente, puntual, direccional y foco. Cada una se calcula en el fragment shader con una subrutina y, como puede haber varias luces a la vez, la imagen se dibuja en varias pasadas (una por luz) que se suman con *blending*. Además, la ventana "Lights" permite crear y editar las luces desde la interfaz.

![Diagrama UML](img/pag08.svg)

## Cambios realizados

- **Nueva clase `PAG::Luz`:** representa una luz de cualquier tipo. Guarda el tipo, los colores (ambiente, difuso y especular), la posición, dirección, apertura del cono y exponente en los bordes suaves. Cada tipo de luz usa solo los atributos necesarios.
- **Nuevo enum `TipoLuz`:** `Ambiente`, `Puntual`, `Direccional` y `Foco`.
- **`PAG::Modelo`:** ahora guarda las **normales** de cada vértice en un VBO de normales en lugar de los colores por vértice, porque la iluminación necesita saber hacia dónde mira cada superficie.
- **`PAG::ShaderProgram`:** nuevas versiones de `setUniform` para `mat3` (matriz de normales) y `float` (apertura, exponentes).
- **`PAG::Renderer`:**
    - Guarda un `std::vector<Luz>` con las luces de la escena y métodos para añadir, consultar, modificar y eliminar luces (`anadirLuz`, `getLuz`, `setLuz`, `eliminarLuz`).
    - `aplicarLuz` elige la subrutina del shader según el tipo de luz y le envía sus datos.
    - `dibujarModelos` contiene el bucle que dibuja todos los modelos. Se separó de `refrescar` para poder repetirlo en cada pasada.
    - `refrescar` hace el renderizado multipasada: una pasada por luz.
    - Ahora se envían al shader todas las propiedades del material (ambiente, difuso, especular y exponente), la matriz de modelado y visión y la matriz de normales.
- **`PAG::GUI`:** nueva ventana "Lights" para añadir, seleccionar, borrar y editar luces.
- **Fragment shader:** nuevas implementaciones de la subrutina `fCalcularColor`: `luzAmbiente`, `luzPuntual`, `luzDireccional` y `luzFoco`.
- **`main.cpp`:** la aplicación arranca sin luces.


Un material refleja la luz de dos formas distintas, y cada luz tiene un color para cada una:

- **Reflexión difusa:** es el color "de base" de la superficie, el aspecto mate. Depende de la **normal** y de la **dirección de la luz**: las zonas que miran hacia la luz se ven más claras y las que miran hacia otro lado, más oscuras. No depende de dónde esté la cámara. Se calcula con el color difuso de la luz (`Id`) y el del material (`Kd`).
- **Reflexión especular:** es el brillo, el reflejo de la luz. Depende de la normal, de la luz **y de la posición de la cámara**: el brillo se desplaza al mover la cámara. El exponente del material (*Shininess*) controla lo concentrado que es. Se calcula con el color especular de la luz (`Is`) y el del material (`Ks`).
  Qué usa cada tipo de luz:

| Tipo | Qué es (ejemplo real) | Parámetros que usa |
|------|-----------------------|--------------------|
| Ambiente | Luz que rebota por todas partes y llega a todo por igual | Color ambiente (`Ia`) |
| Puntual | Una bombilla: sale de un punto en todas direcciones | Posición, `Id`, `Is` |
| Direccional | El sol: está tan lejos que sus rayos son paralelos | Dirección, `Id`, `Is` |
| Foco | Un foco de escenario: una puntual limitada a un cono | Posición, dirección, `Id`, `Is`, apertura y exponente |

- **Luz ambiente:** el color es `Ia × Ka` (color ambiente de la luz por el del material). No depende de la normal ni de la dirección, así que se ve igual en todo el modelo.
- **Luz puntual:** el vector hacia la luz se calcula en cada fragmento, restando su posición a la de la luz. Por eso el brillo cambia por la superficie y sigue a la luz.
- **Luz direccional:** el vector hacia la luz es el mismo en todos los puntos (la dirección, invertida). Se define **desde la luz hacia la escena**.
- **Foco:** se calcula como la puntual y el resultado se multiplica por un factor entre 0 y 1. Se mira el ángulo entre el eje del cono y el vector de la luz al fragmento. Fuera del cono el factor es 0. Dentro, vale `cos(ángulo)^s`, que es 1 en el eje y baja hacia los bordes, más rápido cuanto mayor sea el exponente `s` (bordes más suaves). La apertura es el ángulo entre el eje del cono y su borde.

## Renderizado multipasada

El color final de un píxel es la **suma** de lo que aporta cada luz. Para ello, en lugar de calcular todas las luces a la vez, se dibuja la escena una vez por luz y se acumulan los resultados:

1. Al arrancar se activa el *blending* (`GL_BLEND`) y se cambia la comparación del Z-buffer a "menor o igual" (`GL_LEQUAL`).
2. En cada refresco, la **primera luz** se dibuja con `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`. El resultado sustituye a lo que había en pantalla.
3. Las **demás luces** se dibujan con `glBlendFunc(GL_SRC_ALPHA, GL_ONE)`. Así el color nuevo se **suma** al que ya estaba.
   Se necesita `GL_LEQUAL` porque cada pasada dibuja los modelos exactamente a la misma profundidad que la anterior. Con la comparación por defecto (`GL_LESS`) esos fragmentos se descartarían y solo se vería la primera luz.

## Decisiones de diseño

- **Una única clase `Luz`, con un enum `TipoLuz` (`Ambiente`, `Puntual`, `Direccional`, `Foco`) que indica de qué tipo es. La clase guarda a la vez todos los atributos posibles (colores, posición, dirección, apertura y exponente), y cada tipo usa solo los que necesita. Así, al cambiar el tipo de una luz no se pierde ningún dato.
- **Subrutinas en lugar de condicionales:** el `Renderer` elige la subrutina según el tipo de luz y el shader no decide nada. El cono del foco se calcula con `step` y `max`, sin `if`.
- **Cálculos en el espacio de visión:** las luces se guardan en coordenadas del mundo y `aplicarLuz` las pasa al espacio de visión en cada pasada, para que sigan en su sitio al mover la cámara. La posición es un punto (matriz completa) y la dirección un vector (solo la parte 3x3). Las normales se transforman con la inversa de la traspuesta (`mNormal`), para que sigan siendo perpendiculares al escalar el modelo.
- **El `Renderer` coordina todo:** la GUI pide una copia de la luz con `getLuz`, la edita y la devuelve con `setLuz`, igual que con el material. Si el índice no existe, se lanza `std::out_of_range`.
- **`switch` sin `default` en `aplicarLuz`,** para que el compilador avise si se añade un tipo y no se trata.
- **Arranque sin luces,** como en la demo de clase: sin luces no hay pasadas y el modelo sólido no se dibuja. El modo alambre no depende de las luces.
- **La luz ambiente es una luz más:** se suma como las demás. Sin ella, las zonas sin luz directa quedan negras. Si la suma supera 1 en un canal, el color se satura a blanco.
- **Coste:** se dibuja la escena una vez por luz, por lo que el trabajo crece con el número de luces.

## Instrucciones de uso

1. Pulsa "Load" en la ventana "Shader Program" para cargar los shaders. El shader program `pag03` cargará un triángulo, pero no se verá por falta de luces.
2. En la ventana **"Lights"**:
    - **Add:** los botones `Ambient`, `Point`, `Directional` y `Spot` crean una luz de ese tipo con valores por defecto. La nueva luz queda seleccionada.
    - **Lista:** haz clic en una luz para seleccionarla ("Light 1 (Point)", etc.).
    - **Delete selected light:** elimina la luz seleccionada.
    - **Type:** cambia el tipo de la luz seleccionada sin perder sus datos.
    - **Parámetros:** solo aparecen los que usa el tipo elegido.
      | Control | Qué hace | Se usa en |
      |---------|----------|-----------|
      | Ambient color | Color de la luz ambiente | Ambiente |
      | Diffuse | Color para la reflexión difusa | Puntual, direccional y foco |
      | Specular | Color para la reflexión especular (brillos) | Puntual, direccional y foco |
      | Position | Posición de la luz en la escena (arrastra para cambiarla) | Puntual y foco |
      | Direction | Hacia dónde apunta la luz, desde la luz hacia la escena | Direccional y foco |
      | Aperture | Ángulo del cono, entre 1 y 90 grados | Foco |
      | Exponent | Suavidad de los bordes del cono, entre 0 y 128 | Foco |
3. Añade un modelo desde la ventana "Models" ("Add triangle" o "Load OBJ...").
4. Puedes añadir varias luces a la vez: sus efectos se suman. Con una luz ambiente y otra de otro tipo, las zonas sin luz directa dejan de verse negras.
5. **Para probar el foco:** colócalo con "Position" y apúntalo con "Direction" hacia el modelo, que está en el origen. 
6. El resto de ventanas (material, transformaciones, cámara, fondo y mensajes) funcionan como en las prácticas anteriores. El color difuso, ambiente y especular del material y su *Shininess* ya se ven reflejados al usar luces.


# Práctica 9 - Lucía Cano Cubillo

En esta práctica se han añadido texturas: la aplicación carga imágenes PNG, las guarda en una biblioteca y las aplica a los modelos en un nuevo modo de visualización ("Textured").

![Diagrama UML](img/pag09.svg)

## Cambios realizados

- **Nueva clase `PAG::Textura`:** carga un PNG con LodePNG, lo voltea, crea la textura OpenGL con sus parámetros y mipmaps, y la libera en el destructor.
- **`PAG::Material`:** nuevo atributo `_indiceTextura`, la posición de su textura en la biblioteca (-1 = sin textura).
- **`PAG::Modelo`:** guarda las coordenadas de textura de cada vértice en un VBO propio (atributo 2). Si el OBJ no las trae, se rellenan con (0, 0).
- **`PAG::ShaderProgram`:** gestiona varias subrutinas a la vez y tiene un `setUniform` para enteros.
- **`PAG::Renderer`:** guarda la biblioteca de texturas y, al dibujar cada modelo, activa su textura y elige el color base.
- **`ModoVisualizacion`:** nuevo valor `Textura`.
- **`PAG::GUI`:** "Display mode" con tres opciones y nueva ventana "Textures".
- **Shaders:** el vertex shader pasa las coordenadas de textura al fragment shader, que tiene una nueva subrutina `fElegirColor` (`colorMaterial` / `colorTextura`).
- **`main.cpp`:** la aplicación arranca sin modelos. El triángulo inicial se crea una sola vez, al cargar el primer shader.

## Decisiones de diseño

- **Dos subrutinas en el shader, sin `if`:** `uColorBase` elige el color base (material o textura) y `uMetodoColorElegido` calcula el color final (alambre, sólido o luz) a partir de él.
- **Varias subrutinas a la vez:** `glUniformSubroutinesuiv` necesita los índices de todas en una sola llamada. `ShaderProgram` guarda un vector con la elección de cada una, actualiza solo su posición y envía el vector completo. Al crear el programa se inicializa con implementaciones compatibles.
- **El material guarda un índice, no la textura:** varios modelos pueden compartir una textura sin duplicarla en la GPU.
- **`Textura` no se copia, solo se mueve,** igual que `Modelo`, para no liberarla dos veces. Si el PNG no carga, el constructor lanza una excepción y no se añade nada.
- **Parámetros de la textura:** `GL_LINEAR` al ampliar, `GL_LINEAR_MIPMAP_LINEAR` al reducir y `GL_CLAMP_TO_EDGE` fuera de [0, 1]. Con `GL_REPEAT`, algunos modelos descargados mostraban la textura repetida.
- **Solo se usa la textura en modo `Textured`** y si el modelo tiene una asignada. Si no, se ve el color del material.
- **La luz ambiente no usa la textura** (sigue siendo `Ka × Ia`), para no cambiar el aspecto de los modelos sin textura.
- **Una textura por modelo:** los modelos con varios materiales solo se ven bien en las partes que usan la textura asignada.
- **Los errores se muestran solo desde `GUI`,** en la ventana "Mensajes".

## Instrucciones de uso

1. Pulsa "Load" en "Shader Program" (`pag03`) y añade una luz en "Lights". Sin luces no se ve nada.
2. En "Textures", pulsa "Load PNG..." y elige un `.png`.
3. Selecciona un modelo en "Models" y elige su textura en el desplegable "Texture" (o "None" para quitarla).
4. En "Models", cambia "Display mode" a `Textured`.

**Nota:** solo se admiten PNG, y el modelo debe tener coordenadas de textura; si no, se ve de un solo color.

## Nota sobre dependencias

LodePNG (`lodepng.cpp` y `lodepng.h`) se incluye en el repositorio. La carpeta `texturas` se copia al directorio de ejecución, igual que `modelos`.