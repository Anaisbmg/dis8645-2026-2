#include "audios.h"
#include "audios_pcm.h"
static const Audio audios[4][3] = {
 // ANFIBIOS
 { {audio_sapo_de_atacama, sizeof(audio_sapo_de_atacama)/sizeof(int16_t),22050}, {audio_ranita_de_los_queules,sizeof(audio_ranita_de_los_queules)/sizeof(int16_t),22050}, {audio_ranita_de_darwin,sizeof(audio_ranita_de_darwin)/sizeof(int16_t),22050} },
 // AVES
 { {audio_picaflor_de_arica,sizeof(audio_picaflor_de_arica)/sizeof(int16_t),22050}, {audio_becacina_pintada,sizeof(audio_becacina_pintada)/sizeof(int16_t),22050}, {audio_perdiz_austral_,sizeof(audio_perdiz_austral_)/sizeof(int16_t),22050} },
 // INSECTOS
 { {audio_abejorro_nativo,sizeof(audio_abejorro_nativo)/sizeof(int16_t),22050}, {audio_madre_de_culebra,sizeof(audio_madre_de_culebra)/sizeof(int16_t),22050}, {audio_abeja_negra,sizeof(audio_abeja_negra)/sizeof(int16_t),22050} },
 // MAMIFEROS
 { {audio_chinchilla,sizeof(audio_chinchilla)/sizeof(int16_t),22050}, {audio_lobo_fino_de_jf,sizeof(audio_lobo_fino_de_jf)/sizeof(int16_t),22050}, {audio_zorro_chilote,sizeof(audio_zorro_chilote)/sizeof(int16_t),22050} }
};
const Audio* obtenerAudio(uint8_t c,uint8_t e){ if(c>=4||e>=3)return nullptr; return &audios[c][e]; }
bool audioDisponible(const Audio* a){return a && a->muestras && a->cantidadMuestras && a->frecuenciaMuestreo;}
uint32_t duracionAudio(const Audio* a){if(!audioDisponible(a))return 0; return static_cast<uint32_t>((uint64_t)a->cantidadMuestras*1000/a->frecuenciaMuestreo);}
