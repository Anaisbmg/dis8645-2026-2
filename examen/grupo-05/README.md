# Te escucho sonar, Santiago

**Realizado por:**  
*Francisca Jesús Palma Cuevas (frannciscapalma)*&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;
*Nicolás Elías Valdés Greve (nicolasvaldesgreve)*&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;
*Santiago Cifuentes Vélez (santiagocifuvelez)*&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;
*Tomás Antonio Catrileo Curihual (tomascatri)*&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;

### Decisiones  de diseño

| Criterios | Descargables |
|---|---|
| Alimentación por USB (5 V) y lógica de 3.3 V | [croquis-mapa-de-santiago.dxf](https://github.com/santiagocifuvelez/dis8645-2026-2/blob/main/examen/grupo-05/descargables/croquis-mapa-de-santiago.dxf) |
| Fuente abierta | |
| Bajo licencia del MIT | |
| Lenguaje C++ | |
| Artesanal | |

---

# Descripción técnica del proyecto

Te escucho sonar Santiago es un sampler físico tangible que permite recorrer acústicamente cuatro trayectos en los medios de transporte más comunes para les estudiantes universitaries (metro, micro, colectivo y bicicleta). Los cuatro parten desde la casa de cada integrante del grupo en la ciudad de Santiago de Chile y llegan al mismo lugar: el barrio universitario, específicamente la Universidad Diego Portales (República). Son cuatro caminos distintos que llegan a un mismo punto.

## ¿Cómo funciona este mapa sonoro?

El instrumento es un mapa abstraído de Santiago de Chile hecho de cobre, con 4 líneas que representan el trayecto de cada integrante (metro, micro, colectivo y bicicleta). Cada línea tiene 5 puntos de contacto, y cada punto tiene un sonido grabado de ese tramo del viaje. Las cuatro líneas llegan a un punto general, **República**, que tiene su propia grabación. En total son 21 sonidos pregrabados, guardados en una tarjeta microSD.

**Todos los sonidos se activan solamente cuando se pone el dedo sobre el cobre.** Si nadie toca el mapa, el instrumento permanece en silencio.

| LED de 5 mm: LEDs blancas para los recorridos, más dos LEDs verdes para sensores | 6 | $100 | [MechatronicStore](https://www.mechatronicstore.cl/led-alto-brillo-5mm-colores/) |

## Paso a paso

1. **Encender.** Al mover el switch a ON, la Raspberry Pi Pico 2 W prepara los dos sensores MPR121 y el DFPlayer Mini. El audio queda detenido y los LEDs apagados.
2. **Tocar.** La persona toca con el dedo un punto de cobre, ya sea de una línea o el punto República.
3. **Detectar el punto.** Cada punto de cobre está conectado a un electrodo de un sensor táctil capacitivo MPR121. Funciona como la pantalla táctil de un celular: el cuerpo de la persona cambia la carga eléctrica del cobre, y el sensor detecta ese cambio. Cada MPR121 tiene 12 electrodos, y usamos dos módulos (24 electrodos, de los cuales ocupamos 21). Los módulos se conectan a la Pico por I²C, cada uno en su propio bus, y le informan qué electrodos están siendo tocados. Cada electrodo corresponde a una pista. La sensibilidad se ajusta con dos umbrales en el código: 60 para detectar el toque y 20 para detectar que se soltó.
4. **Reproducir.** La Pico identifica la pista (1 a 21) y le ordena al módulo DFPlayer Mini reproducirla. El DFPlayer lee el audio desde la microSD y lo reproduce por el parlante. Se enciende el LED del recorrido tocado y, al tocar República, se encienden los cuatro.
5. **Mantener, deslizar o soltar.** Mientras el dedo siga en el punto, el sonido se repite en bucle. Si se desliza el dedo a otro punto, el sonido cambia. Al soltar todos los puntos, el audio se detiene y vuelve el silencio.
6. **Varios puntos a la vez.** Si se tocan dos o más puntos, suena el último que se tocó. Si se suelta, vuelve el más reciente de los que siguen tocados.
7. **Volumen.** La perilla regula el volumen de los sonidos tranquilos. Los sonidos clasificados como ruidosos y República tienen un volumen fijo que la perilla no modifica.

## Reglas del instrumento

- **Un solo sonido a la vez.** El instrumento no mezcla audios. Si se tocan varios puntos, suena el último tocado.
- **La perilla solo baja los sonidos tranquilos.** Con los ruidosos no tiene efecto, como tampoco puede bajar la ciudad quien viaja en ella.
- **El silencio es el estado de reposo.** Nada suena sin contacto del dedo.

**A manera de resumen:**

1. El instrumento se compone de 4 líneas de cobre que representan el recorrido de cada integrante, con 5 puntos cada una, y un punto general, República.
2. Hay 21 sonidos pregrabados (4 líneas × 5 puntos + República), en coherencia con el transporte escogido.
3. Los sonidos se clasifican en **tranquilos** y **ruidosos**.
4. El cobre transmite el tacto del dedo a dos sensores capacitivos MPR121, que le informan a la Raspberry Pi Pico 2 W qué punto se está tocando.
5. El DFPlayer Mini lee la microSD y reproduce el audio por el parlante, un sonido a la vez y en bucle mientras haya contacto.
6. **Perilla = volumen** de los sonidos tranquilos.
7. **Switch = on/off**.
8. **LEDs de retroalimentación.** Se enciende el LED del recorrido tocado, o los cuatro si se toca República.

## Reglas del instrumento

- **Un solo sonido a la vez.** El instrumento no mezcla audios.
- **La perilla solo baja los sonidos tranquilos.** Con los ruidosos no tiene efecto, como tampoco puede bajar la ciudad quien viaja en ella.
- **El silencio es el estado de reposo.** Nada suena sin contacto del dedo.

**A manera de resumen:**

1. El instrumento se compone de 4 líneas de cobre que representan el recorrido de cada integrante, con 5 puntos cada una, y un punto general, República.
2. Hay 21 sonidos pregrabados (4 líneas × 5 puntos + República), en coherencia con el transporte escogido.
3. Los sonidos se clasifican en **tranquilos** y **ruidosos**.
4. El dedo toca el cobre y la Raspberry Pi Pico 2 W identifica el punto por su voltaje, gracias a las escaleras de resistencias.
5. El DFPlayer Mini lee la microSD y reproduce el audio por el parlante, un sonido a la vez y en bucle mientras haya contacto.
6. **Perilla = volumen** de los sonidos tranquilos.
7. **Switch = on/off.** Enciende o apaga la máquina.
8. **LEDs de retroalimentación.** Cada línea tiene un LED que se enciende mientras alguien toca uno de sus puntos. Un LED verde indica que todo funciona bien y uno rojo indica un error.

---

# Descripción conceptual del proyecto

Te escucho sonar Santiago, nace desde la rutina que se crea en torno a los medios de transporte y el trazo que se vuelve hábito en nuestro día a día cuando vamos de un lugar a otro. Tanto así que solemos anticipar sonidos en nuestras cabezas para adelantarnos, como el "se inicia el cierre de puertas" o el chillido del frenazo del metro cuando comienza a detenerse y, en vez de ser incómodo, es la antítesis de la felicidad de saber que es tu turno de ir a casa. Pero esa misma costumbre tiene otra cara: lo que se repite todos los días se vuelve invisible, y terminamos aprendiendo a vivir con ruidos que nunca elegimos. Se vuelve un hábito adquirido, no elegido.

## Justicia acústica

Partiendo del concepto de *justicia acústica* de Brandon LaBelle. Según el autor, "las modulaciones de volúmenes o la intensificación de ciertas reverberaciones o transmisiones contribuyen a quién o qué se escucha y cómo, y de qué manera un oír diferente se convierte en un lugar de expresividad y lucha cultural" (LaBelle, 2021, cap. 1, p. 5, traducción propia). El volumen, entonces, no es neutro: quien puede modularlo decide qué se escucha y cómo. En la ciudad, ese volumen lo deciden otros: el tráfico, la infraestructura, la cantidad de gente y el vehículo en el que viajamos.

Nuestra experiencia de escuchar está mediada por muchos factores que a veces no podemos controlar, por ejemplo:

- **Transportarse en bici:** la persona está expuesta directamente al tráfico, los motores, las bocinas y las conversaciones.
- **Transportarse en auto:** la persona puede cerrar las ventanas y aislarse, de manera literal, del ruido exterior.

En Santiago, además, el ruido no se reparte por igual. Según el Mapa de Ruido del Gran Santiago 2023, el 31% de la población de Cerrillos está expuesta a niveles de ruido nocturno inaceptables, frente al 2% en Padre Hurtado (Ministerio del Medio Ambiente, 2024). Sin embargo, ese mapa mide el ruido del lugar donde vivimos, no el que soportamos mientras nos movemos. Por eso grabamos nuestros propios trayectos.

Desde esa idea, nos hacemos dos preguntas:

1. **Control: ¿quién puede bajar el volumen de lo que escucha?**
Quien viaja en un vagón lleno o en una micro no puede bajar el ruido de la ciudad, mientras que otras personas, en otras condiciones, a veces sí pueden alejarse de él. La desigualdad no está solo en cuánto ruido hay, sino en quién puede escapar de él.

2. **Reconocimiento: ¿qué sonidos se tratan como ruido y cuáles se reconocen como parte de la ciudad?**
Las vendedoras, la cantante de la micro o el "permiso" son sonidos de personas que trabajan o piden paso, y no por eso son ruido.

Aquí definimos qué es un sonido tranquilo y qué es ruido en _Te escucho sonar, Santiago_. Antes, queremos dejar claro que esta distinción es subjetiva y depende de la percepción de cada persona.

- **Ruido:** para el Ministerio del Medio Ambiente (s. f.), es todo sonido que quien lo recibe percibe como una molestia o como algo no deseado o fuera de lugar, por lo que un mismo sonido puede ser música para unas personas y ruido para otras. Aunque la percepción es subjetiva, sobre ciertos niveles sonoros todas las personas declaran molestia (Vivanco Font, 2022). Pero quién decide qué es ruido también es una pregunta política: el propio Ministerio incluye entre las fuentes de ruido a las ferias y los vendedores callejeros.
- **Sonido tranquilo (definición propia):** experiencia sonora percibida como agradable, confortable o no intrusiva por quien escucha, que permite mantener una relación de bienestar con el entorno acústico. No necesariamente es un sonido suave o de bajo volumen, sino uno cuya presencia no se experimenta como una imposición.

Como el instrumento necesita una clasificación fija, la hicimos entre las cuatro personas que grabamos, a partir de cómo vivimos cada sonido. Es una decisión subjetiva y la dejamos a la vista.

Esta clasificación no depende de quién produce el sonido, sino de cómo lo vivimos durante el trayecto. Por eso, sonidos de personas que trabajan, como los vendedores ambulantes o el cantante de la micro, quedaron como ruidosos cuando los experimentamos como una imposición. Eso no significa que sean ruido en sí mismos: muestra lo subjetivo, y también lo político, de decidir qué es ruido.

Grabar nuestros propios trayectos es una forma de ser escuchades y de dar presencia a sonidos que rara vez se registran o que quizá ya estamos tan acostumbrades a ellos que no los reconocemos más.

Para hacerlo sentir, el instrumento traspasa esa desigualdad al cuerpo de quien lo toca. Cada sonido está clasificado como **tranquilo** o **ruidoso**. Con los sonidos tranquilos, la perilla de volumen funciona y quien toca puede modular lo que escucha. Con los sonidos ruidosos, la perilla no tiene efecto: el volumen es fijo, como lo es para quien viaja todos los días por ese trayecto. Quien visita puede bajar el volumen del sampler, pero quien viaja no puede bajar el sonido de la ciudad. Y todos los trayectos terminan en el mismo punto, República: llegamos al mismo lugar por caminos que suenan muy distinto.

Con esto, el proyecto busca responder: ¿cómo se habita y se experimenta el sonido dependiendo de dónde habitamos y de cómo nos movemos?

---


## Registro sonoro

Cada integrante grabó su recorrido casa-universidad en un medio de transporte distinto:

1. Metro (Fran): Línea 1 y 5, Maipú - República
2. Micro (Nico): E03 y 210, La Florida - República
3. Colectivo (Tomás): Cerro Navia - República
4. Bicicleta (Santi): San Miguel - República.............

**República** es el punto de llegada común de los cuatro recorridos y tiene una grabación propia.

## Criterios de grabación

Acordamos qué sonidos grabar. Cada línea tiene 5 sonidos, y el punto general República tiene un sonido común a los cuatro trayectos.

| Sonido    | Metro     | Micro | Colectivo | Bicicleta |
| -------- | --------- | ----- | --------- | --------- |
| Sonido 1 | perro | pájaros | sonidos de las llaves | Reja de la casa al cerrarse para salir |
| Sonido 2 | torniquete | tintineo micro | hola se paga | La cadena de la bicicleta al pedalear |
| Sonido 3 | inicio metro | "permiso"s | radio sonando | La respiración agitada |
| Sonido 4 | vendedores <br> ambulantes | cantante micro <br> (en su defecto, <br> alguien predicando) | direccionales sonando | Tomar agua |
| Sonido 5 | Estación Central | sonido motor micro (ayuda) | se sube un pasajero | Los autos en la avenida |

**Punto general, República** 

## Retroalimentación para el usuario



## Simulación en Wokwi

La simulación corresponde a una prueba anterior del mapa con 21 puntos y mensajes por consola. En esa etapa se ensayaron las escaleras de resistencias y la señal de error por contacto múltiple. El montaje físico actual emplea dos MPR121, reproduce audio con el DFPlayer Mini y da prioridad al último contacto activo.

Prompt usado en Chat gpt sol 6.2:

```
Crea en Wokwi un codigo de «Te escucho sonar, Santiago» con una Raspberry Pi Pico 2 W. El circuito debe tener 21 puntos de contacto: cinco para Metro, cinco para Micro, cinco para Colectivo, cinco para Bicicleta y un botón común llamado República.

Al presionar un punto, muestra de inmediato su nombre en la consola serial, por ejemplo Metro | Punto 1. Repite el mensaje cada tres segundos mientras siga presionado y detén la repetición al soltarlo. República debe comportarse igual. Si se presionan dos o más puntos, enciende el LED rojo y muestra un aviso de error. Esta versión de prueba funciona en silencio.

Incluye un interruptor de encendido, un LED de estado, un LED de error y un LED por carril. Conecta todos los retornos al mismo pin GND.2 de la Pico. Representa las escaleras de resistencias con un componente personalizado llamado Escaleras.

Organiza el firmware en C++ con Pico SDK. Usa main.cpp como único punto de entrada y separa la lectura de los contactos y el control del panel en sus propios módulos.

```

https://wokwi.com/projects/481200503805492225

Este esquema, elaborado en KiCad, muestra cómo se conectan la Raspberry Pi Pico 2 W, los sensores táctiles, el módulo de audio, los LEDs y los controles de volumen y encendido del sampler.

## Esquemático y prototipos 

| Versiones | Prototipos |
|-----------|------------|
| [Esquemático v1](https://github.com/santiagocifuvelez/dis8645-2026-2/blob/main/examen/grupo-05/imagenes/prototipov1/esquematicov1.jpeg) |             |

![KiCad proyecto](./imagenes/te-escucho-sonar-santiago-kicad.png)

## Carcasa

La carcasa de *Te escucho sonar Santiago* fue inspirada por el proyecto **1-Bit Symphony** de Tristan Perich, principalmente por la manera en la que fueron enmarcados los componentes de la obra, la cual está muy alineada a un principio propio como grupo: la transparencia expositiva, para que cualquier persona que tenga la oportunidad de ver este proyecto vea que detrás de lo que se da por hecho existe todo un trabajo pensado por un ser humano, y que incluso se puede dejar su huella intencional en lo que se realice.

![1-bit-symphony](./imagenes/1-bit-symphony.jpeg)

La transparencia además nos dio la oportunidad de reforzar nuestro concepto de "escuchar sonar Santiago", revelando en la obra el croquis de la ciudad de Santiago de Chile realizado con cobre, material que hace homenaje al territorio, y en un cuadro a manera de obra museográfica. Es aquí donde comenzamos a integrar diversos materiales, tecnologías e intenciones, para que una artesanía como este proyecto se sienta cercana al usuario y, a la vez, este tenga presente que estas pueden converger para crear un mensaje que se pueda recordar y, sobre todo, que nos lleve a reflexionar, en este caso, sobre el entorno y el sonido.

También, para aterrizar esta idea a un plano material, observamos la obra llamada Tube Map Radio de Yuri Suzuki, la cual es un mapa inspirado en un diagrama satírico creado por Harry Beck, diseñador original del mapa del metro de Londres, que representa las líneas y estaciones como un circuito eléctrico anotado. Los lugares emblemáticos de este mapa están representados mediante componentes relacionados con sus funciones, incluyendo un altavoz donde se encuentra Speaker's Corner y una batería que representa la central eléctrica de Battersea.

Pero eso no es todo: lo más importante de este proyecto es la razón por la que se hizo así, y dice:

Se buscaba hacer visibles los componentes porque "a los consumidores les resulta difícil comprender la complejidad del funcionamiento que se esconde detrás del exterior" de los dispositivos electrónicos actuales. Mediante la creación de una "narrativa que explique cómo funciona la electrónica", se espera incentivar a los usuarios a reparar sus propios dispositivos cuando se averíen.

![Tube Map Radio de Yuri Suzuki](./imagenes/tube-map.jpg)

Los textos anteriormente mencionados se encuentran en [esta página](https://yurisuzuki.com/archive/works/tube-map-radio/).

Para brindar una experiencia interactiva más amable, inmersiva y libre de distracciones, optamos por construir una pieza museográfica sobre la cual habita el mapa de Santiago de Chile en cobre. Esta estructura nos permitió presentar el proyecto como un instrumento independiente, integrando sus componentes electrónicos y dejando el mapa como protagonista de la experiencia.

Además, consideramos importante incorporar en la carcasa un texto que acompañara la pieza y contextualizara su propósito. De esta manera, toda la composición de la carcasa forma parte de una experiencia que no solo busca interactuar con el sonido, sino también generar una reflexión complementaria. 

Te escucho sonar Santiago está dentro de un cuadro de 300 mm x 300 mm, sobre una base de madera autónoma en la cual se encuentran la perilla, el parlante y una pequeña reflexión que refuerza el concepto de la obra.

Materiales utilizados:
- Cobre
- Acrílico
- Madera

Y partimos de este boceto, en el cual hicimos tangible la idea de una pieza museográfica:

![Case](./imagenes/case-table.jpeg)

Luego fueron realizados los planos que se usaron como guías: 

![planos](./imagenes/carcasa/planos-a-mano.png)
 
Y por último, con las manos laboriosas de fran y nico, se hizo realidad nuestra case:

![Construcción](./imagenes/carcasa/carcasa-construccion.gif)

## Clasificación de los sonidos

Clasificación hecha por el grupo (ver la sección de justicia acústica). La pista es el número del archivo en la microSD. Los sonidos ruidosos y República tienen un volumen fijo (17 de 30). En los demás, la perilla regula el volumen.

| Pista | Recorrido | Punto | Sonido | Clasificación | Volumen |
| :---: | --- | :---: | --- | --- | --- |
| 1 | Micro | 1 | pájaros | Tranquilo | Perilla |
| 2 | Micro | 2 | tintineo micro | Tranquilo | Perilla |
| 3 | Micro | 3 | "permiso"s | Tranquilo | Perilla |
| 4 | Micro | 4 | cantante micro (en su defecto, alguien predicando) | Ruidoso | Fijo (17/30) |
| 5 | Micro | 5 | sonido motor micro | Ruidoso | Fijo (17/30) |
| 6 | Bicicleta | 1 | reja de la casa al cerrarse para salir | Tranquilo | Perilla |
| 7 | Bicicleta | 2 | cadena de la bicicleta al pedalear | Tranquilo | Perilla |
| 8 | Bicicleta | 3 | respiración agitada | Tranquilo | Perilla |
| 9 | Bicicleta | 4 | tomar agua | Tranquilo | Perilla |
| 10 | Bicicleta | 5 | autos en la avenida | Ruidoso | Fijo (17/30) |
| 11 | Metro | 1 | perro | Ruidoso | Fijo (17/30) |
| 12 | Metro | 2 | torniquete | Tranquilo | Perilla |
| 13 | Metro | 3 | inicio metro | Tranquilo | Perilla |
| 14 | Metro | 4 | vendedores ambulantes | Ruidoso | Fijo (17/30) |
| 15 | Metro | 5 | Estación Central | Ruidoso | Fijo (17/30) |
| 16 | Colectivo | 1 | sonidos de las llaves | Tranquilo | Perilla |
| 17 | Colectivo | 2 | hola se paga | Tranquilo | Perilla |
| 18 | Colectivo | 3 | radio sonando | Tranquilo | Perilla |
| 19 | Colectivo | 4 | direccionales sonando | Ruidoso | Fijo (17/30) |
| 20 | Colectivo | 5 | se sube un pasajero | Tranquilo | Perilla |
| 21 | General | República | por definir | Por definir | Fijo (17/30) |

---

## Creación del mapa y los recorridos

Comenzamos registrando con la ayuda de google maps, nuestros recorridos de casa a la Universidad Diego Portales, y de allí surgió nuestros primer boceto:

![KiCad proyecto](./imagenes/case-marco.jpeg)

Una vez definidos los recorridos, comenzamos a vectorizados, y superponerlos en los mapas oficiales de la ciudad. Para la creación de los croquis realizados para el corte en cobre, utilizamos este mapa para extraer el [contorno que limita la ciudad de Santiago de Chile](es.wikipedia.org/wiki/Archivo:Comunas_de_Santiago_(2017).svg) y este para ubicar las calles y avenidas principales de la ciudad [avenidas principales de la ciudad ](https://commons.wikimedia.org/wiki/File:Principales_calles_de_Santiago.svg). 

**Recorridos estudiantes** 
![recorridos estudiantes](./imagenes/mapas/recorridos-estudiantes.png)

**Avenidas principales** 
![Avenidas principales](./imagenes/mapas/avenidas-principales.png)

**Mapa superpuesto** 
![Mapas superpuestos](./imagenes/mapas/mapa-superpuesto.png)

**Mapa oficial para corte**
![Mapa oficial para corte ](https://github.com/santiagocifuvelez/dis8645-2026-2/blob/main/examen/grupo-05/imagenes/mapas/mapa-cortes.png)

## ¿Por qué decidimos el cobre como materialidad capacitiva y transmisora? 

<br> 

# Diagramas de flujo 
## Diagrama de flujo máquina 

```mermaid
flowchart TD
    USB(["Conectar la alimentación USB"]) --> INIT["Inicializar la Pico 2 W, los dos MPR121, el DFPlayer Mini, la perilla y los LEDs"]
    INIT --> ESPERA["Esperar a que el switch pase a ON"]
    ESPERA --> BARRIDO["Iniciar barrido: Santiago → Tomás → Nicolás → Francisca"]
    BARRIDO --> SWITCH{"¿El switch sigue en ON?"}

    SWITCH -->|Sí| LEER["Leer los 21 puntos capacitivos y la perilla"]
    LEER --> MODULOS["Actualizar el LED de confirmación de cada MPR121"]
    MODULOS --> AVISO{"¿Hay multitoque o una falla activa?"}

    AVISO -->|Sí| PARPADEO["Hacer parpadear rápido los cuatro LEDs de recorrido"]
    AVISO -->|No| NORMAL["Completar el barrido o mostrar el estado del contacto"]
    PARPADEO --> CONTACTO{"¿Hay exactamente un punto tocado?"}
    NORMAL --> CONTACTO

    CONTACTO -->|No| SILENCIO["Detener el audio si estaba sonando y borrar la pista activa"]
    SILENCIO --> SWITCH
    CONTACTO -->|Sí| PISTA["Identificar la pista del punto tocado"]
    PISTA --> VOLUMEN{"¿La pista tiene volumen fijo?"}
    VOLUMEN -->|Sí| FIJO["Usar volumen 30/30"]
    VOLUMEN -->|No| PERILLA["Usar el nivel de la perilla"]
    FIJO --> CAMBIO{"¿Cambió el punto o se vuelve del silencio?"}
    PERILLA --> CAMBIO
    CAMBIO -->|Sí| REPRODUCIR["Reproducir la pista desde el inicio en bucle"]
    CAMBIO -->|No| MANTENER["Mantener la pista en bucle"]
    REPRODUCIR --> SWITCH
    MANTENER --> SWITCH

    SWITCH -->|No| APAGAR["Detener el audio, apagar todos los LEDs y borrar la pista activa"]
    APAGAR --> ESPERA

    classDef inicio fill:#a7f3d0,stroke:#047857,color:#000
    classDef decision fill:#fde68a,stroke:#b45309,color:#000
    classDef audio fill:#e9d5ff,stroke:#7e22ce,color:#000
    classDef aviso fill:#fecaca,stroke:#b91c1c,color:#000

    class USB inicio
    class SWITCH,AVISO,CONTACTO,VOLUMEN,CAMBIO decision
    class SILENCIO,REPRODUCIR,MANTENER audio
    class PARPADEO aviso
```

## Diagrama de la experiencia de usuario

```mermaid
flowchart TD
    INICIO(["La persona se acerca al sampler"]) --> ON["Mueve el switch a ON"]
    ON --> BARRIDO["Ve el barrido: Santiago → Tomás → Nicolás → Francisca"]
    BARRIDO --> EXPLORAR["Explora los cuatro recorridos de cobre y el punto República"]
    EXPLORAR --> CONTACTO{"¿Cuántos puntos toca?"}

    CONTACTO -->|Ninguno| REPOSO["El sampler queda en silencio y los LEDs de recorrido se apagan"]
    CONTACTO -->|Uno| SONIDO["Escucha la pista en bucle mientras mantiene el contacto"]
    CONTACTO -->|Dos o más| MULTIPLE["El audio se corta y los cuatro LEDs parpadean rápido"]

    SONIDO --> REPUBLICA{"¿Tocó República?"}
    REPUBLICA -->|Sí| CUATRO["Ve encenderse los cuatro LEDs de recorrido"]
    REPUBLICA -->|No| UNO["Ve encenderse el LED del recorrido elegido"]

    CUATRO --> SIGUIENTE{"¿Qué hace después?"}
    UNO --> SIGUIENTE
    REPOSO --> SIGUIENTE
    MULTIPLE --> SIGUIENTE
    EXPLORAR -.->|Si ocurre una falla| FALLA["Ve parpadear rápido los cuatro LEDs de recorrido"]
    FALLA --> SIGUIENTE

    SIGUIENTE -->|Cambia o suelta el contacto| CONTACTO
    SIGUIENTE -->|Gira la perilla mientras suena una pista| VOLUMEN{"¿La pista tiene volumen fijo?"}
    VOLUMEN -->|Sí| FIJO["El volumen se mantiene"]
    VOLUMEN -->|No| AJUSTE["El volumen cambia con la perilla"]
    FIJO --> SIGUIENTE
    AJUSTE --> SIGUIENTE
    SIGUIENTE -->|Termina| OFF["Mueve el switch a OFF"]
    OFF --> FIN(["Se detiene el audio y se apagan las luces"])

    classDef inicio fill:#a7f3d0,stroke:#047857,color:#000
    classDef decision fill:#fde68a,stroke:#b45309,color:#000
    classDef audio fill:#e9d5ff,stroke:#7e22ce,color:#000
    classDef aviso fill:#fecaca,stroke:#b91c1c,color:#000

    class INICIO,FIN inicio
    class CONTACTO,REPUBLICA,SIGUIENTE,VOLUMEN decision
    class SONIDO,REPOSO audio
    class MULTIPLE,FALLA aviso
```
---

# Factura de materiales

Está dividida en 4 secciones:

- Microcontroladores y circuitos integrados.
- Componentes del circuito.
- Carcasa/exhibidor.
- Espacios y materiales de trabajo adjuntos.


### Microcontroladores y circuitos integrados

| Componente | Cantidad | Valor unitario (CLP) | Proveedor / Enlace |
|---|---:|---:|---:|
| Raspberry Pi Pico 2 W con pines soldados | 1 | $14.990 | [Raspberry Pi Chile](https://raspberrypi.cl/products/raspberry-pi-pico-2-w-con-headers) |
| Módulo controlador de sensor táctil capacitivo Teclado I2C MPR121 | 2 | $2.680 | [Afel](https://afel.cl/) |
| DFPlayer Mini | 1 | $2.990 | [Afel](https://afel.cl/) |
| Memoria 16 GB MicroSDHC (FAT32) | 1 | $7.990 | [PC Factory](https://www.pcfactory.cl/) |


### Componentes del circuito

| Componente | Cantidad | Valor unitario (CLP) | Proveedor / Enlace |
|---|---:|---:|---:|
| Protoboard 830 puntos | 1 | $2.500 | [Afel](https://afel.cl/) |
| Interruptor de 3 pines | 1 | $400 | [Afel](https://afel.cl/) (aún falta ponerlo en el circuito) |
| Pack 10 cables caimán a Dupont | 2 | $2.500 | [Afel](https://afel.cl/) |
| Pack 20 cables de conexión macho-macho | 1 | $1.000 | [Afel](https://afel.cl/) |
| Pack 20 cables de conexión macho-hembra | 1 | $1.000 | [Afel](https://afel.cl/) |
| Cable USB a Micro USB de datos para alimentar y programar la Pico | 1 | $1.000 | [Afel](https://afel.cl/) |
| LEDs de 5 mm | 21 | $100 | [MechatronicStore](https://www.mechatronicstore.cl/) |
| Pack de 5 resistencias de 220 a 470 | 5 | $500 | Laboratorio de Interacción Digital (Lid) - udp |
| Parlante de 8 Ω y 1 W | 1 | $3.290 | [MechatronicStore](https://www.mechatronicstore.cl/) |
| Potenciómetro A10k | 1 | $890 | [Kàtode](https://www.katode.cl/) |


### Carcasa / Exhibidor

| Componente | Cantidad | Valor (CLP) | Proveedor / Enlace |
|---|---:|---:|---:|
| Placa de cobre 600 mm × 300 mm × 0,3 mm (grosor) | 1 | $14.990 | [Aceros Muller](https://www.acerosmuller.cl/) |
| Corte de placa de cobre con el croquis de Santiago | 1 | $25.000 | [Grabados y Letras](https://grabadosyletras.cl/) |
| Acrílico para el cuadro de 500 mm × 320 mm | 1 | $5.900 | [Acrimar - Sociedad Comercial Mercosur Limitada](https://acrimar.cl/) |
| Mica de 500 mm × 320 mm | 1 | Por definir | [RyR](https://share.google/IUUx8belOJ55thXwI) |
| Madera para la base | Por definir | Por definir | Por definir |
| Cables de soldadura transparentes | 3 m | $390 | [Sodimac](https://www.sodimac.cl/) |



### Espacios y materiales de trabajo adjuntos

| Espacios | Recursos utilizados |
|---|---|
| Laboratorio de Interacción Digital (Lid) - udp | Wifi, escritorio, sillas, espacios de resguardo del proyecto, cautines de soldadura, estaño sin plomo, absorbedores de humo de estaño, alicates, tijeras, resistencias y luces LED. |
| Pañol de herramientas UDP | Sierra cortadora de madera, taladro y mesa de trabajo. |

---

# Horas de trabajo
Pendientes

---

# Declaración de uso de ia
Para la realización del código, utilizamos la ayuda de Claude y Chatgpt.

Con Claude, introducimos un prompt de la realización de una tarea pequeña la cual era encender una LED utilizando la Raspberry pi pico 2 w, el circuito integrado MPR121 y un cable de cobre. Promtp con el cual hicimos nuestro primer acercamiento al funcionamiento de la raspberry Pi Pico 2 W. 

- Hey claude, I want to turn on and off a LED using a MPR121 and a copper wire as a conductual switch and a Raspberry pi pico 2 w en visual studio. Can u help me doing it in my protoboard please.

| Versiones de código | Imágenes del proceso tangible |
|---|---|
|[V1-ejercicio-de-encender-LED](https://github.com/santiagocifuvelez/dis8645-2026-2/tree/main/examen/grupo-05/codigos/2026-11-28/v1)| [v1](https://github.com/santiagocifuvelez/dis8645-2026-2/tree/main/examen/grupo-05/codigos/2026-11-28/v1)|
|V2-ejercicio-de-unión-de-las-dos-MPR121-para-obtener-21-pines|imagen|
|||

**Clases:**
- MPR121 

**Observaciones que descubrimos en esta primera fase:**
- Estas dos líneas, al inicio del código, son las que nos permiten variar la sensibilidad al tacto del MPR121.

```
static constexpr uint8_t TOUCH_THRESHOLD   = 60; //umbral de toque
static constexpr uint8_t RELEASE_THRESHOLD = 20; //umbral de liberación 
```

- El RELEASE_THRESHOLD hay que procurar que siga siendo menor que TOUCH_THRESHOLD. (Entre más alto sea el número, menor sensibilidad).
- El MPR121 responde a diversas sensibilidades de tacto, ya sea directo o indirecto.

Luego, fue integrado el segundo circuito integrando MPR121, el DFplayer y el parlante.

Para la V4, usamos ChatGPT para integrar esa lectura táctil con la reproducción de audio del DFPlayer Mini. Partimos del código del sensor y de las órdenes de reproducción que ya habíamos probado. El código pasó a coordinar 21 puntos táctiles, las grabaciones de los cuatro recorridos, el punto común de República, los LED y el potenciómetro de volumen.

```text 
Escribe el firmware completo en C++ para mi sampler «Te escucho sonar, Santiago». Uso una Raspberry Pi Pico 2 W, dos módulos táctiles MPR121 y un DFPlayer Mini con 21 pistas en la microSD, impleméntalo en visual studio code para poder desde el mismo, subir el código e ir cambiando el código a medida que vamos avanzando.

## Código de referencia

Usa el main.cpp original del sensor touch que adjunto como punto de partida. Revisa cómo inicializa el MPR121, configura sus filtros y lee los electrodos por I²C. Reutiliza esa lógica y extiéndela a dos módulos. Si adjunto un código del DFPlayer, integra la comunicación y las órdenes de reproducción que ya funcionan allí.

## Conexiones

### Sensores MPR121

| Módulo | Bus | SDA | SCL | LED externo |
|---|---|---|---|---|
| MPR121 1 | I2C0 | GP4, pin físico 6 | GP5, pin físico 7 | GP15, pin físico 20 |
| MPR121 2 | I2C1 | GP2, pin físico 4 | GP3, pin físico 5 | GP14, pin físico 19 |

Ambos MPR121 usan la dirección 0x5A en buses separados. Conecta su alimentación a 3V3(OUT), pin físico 36 de la Pico 2 W, y su GND a la masa común.

### DFPlayer Mini

| Pin del DFPlayer | Conexión |
|---|---|
| VCC | VBUS de la Pico, pin físico 40, con la Pico alimentada por USB |
| GND | GND común de la Pico, por ejemplo el pin físico 38 |
| RX | GP0 de la Pico (UART0 TX, pin físico 1), con una resistencia de 1 kΩ en serie |
| TX | GP1 de la Pico (UART0 RX, pin físico 2) |
| SPK1 | Un terminal del parlante de 8 Ω y 1 W |
| SPK2 | El otro terminal del parlante |

Configura UART0 a 9600 baudios. El parlante va directamente entre SPK1 y SPK2. Deja sus dos terminales aislados de GND.

## Organización por clases

Divide el código en tres clases, cada una con su archivo `.h` y `.cpp`:

- `MPR121` se encarga de inicializar el sensor, configurar los filtros y umbrales, leer los contactos y consultar su estado. Usa la misma clase para los dos módulos. Configura cada instancia con su bus I²C, dirección, pines y cantidad de electrodos.
- `DFPlayer` se encarga de la comunicación por UART y de reproducir, repetir y detener las pistas.
- `Sampler` coordina los sensores y el audio, asigna los electrodos a las pistas, resuelve la prioridad entre toques y controla los LED.

Deja `main.cpp` para crear las instancias, inicializar el hardware y llamar al método de actualización del sampler en el bucle principal.

## Comportamiento

- Define los umbrales una sola vez y compártelos entre ambos MPR121. Usa `60` para detectar el toque y `20` para detectar la liberación.
- Asigna `ELE0` a `ELE11` del módulo 1 a las pistas `01` a `12`. Asigna `ELE0` a `ELE8` del módulo 2 a las pistas `13` a `21`. Los 21 MP3 ya están en la microSD.
- Al tocar un electrodo, reproduce su pista y enciende el LED de su módulo. Mientras se mantenga el toque, repite la pista. Cada LED se apaga cuando se sueltan todos los electrodos de su módulo.
- Si hay varios contactos, reproduce la pista del último electrodo que se tocó. Cuando se suelte, vuelve a la pista del contacto más reciente que siga presionado. Cuando se suelten todos, detén el audio.
- Por USB serie, muestra el módulo, el electrodo y la pista cada vez que se detecte un toque nuevo.
- Incluye un comando de diagnóstico que indique si cada sensor responde, cuántos canales tiene activos y el estado de `OVCF`. Si falla un sensor, el otro debe seguir funcionando.

## Entrega

Entrégame el código completo de cada archivo, incluido `CMakeLists.txt` con todos los `.cpp`, para compilar en VS Code con Pico SDK y CMake para la placa `pico2_w`. Incluye instrucciones breves de compilación y una prueba para comprobar que `ELE0` del primer módulo dispara la pista `01` y `ELE0` del segundo dispara la pista `13`. 
```

| Versiones de código | Imágenes del proceso tangible |
|---|---|
|[V4-ejercicio-con-MPR121-DFplayer-Parlante](https://github.com/tomascatri/dis8645-2026-2/tree/main/examen/grupo-05/codigos/2026-12-1/v4)| [v4](https://github.com/tomascatri/dis8645-2026-2/tree/main/examen/grupo-05/codigos/2026-12-1/v4)|

**Clases**
- MPR121 configura los dos módulos táctiles y lee qué electrodos están presionados.
- DFPlayer envía las órdenes para reproducir, repetir o detener las pistas de la microSD.
- Sampler asigna una pista a cada electrodo, decide cuál debe sonar, controla los LED y aplica las reglas de volumen.

**Observaciones de esta fase**
- Usamos los mismos umbrales de sensibilidad en los dos MPR121: 60 para detectar el toque y 20 para detectar la liberación.
- Cuando se mantienen varios puntos presionados, suena el último que se tocó. Al soltarlo, vuelve a sonar el contacto más reciente que siga presionado. Al soltar todos los puntos, el audio se detiene.
- El potenciómetro regula el volumen de la mayoría de las pistas. Definimos un volumen fijo de 17/30 para los puntos 4, 5, 10, 11, 14, 15, 19 y 21. El punto 21, República, corresponde al punto común y enciende los cuatro LED de recorrido.


## Pseudocódigo

```text
CONFIGURACIÓN DEL SAMPLER
    La Raspberry Pi Pico 2 W lee el interruptor, los dos sensores
    capacitivos MPR121 y la perilla de volumen.
    El DFPlayer Mini reproduce por el parlante las 21 grabaciones
    guardadas en la tarjeta microSD.

    Cada punto de cobre tiene una pista asignada:
        Puntos 1 a 5: Nicolás, Micro
        Puntos 6 a 10: Santiago, Bicicleta
        Puntos 11 a 15: Francisca, Metro
        Puntos 16 a 20: Tomás, Colectivo
        Punto 21: República, punto común a los cuatro recorridos

AL MOVER EL INTERRUPTOR A ON
    El sampler comienza en silencio.
    Hace un barrido encendiendo los LED uno por uno:
        Santiago → Tomás → Nicolás → Francisca

    Prepara los dos MPR121 y el DFPlayer Mini.
    Comprueba que el DFPlayer detecte la tarjeta microSD.

    SI EL SISTEMA ESTÁ LISTO
        Apaga los LED y espera el primer contacto.

    SI HAY UN ERROR DE FUNCIONAMIENTO
        Mantiene el silencio y hace parpadear rápido los cuatro LED.
        Mantiene el aviso mientras persista el error y el switch esté en ON.

MIENTRAS EL INTERRUPTOR ESTÉ EN ON Y EL SISTEMA ESTÉ LISTO
    Lee todas las entradas capacitivas de ambos MPR121.
    Identifica cuántos puntos están tocados en todo el mapa.
    Lee la posición de la perilla.

    SI NO HAY NINGÚN PUNTO TOCADO
        Detiene el audio si estaba sonando.
        Apaga los cuatro LED y borra el punto activo.

    SI HAY DOS O MÁS PUNTOS TOCADOS
        Detiene el audio y borra el punto activo.
        Hace parpadear rápido los cuatro LED
        mientras se mantenga el contacto múltiple.

    SI HAY UN SOLO PUNTO TOCADO
        Identifica el punto y selecciona su pista.
        Enciende únicamente el LED del recorrido correspondiente.
        Si el punto es República, enciende los cuatro LED.

        Determina el volumen de la pista:
            República se reproduce a 30 de 30.
            Los puntos 4, 5, 10, 11, 14, 15 y 19 se reproducen a 30 de 30.
            En los demás puntos, la perilla regula el volumen.

        SI EL PUNTO CAMBIÓ O EL AUDIO ESTABA DETENIDO
            Aplica el volumen y reproduce la pista desde el inicio en bucle.
            Guarda el punto como activo.

        SI SIGUE TOCADO EL MISMO PUNTO
            Mantiene la pista en bucle.
            Si la pista tiene volumen ajustable, actualiza el volumen
            cuando se gira la perilla.

AL MOVER EL INTERRUPTOR A OFF
    Detiene el audio y el parpadeo, si estaban activos.
    Apaga los cuatro LED y borra el punto activo.
    Queda a la espera de que el interruptor vuelva a ON.
```
# 3 aprendizajes importantes y cómo se aplican a su vida post taller
---

# 3 dificultades encontradas, y cómo se resolvieron

- Uno de los sensores capacitivos MPR121 no estaba funcionando; se puso un LED para diagnosticar. No se encontró otra solución más que cambiarla por otro sensor; nuestra hipótesis es que cuando se soldó, parte del calor del estaño y cautín hayan causado un desperfecto.
- Al soldar los recorridos de nuestros hogares a la universidad en cobre y probarlos en la protoboard, la sensibilidad del MPR121 se disparó, y lo que hicimos para resolverlo fue subir el TOUCH_THRESHOLD a 90 y el RELEASE_THRESHOLD a 30. 

---


## Versiones descartadas

1. **Escalera de resistencias (resistor ladder).** Fue nuestra primera idea para detectar qué punto se tocaba: varias resistencias en serie que entregaban un voltaje distinto a cada punto, leído por la Pico. La ensayamos en la simulación de Wokwi y la reemplazamos por los sensores MPR121.
2. **Reproducir varios sonidos a la vez (mezcla simultánea).** La descartamos porque es más compleja de lograr. El instrumento reproduce un solo sonido a la vez.
3. **Amplificador MAX98357A con lector microSD.** Lo reemplazamos por el DFPlayer Mini, que ya trae el lector de microSD y el amplificador, y porque comprar el amplificador por internet tardaba mucho en llegar.
4. **Mapa de grafito.** Pensamos usar grafito como parte del mapa, pero teníamos dudas de cómo asignar parámetros o umbrales a un material tan artesanal, por lo que optamos por el cobre.

## Referentes

1. **Stylophone:**
Dispositivo en el cual el usuario interactúa con el instrumento mediante una herramienta conductora. El instrumento tiende al silencio, y solo se permite generar sonidos al hacer contacto con la interfaz del instrumento mediante la herramienta conductora, y deja de sonar cuando se separa de este.

2. **Brandon LaBelle**, *Acoustic Justice* (2021). De su libro rescatamos la frase citada en la sección de justicia acústica (cap. 1, p. [__]; traducción propia), que nos llevó a preguntarnos quién puede modular el volumen de lo que escucha y qué sonidos se reconocen o se tratan como ruido. De ahí nace la regla de la perilla del instrumento: puede bajar los sonidos tranquilos, pero no los ruidosos.

3. **Goldfinger** es un mezclador matricial que tiene un panel dividido en zonas del tamaño de un dedo. ¿Qué quiere decir esto? Que funciona gracias al tacto de la piel, ya que la señal de audio pasa por el cuerpo de quien lo toca. De este instrumento rescatamos la idea de que **"es más fácil orientarse con el oído que con la vista"** (traducción propia), tal cual como lo tenemos pensado para el mapa abstracto de la ciudad de nuestro sampler, que se recorre explorando con el dedo y escuchando. También nos llama la atención su forma de ajuste: moverse lento o rápido, presionar suave o fuerte, ya que le da total libertad al usuario sobre la mezcla de sonidos que puede crear. En cambio, en nuestro sampler lo que buscamos es limitar o controlar el volumen con el uso de la perilla. La perilla solo baja los sonidos tranquilos, y los ruidosos mantienen un volumen fijo, haciendo sentir al usuario que quien viaja no puede bajar el sonido de la ciudad.

4. **Stereo Field** es un sintetizador de feedback que se toca con la piel. Su superficie son placas y, al tocarlas con varios dedos, el sonido cambia según la ubicación y la presión que se ejerce. Como **la conductividad en cada persona es distinta, este instrumento nunca sonará igual**. Nos interesa que el instrumento necesite varios puntos de contacto simultáneos, mientras que en nuestro sampler un solo punto debe estar en contacto para que este suene. También nos llamó la atención lo caótico que puede ser Stereo Field por el ruido generado y lo impredecible de sus sonidos, mientras que en nuestro proyecto los audios son pregrabados.

5. **Strega** es un instrumento semimodular que su autor presenta como un experimento alquímico de audio. Puede generar tonos, crear señales, procesar sonidos externos, etc. Su manual ni siquiera pretende que se entienda por completo, más bien es un instrumento de exploración. De este referente rescatamos la modulación momentánea por contacto, ya que en nuestro sampler el sonido solo existe si el dedo toca el cobre, siendo la exploración por medio del tacto el mayor atractivo de descubrir los sonidos.

6. **Zapper** es un sintetizador que convierte los campos electromagnéticos de aparatos como microondas, fuentes de poder, computadores, etc., en sonido audible. De este referente rescatamos que **el sonido está ahí presente aunque no lo percibamos**, ya sea porque se ha vuelto tan cotidiano o porque estamos atrofiados de tantos estímulos que simplemente los ignoramos. Esto dialoga con nuestro proyecto porque el mapa de ruido mide el lugar donde vivimos, pero no el ruido que soportamos al desplazarnos.

7. **Tocante Bass Bistab** es un sintetizador táctil de onda cuadrada con 24 pads, y cada uno de ellos corresponde a una nota. Los nodos que los rodean permiten alterar el tono y el timbre. De este referente rescatamos la estructura de la interfaz: así como cada pad tiene una nota, nuestro sampler tiene 21 puntos táctiles (20 en las líneas y 1 en República), uno por cada sonido. También rescatamos la idea de **usar sonidos de origen no musical**: sonidos como los torniquetes o la cadena de la bici no son música, pero los convertimos en un instrumento que sale de la escala occidental. Esto lo podemos relacionar con la cita de LaBelle sobre cómo un oír diferente se vuelve un lugar de expresividad.

8. **Drawdio** es un circuito con un lápiz, donde dibujas con grafito sobre papel y tocas la línea con el dedo para hacer sonar lo dibujado. Su propósito es **hacer visibles las conexiones cotidianas entre las personas y su entorno, usando el tacto y haciendo audibles conexiones eléctricas invisibles**. Esto lo relacionamos con nuestro proyecto en que el trazo del grafito funciona como interfaz sonora, al igual que nuestras líneas de cobre. De hecho, en un principio pensábamos usar grafito como parte de nuestro mapa, pero teníamos dudas de cómo íbamos a designar los parámetros o umbrales a algo tan artesanal.

*Referentes en los cuales nos inspiramos para la carcasa:*

9. **1-Bit Symphony** (ver sección Carcasa).
10. **Tube Map Radio** (ver sección Carcasa).
11. **The Exhibit: Paper Circuits** .

## Fuentes

- <https://www.instructables.com/Stylobit-a-Microbit-Powered-Stylophone/> Stylophone DIY (referencia para el contacto con herramienta conductora)
- <https://en.wikipedia.org/wiki/Resistor_ladder> Escalera de resistencias
- <https://www.perlego.com/ereader/4249819> Acoustic Justice, de Brandon LaBelle
- <https://www.musicthing.co.uk/Goldfinger/> Goldfinger
- <https://www.landscape.fm/stereofield> Stereo Field
- <https://www.makenoisemusic.com/synthesizers-and-controllers/strega/> Strega
- <https://www.errorinstruments.com/a-143415858/new-on-error-eurorack-and-more-welcom/zapper-field-inc-mic/#description> Zapper
- <https://patch-point.com/products/tocante-bass-bistab> Tocante Bass Bistab
- <https://drawdio.com/> Drawdio
- <https://ruido.mma.gob.cl/temas/> Ruido ambiental, Ministerio del Medio Ambiente
- <https://ruido.mma.gob.cl/wp-content/uploads/2024/04/Minuta_Mapa_de_Ruido_Gran_Santiago_DRLO_MMA_2024.pdf> Minuta del Mapa de Ruido del Gran Santiago
- <https://obtienearchivo.bcn.cl/obtienearchivo?id=repositorio/10221/33047/1/BCN_Regulacion_ruidos_Chile_Union_Europea_Francia_2022_FINAL.pdf> Regulación de ruido ambiental, Biblioteca del Congreso Nacional
- <https://arts.mit.edu/tristan-perichs-1-bit-symphony> 1-Bit Symphony, de Tristan Perich
- <https://yurisuzuki.com/archive/works/tube-map-radio/> Tube Map Radio, de Yuri Suzuki

## Referencias

Blasser, P. (s. f.). Tocante - Bass Bistab [Descripción de producto]. Patch Point. https://patch-point.com/products/tocante-bass-bistab

Error Instruments. (s. f.). Zapper field inc mic [Descripción de producto]. https://www.errorinstruments.com/a-143415858/new-on-error-eurorack-and-more-welcom/zapper-field-inc-mic/

LaBelle, B. (2021). Acoustic justice: Listening, performativity, and the work of reorientation. Bloomsbury Academic.

Landscape. (s. f.). Stereo Field [Descripción de producto]. https://www.landscape.fm/stereofield

Make Noise. (s. f.). Strega [Descripción de producto]. https://www.makenoisemusic.com/synthesizers-and-controllers/strega/

Ministerio del Medio Ambiente. (s. f.). Ruido ambiental. https://ruido.mma.gob.cl/temas/

Ministerio del Medio Ambiente. (2024). Minuta: Mapa de Ruido del Gran Santiago. https://ruido.mma.gob.cl/wp-content/uploads/2024/04/Minuta_Mapa_de_Ruido_Gran_Santiago_DRLO_MMA_2024.pdf

MIT Arts. (s. f.). Tristan Perich's 1-Bit Symphony. https://arts.mit.edu/tristan-perichs-1-bit-symphony

Silver, J. (2011). Drawdio: A pencil that lets you draw music. https://drawdio.com/

Suzuki, Y. (s. f.). Tube Map Radio. https://yurisuzuki.com/archive/works/tube-map-radio/

Vivanco Font, E. (2022). Regulación de ruido ambiental: Casos de Chile, Unión Europea y Francia. Biblioteca del Congreso Nacional de Chile, Asesoría Técnica Parlamentaria. https://obtienearchivo.bcn.cl/obtienearchivo?id=repositorio/10221/33047/1/BCN_Regulacion_ruidos_Chile_Union_Europea_Francia_2022_FINAL.pdf

Whitwell, T. (2026). 10 things to know about Goldfinger. Music Thing Modular. https://www.musicthing.co.uk/Goldfinger/
