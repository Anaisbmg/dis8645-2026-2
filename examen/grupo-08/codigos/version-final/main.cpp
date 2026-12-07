// 9dB — Cápsula sonora interactiva
// Raspberry Pi Pico 2 W · DFPlayer Mini · C++17 con Pico SDK
//
// - 3 botones, cada uno reproduce 3 sonidos (en orden aleatorio sin repetir).
// - Los 3 botones juntos reproducen el audio secreto (0010 = casino).
// - La perilla (potenciómetro B100K) controla el VOLUMEN en tiempo real.
//
// Archivo único: incluye el controlador del DFPlayer y la lógica de control.
// En CMakeLists.txt solo debe quedar main.cpp (ver notas del chat).

#include <cstdint>
#include <cstdio>
#include <cmath>
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/uart.h"

// ============================================================
// 1. CONFIGURACIÓN
// ============================================================
namespace config {
// DFPlayer (UART0)
constexpr uint pin_tx = 0;     // GP0 -> resistencia 1k -> RX del DFPlayer
constexpr uint pin_rx = 1;     // GP1 <- TX del DFPlayer
constexpr uint pin_busy = 2;   // GP2 <- BUSY (LOW = sonando)

// Entradas
constexpr uint pines_botones[3] = {15, 3, 4};
constexpr uint pin_perilla = 26;           // GP26 = ADC0

// Cambiar a false si el giro de la perilla queda invertido.
constexpr bool izquierda_es_silencio = true;

// Volumen del DFPlayer: 0 a 30
constexpr uint8_t volumen_maximo = 30;

// Tiempos (ms)
constexpr uint32_t rebote_ms = 25;         // antirrebote de botones
constexpr uint32_t ventana_combo_ms = 180; // espera para detectar los 3 botones
constexpr uint32_t pausa_cambio_ms = 100;  // silencio al cambiar de sonido
constexpr uint32_t gap_comandos_ms = 50;   // separación mínima entre comandos UART
constexpr uint32_t intervalo_volumen_ms = 80; // máx. frecuencia de cambio de volumen

// Audios en la microSD: carpeta /mp3/ con nombres 0001.mp3 ... 0010.mp3
//
//  Nº   Archivo original      Botón
//  0001 taladro               1
//  0002 lijadora              2
//  0003 impresora             3
//  0004 cierra                3
//  0005 mesas                 1
//  0006 mesas-vuelta          2
//  0007 escaleras             3
//  0008 pingpong              1
//  0009 torniquete            2
//  0010 casino                secreto (3 botones juntos)
constexpr uint8_t sorpresa = 10;
constexpr uint8_t registros[3][3] = {
    {1, 5, 8},   // Botón 1: taladro, mesas, pingpong
    {2, 6, 9},   // Botón 2: lijadora, mesas-vuelta, torniquete
    {3, 4, 7},   // Botón 3: impresora, cierra, escaleras
};
constexpr bool orden_aleatorio = true;
} // namespace config

// ============================================================
// 2. CONTROLADOR DFPLAYER MINI
// ============================================================
namespace dfplayer {
constexpr uint8_t cmd_volumen = 0x06;
constexpr uint8_t cmd_fuente = 0x09;
constexpr uint8_t cmd_reproducir_mp3 = 0x12; // /mp3/NNNN.mp3
constexpr uint8_t cmd_detener = 0x16;
constexpr uint8_t fuente_sd = 2;

uart_inst_t *uart = uart0;
uint pin_busy = 0;
uint32_t ultimo_comando_us = 0;

// Envía un paquete de 10 bytes: 7E FF 06 CMD 00 PH PL CKH CKL EF
void enviar(uint8_t comando, uint16_t parametro) {
    // Respeta la separación mínima entre comandos.
    while (time_us_32() - ultimo_comando_us < config::gap_comandos_ms * 1000u)
        sleep_us(200);

    uint8_t p[10] = {0x7E, 0xFF, 0x06, comando, 0x00,
                     static_cast<uint8_t>(parametro >> 8),
                     static_cast<uint8_t>(parametro & 0xFF),
                     0x00, 0x00, 0xEF};
    uint16_t suma = 0;
    for (int i = 1; i <= 6; ++i) suma += p[i];
    const uint16_t checksum = static_cast<uint16_t>(0 - suma);
    p[7] = static_cast<uint8_t>(checksum >> 8);
    p[8] = static_cast<uint8_t>(checksum & 0xFF);

    uart_write_blocking(uart, p, sizeof(p));
    ultimo_comando_us = time_us_32();
}

void iniciar(uint pin_tx, uint pin_rx, uint pin_busy_) {
    pin_busy = pin_busy_;
    uart_init(uart, 9600);
    gpio_set_function(pin_tx, GPIO_FUNC_UART);
    gpio_set_function(pin_rx, GPIO_FUNC_UART);

    gpio_init(pin_busy);
    gpio_set_dir(pin_busy, GPIO_IN);
    gpio_pull_up(pin_busy);

    sleep_ms(2000); // el módulo tarda 1-2 s en leer la tarjeta
    enviar(cmd_fuente, fuente_sd);
    sleep_ms(200);
}

void volumen(uint8_t v) {
    if (v > config::volumen_maximo) v = config::volumen_maximo;
    enviar(cmd_volumen, v);
}
void reproducir(uint16_t numero) { enviar(cmd_reproducir_mp3, numero); }
void detener() { enviar(cmd_detener, 0); }
bool sonando() { return !gpio_get(pin_busy); }
} // namespace dfplayer

