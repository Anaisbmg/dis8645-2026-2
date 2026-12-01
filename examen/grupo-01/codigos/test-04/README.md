# MiAudio – test-04

Sampler para Daisy Pod: graba lo que entra por el jack de audio (hasta 30 s), permite modificarlo con 5 efectos y lo guarda en la memoria SD. Los sonidos guardados suenan superpuestos.

## Controles

| Control | Función |
| --- | --- |
| SW1 | Grabar un sonido nuevo, con los efectos en su valor base. Se detiene al volver a presionar o al llegar a 30 s. Si hay un sonido sin guardar, primero lo guarda en la SD. |
| SW2 | Guarda el sonido en la SD con sus efectos. Desde ahí ya no se puede editar. |
| Switch del encoder | Cambia el efecto a editar |
| Giro del encoder | Sube o baja el valor del efecto seleccionado. Bloqueado si no hay un sonido nuevo |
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

Cada efecto conserva su valor al cambiar a otro. Al grabar un sonido nuevo todos vuelven a su valor base.

## Memoria SD

Tarjeta formateada en FAT32. Se puede poner o cambiar sin reiniciar; los sonidos que ya tenga se cargan solo al encender.

- Cada sonido es un archivo con sus efectos aplicados: `SON001.WAV`, `SON002.WAV`... (48 kHz, 16 bits, estéreo). El volumen no se guarda.
- Dura una vuelta completa a la velocidad elegida, más la cola de la reverb, con un máximo de 60 s. Con la velocidad en 0 % no se guarda.
- Al guardar hay silencio y la pantalla muestra GUARDANDO. Después todo suena desde el inicio.
- Los sonidos guardados parten juntos. El más largo define el ciclo: los más cortos suenan una vez y esperan. Se suman sin atenuar, así que con muchos conviene bajar el volumen.
- Al grabar no suena nada. Al editar suena solo el sonido nuevo, en bucle.
- Caben 4 min 30 s en total, con un máximo de 64 sonidos. Para borrar sonidos hay que hacerlo en el computador.

| Aviso | Significado |
| --- | --- |
| SIN SD | No hay tarjeta o no responde |
| ERROR SD | La tarjeta no está en FAT32 o falló la lectura o escritura |
| SD LLENA | No queda espacio en la tarjeta, o ya existe SON999.WAV |
| MEMORIA LLENA | No caben más sonidos en la memoria del Daisy |
| VELOCIDAD 0 | El sonido está detenido y no se puede guardar |

Con cualquier aviso, SW2 conserva el sonido y su edición. SW1 también lo conserva con MEMORIA LLENA y VELOCIDAD 0; con los avisos de la SD lo descarta y graba.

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

- **Sin grabar:** grilla de 8x8 puntos con el color del efecto seleccionado. Muestra solo ese efecto: está quieta si está en su valor base y se mueve más mientras más se edita.

| Efecto | Movimiento de los puntos |
| --- | --- |
| Velocidad | Avanzan de lado según la velocidad: a la derecha, a la izquierda en reversa, quietos en 0 % |
| Pitch | Suben (agudo) o bajan (grave) y vibran cada vez más rápido |
| Bit crushing | Saltan a tirones a una grilla cada vez más gruesa |
| Reverb | Ondas que se alejan del centro |
| Trémolo | Crecen y se achican a la misma frecuencia que el trémolo |

- **Grabando:** texto GRABANDO, círculo rojo parpadeante, cuenta regresiva de 30 a 0 y barra de tiempo restante.
- **Guardando o cargando:** texto GUARDANDO o CARGANDO y barra de avance.
