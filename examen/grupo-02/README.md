# grupo-02

<h1 align="center">Lenguaje que existe solo cuando nos encontramos</h1>

<p align="center">
  <img src="./animaciones/figuras.gif" alt="figuras" />
</p>

## Integrantes y roles
+ ***Antonia Loch*** @antoloch
+ ***Anais Marschhausen*** @anaisbmg
+ ***Carla Nuñez*** @ccarlabelenn
+ ***Hugo Montoya*** @hugomontoya

## Descripción conceptual del proyecto

Hoy en día vivimos hiperconectados, pero cada vez tenemos menos momentos de encuentro real, nos estamos olvidando de cómo empezar una charla con un desconocido. Este proyecto busca volver a lo básico, conectar antes de las palabras, a través de los gestos y la escucha. Acá, los botones y los sonidos funcionan como un lenguaje previo al habla, un espacio de prueba donde la máquina no guarda memoria, pero lo que queda es el cambio en las personas.

La propuesta consiste en dos objetos separados, por una parte tenemos un teclado con cuatro botones con sonido digital y en el otro lado tenemos un micrófono con sonido humano, que invita a dos personas a interactuar usando distintos sonidos y de distintas formas. Cuando se juntan que logran armar una melodía que nadie podría hacer por su cuenta. Al mezclarse ambos sonidos, el sistema los transforma en vivo en una figura visual única e irrepetible, que es el reflejo exacto de ese encuentro.

La idea es poner el foco en ese primer contacto humano, usando la tecnología solo como una excusa para acercarnos. Es una experiencia que te obliga a colaborar: no se puede completar en soledad y el resultado solo existe si los dos participan. En una época donde todo se graba, se archiva y se sube a las redes, proponemos una pequeña rebeldía, **una tecnología con amnesia**. Al no quedar ningún registro, lo que pasa ahí es totalmente privado y pasajero. Ese instante les pertenece solo a esas dos personas, convirtiendo un momento fugaz en el inicio de un vínculo real.

## Descripción técnica del proyecto

## Descripción del proceso de desarrollo

## Diagramas de flujo

## Pseudocódigo

**Inicio**

```cpp
disponible proyector
disponible parlante
disponible botón A1, A2, A3 y A4
//sonido digital
disponible micrófono
//sonido humano

//mínimo y máximo de 2 personas
//no existe memoria, no se guarda el sonido

estado = activo
```
**Intervenir**

```cpp
cada persona se ubica frente a un objeto

//las personas deben conversar y decidir juntas qué boton pulsar y que decir en el micrófono  
//generando una interacción humana, con la máquina como medio

Si solo hay una persona participando
Se podrán presionar uno de los botones o hablar por el micrófono y se verán la visualización pero no se podrá reproducir el sonido
//así queda claro que la experiencia no se puede completar sola ya que no existe el sonido de la experiencia
```
**Intervenir** 

```cpp
Presionar botones de A (a1, a2, a3, a4)
Hablar en el micrófono 

Si se presiona un botón de a
Se reproducirá un sonido digital predeterminado
    
Si se hablar por el micrófono
Se reproducirá el sonido humano

//cada botón tiene un sonido predeterminado dentro del rango
//el micrófono se reproducirá distorsionado y existirá tres niveles dentro del rango
//así se genera nuevas características para el sonido en común
```

**Par** 

```cpp
Para poder intervenir y ser parte de este proyecto 
dos personas deben estar en cada parte del proyecto 

si solo una participa, se podrá ver la visualización pero no se reproducirá el sonido 
//solo si hay dos personas participando
el sonido acompaña la visualización en el encuentro 
```

**Dualidad** 

```cpp
Si A da sonido y el micrófono da sonido al mismo tiempo
se fusiona sonido A con sonido del micrófono
generando un nuevo sonido 

Se transmite el nuevo sonido al parlante

//ninguna persona podría haber creado este sonido por separado
```
**Visualizar**

```cpp
Los sonidos generados se proyectan en forma de oscilador en la figura de las vibraciones


//la figura cambia según el sonido creado de los botones y el micrófono
//Así la figura creada es única y representa el encuentro de las dos personas
//Figura de botones y el micrófono fusionadas, como también el sonido
```
**Unión**

```cpp
Si las personas dejan de pulsar o de hablar
se detiene el sonido

//no se guarda nada, lo que ocurrió solo le pertenece a las personas de ese instante
//lo que se deja ir, se va, pero antes se convierte en una relación e interacción nueva
//cada figura es distinta e irrepetible
```

## Esquemático  

