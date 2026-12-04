# Te escucho sonar, Santiago

Firmware C++ para una Raspberry Pi Pico 2 W, dos MPR121 y un DFPlayer Mini. Dos LED confirman los toques de los módulos, cuatro indican los recorridos, dos muestran el estado del sampler y uno indica toques simultáneos. Un solo punto activo reproduce su pista en bucle. Con dos o más puntos activos, el audio se detiene y se enciende el LED de toques simultáneos. Al quedar un solo punto activo, su pista vuelve a sonar desde el inicio.

## Editar, compilar y cargar en VS Code

1. Abre en VS Code la carpeta que contiene `CMakeLists.txt`. El proyecto está configurado para las versiones instaladas en este equipo, Pico SDK y picotool 2.3.1, CMake 4.3.4 y Ninja 1.13.2. Si CMake Tools pide un preset, selecciona **Raspberry Pi Pico 2 W**.
2. Usa **Ctrl+Shift+B** para configurar CMake y compilar. Guarda los cambios antes de compilar. El UF2 y los archivos de IntelliSense quedan en `%USERPROFILE%\AppData\Local\Temp\<nombre de la carpeta del proyecto>\build`.
3. Con la Pico conectada por USB, abre **Tasks: Run Task** en la paleta de comandos y ejecuta **Run Project**. Esta tarea vuelve a compilar, verifica la escritura y reinicia la Pico. Si el firmware anterior impide el reinicio automático o picotool no detecta la placa, mantén presionado **BOOTSEL** mientras conectas el USB y vuelve a ejecutar **Run Project**.
4. Abre **Serial Monitor**, elige el puerto USB de la Pico y usa **115200**. En este equipo el puerto habitual es `COM10`. Si Windows lo reasigna después de cargar, selecciona el que reaparezca. El UART que conecta la Pico al DFPlayer funciona a **9600**.

Para cargar el firmware incluido, conecta la Pico mientras mantienes presionado **BOOTSEL** y copia `firmware/Santiago_V4_Multitoque_9_LEDs.uf2` a la unidad USB que aparece.

| Archivo | Qué puedes cambiar |
| --- | --- |
| `main.cpp` | Buses, pines, dirección, cantidad de electrodos por sensor y pines del potenciómetro, el interruptor y el LED de toques simultáneos. |
| `MPR121.h` y `MPR121.cpp` | Inicialización, filtros, lectura I²C y umbrales compartidos de 60 para toque y 20 para liberación. |
| `DFPlayer.h` y `DFPlayer.cpp` | UART y comandos de audio, incluido el nivel de volumen. |
| `Sampler.h` y `Sampler.cpp` | Detección de toques simultáneos, asignación de pistas, LED, lectura del potenciómetro y diagnóstico. |

## Conexiones

| Señal | MPR121 1 | MPR121 2 |
| --- | --- | --- |
| Bus y dirección | `I2C0`, `0x5A` | `I2C1`, `0x5A` |
| SDA | GP4, pin físico 6 | GP2, pin físico 4 |
| SCL | GP5, pin físico 7 | GP3, pin físico 5 |
| Alimentación | 3V3(OUT), pin físico 36 | 3V3(OUT), pin físico 36 |
| GND | Masa común de la Pico | Masa común de la Pico |
| LED de confirmación | GP15, pin físico 20 | GP14, pin físico 19 |
| Electrodos y pistas | ELE0–ELE11 → 01–12 | ELE0–ELE8 → 13–21 |

Para cada LED, conecta el ánodo al GPIO con una resistencia de 220 Ω en serie y el cátodo a GND. Mantén `ADD/ADDR` en la configuración del módulo para `0x5A`. En los módulos que ya traen `ADD/ADDR` unido a GND, puedes dejar ese pin sin cable. El firmware usa sondeo I²C y deja libres los pines IRQ.

| Puntos | Recorrido | GPIO | Pin físico |
| --- | --- | --- | --- |
| 1–5 | Nicolas :) / Micro | GP16 | 21 |
| 6–10 | Santiago Cifuentes Vélez / Bici | GP17 | 22 |
| 11–15 | Francisca Palma / Metro | GP18 | 24 |
| 16–20 | Tomaz / Colectivo | GP19 | 25 |
| 21 | República | GP16–GP19 | 21, 22, 24 y 25 |

El punto 21, ELE8 del segundo MPR121, enciende los cuatro LED de recorrido. Al soltarlo, quedan encendidos los LED de los recorridos que sigas tocando. El monitor serie muestra el recorrido junto al número de pista.

### Interruptor de encendido

| Componente | GPIO | Pin físico | Estado |
| --- | --- | --- | --- |
| SW1 | GP22 | 29 | Cerrado = ON, abierto = OFF |
| LED verde | GP20 | 26 | Sampler activo |
| LED rojo | GP21 | 27 | Sampler inactivo o iniciando |

