# Cómo pasamos las ilustraciones a código

## Qué se hizo

1. Partimos de los PNG transparentes finales: zorrito leyendo, pajarito con nota musical y burbujita con corazón.
2. Leímos el canal alfa para separar el trazo visible del fondo transparente.
3. Recortamos el margen transparente y ajustamos cada dibujo manteniendo su proporción al tamaño disponible para la pantalla.
4. Como la pantalla dibuja RGB565 y no decodifica PNG directamente, convertimos cada píxel a una máscara binaria: 1 = trazo negro; 0 = transparente.
5. Agrupamos ocho píxeles por byte y guardamos las tres máscaras como arreglos const en Ilustraciones.h. Así los datos quedan en el código y no hace falta cargar los PNG al encender.
6. dibujarIlustracion() lee las máscaras, pinta los bits 1 de negro y reemplaza los bits 0 con el color crema del fondo. Los envía al controlador ILI934X con blit().

La máscara reduce el peso de las ilustraciones frente a una imagen RGB565 completa y conserva transparencia visual porque el fondo sin tinta se pinta del mismo crema que la pantalla.

## Asignación

- Inicio: los tres personajes aparecen pequeños, con su nombre.
- Cuentos: zorrito leyendo.
- Música: pajarito con nota musical.
- Mensaje activo: burbujita con corazón.

## Qué falta comprobar

El código 6 conserva la resolución objetivo de la pantalla comprada (480×320). Wokwi solo ofrece un ILI9341 simulado de 320×240, así que la vista en el simulador sirve como referencia del trazo, no como prueba de encuadre en el display físico. Tampoco se ha compilado ni ejecutado todavía el firmware completo.