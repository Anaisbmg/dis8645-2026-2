# Código 6 · integración de ilustraciones

Esta copia parte de codigo_5_2026-12-2 de Google Drive. El código 5 original permanece intacto en Drive.

## Cambios

- Fondo crema (RGB 248, 241, 224) y texto negro.
- Pantalla inicial: muestra los tres personajes en pequeño.
- Cuentos: zorrito leyendo.
- Música: pajarito con nota musical.
- Mensaje activo: burbujita con corazón.
- Ilustraciones.h contiene máscaras de 1 bit listas para dibujarse con el controlador ILI934X.
- assets conserva los PNG transparentes usados para generar las máscaras.
- La resolución se mantiene en 480×320 para la pantalla comprada.

## Sobre el efecto de aparición

El código no implementa una animación de deslizamiento. La pantalla recibe los píxeles por SPI en bloques, así que el dibujo se actualiza progresivamente y puede parecer un barrido.

## Archivos tocados

- Pantallita.cpp: colores, renderizado de personajes y asignación a cada vista.
- Pantallita.h: comentarios de los estados actualizados.
- Ilustraciones.h: datos compactos de las tres ilustraciones.
- EXPLICACION_ILUSTRACIONES.md: pasos para explicar la conversión.