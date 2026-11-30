# Te escucho sonar, Santiago
### Prueba 01 · MPR121 + DFPlayer

Prueba para Raspberry Pi Pico 2 W, un MPR121 y un DFPlayer Mini / MP3-TF-16P. Cada uno de los cuatro electrodos reproduce su propio MP3. El LED de GP15 se enciende mientras hay contacto. Si mantienes el dedo, la pista vuelve a empezar cuando el DFPlayer informa que terminó. Si tocas otro contacto, su pista reemplaza a la anterior. Al soltarlo, vuelve al último contacto que siga presionado. Si sueltas todos, el audio se detiene.

## Conexiones

Haz el cableado con el USB desconectado. Alimenta la Pico por USB y usa una masa común para la Pico, el sensor, el módulo de audio y el LED. Este montaje usa el amplificador integrado del DFPlayer.

| Componente | Terminal | Conexión |
| --- | --- | --- |
| MPR121 | VIN o VCC | 3V3(OUT) de la Pico, pin físico **36** |
| MPR121 | GND | GND de la Pico, pin físico **38** |
| MPR121 | SDA | GP4 de la Pico, pin físico **6** |
| MPR121 | SCL | GP5 de la Pico, pin físico **7** |
| MPR121 | ADD/ADDR | Libre si el módulo ya responde en `0x5A`. Conecta a GND si requiere fijar esa dirección externamente |
| MPR121 | IRQ/INT | Libre, el firmware lee por I²C |
| MPR121 | ELE0, ELE1, ELE2, ELE3 | Un cable a cada una de las cuatro superficies de cobre |
| MPR121 | ELE4 a ELE11 | Libres |
| DFPlayer | VCC | VBUS de la Pico, pin físico **40** (5 V del USB) |
| DFPlayer | GND | GND de la Pico, pin físico **38** |
| DFPlayer | RX | GP0/TX de la Pico, pin físico **1**, con **1 kΩ** en serie |
| DFPlayer | TX | GP1/RX de la Pico, pin físico **2** |
| DFPlayer | SPK1 | Terminal positivo del parlante de 8 Ω / 1 W |
| DFPlayer | SPK2 | Terminal negativo del parlante de 8 Ω / 1 W |
| DFPlayer | Resto de pines | Libres |
| LED de prueba | Ánodo (+) | GP15 de la Pico, pin físico **20**, con **220 Ω** en serie |
| LED de prueba | Cátodo (−) | GND de la Pico, por ejemplo el pin físico **18** |

Cada superficie de cobre se conecta únicamente a su electrodo. El parlante va entre **SPK1 y SPK2**, con ambos terminales aislados de GND. El LED externo es opcional para escuchar las pistas. Si el breakout no trae resistencias de pull-up, instala una de **4,7 kΩ** desde SDA a 3V3 y otra desde SCL a 3V3.

## Preparar la microSD

Usa una microSD FAT32 con espacio para las cuatro pistas. Respalda antes los archivos de cualquier tarjeta que ya uses. El firmware mantiene el comando por índice de la prueba anterior, así que el orden de copia importa. Con la raíz de la tarjeta libre de otros audios, copia estos cuatro archivos **uno por uno, en el orden indicado**, directamente a la raíz. Expulsa la tarjeta e insértala en el DFPlayer antes de alimentar el montaje.

| Electrodo | Nombre en la tarjeta | Origen en Myinstants | Duración final |
| --- | --- | --- | --- |
| ELE0 | `0001.mp3` | [Risa de gato](https://www.myinstants.com/es/instant/cat-laugh-meme-1-15761/) | ~ 5 s |
| ELE1 | `0002.mp3` | [Pato de juguete](https://www.myinstants.com/es/instant/duck-toy-sound-18073/) | ~ 5 s |
| ELE2 | `0003.mp3` | [Resbalón de caricatura](https://www.myinstants.com/es/instant/cartoon-slip-and-fall-27140/) | ~ 5 s |
| ELE3 | `0004.mp3` | [Ronquido mimimimí](https://www.myinstants.com/es/instant/snore-mimimimimimi-76562/) | ~ 5 s |

Los cuatro originales de Myinstants ya eran MP3. El pato y el resbalón se repiten con pausas, la risa termina con un silencio breve y el ronquido se recortó con un fundido. Las pistas duran aproximadamente cinco segundos y están codificadas en MP3 mono, 44,1 kHz y 96 kb/s.

## Cargar y probar

1. Conecta el montaje sin tocar los electrodos durante el arranque. Para cargar el firmware, conecta la Pico manteniendo presionado **BOOTSEL** y copia `santiago_touch_dfplayer.uf2` a la unidad **RP2350**. La placa se reinicia automáticamente.
2. Abre el monitor serie USB en el puerto COM de la Pico a **115200**. Escribe `?`: debe aparecer el conteo de **4 archivos**. `p` recorre las cuatro pistas y `s` detiene el audio. Esto permite verificar el DFPlayer incluso si el sensor no responde.
3. Toca ELE0 a ELE3 uno por uno. Mantén un dedo durante más de cinco segundos para probar la repetición. El monitor muestra el electrodo detectado y la pista solicitada. Si el LED externo parpadea rápidamente, revisa que el MPR121 esté conectado y tenga la dirección `0x5A`.
4. El DFPlayer parte en **8/30**. Ajusta el volumen con `+` o `-` desde el monitor, con un tope de prueba de **14/30**. Si el parlante se calienta, desconecta el USB.

Extrae el proyecto en una ruta sin comas. Abre en VS Code la carpeta que contiene `CMakeLists.txt` con **Archivo → Abrir carpeta**. Con el SDK 2.3.1, **Compile Project** ejecuta CMake primero para generar `build/build.ninja` y después compila. **Run Project** compila y carga el firmware por USB. Ambas tareas se pueden ejecutar desde **Tasks → Run Task**. Los archivos `main.cpp` y `dfplayer.cpp` contienen el código del sensor y de audio, respectivamente.

## Segunda etapa

El segundo MPR121 puede compartir 3V3, GND, SDA y SCL. Su ADDR se conecta al nivel lógico de **3,3 V del MPR121** para la dirección `0x5B`, y el primero sigue en `0x5A`. Habrá que habilitar ambos sensores en el firmware y mapear los 24 electrodos a sus pistas. El DFPlayer reproduce una pista a la vez.
