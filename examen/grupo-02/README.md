# grupo-02

<p align="center">
  <img src="./animaciones/figuras.gif" alt="figuras" />
</p>

<h1 align="center">Lenguaje que existe solo cuando nos encontramos</h1>

## Integrantes y roles
+ ***Antonia Loch*** @antoloch

    Participó en todas las etapas del proyecto: desde la idea y el diseño, hasta el montaje y las pruebas finales. Estuvo a cargo del diseño y construcción de la carcasa, y apoyó el desarrollo del código y la resolución de problemas durante todo el proceso.
    
+ ***Anais Marschhausen*** @anaisbmg

    Participó en todas las etapas del proyecto: desde la idea y el diseño, hasta el montaje y las pruebas finales. Estuvo a cargo del diseño y construcción de la carcasa, y apoyó el desarrollo del código y la resolución de problemas durante todo el proceso.
    
+ ***Carla Nuñez*** @ccarlabelenn

    Participó en todas las etapas del proyecto: desde la idea y el diseño, hasta el montaje y las pruebas finales. Lideró el desarrollo del código y la resolución de problemas técnicos, además de colaborar en la carcasa y el armado del proyecto. 
      
+ ***Hugo Montoya*** @hugomontoya

    Colaboración inicial: conversación del proyecto y esquemático

## Descripción conceptual del proyecto

Hoy en día vivimos hiperconectados, pero cada vez tenemos menos momentos de encuentro real, nos estamos olvidando de cómo empezar una charla con un desconocido. Este proyecto busca volver a lo básico, conectar antes de las palabras, a través de los gestos y la escucha. Acá, los botones y los sonidos funcionan como un lenguaje previo al habla, un espacio de prueba donde la máquina no guarda memoria, pero lo que queda es el cambio en las personas.

La propuesta consiste en dos objetos separados, por una parte tenemos un teclado con cuatro botones con sonido digital y en el otro lado tenemos un micrófono con sonido humano, que invita a dos personas a interactuar usando distintos sonidos y de distintas formas. Cuando se juntan que logran armar una melodía que nadie podría hacer por su cuenta. Al mezclarse ambos sonidos, el sistema los transforma en vivo en una figura visual única e irrepetible, que es el reflejo exacto de ese encuentro.

La idea es poner el foco en ese primer contacto humano, usando la tecnología solo como una excusa para acercarnos. Es una experiencia que te obliga a colaborar: no se puede completar en soledad y el resultado solo existe si los dos participan. En una época donde todo se graba, se archiva y se sube a las redes, proponemos una pequeña rebeldía, **una tecnología con amnesia**. Al no quedar ningún registro, lo que pasa ahí es totalmente privado y pasajero. Ese instante les pertenece solo a esas dos personas, convirtiendo un momento fugaz en el inicio de un vínculo real.

## Descripción técnica del proyecto

## Descripción del proceso de desarrollo

## Diagramas de flujo

## Bajada de la visualización

La visualización final está compuesta por cuatro figuras, de un color representante del grupo, cada una con su propio color y forma. Ninguna es igual a otra, pero todas componen el proyecto. Esa es la lógica de todo el proyecto, así como un sonido digital y una voz humana forman algo que no podría haber creado por separado, estas cuatro figuras conviven y construyen una visualización.

Decidimos que cada figura representa a un integrante del equipo. Somos cuatro personas distintas, durante el desarrollo del proyecto, compartimos frustraciones, tomamos decisiones y nos hicimos cargo de los errores juntos. Al igual que en referentes como Patatap, donde cada tecla tiene su propia animación y sonido, aquí cada una aporta su propia voz a un resultado colectivo.

Nuestro proyecto trabaja bajo la amnesia de cómo las figuras aparecen y desaparecen sin dejar registro. Pero al terminar este trabajo, quedaron los lazos que creamos entre nosotros, lo que esperamos que pase con las personas que interactúen con la instalación, es la prueba viviente que el proyecto cumple lo que propone.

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
la máquina no reaccionara 
//así queda claro que la experiencia no se puede completar sola 
```
**Intervenir** 

```cpp
Presionar botones de A (a1, a2, a3, a4)
Hablar en el micrófono 

