# test-06

Versión completa del dispositivo para **Daisy Pod Rev 5**: grabar, editar con 8 efectos, guardar en la mezcla de 60 s y reproducirla. La mezcla queda en la tarjeta SD, así se conserva al apagar.

Toma como base el `Modo Editar` de `test-05`, las correcciones de la revisión v04 y lo que el README describe en *Coreografía*, *Audio* y *Luces*. La pantalla sigue [`funcionamiento_pantalla_sampler.json`](./funcionamiento_pantalla_sampler.json) y, para medidas y colores, [`pdfs/visuales.pdf`](../../pdfs/visuales.pdf).

Compila sin errores ni advertencias. **Todavía no se ha probado en el Pod.**

## Controles

| Control | Neutro | Grabando | Editando |
|---|---|---|---|
| SW1 (`botonGrabar`) | Empieza a grabar | Corta la grabación (mínimo 0,5 s) | Guarda el audio en la mezcla |
| SW2 (`botonReproducir`) | Reproduce o detiene la mezcla | — | — |
| Giro del encoder | — | — | Elige el efecto (9 posiciones) |
| Botón del encoder (`guardarEdicion`) | — | — | Aplica el efecto al audio |
| Perillas 1 y 2 | — | — | Los 2 parámetros del efecto |
| Potenciómetro en D22 (`volumenGeneral`) | Volumen | Volumen | Volumen |

- La grabación dura como máximo 6 s y entra por el jack de audio del Pod.
- Al editar, un audio puede crecer hasta 24 s (por ejemplo con Velocidad a 0,25x). Si se corta, la pantalla muestra **guardado 24s**.
- Al terminar de grabar se pasa directo a editar.
- Si se cambia de efecto sin presionar `guardarEdicion`, los cambios se pierden.
- Grabar mientras suena la mezcla la detiene. Después de guardar, la mezcla queda detenida.
- Con 60 audios (60/60) ya no se puede grabar.

## Efectos

| # | Nombre | Color | Perilla 1 | Perilla 2 |
|---|---|---|---|---|
| 1 | Neutro | `#F04455` | — | — |
| 2 | Ascenso | `#83D64A` | Attack 0,005–3 s | Release 0,005–3 s |
| 3 | Rebote | `#9B4ACB` | Tamaño (feedback 0,30–0,97) | Mezcla seco/mojado |
| 4 | Tono | `#354FE8` | −12 a +12 semitonos | Mezcla seco/mojado |
| 5 | Pulsacion | `#F4D735` | Rapidez 0,5–15 Hz | Profundidad |
| 6 | Triturador | `#65D8E8` | Bits | Muestras por segundo |
| 7 | Roboto | `#F39A35` | Frecuencia 20–2000 Hz | Mezcla seco/mojado |
| 8 | Velocidad | `#FFFFFF` | 0,25x a 2x (de 0,45 a 0,55 = 1x) | Inercia |
| 9 | Filtro | `#F27BC1` (no está en el JSON) | Pasa altos 20–5000 Hz | Pasa bajos 200–14000 Hz |

Los colores son los del JSON. Los usan la pantalla y los LEDs. La pantalla no tiene tildes: "Pulsación" se ve como `Pulsacion`.

- **Ascenso**: el audio aparece desde el silencio al inicio de cada vuelta (attack) y se apaga antes de terminar (release).
- **Tono**: usa el cambio de tono propio de `test-04`, porque el `PitchShifter` de DaisySP baja mal el tono (revisión v04).
- **Velocidad**: funciona como una cinta: más rápido también suena más agudo.

## Conexiones

### Pantalla TFT 2,4" (ILI9341, 240 × 320, se usa acostada)

| Pantalla | Daisy Seed |
|---|---|
| VCC | 3V3 digital |
| GND | GND |
| CS | D7 |
| RESET | D12 |
| DC | D11 |
| SDI (MOSI) | D10 |
| SCK | D8 |
| LED | 3V3 digital |
| SDO (MISO) | sin conectar |
| T_* (táctil) | sin conectar |

Son los mismos pines de la ST7789 de `test-04`. Si la imagen sale de cabeza o con el rojo y el azul cambiados, ver `PANTALLA_ORIENTACION` en `PantallaILI9341.h`.

### Potenciómetro de volumen general

| Potenciómetro | Daisy Seed |
|---|---|
| Extremo 1 | 3V3 analógico |
| Centro | D22 (ADC7) |
| Extremo 2 | AGND |

## Tarjeta SD

Formateada en FAT32. Al encender se carga la mezcla mientras se ve la presentación. Si la tarjeta está vacía se crea `mezcla.wav` con 60 s de silencio, lo que demora unos segundos la primera vez.

| Archivo | Qué es |
|---|---|
| `mezcla.wav` | Los 60 s de la mezcla (32 kHz, mono, 16 bits, 3,8 MB). Se puede escuchar en el computador. |
| `audios.txt` | Una línea por audio: `segmento largo linea efectosUsados ultimoEfecto`. Solo sirve para dibujar los círculos. |

Sin tarjeta el dispositivo funciona igual, pero la mezcla se pierde al apagar y la pantalla muestra **sin sd**.

Una `mezcla.wav` de la versión anterior (48 kHz) no calza en tamaño y se reemplaza por una vacía.

## Memoria

| Qué | Formato | Tamaño |
|---|---|---|
| Mezcla (60 s) | `int16_t`, 32 kHz | 3,8 MB en SDRAM |
| 2 buffers de edición (24 s cada uno) | `int16_t`, 32 kHz | 1,5 MB cada uno en SDRAM |
| Grabación | Directo en el buffer de edición | 0 |
| Imagen de la pantalla | 1 byte por píxel (paleta de 256 colores) | 75 KB en SRAM |

En total la SDRAM usa 7,3 MB de 64 MB.

La mezcla se guarda en 16 bits, que no admite valores sobre 1. Por eso, al sumar cada audio, lo que pasa de 0,8 se satura suave. Con muchos audios encima la mezcla se va distorsionando para siempre.

## Archivos

| Archivo | Qué es |
|---|---|
| `main.cpp` | Estados de la máquina, controles y audio |
| `ajustes.h` | Duraciones, cantidades, estados y colores de los efectos |
| `Grabar.h/.cpp` | Modo grabar (graba directo en la memoria de `ModoEditar`) |
| `ModoEditar.h/.cpp` | Modo editar: encoder, perillas y `guardarEdicion` |
| `Mezcla.h/.cpp` | La mezcla de 60 s: sumar audios al azar y reproducir |
| `SDCard.h/.cpp` | Leer y escribir la mezcla en la tarjeta |
| `Pantalla.h/.cpp` | Las vistas: presentación, neutro, grabación, edición y guardado |
| `PantallaILI9341.h/.cpp` | Controlador de la pantalla, con paleta de 256 colores |
| `Lucecitas.h/.cpp` | Los 2 LEDs del Pod |
| `texto.h` | Escribir números como texto (reemplaza a `snprintf`) |
| `efectos/` | Un `.h` y un `.cpp` por efecto, más la clase base `Efecto` |
| `funcionamiento_pantalla_sampler.json` | Especificación de la pantalla |

## Compilar y cargar

```
make
make program-dfu
```

Se compila con `-Os` (optimizar tamaño): con `-O2` el programa llenaba el 99,97 % de la memoria flash del Daisy (128 KB). Con `-Os` ocupa el **97,2 %**. Si se agrega algo más y no cabe, hay que usar el bootloader de Daisy (`APP_TYPE = BOOT_SRAM` en el `makefile`).
