# EXAMEN grupo-06 

## integrantes

- Belén Castillo / [bombobby](https://github.com/bombobby) 


- Martina Fernandez / [pumpkinguurl](https://github.com/pumpkinguurl) 

- Maite Villarroel / [maiteev](https://github.com/maiteev) 


- Nacha Zamudio / [nachazamudio](https://github.com/nachazamudio)

## Descripción sobre el proyecto 
El proyecto consiste en diseñar una máquina interactiva con forma de radio antigua que cuenta, solo con sonido, la vida de cuatro personas cualquiera chilenas de generaciones distintas y vidas distintas (Giliano, Anita, Sofía y Nicolás), este proyecto busca explorar desde el llanto de una guagua hasta la vejez. Se plantea así porque los sonidos cotidianos despiertan recuerdos y nostalgia, y cada generación recuerda el país de una manera distinta. Para lograrlo, un microcontrolador Raspberry Pi Pico controla un reproductor de audio con los sonidos de cada etapa de vida, y sobre ellos se suman cuatro capas que construyen el paisaje sonoro de cada personaje: la casa, la escuela o el trabajo y el país. El usuario se mueve por la vida de cada personaje con perillas y botones, y una pantalla le muestra en qué etapa está. Además, en la vejez de algunos personajes el audio se distorsiona para imitar un recuerdo borroso. 

La máquina se ubica sobre una mesa en diseño abierto y se parece a una radio antigua. El usuario la enciende con un botón y, con una de las perillas, elige a uno de los cuatro personajes, cuyo nombre aparece en la pantalla. Luego gira otra perilla, que funciona como una línea de tiempo, para avanzar o retroceder por las etapas de su vida, desde la primera infancia hasta la vejez, y la pantalla muestra la edad y el nombre de la etapa. En cada etapa suena un audio de unos 20 segundos, y el usuario puede activar o apagar con cuatro botones las capas de sonido para armar su propia mezcla de recuerdos: la casa, con los sonidos del hogar; la escuela o el trabajo, con los sonidos del patio, la oficina o la caleta; y el país, con los hitos que vivió toda una generación. Una tercera perilla sube y baja el volumen. En la vejez de Giliano el sonido se vuelve borroso y se busca recuperar  su nitidez. Al terminar su historia, el latido se hace lento, hay un silencio y vuelve el llanto de una guagua: otra vida comienza.

FALTA ARREGLAR COMPLETITO EL BOOM 

# Una vida en sonidos – Lista de materiales (BOM)
## Lista de Materiales (BOM)

| # | Componente | Cant. | Precio unitario | Enlace |
| :---: | :--- | :---: | :---: | :--- |
| 1 | Raspberry Pi Pico W | 1 | $14.990 | [Ver en RaspberryPi.cl](https://raspberrypi.cl/products/raspberry-pi-pico-2-w-con-headers?variant=47160238244018) |
| 2 | Módulo reproductor MP3-TF-16P V3.0 (tipo DFPlayer Mini) | 1 | $2.990 | [Ver en Afel.cl](https://afel.cl/products/modulo-reproductor-mp3-tf-16p-v3-0?variant=45125276598424) |
| 3 | Tarjeta microSD 2–32 GB (FAT32) | 1 | $3.500 | [Ver en MercadoLibre](https://www.mercadolibre.cl/tarjeta-de-memoria-maxell-micro-sd-32gb-clase-10-90mbs/p/MLC19813155) |
| 4 | Mini parlante 3 W, 8 Ω | 1 | *Por definir* | [Ver en Afel.cl](https://afel.cl/products/mini-parlante-altavoz-de-3w?_pos=1&_sid=0b10f9239&_ss=r) |
| 5 | Potenciómetro rotatorio 10 kΩ lineal | 2 | $500 | [Ver en Afel.cl](https://afel.cl/products/potenciometro-10k-ohm) |
| 6 | Pulsador (botón) | 6 | $100 | [Ver en Afel.cl](https://afel.cl/products/boton-tactil-tapa-12x12x7-3-interruptor?variant=45125247631512) |
| 7 | Pantalla OLED 2.42" 128x64 SPI controlador SSD1309 | 1 | $23.000 | [Ver en Afel.cl](https://afel.cl/products/pantalla-oled-2-42-128x64-spi-controlador-ssd1309?variant=45125081628824) |
# Antecedentes y fundamentos:

1- La Fonoteca Nacional, institución de la Secretaría de Cultura del Gobierno de México, presenta Testimonium: una instalación sonora inmersiva y multicanal, del artista danés Jacob Kirkegaard, que propone una aproximación a los residuos de la sociedad contemporánea a través de la escucha. La obra permite percibir las vibraciones, pulsaciones y texturas de materiales de desecho que suelen quedar fuera de nuestra atención cotidiana, al tiempo de que plantea preguntas sobre el consumo excesivo y las consecuencias de aquello que tiramos a la basura. 
Que rescatamos: Escuchar lo que normalmente ignoramos.

https://www.gob.mx/cultura/prensa/la-fonoteca-nacional-presenta-testimonium-una-instalacion-sonora-inmersiva-del-artista-danes-jacob-kirkegaard?idiom=es 

2- The Caretaker - Everywhere At The End Of Time
Proyecto musical que representa las distintas etapas de la demencia o alzheimer (deterioro de la memoria)
Que rescatamos: La degradación por etapas: el mismo material se va deshaciendo de a poco, no de golpe.

 https://www.youtube.com/watch?v=wJWksPWDKOc

3- I am sitting in a room Alvin Lucier
Degradación sonora. 2 grabadoras en una habitación: Una reproduce una voz, el micrófono graba el sonido de la habitación, y la segunda grabadora lo vuelve a grabar en bucle. Con cada ciclo, las frecuencias de la habitación se comen la voz humana hasta convertirla en un zumbido borroso e irreconocible. 
Que rescatamos: El espacio y la repetición como método para degradar.

https://www.google.com/search?q=3-+I+am+sitting+in+a+room+Alvin+Lucier&oq=3-+I+am+sitting+in+a+room+Alvin+Lucier&gs_lcrp=EgZjaHJvbWUyBggAEEUYOTIHCAEQIRifBTIHCAIQIRifBdIBBzgyMGowajeoAgCwAgA&sourceid=chrome&source=chrome.ob&ie=UTF-8#fpstate=ive&vld=cid:dc1ec962,vid:DwPMv53k-a8,st:0 


4- The Disintegration Loops (de William Basinski)
Al intentar digitalizar antiguas grabaciones en cinta magnética de los años 80, el polvo magnético se iba desprendiendo al pasar por los cabezales, haciendo que las melodías se fueran borrando y deshaciendo en tiempo real. 
Que rescatamos:La pérdida como proceso físico visible.

https://www.youtube.com/watch?v=mjnAE5go9dI 





5- La fantasmología o Hauntology/Hauntología en general
Es el concepto de como en el presente aún hay indicios del pasado. El presente está embrujado por el pasado.
Que rescatamos: Sonidos del pasado que vuelven como fantasmas.

https://www.perlego.com/knowledge/study-guides/what-is-hauntology 


6- SONIDOS DE APIAO:¿como suena nuestra isla? 
Documental sonoro de la UC que busca capturar el ecosistema sonoro chilote y generar un archivo patrimonial. 
 la isla de Apiao desde los oídos de niños, niñas y adolescentes 
Que rescatamos: Archivo sonoro de un territorio chileno, hecho con niños y niñas de la isla. 

https://open.spotify.com/episode/6S1cDksKuc8zHf0zY7s3zA 

7- The Forty Part Motet (2001), de la artista canadiense Janet Cardiff, es una instalación sonora que deconstruye la monumental obra coral renacentista Spem in alium (1570) de Thomas Tallis mediante 40 altavoces individuales dispuestos en un gran óvalo a la altura del oído humano, cada uno reproduciendo la grabación aislada de un cantante distinto. El verdadero poder del sonido en esta pieza radica en su capacidad para transformar la música en una escultura física y emocional: mientras que en el centro de la sala el espectador percibe la armonía envolvente y celestial de las cuarenta voces unidas, al acercarse a un altavoz específico la masa coral se disuelve en una experiencia profundamente íntima y humana donde se distinguen el timbre único, la respiración y hasta las conversaciones previas de cada intérprete, convirtiendo el desplazamiento del oyente en una mezcla musical personal y catártica.
Que rescatamos: Separar en capas individuales; el público elige a cuál se acerca.

https://www.youtube.com/watch?v=FwVf548Ix8I 

8- Chase bliss audio Generation Loss MKII 
pedal estéreo de degradación de audio y simulación de cinta magnética Recrea con precisión la coloración tonal, la saturación y las fallas mecánicas de videograbadoras VHS, casetes y dictáfonos envejecidos. 
Que rescatamos: Una referencia técnica concreta de qué suena “viejo”: saturación, vaivén de velocidad y fallas de cinta.

https://www.chasebliss.com/generation-loss-mkii 


9- Outerwilds | Signalscope (videojuego)
Herramienta con la que apuntas y sintonizas frecuencias de audio a la distancia; cuando estás fuera de sintonía o lejos, el sonido se escucha apagado, con eco y distorsionado, y al sintonizarlo se vuelve nítido 
Que rescatamos: Apagado y distorsionado cuando estás lejos, nítido cuando sintonizas.

10- Critter & Guitari Pocket Piano (2010):  Se vendió desde 2010, con 16 teclas de arce reales, y trae un parlante incorporado de 3 W, referente fomar 
Que rescatamos: Objeto pequeño, de madera, con parlante incorporado de 3 W.

https://www.wired.com/2010/11/pocket-piano-a-beautiful-hand-made-circuit-bending-synth/ 

## Bibliografía referentes


- Allen, P. (2023, 15 de marzo). *What is hauntology?* Perlego. https://www.perlego.com/knowledge/study-guides/what-is-hauntology
- Basinski, W. (2002–2003). *The disintegration loops* [Álbum]. 2062. Escuchar en YouTube: https://www.youtube.com/watch?v=mjnAE5go9dI
- Cardiff, J. (2001). *The forty part motet* [Instalación sonora]. Registro en video: https://www.youtube.com/watch?v=FwVf548Ix8I
- The Caretaker. (2016–2019). *Everywhere at the end of time* [Álbum]. History Always Favours the Winners. Escuchar en YouTube: https://www.youtube.com/watch?v=wJWksPWDKOc
- Chase Bliss. (2022). *Generation Loss MKII* [Pedal de efectos]. https://www.chasebliss.com/generation-loss-mkii
- Critter & Guitari. (2010). *Pocket Piano* [Sintetizador portátil]. https://www.critterandguitari.com/pocket-piano
- Laboratorio de Antropología y Arqueología Visual UC. (2023, 12 de diciembre). Sonidos de Apiao [Episodio de pódcast]. En *¿Cómo suena nuestra isla?* Spotify. https://open.spotify.com/episode/6S1cDksKuc8zHf0zY7s3zA
- Lucier, A. (1969). *I am sitting in a room* [Composición]. Registro en YouTube: https://www.youtube.com/watch?v=DwPMv53k-a8
- Mobius Digital. (2019). *Outer Wilds* [Videojuego]. Annapurna Interactive. Sobre el signalscope: https://www.mobiusdigitalgames.com/news/separating-the-signal-from-the-noise
- *Pocket piano, a beautiful, hand-made circuit-bending synth*. (2010, noviembre). Wired. https://www.wired.com/2010/11/pocket-piano-a-beautiful-hand-made-circuit-bending-synth/
- Secretaría de Cultura. (2026, 9 de noviembre). *La Fonoteca Nacional presenta Testimonium, una instalación sonora inmersiva del artista danés Jacob Kirkegaard* [Comunicado de prensa]. Gobierno de México. https://www.gob.mx/cultura/prensa/la-fonoteca-nacional-presenta-testimonium-una-instalacion-sonora-inmersiva-del-artista-danes-jacob-kirkegaard