// ============================================================
// 3. LÓGICA DE CONTROL (independiente del hardware)
// ============================================================
namespace logica {

// Comprueba si un plazo terminó, incluso si el contador se desborda.
inline bool vencido(uint32_t ahora, uint32_t plazo) {
    return static_cast<int32_t>(ahora - plazo) >= 0;
}

// Antirrebote: devuelve true solo en el flanco de pulsación.
class Boton {
    bool lectura_ = false, estable_ = false;
    uint32_t cambio_ = 0;
public:
    bool presionado() const { return estable_; }
    bool actualizar(bool presionado, uint32_t ahora) {
        if (presionado != lectura_) { lectura_ = presionado; cambio_ = ahora; }
        if (lectura_ != estable_ && ahora - cambio_ >= config::rebote_ms) {
            estable_ = lectura_;
            return estable_;
        }
        return false;
    }
};

// Reparte los 3 sonidos de cada botón en rondas aleatorias sin repetición.
class Archivo {
    uint8_t bolsa_[3][3]{};
    uint8_t indice_[3] = {3, 3, 3}, ultimo_[3]{};
    uint32_t rng_ = 0x9db123u;

    uint32_t azar() { // xorshift32
        rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
        return rng_;
    }
    void mezclar(unsigned boton) {
        auto &b = bolsa_[boton];
        for (unsigned i = 0; i < 3; ++i) b[i] = config::registros[boton][i];
        if (config::orden_aleatorio) {
            for (int i = 2; i > 0; --i) { // Fisher-Yates
                unsigned j = azar() % (i + 1);
                auto t = b[i]; b[i] = b[j]; b[j] = t;
            }
            // Evita repetir el último sonido de la ronda anterior.
            if (b[0] == ultimo_[boton]) {
                unsigned j = 1 + azar() % 2;
                auto t = b[0]; b[0] = b[j]; b[j] = t;
            }
        }
        indice_[boton] = 0;
    }
public:
    void semilla(uint32_t v) { rng_ = v ? v : 0x9db123u; }
    uint8_t siguiente(unsigned boton) {
        if (boton >= 3) return 0;
        if (indice_[boton] == 3) mezclar(boton);
        return ultimo_[boton] = bolsa_[boton][indice_[boton]++];
    }
};

// Distingue botón individual (1..3) de la combinación de los tres (sorpresa).
class Gestos {
    bool bloqueado_ = false;
    uint8_t pendiente_ = 0;
    uint32_t plazo_ = 0;
public:
    uint8_t actualizar(uint8_t sostenidos, uint8_t nuevos, uint32_t ahora) {
        if (bloqueado_) { // espera a soltar todo tras el secreto
            if (!sostenidos) bloqueado_ = false;
            return 0;
        }
        if (sostenidos == 7) { // 0b111 = los tres botones
            pendiente_ = 0;
            bloqueado_ = true;
            return config::sorpresa;
        }
        if (nuevos) {
            for (unsigned i = 0; i < 3; ++i)
                if (nuevos & (1u << i)) pendiente_ = i + 1;
            plazo_ = ahora + config::ventana_combo_ms;
        }
        if (pendiente_ && (!sostenidos || vencido(ahora, plazo_))) {
            const uint8_t evento = pendiente_;
            pendiente_ = 0;
            return evento;
        }
        return 0;
    }
};

// Perilla: filtra el ADC y lo convierte en volumen 0..30 con histéresis.
class Perilla {
    float filtrado_ = 0;
    int volumen_ = 0;
public:
    void iniciar(uint16_t lectura) {
        filtrado_ = lectura;
        volumen_ = calcular();
    }
    void leer(uint16_t lectura) { filtrado_ += (lectura - filtrado_) / 8.0f; }
    int volumen() const { return volumen_; }

