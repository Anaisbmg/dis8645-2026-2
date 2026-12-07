// Evita incluir el mismo archivo de cabecera más de una vez.
#pragma once
// Importa tipos enteros de tamaño definido para la lógica de control.
#include <cstdint>

// Lógica independiente del hardware (C++ estándar).
namespace db9 {
// Identifica el décimo registro, reservado para la combinación de tres botones.
constexpr uint8_t sorpresa = 10;
// Define el tiempo mínimo de estabilidad necesario para aceptar un cambio de botón.
constexpr uint32_t rebote_ms = 25;
// Define la pausa de silencio al cambiar de sonido.
constexpr uint32_t pausa_ms = 100;
// Comprueba si un plazo ha terminado, incluso al desbordarse el contador de tiempo.
inline bool vencido(uint32_t ahora, uint32_t plazo) {
    return static_cast<int32_t>(ahora - plazo) >= 0;
}

// Filtra las fluctuaciones eléctricas de los pulsadores y detecta pulsaciones nuevas.
class Boton {
    // Guarda la última lectura física y el estado estable confirmado.
    bool lectura_ = false, estable_ = false;
    // Recuerda cuándo cambió la lectura física.
    uint32_t cambio_ = 0;
public:
    // Devuelve el estado estable del botón.
    bool presionado() const { return estable_; }
    // Comprueba si la nueva lectura se mantiene durante el tiempo de antirrebote.
    bool actualizar(bool presionado, uint32_t ahora) {
        // Si cambia la lectura física, reinicia el temporizador de estabilidad.
        if (presionado != lectura_) { lectura_ = presionado; cambio_ = ahora; }
        // Acepta el cambio únicamente cuando supera el intervalo de antirrebote.
        if (lectura_ != estable_ && ahora - cambio_ >= rebote_ms) {
            estable_ = lectura_;
            return estable_; // solo flanco de pulsación
        }
        return false;
    }
};

// Tres registros por boton, mezclados sin categorias tematicas.
constexpr uint8_t registros[3][3] = {{1,5,8},{2,6,9},{3,4,7}};
// Cambiar a false para recorrer cada grupo en orden fijo.
constexpr bool orden_aleatorio = true;
// Administra tres registros por botón sin categorías temáticas.
class Archivo {
    // Almacena un orden de reproducción independiente para cada botón.
    uint8_t bolsa_[3][3]{};
    // Guarda la posición del siguiente sonido y el último reproducido de cada grupo.
    uint8_t indice_[3] = {3,3,3}, ultimo_[3]{};
    // Almacena el estado del generador pseudoaleatorio.
    uint32_t rng_ = 0x9db123u;
    // Genera números pseudoaleatorios mediante operaciones de desplazamiento y XOR.
    uint32_t azar() {
        rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
        return rng_;
    }
    // Prepara una nueva ronda de tres sonidos para el botón seleccionado.
    void mezclar(unsigned boton) {
        // Accede a la bolsa de ese botón y carga sus tres identificadores.
        auto &b = bolsa_[boton];
        for (unsigned i = 0; i < 3; ++i) b[i] = registros[boton][i];
        // Mezcla los tres registros cuando el modo aleatorio está habilitado.
        if (orden_aleatorio) {
            // Intercambia posiciones mediante el algoritmo de Fisher-Yates.
            for (int i = 2; i > 0; --i) {
                unsigned j = azar() % (i + 1);
                auto temp = b[i]; b[i] = b[j]; b[j] = temp;
            }
            // Evita repetir el último sonido de la ronda anterior al iniciar una nueva.
            if (b[0] == ultimo_[boton]) {
                unsigned j = 1 + azar() % 2;
                auto temp = b[0]; b[0] = b[j]; b[j] = temp;
            }
        }
        // Reinicia la posición para comenzar la nueva ronda.
        indice_[boton] = 0;
    }
public:
    // Inicializa el generador y evita usar cero como estado.
    void semilla(uint32_t valor) { rng_ = valor ? valor : 0x9db123u; }
    // Devuelve el siguiente registro disponible del botón seleccionado.
    uint8_t siguiente(unsigned boton) {
        // Descarta identificadores de botón fuera del rango permitido.
        if (boton >= 3) return 0;
        // Cuando se reproducen los tres registros, prepara una nueva ronda.
        if (indice_[boton] == 3) mezclar(boton);
        // Devuelve el registro, lo recuerda y avanza la posición de la bolsa.
        return ultimo_[boton] = bolsa_[boton][indice_[boton]++];
    }
};

// Evento 1..3 = boton individual, 10 = secreto, 0 = ninguno.
// Breve ventana para que una combinacion no dispare sonidos individuales.
constexpr uint32_t ventana_combo_ms = 180;
// Distingue pulsaciones individuales de la combinación que activa el secreto.
class Gestos {
    // Impide que se repita el sonido secreto mientras se mantienen los botones.
    bool bloqueado_ = false;
    // Guarda temporalmente la última pulsación individual detectada.
    uint8_t pendiente_ = 0;
    // Indica hasta cuándo se espera una posible combinación.
    uint32_t plazo_ = 0;
public:
    // Recibe las máscaras de botones sostenidos y nuevos para producir un evento.
    uint8_t actualizar(uint8_t sostenidos, uint8_t nuevos, uint32_t ahora) {
        // Tras activar el secreto, espera a que se suelten los tres botones.
        if (bloqueado_) {
            if (!sostenidos) bloqueado_ = false;
            return 0;
        }
        // La máscara 7 (111 en binario) indica los tres botones presionados.
        if (sostenidos == 7) {
            // Cancela la pulsación individual que estaba pendiente.
            pendiente_ = 0;
            bloqueado_ = true;
            return sorpresa;
        }
        // Si hay varias pulsaciones sin completar el trio, prima la ultima
        // detectada (si coinciden en la misma lectura, el numero mayor).
        // Registra la pulsación nueva y abre la ventana de detección de combinación.
        if (nuevos) {
            for (unsigned i = 0; i < 3; ++i)
                if (nuevos & (1u << i)) pendiente_ = i + 1;
            // Calcula el momento en que se confirma una pulsación individual sostenida.
            plazo_ = ahora + ventana_combo_ms;
        }
        // Confirma el botón individual cuando se suelta todo o termina la ventana.
        if (pendiente_ && (!sostenidos || vencido(ahora, plazo_))) {
            auto evento = pendiente_;
            // Cancela la pulsación individual que estaba pendiente.
            pendiente_ = 0;
            return evento;
        }
        // Devuelve cero cuando no se genera un evento nuevo.
        return 0;
    }
};

// Representa un fragmento de sonido simulado mediante frecuencia y duración.
struct Paso { uint16_t hz; uint16_t ms; };
// Patrones sintéticos distintos: marcadores, NO registros de audio reales.
constexpr Paso patrones[10][6] = {
    {{210,70},{0,140},{210,70},{0,140},{180,70},{0,100}},
    {{140,180},{230,120},{100,200},{0,100},{0,100},{0,100}},
    {{120,200},{170,220},{110,220},{150,220},{0,100},{0,100}},
    {{620,160},{700,160},{620,160},{760,160},{620,160},{0,100}},
    {{270,210},{340,180},{420,220},{340,180},{270,120},{0,100}},
    {{950,180},{1150,180},{950,180},{1150,180},{950,180},{0,100}},
    {{260,100},{0,90},{420,100},{0,90},{310,100},{0,90}},
    {{740,90},{0,120},{350,110},{0,100},{740,90},{0,120}},
    {{520,200},{780,200},{0,100},{390,180},{260,220},{0,100}},
    {{180,200},{320,200},{450,200},{320,200},{180,200},{0,100}}
};
// Asocia cada identificador con el nombre de la grabación universitaria prevista.
constexpr const char* nombres[10] = {
    "Martilleo", "Voltear una mesa", "Arrastre de mesas del piso superior",
    "Impresora 3D del LiD", "Impresora grande sala Alfa", "Maquina de corte laser",
    "Escalera con resortes", "Gente pasando por el torniquete",
    "Gente entrando al ascensor", "Sorpresa: herramienta o maquina del panol"
};
} // namespace db9
