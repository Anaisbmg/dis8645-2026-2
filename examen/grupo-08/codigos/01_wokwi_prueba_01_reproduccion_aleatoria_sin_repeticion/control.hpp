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
    bool actualizar(bool presionado, uint32_t ahora) {
        if (presionado != lectura_) { lectura_ = presionado; cambio_ = ahora; }
        if (lectura_ != estable_ && ahora - cambio_ >= rebote_ms) {
            estable_ = lectura_;
            return estable_; // solo flanco de pulsación
        }
        return false;
    }
};

class Archivo {
    uint8_t bolsa_[9]{};
    uint8_t indice_ = 9, ultimo_ = 0;
    uint32_t rng_ = 0x9db123u;
    uint32_t azar() {
        rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
        return rng_;
    }
    void mezclar() {
        for (uint8_t i = 0; i < 9; ++i) bolsa_[i] = i + 1;
        for (int i = 8; i > 0; --i) {
            unsigned j = azar() % (i + 1);
            auto temp = bolsa_[i]; bolsa_[i] = bolsa_[j]; bolsa_[j] = temp;
        }
        if (bolsa_[0] == ultimo_) {
            unsigned j = 1 + azar() % 8;
            auto temp = bolsa_[0]; bolsa_[0] = bolsa_[j]; bolsa_[j] = temp;
        }
        indice_ = 0;
    }
public:
    void semilla(uint32_t valor) { rng_ = valor ? valor : 0x9db123u; }
    uint8_t siguiente() {
        if (indice_ == 9) mezclar();
        return ultimo_ = bolsa_[indice_++];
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
