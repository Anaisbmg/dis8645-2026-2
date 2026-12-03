# editar/ — Modo Editar del sampler

Efectos para un sampler hecho con Daisy Seed y Daisy Pod. Cada efecto es una clase independiente que se puede usar en otros proyectos.

## Archivos

| Archivo | Qué es |
|---|---|
| `Efecto.h` | Clase base de todos los efectos, más ayudantes para pasar una perilla (0..1) a un rango |
| `efectos/*.h` | Un archivo por efecto |
| `ModoEditar.h/.cpp` | Lógica del modo: encoder, perillas, guardar efecto y guardar en la mezcla |

## Efectos (posición del encoder)

| # | Efecto | Perilla 1 | Perilla 2 |
|---|---|---|---|
| 1 | Limpio | — | — |
| 2 | Filtros | Pasa altos 20–5000 Hz | Pasa bajos 200–16000 Hz |
| 3 | Envolvente | Attack 0.005–1.5 s | Release 0.02–2 s |
| 4 | Pitching | −12 a +12 semitonos | Dry/Wet |
| 5 | Reverb | Feedback 0.30–0.97 | Dry/Wet |
| 6 | Trémolo | 0.5–15 Hz | Profundidad |
| 7 | Bit Crush | Bitcrush 0–1 | Downsample 0–0.95 |
| 8 | Ring Mod | 20–2000 Hz | Dry/Wet |
| 9 | Velocidad | 0.25x–2x (centro = 1x) | Inercia |

## Usar un efecto en otro proyecto

1. Copia `Efecto.h` y el archivo del efecto (por ejemplo `efectos/Tremolo.h`), respetando las carpetas.
2. Usa el efecto así:
   ```cpp
   #include "efectos/Tremolo.h"
   EfectoTremolo trem;
   trem.Iniciar(48000);                        // 1 vez
   trem.CambiarParametros(perilla1, perilla2); // cuando cambian las perillas
   float salida = trem.Procesar(entrada);      // por cada muestra
   ```
3. Reverb y Pitching reciben su memoria desde afuera, para poder guardarla en la SDRAM. Revisa `ModoEditar.cpp`.
4. Reverb necesita `USE_DAISYSP_LGPL = 1` en el Makefile.

## Agregar un efecto nuevo

1. Crea `efectos/MiEfecto.h` copiando uno existente, por ejemplo `Tremolo.h`.
2. Completa `Preparar()`, `Actualizar()` y `Procesar()`.
3. En `ModoEditar.cpp`, inclúyelo, crea el objeto y agrégalo a la lista `efectos[]`. Si cambia la cantidad, actualiza `CANTIDAD_POSICIONES` en `ModoEditar.h`.

## Licencias

- DaisySP: MIT
- DaisySP-LGPL (ReverbSc): LGPL-2.1
