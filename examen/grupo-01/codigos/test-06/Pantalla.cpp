#include "Pantalla.h"
#include "texto.h"
#include <cmath>
#include <cstring>

using namespace daisy;

// un cuadro cada 40 ms como minimo. enviar la imagen completa demora
// otro poco, asi que quedan unos 8 a 10 cuadros por segundo
constexpr uint32_t MS_POR_CUADRO = 40;

// cuanto dura cada mitad del desvanecer (apagar y encender), en segundos
constexpr float SEGUNDOS_DESVANECER = 0.25f;

// cuanto se ve "guardado" despues de presionar guardarEdicion
constexpr uint32_t MS_TEXTO_GUARDADO = 1500;

// cada segmento de 1 s ocupa este ancho en las lineas. asi el ciclo
// completo de 60 s cabe justo en el ancho de la pantalla, y un circulo
// que sale por la izquierda vuelve a entrar por la derecha
constexpr float PIXELES_POR_SEGMENTO
    = (float)PANTALLA_ANCHO / (float)CANTIDAD_SEGMENTOS;

// colores de las franjas de la esfera de grabacion (pdfs/visuales.pdf),
// de arriba hacia el centro. abajo se repiten en espejo
static const ColorEfecto COLORES_ESFERA[5] = {
    {243, 130, 50},  // naranjo
    {85, 95, 235},   // azul
    {245, 225, 30},  // amarillo
    {165, 235, 125}, // verde claro
    {232, 22, 110},  // rosado fuerte (el ecuador)
};

void Pantalla::Iniciar(uint8_t* memoriaImagen)
{
    hayPantalla = tft.Iniciar(memoriaImagen);

    // la paleta se arma una sola vez: despues solo se usan los numeros
    tft.DefinirColor(COLOR_NEGRO, 0, 0, 0);
    tft.DefinirColor(COLOR_BLANCO, 255, 255, 255);
    tft.DefinirColor(COLOR_GRIS, 150, 150, 150);
    for(int i = 0; i < CANTIDAD_POSICIONES; i++)
        tft.DefinirColor(COLOR_EFECTO + i,
                         COLORES_EFECTOS[i].rojo,
                         COLORES_EFECTOS[i].verde,
                         COLORES_EFECTOS[i].azul);
    for(int i = 0; i < 5; i++)
        tft.DefinirColor(COLOR_ESFERA + i,
                         COLORES_ESFERA[i].rojo,
                         COLORES_ESFERA[i].verde,
                         COLORES_ESFERA[i].azul);

    vistaPedida     = VISTA_PRESENTACION;
    vistaActual     = VISTA_PRESENTACION;
    brillo          = 0.0f; // la presentacion aparece desde negro
    ultimoCuadro    = System::GetNow();
    inicioVista     = ultimoCuadro;
    desplazamiento  = 0.0f;
    audiosVisibles  = 0;
    guardadosVistos = 0;
    momentoGuardado = 0;
    avanceCarga     = -1.0f;
}

void Pantalla::Actualizar()
{
    uint32_t ahora = System::GetNow();

    // sin pantalla se cambia de vista al tiro, para que el programa
    // principal no se quede esperando un desvanecer que no ocurre
    if(!hayPantalla)
    {
        vistaActual = vistaPedida;
        return;
    }

    if(ahora - ultimoCuadro < MS_POR_CUADRO)
        return;
    // tiempo desde el cuadro anterior. se limita para que una pausa larga
    // (por ejemplo leyendo la tarjeta) no produzca un salto enorme
    float segundos = (float)(ahora - ultimoCuadro) / 1000.0f;
    if(segundos > 0.2f)
        segundos = 0.2f;
    ultimoCuadro = ahora;

    // ---- desvanecer: se apaga la vista vieja y se enciende la nueva ----
    if(vistaPedida != vistaActual)
    {
        brillo -= segundos / SEGUNDOS_DESVANECER;
        if(brillo <= 0.0f)
        {
            brillo      = 0.0f;
            vistaActual = vistaPedida;
            inicioVista = ahora;
            if(vistaActual == VISTA_EDICION)
            {
                // se parte sin el "guardado" de una edicion anterior
                guardadosVistos = modoEditar->cantidadGuardados;
                momentoGuardado = 0;
            }
        }
    }
    else if(brillo < 1.0f)
    {
        brillo += segundos / SEGUNDOS_DESVANECER;
        if(brillo > 1.0f)
            brillo = 1.0f;
    }

    // ---- movimiento de las lineas ----
    // todas a la misma velocidad: una vuelta completa en 60 s, igual que
    // la mezcla. en guardado la grafica queda congelada
    if(vistaActual != VISTA_GUARDADO)
    {
        desplazamiento += segundos * PIXELES_POR_SEGMENTO;
        if(desplazamiento >= PANTALLA_ANCHO)
            desplazamiento -= PANTALLA_ANCHO;
    }

    tft.Limpiar();
    switch(vistaActual)
    {
        case VISTA_PRESENTACION: DibujarPresentacion(); break;
        case VISTA_NEUTRO: DibujarNeutro(); break;
        case VISTA_GRABACION: DibujarGrabacion(); break;
        case VISTA_EDICION: DibujarEdicion(); break;
        case VISTA_GUARDADO: DibujarGuardado(); break;
    }
    tft.EnviarTodo(brillo);
}

