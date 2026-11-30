# MiAudio – test-03

Sampler para Daisy Pod: graba lo que entra por el jack de audio (hasta 30 s), lo reproduce en bucle y permite modificarlo con 5 efectos.

## Controles

| Control | Función |
| --- | --- |
| SW1 | Grabar. Al presionar se borra el audio anterior y empieza una nueva grabación. Se detiene al volver a presionar o al llegar a 30 s. |
| SW2 | Restaura todos los efectos a sus valores base (el LED 2 destella en blanco) |
| Switch del encoder | Cambia el efecto a editar |
| Giro del encoder | Sube o baja el valor del efecto seleccionado |
| Potenciómetro 2 | Volumen |
| LED 1 | Parpadea en rojo mientras graba |
| LED 2 | Color del efecto seleccionado. El brillo indica su valor |

## Efectos

| Efecto | LED 2 | Rango | Paso por clic | Valor base |
| --- | --- | --- | --- | --- |
| Velocidad | rojo | -100 % a 200 % (0 = detenido, negativo = reversa) | 5 % | 100 % |
| Pitch | verde | 100 a 20.000 Hz | 1 semitono | ~1414 Hz (sin cambio) |
| Bit crushing | azul | de limpio a muy sucio (reduce bits y frecuencia de muestreo) | 2 % | limpio |
| Reverb | morado | mezcla 0 a 80 %, cola cada vez más larga | 2 % | sin reverb |
| Trémolo | amarillo | profundidad 0 a 100 %, oscilación de 2 a 12 Hz | 2 % | sin trémolo |

Cada efecto guarda su valor al cambiar a otro.

## Pantalla TFT ST7789 1.54" (240x240, SPI)

| Pantalla | Daisy Seed | Conector P2 del Pod (Rev5) |
| --- | --- | --- |
| GND | GND | 12 |
| VCC | 3V3 digital | 10 |
| SCL | D8 | 2 |
| SDA | D10 | 4 |
| RES | D12 | 6 |
| DC | D11 | 5 |
| CS | D7 | 1 |
| BLK | 3V3 digital | 10 |

- **Sin grabar:** grilla de 8x8 puntos con el color del efecto seleccionado. Con todos los efectos en su valor base está quieta y ordenada. Mientras más se editan los efectos (se suman los 5), más rápido y descontrolados se mueven los puntos. En velocidad y pitch, subir o bajar cuenta igual. SW2 los devuelve a su lugar.
- **Grabando:** texto GRABANDO, círculo rojo parpadeante, cuenta regresiva de 30 a 0 y barra de tiempo restante.