    // Devuelve true si el volumen cambió (evita saltos por ruido del ADC).
    bool actualizar() {
        const float exacto = valor_exacto();
        if (std::fabs(exacto - volumen_) > 0.75f) {
            volumen_ = static_cast<int>(std::lround(exacto));
            return true;
        }
        return false;
    }
private:
    float valor_exacto() const {
        float pos = filtrado_ / 4095.0f;
        if (!config::izquierda_es_silencio) pos = 1.0f - pos;
        return pos * config::volumen_maximo;
    }
    int calcular() const { return static_cast<int>(std::lround(valor_exacto())); }
};

} // namespace logica

// ============================================================
// 4. PROGRAMA PRINCIPAL
// ============================================================
namespace {
logica::Boton botones[3];
logica::Archivo archivo;
logica::Gestos gestos;
logica::Perilla perilla;

bool semilla_lista = false;
bool sonando_antes = false;
uint8_t pendiente = 0;          // registro agendado para reproducir
uint32_t inicio_pendiente = 0;
uint32_t ultimo_volumen_ms = 0;
int volumen_enviado = -1;

uint32_t ahora_ms() { return to_ms_since_boot(get_absolute_time()); }

// Envía el volumen solo si cambió.
void aplicar_volumen() {
    if (perilla.volumen() == volumen_enviado) return;
    volumen_enviado = perilla.volumen();
    dfplayer::volumen(static_cast<uint8_t>(volumen_enviado));
}

// Detiene el audio actual y agenda el siguiente tras una breve pausa.
void solicitar(uint8_t id) {
    dfplayer::detener();
    pendiente = id;
    inicio_pendiente = ahora_ms() + config::pausa_cambio_ms;
}

// Cuando termina la pausa, fija el volumen de la perilla y reproduce.
void actualizar_audio(uint32_t ahora) {
    if (!pendiente || !logica::vencido(ahora, inicio_pendiente)) return;
    const uint8_t id = pendiente;
    pendiente = 0;
    aplicar_volumen();
    dfplayer::reproducir(id);
    printf("[9dB] Reproduciendo %04u.mp3 (volumen %d)%s\n", unsigned(id),
           volumen_enviado, id == config::sorpresa ? " (secreto)" : "");
}

// Lee la perilla; el volumen se actualiza en vivo mientras suena el audio.
void actualizar_perilla(uint32_t ahora) {
    perilla.leer(adc_read());
    if (perilla.actualizar() && logica::vencido(ahora, ultimo_volumen_ms)) {
        ultimo_volumen_ms = ahora + config::intervalo_volumen_ms;
        aplicar_volumen();
    }
}
} // namespace

int main() {
    stdio_init_all();

    // Botones activos en LOW con pull-up interno.
    for (uint pin : config::pines_botones) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);
        gpio_pull_up(pin);
    }

    // Perilla en ADC0.
    adc_init();
    adc_gpio_init(config::pin_perilla);
    adc_select_input(0);
    perilla.iniciar(adc_read());

    // Reproductor: volumen inicial según la posición de la perilla.
    dfplayer::iniciar(config::pin_tx, config::pin_rx, config::pin_busy);
    aplicar_volumen();
    dfplayer::detener();
    printf("9dB listo. Tres botones; los tres juntos activan el secreto.\n");

    while (true) {
        const uint32_t ahora = ahora_ms();

        // Botones: máscara de sostenidos y de pulsaciones nuevas.
        uint8_t sostenidos = 0, nuevos = 0;
        for (unsigned i = 0; i < 3; ++i) {
            if (botones[i].actualizar(!gpio_get(config::pines_botones[i]), ahora))
                nuevos |= 1u << i;
            if (botones[i].presionado()) sostenidos |= 1u << i;
        }

        const uint8_t evento = gestos.actualizar(sostenidos, nuevos, ahora);
        if (evento == config::sorpresa) {
            solicitar(config::sorpresa); // el 10 nunca entra al sorteo
        } else if (evento) {
            if (!semilla_lista) {
                archivo.semilla(time_us_32() ^ (adc_read() << 16));
                semilla_lista = true;
            }
            const uint8_t id = archivo.siguiente(evento - 1);
            printf("[9dB] Boton %u -> registro %02u\n", unsigned(evento), unsigned(id));
            solicitar(id);
        }

        actualizar_audio(ahora_ms());
        actualizar_perilla(ahora_ms());

        // BUSY: informa inicio y fin reales del audio.
        const bool sonando = dfplayer::sonando();
        if (sonando != sonando_antes) {
            printf(sonando ? "[9dB] Sonando\n" : "[9dB] Silencio\n");
            sonando_antes = sonando;
        }
        sleep_ms(5);
    }
}