// =============================================================
//  vistas
// =============================================================

void Pantalla::DibujarPresentacion()
{
    float segundos = (float)(System::GetNow() - inicioVista) / 1000.0f;

    if(segundos < 1.5f)
    {
        // primero el nombre del proyecto, centrado
        int ancho = (int)strlen(NOMBRE_PROYECTO) * Font_16x26.FontWidth;
        tft.Texto((PANTALLA_ANCHO - ancho) / 2,
                  (PANTALLA_ALTO - Font_16x26.FontHeight) / 2,
                  NOMBRE_PROYECTO,
                  Font_16x26,
                  COLOR_BLANCO);
    }
    else
    {
        // despues la animacion: los puntos salen del centro y se ordenan
        // en las 3 lineas, anticipando la vista neutro
        float avance = (segundos - 1.5f) / 1.5f;
        if(avance > 1.0f)
            avance = 1.0f;
        // empieza rapido y frena al llegar, para que se vea mas natural
        float suave = 1.0f - (1.0f - avance) * (1.0f - avance);

        const float centroX = PANTALLA_ANCHO * 0.5f;
        const float centroY = PANTALLA_ALTO * 0.5f;
        for(int linea = 0; linea < CANTIDAD_LINEAS; linea++)
        {
            for(int s = 0; s < CANTIDAD_SEGMENTOS; s++)
            {
                float destinoX = (s + 0.5f) * PIXELES_POR_SEGMENTO;
                float destinoY = (float)LineaY(linea);
                int   x        = (int)(centroX + (destinoX - centroX) * suave);
                int   y        = (int)(centroY + (destinoY - centroY) * suave);
                tft.Circulo(x, y, 1, COLOR_BLANCO);
            }
        }
    }

    // barra de carga de la tarjeta sd, solo mientras se esta leyendo
    if(avanceCarga >= 0.0f)
    {
        const int barraX = 60, barraY = 205, barraAncho = 200, barraAlto = 4;
        tft.Rectangulo(barraX, barraY, barraAncho, barraAlto, COLOR_GRIS);
        tft.Rectangulo(
            barraX, barraY, (int)(barraAncho * avanceCarga), barraAlto, COLOR_BLANCO);
    }
}

void Pantalla::DibujarNeutro()
{
    // de derecha a izquierda, cada audio con su color
    DibujarLineas(-desplazamiento, -1);
    DibujarContador();
    // el json usa "neutro" tambien mientras se reproduce la mezcla
    TextoAbajoDerecha("neutro");

    // aviso: sin tarjeta, la mezcla se pierde al apagar
    if(!sdCard->haySD)
        tft.Texto(10, 10, "sin sd", Font_11x18, COLOR_GRIS);
}