Si se presiona un botón de a
Se reproducirá un sonido digital predeterminado
    
Si se habla por el micrófono
Se reproducirá el sonido humano

//cada botón tiene un sonido predeterminado dentro del rango
//el micrófono capta la intensidad de la voz de la persona 
//así se genera nuevas características para la visualización en común
```

**Dualidad** 

```cpp
Si A da sonido y el micrófono da sonido al mismo tiempo
se reproduce el sonido A con las caracteristicas del micrófono
generando una nueva visualización

Se transmite el sonido por el parlante

//ninguna persona podría haber creado esta vizualización por separado
```
**Visualizar**

```cpp
Los sonidos generados se proyectan en forma de figuras de las características entregadas


//la figura cambia según el sonido de los botones y la intensidad del micrófono
//Así la figura creada es única y representa el encuentro de las dos personas
//Figura de botones y el micrófono fusionadas
```
**Unión**

```cpp
Si las personas dejan de pulsar o de hablar
se detiene el sonido

//no se guarda nada, lo que ocurrió solo le pertenece a las personas de ese instante
//lo que se deja ir, se va, pero antes se convierte en una relación e interacción nueva
//cada figura es distinta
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

El proyecto 3 fue nuestro gran avance de propuesta y nos dio un primer paso para el trabajo final.

Después de eso, buscamos referentes y trabajamos en mejorar la idea del proyecto. Durante las clases avanzamos con lluvias de ideas sobre lo que se podría lograr y las cosas que había que descartar. También empezamos el código de a poco.

En la semana de avances nos enfocamos en la compra de los materiales que necesitábamos y armamos el Excel. Luego volvimos al código y comenzamos el README.

El domingo 06-12-2026 logramos que todo funcionara: las conexiones, el código y el proyecto en general, y ya teníamos los modelados de las partes de la carcasa. Los días previos al examen nos enfocamos en terminar el README con lo que nos faltaba.

## Uso de ia
*Declaración de uso de ia: dónde y cómo la usaron, incluir conversaciones, mostrar prompts, resultados

## Aprendizajes 
- **Tolerancia a la frustración** aprendimos que no todo salió o saldrá como lo planeamos, y que en el avance, debemos ir resolviendo sobre la marcha, si nos dejábamos llevar por la frustración no hubiéramos podido sacar el proyecto adelante, tanto para este o para la vida

- **Toma de decisiones** entendemos como influye la necesidad y capacidad de priorizar, al priorizar ganamos tiempo para concentramos en lo que humanamente consideramos más importante 

- **Responsabilidad** debemos y aprendimos a hacernos cargo de nuestras decisiones y también que cada una de estas puede repercutir en el equipo

***Equivocarse o fallar esta bien y este es parte del proceso***

## Dificultades 
- Durante los primeros días del proyecto, **la Raspberry no encendía**. Nos preocupamos porque pensamos que la habíamos echado a perder, así que compramos otro cable para conectarla, pero ese no era el problema. Después de investigar, creímos que el led debía estar siempre encendido, pero no era así, y además el computador la detectaba sin problemas. Aprendimos que conviene probar primero antes de volvernos locas buscando una solución. 

- Teníamos en mente y grabamos unas **notas de guitarra**, al presentarlas, decidimos que no era lo que realmente queríamos para nuestro proyecto, así que buscamos y preguntamos cómo podríamos generar melodías propias, así Aaron Montoya nos habló sobre patatap y garageband, así fuimos  probando distintos sonidos propios desde garageband y patatap nos ayudó abrir un poco más la mente sobre las figuras