Conecta el otro terminal de SW1 a GND. Conecta el ánodo de cada LED de estado a su GPIO con una resistencia de **330 Ω** en serie y ambos cátodos a GND (por ejemplo, el pin físico 28). El firmware activa el pull-up interno para SW1 y filtra los rebotes durante 30 ms. Con el contacto cerrado, se enciende el verde y el sampler responde a los toques. Al abrirlo, se enciende solo el rojo y el DFPlayer detiene el audio.

### LED de toques simultáneos

Conecta el ánodo del LED amarillo a **GP13 (pin físico 17)** con una resistencia de **330 Ω** en serie y el cátodo a **GND (pin físico 18)**. El LED se enciende cuando el sampler detecta dos o más puntos entre ambos módulos.

| DFPlayer Mini | Conexión |
| --- | --- |
| VCC | VBUS, pin físico 40, con la Pico alimentada por USB |
| GND | Masa común, por ejemplo pin físico 38 |
| RX | GP0, pin físico 1, con resistencia de 1 kΩ en serie |
| TX | GP1, pin físico 2 |
| SPK1 y SPK2 | Un terminal del parlante de 8 Ω y 1 W en cada pin, ambos aislados de GND |

Conserva los 21 MP3 de la prueba anterior en la raíz de la tarjeta. La orden `0x03` del DFPlayer usa el índice de la tarjeta. Si algún índice dispara un archivo distinto después de rehacer la microSD, copia los archivos en orden de `0001.mp3` a `0021.mp3`.

### Potenciómetro B500K

Conecta el potenciómetro de volumen con el USB desconectado. Funciona como divisor de 3,3 V para la entrada analógica de la Pico.

| Terminal del B500K | Conexión a la Pico 2 W |
| --- | --- |
| Un extremo | AGND, pin físico 33 |
| Pata central (cursor) | GP26 / ADC0, pin físico 31 |
| Otro extremo | 3V3(OUT), pin físico 36 |

Instala un capacitor cerámico de **100 nF (104)** entre GP26 y AGND, cerca de la Pico, para estabilizar la lectura de este potenciómetro de 500 kΩ. Si el volumen sube al girar en la dirección contraria a la deseada, intercambia las dos patas exteriores. Parte con la perilla al mínimo y sube gradualmente con el parlante conectado.

## Prueba en la Pico

Pon el interruptor en ON y comprueba que se encienda el verde. Durante la reproducción, pásalo a OFF y comprueba que se encienda solo el rojo y se detenga el audio, incluso si mantienes un punto tocado. Vuelve a ON y prueba un punto para verificar que el sampler responda.

1. Envía `e` por USB serie. Con ambos sensores operativos, debes ver `canales activos=12/12 | OVCF=0` y `canales activos=9/9 | OVCF=0`. Envía `?` para consultar la cantidad de archivos de la microSD.
2. Toca ELE0 del primer módulo. Debe sonar la pista **01**, encenderse GP15 junto con GP16 y aparecer `MPR121 1 / I2C0 / ELE0 -> pista 01.`. Mantén el toque hasta que termine la pista y comprueba que vuelva a empezar.
3. Sin soltar el primer toque, toca ELE0 del segundo módulo. El audio se detiene y el LED amarillo se enciende. Prueba también dos puntos del mismo módulo.
4. Suelta el segundo toque. El LED amarillo se apaga y vuelve a sonar desde el inicio la pista **01**. Suelta el primero. GP15 se apaga y el audio se detiene.
5. Para comprobar el aislamiento de fallas, desconecta el USB, deja uno de los módulos fuera del circuito y vuelve a encender. `e` debe mostrar `responde=no` para ese módulo, y el otro debe mantener su pista y su LED.
6. Mantén tocado el punto 1 y gira la perilla para escuchar el cambio de volumen. Envía `v` con la perilla al mínimo, al centro y al máximo para comprobar los niveles `0/30`, cerca de `15/30` y `30/30`. En las pistas ajustables, `+` y `-` cambian el volumen temporalmente hasta que la perilla pase a otro nivel.
7. Toca un punto de volumen fijo (**4, 5, 10, 11, 14, 15, 19 o 21**). Gira la perilla y comprueba con `v` que el volumen solicitado sigue en `30/30`. Al pasar a un punto ajustable, se recupera la posición de la perilla.

Si un módulo deja de responder, el firmware libera sus contactos después de tres lecturas fallidas y vuelve a intentar inicializarlo cada segundo. Si `e` muestra `OVCF=1`, el propio MPR121 está en modo Stop. Revisa el módulo antes de cortar y restaurar la alimentación para comprobarlo de nuevo.
