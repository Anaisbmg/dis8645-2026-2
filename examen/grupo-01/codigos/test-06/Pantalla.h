// =============================================================
//  Pantalla.h  -  lo que se ve en cada momento
// =============================================================
//  sigue funcionamiento_pantalla_sampler.json (y pdfs/visuales.pdf
//  para proporciones y colores). fondo negro, texto blanco:
//    presentacion -> nombre del proyecto + animacion breve
//    neutro       -> 3 lineas de circulos que van de derecha a izquierda.
//                    cada circulo es un audio: su tamano es la duracion y
//                    su color el del ultimo efecto. contador x/60 arriba a
//                    la derecha y "neutro" abajo a la derecha
//    grabacion    -> esfera de puntos de colores que se expande y contrae,
//                    cuenta regresiva 00:06 -> 00:00 y el texto grabando
//    edicion      -> las mismas lineas, todas del color del efecto, de
//                    izquierda a derecha. nombre del efecto (en su color)
//                    arriba y "editar..." o "guardado" abajo
//    guardado     -> lineas congeladas que alternan los colores de los
//                    efectos usados
//  entre una vista y otra hay una transicion de desvanecer
//
//  donde se llama:
//    al encender               -> Iniciar()
//    en el programa principal  -> Actualizar() lo mas seguido posible
// =============================================================
#pragma once
#include "PantallaILI9341.h"
#include "ajustes.h"
#include "Mezcla.h"
#include "Grabar.h"
#include "ModoEditar.h"
#include "SDCard.h"

enum Vista
{
    VISTA_PRESENTACION = 0,
    VISTA_NEUTRO,
    VISTA_GRABACION,
    VISTA_EDICION,
    VISTA_GUARDADO,
};

// numeros de la paleta de colores (ver PantallaILI9341.h)
enum ColorPaleta
{
    COLOR_NEGRO = 0,
    COLOR_BLANCO,
    COLOR_GRIS,
    COLOR_EFECTO,                                  // 9 colores, uno por efecto
    COLOR_ESFERA = COLOR_EFECTO + CANTIDAD_POSICIONES, // 5 colores de la esfera
};

// nombre del proyecto en la presentacion. el readme no lo define, se usa
// el de la decision 5 de la revision v02
constexpr const char* NOMBRE_PROYECTO = "GRUPO-01";

class Pantalla
{
  public:
    PantallaILI9341 tft;
    bool            hayPantalla;

    // de donde saca la informacion que dibuja
    Mezcla*     mezcla;
    Grabar*     grabar;
    ModoEditar* modoEditar;
    SDCard*     sdCard;

    // la vista que pide el programa principal y la que se ve ahora. son
    // distintas mientras dura el desvanecer
    int   vistaPedida;
    int   vistaActual;
    float brillo; // 0 = negro, 1 = colores completos

    uint32_t ultimoCuadro;    // en milisegundos
    uint32_t inicioVista;     // cuando empezo la vista actual
    float    desplazamiento;  // cuanto se han movido las lineas, en pixeles
    int      audiosVisibles;  // circulos que se dibujan en las lineas
    int      guardadosVistos; // para notar un guardarEdicion nuevo
    uint32_t momentoGuardado; // cuando se mostro "guardado"
    float    avanceCarga;     // barra al encender (0 a 1, -1 = no hay)

    void Iniciar(uint8_t* memoriaImagen);
    void Actualizar();

    // ---- cada vista ----
    void DibujarPresentacion();
    void DibujarNeutro();
    void DibujarGrabacion();
    void DibujarEdicion();
    void DibujarGuardado();

    // ---- ayudantes ----
    // dibuja las 3 lineas. colorFijo = -1: cada audio con su color y los
    // puntos vacios en blanco. si no, todo del color de ese efecto
    void DibujarLineas(float corrimiento, int colorFijo);
    void DibujarCirculoRepetido(float x, int y, int radio, uint8_t color);
    void DibujarContador();
    int  RadioSegunDuracion(uint32_t largo);
    int  LineaY(int linea);
    float RadioEsfera(float segundosGrabados);
    void TextoArribaDerecha(const char* texto, uint8_t color);
    void TextoAbajoDerecha(const char* texto);
};
