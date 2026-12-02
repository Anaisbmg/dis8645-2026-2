# Ecos en extincion - version integrada con audio I2S

## Que hace esta version
- Lee los nueve potenciometros mediante el CD74HC4067.
- Usa el orden de categorias: anfibios, aves, insectos y mamiferos.
- Selecciona una de tres especies por categoria.
- Recorre las cinco posiciones de cada trayectoria temporal e interpola entre ellas.
- Convierte el indice de presencia sonora a BPM con la regla indice x 0,6.
- Cada categoria tiene su propio temporizador y sorteo de probabilidad (0 a 100%).
- Puede reproducir simultaneamente hasta cuatro especies distintas, mezclando sus muestras.
- Envia audio PCM mono de origen, 16 bits y 22050 Hz al MAX98357A por I2S estereo.
- El monitor serial informa cambios de controles y comienzos de sonido; no imprime cada lectura.

## Pines segun el esquematico compartido

| Funcion | GPIO Pico 2W |
|---|---:|
| Multiplexor S0 | GP2 |
| Multiplexor S1 | GP3 |
| Multiplexor S2 | GP4 |
| Multiplexor S3 | GP5 |
| Multiplexor COM | GP26 / ADC0 |
| Boton | GP14 |
| MAX98357A DIN | GP20 |
| MAX98357A BCLK | GP18 |
| MAX98357A LRC / WS | GP19 |

GP15 no se utiliza.

## Requisitos de compilacion
- Raspberry Pi Pico SDK 2.3.1.
- Repositorio `pico-extras` disponible en `~/pico-extras` o indicado mediante `PICO_EXTRAS_PATH`.
- El target `pico_audio_i2s` se obtiene desde pico-extras.

## Compilar en Mac desde la carpeta del proyecto

Si la carpeta de pico-extras esta en `~/pico-extras`, abre la terminal integrada de VS Code en la carpeta del proyecto y ejecuta:

```bash
rm -rf build
cmake -S . -B build -G Ninja \
  -DPICO_BOARD=pico2_w \
  -DPICO_SDK_PATH="$HOME/.pico-sdk/sdk/2.3.1" \
  -DPICO_EXTRAS_PATH="$HOME/pico-extras" \
  -DCMAKE_C_COMPILER="$HOME/.pico-sdk/toolchain/13_2_Rel1/bin/arm-none-eabi-gcc" \
  -DCMAKE_CXX_COMPILER="$HOME/.pico-sdk/toolchain/13_2_Rel1/bin/arm-none-eabi-g++" \
  -DCMAKE_ASM_COMPILER="$HOME/.pico-sdk/toolchain/13_2_Rel1/bin/arm-none-eabi-gcc"
cmake --build build -j4
```

El archivo que se carga en la placa es `build/ecosenextincion.uf2`.

## Prueba
1. Conecta el MAX98357A al parlante mediante OUTP y OUTN.
2. Comprueba que el modulo MAX98357A tenga alimentacion y GND comunes con la Pico.
3. Mantén el parlante conectado al amplificador antes de encenderlo.
4. Mantén la probabilidad de una categoria por encima de 0%.
5. Selecciona una especie y mueve temporalidad para probar distintas trayectorias.
6. Abre el Serial Monitor a 115200 baudios.

## Notas de funcionamiento
- La perilla de especie selecciona valores 1, 2 o 3. Al consultar la matriz temporal y la tabla de audios, el programa convierte internamente a indices 0, 1 o 2.
- La probabilidad 0% impide nuevos sorteos; 100% permite que cada sorteo sea exitoso si esa voz no esta reproduciendo ya.
- El tempo se calcula individualmente para la especie seleccionada de cada categoria. Si el indice llega a 0, esa categoria deja de realizar sorteos.
- Los audios estan guardados como arreglos constantes en `audios_pcm.h`; no se copian completos a RAM.
- Esta version mezcla las cuatro voces en un flujo mono duplicado a izquierda y derecha. El volumen se promedia entre las voces que coinciden para reducir saturacion.