void Pantalla::DibujarGrabacion()
{
    float grabados = SEGUNDOS_GRABACION - grabar->SegundosRestantes();
    float radio    = RadioEsfera(grabados);

    // esfera de puntos ordenados en 9 anillos (como lineas de latitud).
    // cada anillo tiene un color: naranjo, azul, amarillo, verde claro,
    // rosado al centro, y de vuelta en espejo hacia abajo
    static const int colorDeAnillo[9] = {0, 1, 2, 3, 4, 3, 2, 1, 0};
    const float      centroX          = PANTALLA_ANCHO * 0.5f;
    const float      centroY          = PANTALLA_ALTO * 0.5f;
    for(int anillo = 0; anillo < 9; anillo++)
    {
        // latitudes de 80 a -80 grados, de 20 en 20
        float latitud = (80.0f - 20.0f * anillo) * PI_F / 180.0f;
        float ancho   = cosf(latitud); // los anillos de los polos son chicos
        float alto    = sinf(latitud);
        // mas puntos en los anillos grandes para que queden parejos
        int puntos = (int)(36.0f * ancho + 0.5f);
        if(puntos < 6)
            puntos = 6;

        for(int k = 0; k < puntos; k++)
        {
            float longitud = TWOPI_F * k / puntos;
            float x        = ancho * sinf(longitud);
            float frente   = ancho * cosf(longitud); // 1 = mira a la camara
            // solo se ve la mitad de adelante de la esfera
            if(frente <= 0.05f)
                continue;
            // los puntos de adelante son mas grandes, como en el pdf
            int tamano = (int)((1.0f + 4.5f * frente) * radio / 90.0f + 0.5f);
            if(tamano < 1)
                tamano = 1;
            tft.Circulo((int)(centroX + x * radio),
                        (int)(centroY - alto * radio),
                        tamano,
                        COLOR_ESFERA + colorDeAnillo[anillo]);
        }
    }

    // cuenta regresiva 00:06 -> 00:00
    int  restantes = (int)ceilf(grabar->SegundosRestantes());
    char tiempo[8];
    // minutos y segundos, siempre con 2 cifras: "00:06"
    EscribirNumero(tiempo, restantes / 60, 2);
    tiempo[2] = ':';
    EscribirNumero(tiempo + 3, restantes % 60, 2);
    TextoArribaDerecha(tiempo, COLOR_BLANCO);
    TextoAbajoDerecha("Grabando");
}

void Pantalla::DibujarEdicion()
{
    int posicion = modoEditar->posicion;

    // de izquierda a derecha y todo del color del efecto
    DibujarLineas(desplazamiento, posicion);

    // el nombre del efecto va en su mismo color (pdfs/visuales.pdf)
    TextoArribaDerecha(modoEditar->efectoActual->nombre, COLOR_EFECTO + posicion);

    // al confirmar un efecto aparece "guardado" por un momento
    uint32_t ahora = System::GetNow();
    if(modoEditar->cantidadGuardados != guardadosVistos)
    {
        guardadosVistos = modoEditar->cantidadGuardados;
        momentoGuardado = ahora;
    }
    if(momentoGuardado != 0 && ahora - momentoGuardado < MS_TEXTO_GUARDADO)
        // si el audio paso de 24 s y se corto, se avisa
        TextoAbajoDerecha(modoEditar->audioCortado ? "guardado 24s" : "guardado");
    else
        TextoAbajoDerecha("editar...");
}

void Pantalla::DibujarGuardado()
{
    // se juntan los efectos usados en la edicion
    int      usados[CANTIDAD_POSICIONES];
    int      cantidad = 0;
    uint16_t bits     = modoEditar->efectosUsados;
    for(int p = 1; p < CANTIDAD_POSICIONES; p++)
        if(bits & (1 << p))
            usados[cantidad++] = p;

    // cada 300 ms todo cambia al color del siguiente efecto usado.
    // si no se uso ninguno, queda del color de neutro
    int color = POSICION_NEUTRO;
    if(cantidad > 0)
        color = usados[(System::GetNow() / 300) % cantidad];

    // la composicion de neutro, congelada (desplazamiento no avanza)
    DibujarLineas(-desplazamiento, color);
    DibujarContador();
}

// =============================================================
//  ayudantes
// =============================================================

int Pantalla::LineaY(int linea)
{
    // 3 lineas juntas en la zona central, como en el pdf
    return 115 + linea * 19;
}

int Pantalla::RadioSegunDuracion(uint32_t largo)
{
    // de 1 s (pequeno) a 6 s (maximo); mas de 6 s tambien es maximo.
    // el radio nunca pasa de 2,66 pixeles por segundo de audio, asi dos
    // audios seguidos de una misma linea no se tocan (ver DibujarLineas)
    static const int radios[6] = {2, 3, 4, 5, 6, 7};
    int segundos = (int)ceilf((float)largo / SAMPLE_RATE);
    if(segundos < 1)
        segundos = 1;
    if(segundos > 6)
        segundos = 6;
    return radios[segundos - 1];
}