## Lista de materiales
(incluir lo conseguido prestado o de laboratorio de interacción digital)
(boletas)
| Material | Proveedor | Precio unitario | Enlace | Cantidad grupo-02 | Cantidad total | Precio total |  
|---|---|---:|---|---:|---:|---:|
| raspberry pi pico 2w | MCI Electronics | $14.990 | [Comprar](https://mcielectronics.cl/shop/product/raspberry-pi-pico-2-w-con-headers/) | 1 | 1 | $14.990 |
| cable micro usb | Mechatronic Store | $2.190 | [Comprar](https://www.mechatronicstore.cl/cable-micro-usb-de-datos/) | 1 | 1 | $2.190 | 
| protoboard | Mechatronic Store | $3.790 | [Comprar](https://www.mechatronicstore.cl/breadboard-830-puntos-mb102/) | 4 | 4 | $15.160| 
| parlante | Afel | $3.000 | [Comprar](https://afel.cl/products/mini-parlante-altavoz-de-3w) | 1 | 1 | $3.000 | 
| boton pulsador | Afel | $100 | [Comprar](https://afel.cl/products/boton-tactil-tapa-12x12x7-3-interruptor) | 5 | 5 | $500 |
| Proyector | Mercado Libre | $35.450 | [Comprar](https://www.mercadolibre.cl/proyector-android-h300p-philco-usb-hdmi-smart-4k-compatible-con-audio-video-imagen-textos/p/MLC61688106?p) | 1 | 1 | $48.499 | 
| cables dupont macho-macho (pack 20) | Afel | $1.000 | [Comprar](https://afel.cl/products/pack-20-cables-de-conexion-macho-macho) | 1 | 1 | $1.000 | 
| cables dupont macho-hembra (pack 20) | Afel | $1.000 | [Comprar](https://afel.cl/products/pack-20-cables-de-conexion-macho-hembra) | 1 | 1 | $1.000 |
| cables dupont hembra-hembra (pack 20) | Afel | $1.000 | [Comprar](https://afel.cl/products/pack-20-cables-de-conexion-hembra-hembra) | 1 | 1 | $1.000 | 
| cables caiman a dupont macho (kit 10) | Afel | $2.500 | [Comprar](https://afel.cl/products/kit-10-cables-caiman-a-dupont-macho) | 1 | 1 | $2.500| 
| micrófono MAX4466 | Afel | $2.990 | [Comprar](https://afel.cl/products/modulo-microfono-amplificador-max4466) | 1 | 1 | $2.990 | 
| acrílico | Sodimac | $15.000 | [Comprar](https://norglas.cl/?srsltid=AY6E962ENhAJjkmaPLsx7MtpS95zZKCVaiMqpRLO8RY6cOnRgUGE66eT) | 1 | 1 | $15.000|
| Amplificador PAM8403 3w x 2 con Potenciometro | Afel | $2.500 | [Comprar](https://afel.cl/products/amplificador-pam8403-3w-x-2-con-potenciometro/) | 1 | 1 | $2.500 |
| Impresión 3D para soporte Láser | LID - UDP | — | — | — | — | $0 |

 total: $110.329 

 ## Origen de los materiales

- **Raspberry Pi Pico 2 W:** prestada por el LID.
- **Cable micro USB:** comprado por el grupo.
- **Protoboards:** aportadas por cada integrante del grupo.
- **Parlante:** aportado por el grupo.
- **Botones pulsadores:** comprados por el grupo.
- **Proyector:** prestado gracias a Renata Arévalo.
- **Cables:** comprados por el grupo.
  - Pack de 20 cables dupont macho-macho
  - Pack de 20 cables dupont macho-hembra
  - Pack de 20 cables dupont hembra-hembra
  - Kit de 10 cables caimán a dupont macho
- **Micrófono MAX4466:** comprado por el grupo.
- **Acrílico:** comprado por Camila Ramírez.
- **Amplificador PAM8403:** comprado por el grupo.
- **Impresión 3D del soporte láser:** realizada gracias al LID.

## Horas de trabajo

## Uso de ia
*Declaración de uso de ia: dónde y cómo la usaron, incluir conversaciones, mostrar prompts, resultados

## 3 aprendizajes 
**Tolerancia a la frustración** aprendimos que no todo salió o saldrá como lo planeamos, y que en el avance, debemos ir resolviendo sobre la marcha, si nos dejábamos llevar por la frustración no hubiéramos podido sacar el proyecto adelante, tanto para este o para la vida

**Toma de decisiones** entendemos como influye la necesidad y capacidad de priorizar, al priorizar ganamos tiempo para concentramos en lo que humanamente consideramos más importante 

**Responsabilidad** debemos y aprendimos a hacernos cargo de nuestras decisiones y también que cada una de estas puede repercutir en el equipo

**Equivocarse o fallar esta bien y este es parte del proceso**


## 3 dificultades 
*encontradas, y cómo se resolvieron
*que parte debería ser humano y que parte ia

## Referentes
[Ben Laposky](https://computer-arts-society.com/casarchive/computerartsthesis/index115.html) en 1950, es un generador de ondas con una cámara, el cual Laposky manipulaba las ondas, creando abstracciones electronicas. Lo tomamos como referente ya que fue uno de los primeros casos de electrónica analógica.

[Wellenwanne, Carsten Nicolai](https://vimeo.com/48454665?su_via=got&signup=true) en 2001/2003/2008, son frecuencias que generan ondas visibles proyectadas en el agua, en una instalación, con luz y agua, con una estética minimalista y milimétrica.

[Colloquy of Mobiles, Gordon Pask](https://zkm.de/en/artworks/the-colloquy-of-mobiles) en 1968, comunicación entre luz y sonido, que se satisfacen entre sí, hablando entre ellas y con las personas de alrededor.

[SAM, Edward Ihnnatowicz](https://laboralcentrodearte.org/es/obras-y-proyectos/sam-sound-activated-mobile-1968/) en 1968, escultura que vela y espera un intercambio, generando un movimiento de la escultura con luces dependiendo de las voces de las personas al rededor.

[Homage to New York, Jean Tinguely](https://smarthistory.org/tinguely-homage-new-york/) en 1960, es una máquina que nos habla y se refleja perfectamente la autodestrucción, o llevado a nuestro proyecto a la amnesia, consiste en una máquina que se autodestruye. 

[Patatap, Jono Brandel](https://patatap.com/) en 2012, cada tecla es un sonido y una animación, la cual tiene sonidos predeterminados que van generando una visualización web.

[Tenori-on, Toshio Iwai](https://proyectoidis.org/tenori-on/) en 2005, matriz led donde cada luz es una nota, que contiene colores planos acompañado de unas formas simples, accesible para todas personas.


## bibliografía
*en apa
