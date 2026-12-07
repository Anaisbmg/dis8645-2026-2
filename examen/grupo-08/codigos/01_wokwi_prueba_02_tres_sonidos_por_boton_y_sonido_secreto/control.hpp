#pragma once
#include <cstdint>

// Lógica independiente del hardware (C++ estándar).
namespace db9 {
constexpr uint8_t sorpresa = 10;
constexpr uint32_t rebote_ms = 25;
constexpr uint32_t pausa_ms = 100;
inline bool vencido(uint32_t ahora, uint32_t plazo) {
    return static_cast<int32_t>(ahora - plazo) >= 0;
}

class Boton {
    bool lectura_ = false, estable_ = false;
    uint32_t cambio_ = 0;
public:
    bool presionado() const { return estable_; }
    bool actualizar(bool presionado, uint32_t ahora) {
        if (presionado != lectura_) { lectura_ = presionado; cambio_ = ahora; }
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
class Archivo {
    uint8_t bolsa_[3][3]{};
    uint8_t indice_[3] = {3,3,3}, ultimo_[3]{};
    uint32_t rng_ = 0x9db123u;
    uint32_t azar() {
        rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
        return rng_;
    }
    void mezclar(unsigned boton) {
        auto &b = bolsa_[boton];
        for (unsigned i = 0; i < 3; ++i) b[i] = registros[boton][i];
        if (orden_aleatorio) {
            for (int i = 2; i > 0; --i) {
                unsigned j = azar() % (i + 1);
                auto temp = b[i]; b[i] = b[j]; b[j] = temp;
            }
            if (b[0] == ultimo_[boton]) {
                unsigned j = 1 + azar() % 2;
                auto temp = b[0]; b[0] = b[j]; b[j] = temp;
            }
        }
        indice_[boton] = 0;
    }
public:
    void semilla(uint32_t valor) { rng_ = valor ? valor : 0x9db123u; }
    uint8_t siguiente(unsigned boton) {
        if (boton >= 3) return 0;
        if (indice_[boton] == 3) mezclar(boton);
        return ultimo_[boton] = bolsa_[boton][indice_[boton]++];
    }
};

// Evento 1..3 = boton individual, 10 = secreto, 0 = ninguno.
// Breve ventana para que una combinacion no dispare sonidos individuales.
constexpr uint32_t ventana_combo_ms = 180;
class Gestos {
    bool bloqueado_ = false;
    uint8_t pendiente_ = 0;
    uint32_t plazo_ = 0;
public:
    uint8_t actualizar(uint8_t sostenidos, uint8_t nuevos, uint32_t ahora) {
        if (bloqueado_) {
            if (!sostenidos) bloqueado_ = false;
            return 0;
        }
        if (sostenidos == 7) {
            pendiente_ = 0;
            bloqueado_ = true;
            return sorpresa;
        }
        // Si hay varias pulsaciones sin completar el trio, prima la ultima
        // detectada (si coinciden en la misma lectura, el numero mayor).
        if (nuevos) {
            for (unsigned i = 0; i < 3; ++i)
                if (nuevos & (1u << i)) pendiente_ = i + 1;
            plazo_ = ahora + ventana_combo_ms;
        }
        if (pendiente_ && (!sostenidos || vencido(ahora, plazo_))) {
            auto evento = pendiente_;
            pendiente_ = 0;
            return evento;
        }
        return 0;
    }
};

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
constexpr const char* nombres[10] = {
    "Martilleo", "Voltear una mesa", "Arrastre de mesas del piso superior",
    "Impresora 3D del LiD", "Impresora grande sala Alfa", "Maquina de corte laser",
    "Escalera con resortes", "Gente pasando por el torniquete",
    "Gente entrando al ascensor", "Sorpresa: herramienta o maquina del panol"
};
} // namespace db9
