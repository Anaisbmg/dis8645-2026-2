# Interruptor LED táctil capacitivo (MPR121 + Raspberry Pi Pico 2 W)

Toca cualquiera de varios cables de cobre pelados para encender y apagar un LED. Un sensor táctil capacitivo (MPR121) detecta el toque y una Raspberry Pi Pico 2 W cambia el estado del LED. Escrito en C++ con el Pico SDK.

[English version](README.md)

## Componentes

| Cant. | Componente |
|-------|------------|
| 1 | Raspberry Pi Pico 2 W |
| 1 | Módulo sensor táctil capacitivo MPR121 |
| 1 | LED (de cualquier color) |
| 1 | Resistencia de 220 Ω |
| 4 | Cables de cobre (los "interruptores" táctiles) |
| 1 | Protoboard y cables jumper |
| 1 | Cable micro-USB (de datos) |

## Conexiones

### MPR121 a Pico 2 W

| Pin del MPR121 | Pin de la Pico 2 W | Notas |
|----------------|--------------------|-------|
| VIN | 3V3(OUT) (pin 36) | Usar 3.3 V, no 5 V |
| GND | GND (pin 38) | |
| SDA | GP4 (pin 6) | SDA de I2C0 |
| SCL | GP5 (pin 7) | SCL de I2C0 |
| ADDR | sin conectar | La dirección I2C queda en 0x5A |
| IRQ | sin conectar | El código consulta el sensor continuamente |

### Cables de cobre al MPR121

| Pad del MPR121 | Conectar a |
|----------------|------------|
| 0 | Cable de cobre 1 |
| 1 | Cable de cobre 2 |
| 2 | Cable de cobre 3 |
| 3 | Cable de cobre 4 |

Tocar cualquiera de estos cables cambia el estado del mismo LED.

### LED

| Desde | Hasta |
|-------|-------|
| GP15 (pin 20) | Resistencia de 220 Ω |
| Resistencia de 220 Ω | Ánodo del LED (+, pata larga) |
| Cátodo del LED (-, pata corta) | GND |

## Diagrama de conexión

```
        Raspberry Pi Pico 2 W                    MPR121
       +---------------------+              +---------------+
       | GP4  (pin 6)  ------+--- SDA ------+ SDA           |
       | GP5  (pin 7)  ------+--- SCL ------+ SCL           |
       | 3V3  (pin 36) ------+--- 3.3V -----+ VIN           |
       | GND  (pin 38) ------+--- GND ------+ GND           |
       |                     |              | pad 0 --------+--- cable de cobre 1
       |                     |              | pad 1 --------+--- cable de cobre 2
       |                     |              | pad 2 --------+--- cable de cobre 3
       |                     |              | pad 3 --------+--- cable de cobre 4
       | GP15 (pin 20) ---[220 ohm]---(LED+)|               |
       | GND  ---------------------- (LED-) +---------------+
       +---------------------+
```

## Cómo funciona

- La Pico se comunica con el MPR121 por I2C (dirección `0x5A`) y lee el estado táctil cada 20 ms.
- Cuando se toca cualquiera de los cables de cobre, el LED cambia de estado.
- El cambio ocurre solo en el momento del toque, no mientras se mantiene el cable presionado.
- Si no se encuentra el MPR121, el LED parpadea rápido. En ese caso revisa los cables SDA y SCL.
- Los mensajes se imprimen por el puerto serie USB (por ejemplo `Pad 2 touched. LED is now ON`).

## Configuración

Estos valores están al inicio de `main.cpp`:

| Ajuste | Valor por defecto | Descripción |
|--------|-------------------|-------------|
| `LED_PIN` | 15 | Pin GPIO del LED |
| `WIRE_MASK` | `0b0000'0000'1111` | Qué pads del MPR121 tienen cable (un bit por pad, pads 0 a 11) |
| `I2C_SDA_PIN` | 4 | Pin de datos I2C |
| `I2C_SCL_PIN` | 5 | Pin de reloj I2C |
| `TOUCH_THRESHOLD` | 12 | Un valor menor significa más sensibilidad |
| `RELEASE_THRESHOLD` | 6 | Debe ser menor que el umbral de toque |

Ejemplo: cables solo en los pads 0 y 5 significa `WIRE_MASK = 0b0000'0010'0001`.

## Compilar y cargar

1. Instala [Visual Studio Code](https://code.visualstudio.com/) y la extensión **Raspberry Pi Pico**.
2. Abre esta carpeta en VS Code e impórtala como proyecto Pico (placa: **Pico 2 W**).
3. Haz clic en **Compile**.
4. Mantén presionado el botón **BOOTSEL** mientras conectas la Pico por USB. Aparecerá una unidad llamada **RP2350**.
5. Haz clic en **Run**, o arrastra `build/mpr121_led.uf2` a la unidad **RP2350**.

## Consejos

- Mantén los cables de cobre cortos. Un cable muy largo puede comportarse como si siempre estuviera tocado.
- No toques los cables mientras la placa se enciende. El MPR121 calibra su valor base al arrancar.
- Alimenta el MPR121 solo con 3.3 V.

## Archivos del proyecto

| Archivo | Función |
|---------|---------|
| `main.cpp` | Código fuente (controlador del MPR121 y lógica del LED) |
| `CMakeLists.txt` | Configuración de compilación |
| `pico_sdk_import.cmake` | Conecta el proyecto con el Pico SDK |