- Cerca del exámen, nuestro código ya funcionaba, pero **necesitábamos conectarlo con los audios** que habíamos realizado. El audio se escuchaba muy saturado y no se escuchaba la melodía que habíamos grabado. Fue difícil, porque no sabíamos cuál era el problema, así que decidimos ordenarlo y volver a revisarlo con la mente fresca. Finalmente, según nosotras, el problema era que el sistema transmitía demasiados sonidos y demasiada información, ya que la voz tiene matices y no es un sonido continuo. Lo simplificamos para que solo detecte si hay voz o no, junto a la intensidad, y ese fue el último cambio que le hicimos al proyecto. Esta experiencia nos enseñó a que, cuando algo no está saliendo bien, tenemos que hacernos cargo, por muy encima de la fecha de entrega que estemos.


## Referentes
<p align="center">
  <img src="imagenes/benlaposky.png" alt="benlaposky" width="400">
</p>

[Ben Laposky](https://computer-arts-society.com/casarchive/computerartsthesis/index115.html) en 1950, es un generador de ondas con una cámara, el cual Laposky manipulaba las ondas, creando abstracciones electronicas. Lo tomamos como referente ya que fue uno de los primeros casos de electrónica analógica.

<p align="center">
  <img src="imagenes/colloquyofmobiles.png" alt="colloquyofmobiles" width="400">
</p>

[Colloquy of Mobiles, Gordon Pask](https://zkm.de/en/artworks/the-colloquy-of-mobiles) en 1968, comunicación entre luz y sonido, que se satisfacen entre sí, hablando entre ellas y con las personas de alrededor.

<p align="center">
  <img src="imagenes/sam.png" alt="sam" width="400">
</p>

[SAM, Edward Ihnnatowicz](https://laboralcentrodearte.org/es/obras-y-proyectos/sam-sound-activated-mobile-1968/) en 1968, escultura que vela y espera un intercambio, generando un movimiento de la escultura con luces dependiendo de las voces de las personas al rededor.

<p align="center">
  <img src="imagenes/homage.png" alt="homage" width="400">
</p>

[Homage to New York, Jean Tinguely](https://smarthistory.org/tinguely-homage-new-york/) en 1960, es una máquina que nos habla y se refleja perfectamente la autodestrucción, o llevado a nuestro proyecto a la amnesia, consiste en una máquina que se autodestruye. 

<p align="center">
  <img src="imagenes/tenori.png" alt="tenori" width="400">
</p>

[Tenori-on, Toshio Iwai](https://proyectoidis.org/tenori-on/) en 2005, matriz led donde cada luz es una nota, que contiene colores planos acompañado de unas formas simples, accesible para todas personas.

[Wellenwanne, Carsten Nicolai](https://vimeo.com/48454665?su_via=got&signup=true) en 2001/2003/2008, son frecuencias que generan ondas visibles proyectadas en el agua, en una instalación, con luz y agua, con una estética minimalista y milimétrica.

[Patatap, Jono Brandel](https://patatap.com/) en 2012, cada tecla es un sonido y una animación, la cual tiene sonidos predeterminados que van generando una visualización web.

## bibliografía

- Computer Arts Society. (2009). *Ben Laposky’s Oscillons* (obra original de 1950). https://computer-arts-society.com/casarchive/computerartsthesis/index115.html

- Folland, T. (2020, 12 de octubre). *Jean Tinguely, Homage to New York*. Smarthistory. https://smarthistory.org/tinguely-homage-new-york/

- LABoral Centro de Arte y Creación Industrial. (s. f.). *SAM (Sound-Activated Mobile)* (1968). https://laboralcentrodearte.org/es/obras-y-proyectos/sam-sound-activated-mobile-1968/

- Nicolai, C. (s. f.). *Wellenwanne* (2001–2008) [Instalación]. Vimeo. https://vimeo.com/48454665

- Brandel, J., & Lullatone. (2014). *Patatap: A portable animation and sound kit* [Instrumento audiovisual interactivo]. https://patatap.com/

- Rosen, M. (s. f.). *The Colloquy of Mobiles* (1967–1968). ZKM | Center for Art and Media. https://zkm.de/en/artworks/the-colloquy-of-mobiles

- Trilnick, C. (2005, 23 de mayo). *Tenori-on*. IDIS. https://proyectoidis.org/tenori-on/