float Pantalla::RadioEsfera(float segundosGrabados)
{
    // tamano de la esfera en cada segundo, medido en pdfs/visuales.pdf:
    // crece hasta el segundo 2 y despues se va achicando hasta el final
    static const float radios[7] = {59, 75, 90, 79, 79, 58, 39};
    if(segundosGrabados <= 0.0f)
        return radios[0];
    if(segundosGrabados >= 6.0f)
        return radios[6];
    // entre dos segundos se mezclan los dos tamanos, para que el cambio
    // sea suave y no a saltos
    int   segundo  = (int)segundosGrabados;
    float fraccion = segundosGrabados - segundo;
    return radios[segundo] + (radios[segundo + 1] - radios[segundo]) * fraccion;
}

void Pantalla::DibujarCirculoRepetido(float x, int y, int radio, uint8_t color)
{
    // las lineas dan la vuelta: un circulo que sale por un borde aparece
    // por el otro. por eso se dibuja tambien una pantalla mas alla
    while(x < 0.0f)
        x += PANTALLA_ANCHO;
    while(x >= PANTALLA_ANCHO)
        x -= PANTALLA_ANCHO;
    tft.Circulo((int)x, y, radio, color);
    if(x < radio)
        tft.Circulo((int)x + PANTALLA_ANCHO, y, radio, color);
    if(x > PANTALLA_ANCHO - radio)
        tft.Circulo((int)x - PANTALLA_ANCHO, y, radio, color);
}

void Pantalla::DibujarLineas(float corrimiento, int colorFijo)
{
    // que segundos de cada linea estan ocupados por un audio
    bool ocupado[CANTIDAD_LINEAS][CANTIDAD_SEGMENTOS] = {};
    for(int i = 0; i < audiosVisibles; i++)
    {
        const AudioGuardado& audio = mezcla->audios[i];
        int segmentos = (int)ceilf((float)audio.largo / MUESTRAS_POR_SEGMENTO);
        if(segmentos > CANTIDAD_SEGMENTOS)
            segmentos = CANTIDAD_SEGMENTOS;
        for(int k = 0; k < segmentos; k++)
            ocupado[audio.linea][(audio.segmento + k) % CANTIDAD_SEGMENTOS] = true;
    }

    // un punto pequeno en cada segundo libre, para que se vean las 3
    // lineas aunque haya pocos audios (los puntos blancos del pdf)
    uint8_t colorPunto
        = (colorFijo >= 0) ? (uint8_t)(COLOR_EFECTO + colorFijo) : COLOR_BLANCO;
    for(int linea = 0; linea < CANTIDAD_LINEAS; linea++)
        for(int s = 0; s < CANTIDAD_SEGMENTOS; s++)
            if(!ocupado[linea][s])
                DibujarCirculoRepetido((s + 0.5f) * PIXELES_POR_SEGMENTO + corrimiento,
                                       LineaY(linea),
                                       1,
                                       colorPunto);

    // un circulo por audio, al centro del tiempo que dura. asi, dentro de
    // una misma linea, los audios mantienen su separacion
    for(int i = 0; i < audiosVisibles; i++)
    {
        const AudioGuardado& audio = mezcla->audios[i];
        float segundos = (float)audio.largo / MUESTRAS_POR_SEGMENTO;
        float centro   = (audio.segmento + segundos * 0.5f) * PIXELES_POR_SEGMENTO;
        int   color    = (colorFijo >= 0) ? colorFijo : audio.ultimoEfecto;
        DibujarCirculoRepetido(centro + corrimiento,
                               LineaY(audio.linea),
                               RadioSegunDuracion(audio.largo),
                               COLOR_EFECTO + color);
    }
}

void Pantalla::DibujarContador()
{
    // contador "x/60". queda fijo mientras las lineas se mueven
    char contador[8];
    int  letras        = EscribirNumero(contador, audiosVisibles);
    contador[letras++] = '/';
    EscribirNumero(contador + letras, MAXIMO_AUDIOS);
    TextoArribaDerecha(contador, COLOR_BLANCO);
}

void Pantalla::TextoArribaDerecha(const char* texto, uint8_t color)
{
    int ancho = (int)strlen(texto) * Font_11x18.FontWidth;
    tft.Texto(PANTALLA_ANCHO - 10 - ancho, 10, texto, Font_11x18, color);
}

void Pantalla::TextoAbajoDerecha(const char* texto)
{
    int ancho = (int)strlen(texto) * Font_11x18.FontWidth;
    tft.Texto(PANTALLA_ANCHO - 10 - ancho,
              PANTALLA_ALTO - 10 - Font_11x18.FontHeight,
              texto,
              Font_11x18,
              COLOR_BLANCO);
}
