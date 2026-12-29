// Parti interne del motore degli effetti condivise fra effetti.cpp (grafica) ed effetti_audio.cpp (suoni).
#pragma once
#include "effetti.h"

// I suoni sintetizzati degli effetti. I "Loop" girano finche' un effetto li tiene accesi.
enum class SuonoFx {
    Pioggia, Vento, Fuoco, Lava, Acqua, Cascata, Bolle, Elettrico, Gas, Portale, Tornado, Sabbia, Grandine,
    Grilli, Sfrigolio, Aura, TerremotoLoop,   // --- fine dei loop
    TuonoVicino, TuonoLontano, Fulmine, Esplosione, Terremoto, Frana, Fango, Magia, Ghiaccio, Splash, Sbuffo,
    Totale
};
constexpr int PrimoColpoFx = (int)SuonoFx::TuonoVicino;

namespace MixerFx {
    // Volume voluto (0..1) di un loop in questo fotogramma: il mixer ci arriva dolcemente.
    // Chiamare Loop() ogni fotogramma per tutti i loop: quelli non chiamati si spengono.
    void IniziaFotogramma();
    void Loop(SuonoFx s, float volume);
    void FineFotogramma(float dt);
    // Un suono singolo; ritardo in secondi (il tuono arriva dopo il fulmine). pitch 1 = normale.
    void Suona(SuonoFx s, float volume, float ritardo = 0, float pitch = 1);
    void Offline(bool si);
    void Mescola(float* out, int campioni);   // per l'anteprima video (senza scheda audio)
    void Chiudi();
    // Il suono generato (mono 44100 Hz), per l'esportazione e per le prove.
    const std::vector<float>& Campioni(SuonoFx s);
}

// Texture morbide (generate all'avvio) e shader degli effetti.
enum TexFx { T_GLOW, T_PUNTO, T_FUMO0, T_FUMO1, T_FUMO2, T_FUMO3, T_FIAMMA, T_GOCCIA, T_ROCCIA0, T_ROCCIA1,
             T_FOGLIA, T_PETALO, T_FIOCCO, T_ANELLO, T_CRISTALLO, T_BOLLA, T_RUNE, T_BIANCO, T_TOT };

namespace RisorseFx {
    void Prepara();                 // serve la finestra (contesto OpenGL) aperta
    bool Pronte();
    const Texture2D& Tex(int t);
    // Modi dello shader "volume": 0 nebbia, 1 ombre delle nuvole, 2 sabbia, 3 gas, 4 fango, 5 campo di forza,
    // 6 cascata, 7 raggi di luce, 8 ghiaccio, 9 caustiche
    Shader Volume();
    Shader Lava();
    Shader Post();
    int Loc(Shader s, const char* nome);   // posizione di un uniform (in cache)
    void Libera();
}
