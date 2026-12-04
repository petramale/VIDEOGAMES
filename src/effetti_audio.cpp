// Suoni degli effetti speciali: sintetizzati dal nulla con rumore filtrato (pioggia, vento, fuoco,
// tuono...) e mescolati in un flusso audio proprio, con i loop che salgono e scendono dolcemente.
#include "effetti_interni.h"
#include "audio.h"
#include <algorithm>
#include <atomic>
#include <cstring>
#include <mutex>

namespace {
constexpr int SR = 44100;
struct Mixer;
Mixer& IlMixer();

// --- Piccola cassetta degli attrezzi del sintetizzatore ------------------------------------------
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seme) : s(seme ? seme : 1) {}
    uint32_t U() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float F() { return (U() & 0xFFFFFF) / 16777215.0f; }        // 0..1
    float B() { return F() * 2 - 1; }                            // -1..1
    float R(float a, float b) { return a + (b - a) * F(); }
};
struct PassaBasso {
    float y = 0, a = 0;
    void Taglio(float hz) { a = 1 - std::exp(-2 * PI * hz / SR); }
    float operator()(float x) { y += a * (x - y); return y; }
};
struct PassaAlto {
    PassaBasso lp;
    void Taglio(float hz) { lp.Taglio(hz); }
    float operator()(float x) { return x - lp(x); }
};
// Biquad passa-banda (RBJ), guadagno di picco 1.
struct Banda {
    float b0 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    void Imposta(float hz, float q) {
        float w = 2 * PI * Limita(hz, 20, SR * 0.45f) / SR, al = std::sin(w) / (2 * q), a0 = 1 + al;
        b0 = al / a0; b2 = -al / a0; a1 = -2 * std::cos(w) / a0; a2 = (1 - al) / a0;
    }
    float operator()(float x) {
        float y = b0 * x + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1; x1 = x; y2 = y1; y1 = y;
        return y;
    }
};
// Rumore "marrone" (passeggiata casuale smorzata): il rombo.
struct Marrone {
    float y = 0;
    float operator()(Rng& r) { y = (y + 0.02f * r.B()) * 0.998f; return y * 3.5f; }
};
// Curva lenta e morbida (raffiche, onde): rumore di valore interpolato.
struct Lento {
    Rng r; float a, b, t = 0, passo;
    Lento(uint32_t seme, float hz) : r(seme), a(r.F()), b(r.F()), passo(hz / SR) {}
    float operator()() {
        t += passo;
        if (t >= 1) { t -= 1; a = b; b = r.F(); }
        float u = t * t * (3 - 2 * t);
        return a + (b - a) * u;
    }
};

void Normalizza(std::vector<float>& v, float picco) {
    float m = 0.0001f;
    for (float x : v) m = std::max(m, std::fabs(x));
    for (float& x : v) x = x / m * picco;
}
// Loop senza giunture: gli ultimi 'f' campioni sfumano nei primi.
std::vector<float> Chiudi(std::vector<float> v, int f) {
    if ((int)v.size() <= f * 2) return v;
    int n = (int)v.size() - f;
    for (int i = 0; i < f; i++) {
        float k = (float)i / f;
        v[i] = v[i] * k + v[n + i] * (1 - k);
    }
    v.resize(n);
    return v;
}
// Un "colpetto" (goccia, crepitio, ticchettio): rumore filtrato che si spegne in fretta.
void Colpetto(std::vector<float>& v, int inizio, float ampiezza, float hz, float q, float decadimento, Rng& r) {
    Banda b; b.Imposta(hz, q);
    int n = (int)(decadimento * 6 * SR);
    for (int i = 0; i < n && inizio + i < (int)v.size(); i++) {
        float env = std::exp(-(float)i / (decadimento * SR));
        v[inizio + i] += b(r.B() * ampiezza * env);
    }
}
// Un tono che scivola (bolle, blop della lava, pling dei cristalli).
void Tono(std::vector<float>& v, int inizio, float f0, float f1, float durata, float ampiezza, float attacco = 0.004f) {
    int n = (int)(durata * SR);
    float fase = 0;
    for (int i = 0; i < n && inizio + i < (int)v.size(); i++) {
        float t = (float)i / n;
        float f = f0 * std::pow(f1 / f0, t);
        fase += 2 * PI * f / SR;
        float env = std::min(1.0f, i / (attacco * SR)) * std::pow(1 - t, 2.0f);
        v[inizio + i] += std::sin(fase) * ampiezza * env;
    }
}

std::vector<float> Genera(SuonoFx s) {
    Rng r(1234u + (uint32_t)s * 7919u);
    auto Durata = [&](float sec) { return std::vector<float>((size_t)(sec * SR), 0.0f); };
    std::vector<float> v;
    const int CF = SR / 4;   // dissolvenza dei loop
    switch (s) {
        case SuonoFx::Pioggia: {
            v = Durata(6.25f);
            PassaBasso lp; lp.Taglio(5500); PassaAlto hp; hp.Taglio(500);
            Marrone m; PassaBasso lpm; lpm.Taglio(180);
            for (auto& x : v) x = hp(lp(r.B())) * 0.35f + lpm(m(r)) * 0.25f;
            for (int k = 0; k < 6 * 140; k++) Colpetto(v, (int)r.R(0, (float)v.size()), r.R(0.05f, 0.5f), r.R(1800, 6500), 4, r.R(0.0015f, 0.004f), r);
            for (int k = 0; k < 6 * 6; k++) Tono(v, (int)r.R(0, (float)v.size()), r.R(900, 1400), r.R(1800, 2600), 0.025f, r.R(0.05f, 0.15f));
            Normalizza(v, 0.8f); v = Chiudi(v, CF); break;
        }
        case SuonoFx::Vento: case SuonoFx::Tornado: case SuonoFx::Sabbia: {
            v = Durata(8.25f);
            bool torn = s == SuonoFx::Tornado, sab = s == SuonoFx::Sabbia;
            Lento raffica(77 + (int)s, 0.35f), fischio(91 + (int)s, 0.22f);
            Banda b1, b2; Marrone m; PassaBasso lpm; lpm.Taglio(torn ? 140 : 90); PassaAlto hp; hp.Taglio(3500);
            for (size_t i = 0; i < v.size(); i++) {
                float g = raffica(), f = fischio();
                if (i % 64 == 0) { b1.Imposta((torn ? 160 : 280) + g * (torn ? 380 : 700), 1.4f); b2.Imposta(700 + f * 900, 18); }
                float n = r.B();
                float x = b1(n) * (0.35f + 0.9f * g) + b2(n) * 0.25f * f * g + lpm(m(r)) * (torn ? 0.9f : 0.3f) * (0.4f + g);
                if (sab) x += hp(n) * 0.18f * (0.3f + g);
                v[i] = x;
            }
            Normalizza(v, 0.8f); v = Chiudi(v, CF); break;
        }
        case SuonoFx::Fuoco: case SuonoFx::Sfrigolio: {
            v = Durata(5.25f);
            bool sfr = s == SuonoFx::Sfrigolio;
            Marrone m; PassaBasso lp; lp.Taglio(sfr ? 600 : 260); PassaAlto hp; hp.Taglio(2500); Lento vivo(5, 2.5f);
            for (auto& x : v) { float k = 0.6f + 0.6f * vivo(); x = lp(m(r)) * (sfr ? 0.15f : 0.55f) * k + hp(r.B()) * (sfr ? 0.12f : 0.04f) * k; }
            int crepitii = sfr ? 5 * 90 : 5 * 28;
            for (int k = 0; k < crepitii; k++) {
                int t = (int)r.R(0, (float)v.size());
                int grappolo = r.F() < 0.3f ? (int)r.R(2, 6) : 1;
                for (int g = 0; g < grappolo; g++)
                    Colpetto(v, t + g * (int)r.R(200, 1500), r.R(0.2f, 1.0f) * (sfr ? 0.5f : 1), r.R(1500, 5000), 1.5f, r.R(0.0008f, 0.003f), r);
            }
            Normalizza(v, 0.8f); v = Chiudi(v, CF); break;
        }
        case SuonoFx::Lava: {
            v = Durata(6.25f);
            Marrone m; PassaBasso lp; lp.Taglio(110); PassaAlto hp; hp.Taglio(3000);
            for (auto& x : v) x = lp(m(r)) * 0.9f + hp(r.B()) * 0.02f;
            for (int k = 0; k < 6 * 3; k++) { int t = (int)r.R(0, (float)v.size()); Tono(v, t, r.R(140, 220), r.R(50, 80), r.R(0.08f, 0.18f), r.R(0.3f, 0.6f), 0.01f); Colpetto(v, t + (int)(0.1f * SR), 0.3f, 900, 1, 0.01f, r); }
            Normalizza(v, 0.8f); v = Chiudi(v, CF); break;
        }
        case SuonoFx::Acqua: {
            v = Durata(6.25f);
            Lento onda(9, 0.45f); Banda b; PassaBasso lp; lp.Taglio(1200);
            for (size_t i = 0; i < v.size(); i++) { float o = onda(); if (i % 64 == 0) b.Imposta(350 + 500 * o, 1.2f); v[i] = b(r.B()) * (0.2f + 0.8f * o * o) + lp(r.B()) * 0.05f; }
            for (int k = 0; k < 6 * 5; k++) Tono(v, (int)r.R(0, (float)v.size()), r.R(500, 800), r.R(900, 1500), r.R(0.02f, 0.05f), r.R(0.05f, 0.15f));
            Normalizza(v, 0.7f); v = Chiudi(v, CF); break;
        }
        case SuonoFx::Cascata: {
            v = Durata(5.25f);
            PassaBasso lp; lp.Taglio(2600); Marrone m; PassaBasso lpm; lpm.Taglio(160); Lento l(3, 1.5f);
            for (auto& x : v) x = lp(r.B()) * (0.55f + 0.15f * l()) + lpm(m(r)) * 0.6f;
            Normalizza(v, 0.8f); v = Chiudi(v, CF); break;
        }
        case SuonoFx::Bolle: {
            v = Durata(4.25f);
            PassaBasso lp; lp.Taglio(300); Marrone m;
            for (auto& x : v) x = lp(m(r)) * 0.25f;
            for (int k = 0; k < 4 * 6; k++) { int t = (int)r.R(0, (float)v.size()); int q = (int)r.R(1, 4); for (int g = 0; g < q; g++) Tono(v, t + g * 3000, r.R(300, 600), r.R(900, 1600), r.R(0.03f, 0.07f), r.R(0.2f, 0.45f)); }
            Normalizza(v, 0.7f); v = Chiudi(v, CF); break;
        }
        case SuonoFx::Elettrico: {
            v = Durata(3.25f);
            float fase = 0; Lento tr(4, 6); PassaAlto hp; hp.Taglio(2000);
            for (auto& x : v) {
                fase += 100.0f / SR; fase -= std::floor(fase);
                float saw = fase * 2 - 1, k = tr();
                x = (saw * 0.25f + std::sin(fase * 2 * PI * 3) * 0.1f) * (0.6f + 0.5f * k) + hp(r.B()) * 0.06f * k;
            }
            for (int k = 0; k < 3 * 12; k++) { int t = (int)r.R(0, (float)v.size()); for (int g = 0; g < (int)r.R(3, 12); g++) Colpetto(v, t + g * (int)r.R(150, 600), r.R(0.3f, 0.9f), r.R(2500, 7000), 0.8f, 0.0012f, r); }
            Normalizza(v, 0.7f); v = Chiudi(v, CF / 2); break;
        }
        case SuonoFx::Gas: {
            v = Durata(4.25f);
            PassaAlto hp; hp.Taglio(2800); Lento l(8, 0.8f); Marrone m; PassaBasso lp; lp.Taglio(200);
            for (auto& x : v) x = hp(r.B()) * (0.25f + 0.25f * l()) + lp(m(r)) * 0.2f;
            for (int k = 0; k < 4 * 4; k++) Tono(v, (int)r.R(0, (float)v.size()), r.R(120, 200), r.R(250, 400), 0.06f, 0.25f);
            Normalizza(v, 0.6f); v = Chiudi(v, CF); break;
        }
        case SuonoFx::Portale: {
            v = Durata(4.25f);
            float f1 = 0, f2 = 0, f3 = 0; Lento l(12, 0.7f); Banda b;
            for (size_t i = 0; i < v.size(); i++) {
                float t = (float)i / SR;
                f1 += 2 * PI * 55 / SR; f2 += 2 * PI * (110.6f + 0.8f * std::sin(t * 1.5f)) / SR; f3 += 2 * PI * 164.4f / SR;
                float k = l();
                if (i % 64 == 0) b.Imposta(300 + 1500 * k, 3);
                v[i] = std::sin(f1) * 0.4f + std::sin(f2) * 0.25f + std::sin(f3) * 0.1f + b(r.B()) * 0.5f * k;
            }
            Normalizza(v, 0.7f); v = Chiudi(v, CF); break;
        }
        case SuonoFx::Grandine: {
            v = Durata(4.25f);
            PassaAlto hp; hp.Taglio(1500);
            for (auto& x : v) x = hp(r.B()) * 0.03f;
            for (int k = 0; k < 4 * 70; k++) Colpetto(v, (int)r.R(0, (float)v.size()), r.R(0.2f, 1.0f), r.R(2000, 5000), 3, r.R(0.001f, 0.003f), r);
            Normalizza(v, 0.7f); v = Chiudi(v, CF); break;
        }
        case SuonoFx::Grilli: {
            v = Durata(6.25f);
            for (int c = 0; c < 4; c++) {
                float hz = r.R(4200, 5200), passo = r.R(0.55f, 0.9f);
                for (float t = r.R(0, 0.5f); t < 6.2f; t += passo * r.R(0.9f, 1.1f))
                    for (int g = 0; g < 3; g++) Tono(v, (int)((t + g * 0.045f) * SR), hz, hz * 1.01f, 0.03f, (c == 0 ? 0.5f : 0.25f), 0.003f);
            }
            Normalizza(v, 0.5f); v = Chiudi(v, CF); break;
        }
        case SuonoFx::Aura: {
            v = Durata(4.25f);
            float fr[] = { 220, 277.2f, 329.6f, 440 };
            float ph[4] = {};
            for (size_t i = 0; i < v.size(); i++) {
                float t = (float)i / SR, x = 0;
                for (int k = 0; k < 4; k++) { ph[k] += 2 * PI * fr[k] * (1 + 0.003f * std::sin(t * (1.3f + k))) / SR; x += std::sin(ph[k]) * (0.25f - k * 0.04f); }
                v[i] = x * (0.7f + 0.3f * std::sin(t * 2 * PI * 0.5f));
            }
            for (int k = 0; k < 4 * 5; k++) Tono(v, (int)r.R(0, (float)v.size()), r.R(1800, 3500), r.R(1800, 3500), 0.25f, 0.06f);
            Normalizza(v, 0.5f); v = Chiudi(v, CF); break;
        }
        case SuonoFx::TerremotoLoop: case SuonoFx::Terremoto: {
            bool loop = s == SuonoFx::TerremotoLoop;
            v = Durata(loop ? 4.25f : 4.0f);
            Marrone m; PassaBasso lp; lp.Taglio(75); Lento am(21, 9);
            for (size_t i = 0; i < v.size(); i++) {
                float t = (float)i / v.size();
                float env = loop ? 1 : std::min(1.0f, t * 8) * std::pow(1 - t, 1.2f);
                v[i] = lp(m(r)) * (0.6f + 0.6f * am()) * env;
            }
            for (int k = 0; k < 14; k++) { int t = (int)r.R(0, v.size() * 0.8f); Colpetto(v, t, r.R(0.3f, 0.7f), r.R(80, 250), 1.5f, r.R(0.02f, 0.06f), r); }
            Normalizza(v, 0.9f); if (loop) v = Chiudi(v, CF); break;
        }
        case SuonoFx::TuonoVicino: case SuonoFx::TuonoLontano: {
            bool vicino = s == SuonoFx::TuonoVicino;
            v = Durata(vicino ? 5.5f : 6.5f);
            // Colpi di rombo che si accavallano e si spengono rotolando.
            std::vector<std::pair<float, float>> rotoli;
            float tt = vicino ? 0.02f : 0.25f;
            for (int k = 0; k < 9; k++) { rotoli.push_back({ tt, r.R(0.4f, 1.0f) * (1 - k * 0.08f) }); tt += r.R(0.15f, 0.55f); }
            Marrone m; PassaBasso lp, lp2; PassaAlto hp; hp.Taglio(1200); lp2.Taglio(1000);
            for (size_t i = 0; i < v.size(); i++) {
                float t = (float)i / SR;
                float env = 0;
                for (auto& ro : rotoli) if (t > ro.first) env += ro.second * std::exp(-(t - ro.first) * (vicino ? 1.6f : 1.1f)) * std::min(1.0f, (t - ro.first) * 12);
                if (i % 32 == 0) lp.Taglio(std::max(60.0f, (vicino ? 380.0f : 170.0f) * std::exp(-t * 0.5f)));
                float x = lp(m(r) + r.B() * 0.15f) * env;
                if (vicino && t < 0.25f) x += hp(r.B()) * std::exp(-t * 30) * 1.6f + lp2(r.B()) * 0.3f;   // lo schiocco iniziale
                v[i] = x;
            }
            Normalizza(v, vicino ? 1.0f : 0.75f); break;
        }
        case SuonoFx::Fulmine: {
            v = Durata(0.9f);
            PassaAlto hp; hp.Taglio(900); PassaBasso lp; lp.Taglio(400); Marrone m;
            for (size_t i = 0; i < v.size(); i++) { float t = (float)i / SR; v[i] = hp(r.B()) * std::exp(-t * 18) + lp(m(r)) * std::exp(-t * 4) * 0.5f; }
            for (int k = 0; k < 30; k++) Colpetto(v, (int)r.R(0, 0.35f * SR), r.R(0.3f, 1.0f), r.R(2000, 7000), 1, 0.001f, r);
            Normalizza(v, 1.0f); break;
        }
        case SuonoFx::Esplosione: {
            v = Durata(3.5f);
            PassaBasso lp; Marrone m; float fase = 0;
            for (size_t i = 0; i < v.size(); i++) {
                float t = (float)i / SR;
                if (i % 32 == 0) lp.Taglio(150 + 3500 * std::exp(-t * 4));
                fase += 2 * PI * (30 + 40 * std::exp(-t * 6)) / SR;
                v[i] = lp(r.B() + m(r) * 0.5f) * std::exp(-t * 1.4f) * std::min(1.0f, t * 400) + std::sin(fase) * std::exp(-t * 3) * 0.9f;
            }
            for (int k = 0; k < 25; k++) Colpetto(v, (int)r.R(0.2f * SR, 2.0f * SR), r.R(0.05f, 0.25f), r.R(800, 3000), 2, 0.004f, r);
            Normalizza(v, 1.0f); break;
        }
        case SuonoFx::Frana: {
            v = Durata(3.0f);
            Marrone m; PassaBasso lp; lp.Taglio(120);
            for (size_t i = 0; i < v.size(); i++) { float t = (float)i / v.size(); v[i] = lp(m(r)) * 0.5f * std::sin(t * PI); }
            for (int k = 0; k < 70; k++) { float t = r.R(0, 2.6f); Colpetto(v, (int)(t * SR), r.R(0.2f, 1.0f), r.R(150, 900), 2.5f, r.R(0.008f, 0.03f), r); }
            Normalizza(v, 0.9f); break;
        }
        case SuonoFx::Fango: {
            v = Durata(0.35f);
            Banda b;
            for (size_t i = 0; i < v.size(); i++) { float t = (float)i / v.size(); if (i % 32 == 0) b.Imposta(250 + 1200 * t, 4); v[i] = b(r.B()) * std::sin(t * PI) * (1 - t); }
            Tono(v, 0, 220, 90, 0.15f, 0.3f);
            Normalizza(v, 0.7f); break;
        }
        case SuonoFx::Magia: {
            v = Durata(1.8f);
            float note[] = { 1046.5f, 1318.5f, 1568, 1975.5f, 2093 };
            for (int k = 0; k < 5; k++) Tono(v, (int)(k * 0.06f * SR), note[k], note[k] * 1.002f, 1.6f - k * 0.1f, 0.25f, 0.01f);
            for (int k = 0; k < 25; k++) Tono(v, (int)r.R(0, 1.2f * SR), r.R(2500, 6000), r.R(2500, 6000), 0.12f, r.R(0.03f, 0.1f));
            Normalizza(v, 0.6f); break;
        }
        case SuonoFx::Ghiaccio: {
            v = Durata(1.4f);
            for (int k = 0; k < 18; k++) Colpetto(v, (int)r.R(0, 1.0f * SR), r.R(0.3f, 1.0f), r.R(2500, 7000), 6, r.R(0.002f, 0.006f), r);
            for (int k = 0; k < 8; k++) Tono(v, (int)r.R(0.1f * SR, 1.0f * SR), r.R(2000, 4200), r.R(2000, 4200), 0.3f, 0.12f);
            Normalizza(v, 0.6f); break;
        }
        case SuonoFx::Splash: {
            v = Durata(0.6f);
            PassaBasso lp; lp.Taglio(3000);
            for (size_t i = 0; i < v.size(); i++) { float t = (float)i / SR; v[i] = lp(r.B()) * std::exp(-t * 9) * std::min(1.0f, t * 200); }
            for (int k = 0; k < 6; k++) Tono(v, (int)r.R(0.03f * SR, 0.3f * SR), r.R(500, 900), r.R(1200, 2000), 0.04f, 0.2f);
            Normalizza(v, 0.7f); break;
        }
        case SuonoFx::Sbuffo: {
            v = Durata(0.8f);
            PassaAlto hp; hp.Taglio(1500);
            for (size_t i = 0; i < v.size(); i++) { float t = (float)i / v.size(); v[i] = hp(r.B()) * std::sin(t * PI) * (1 - t * 0.5f); }
            Normalizza(v, 0.5f); break;
        }
        default: v = Durata(0.1f); break;
    }
    return v;
}

// --- Il mixer ------------------------------------------------------------------------------------
struct VoceLoop { size_t pos = 0; float vol = 0, obiettivo = 0; bool chiesto = false; };
struct VoceColpo { const std::vector<float>* dati; double pos; float vol, pitch; long ritardo; };

struct Mixer {
    std::mutex m;
    std::vector<float> campioni[(int)SuonoFx::Totale];
    bool generati[(int)SuonoFx::Totale] = {};
    VoceLoop loop[PrimoColpoFx];
    std::vector<VoceColpo> colpi;
    AudioStream flusso{};
    bool aperto = false, offline = false;
    std::atomic<float> volumeGenerale{ 1 };

    const std::vector<float>& Dati(SuonoFx s) {
        int i = (int)s;
        if (!generati[i]) { campioni[i] = Genera(s); generati[i] = true; }
        return campioni[i];
    }
    void Mix(float* out, int n) {
        std::memset(out, 0, n * sizeof(float));
        std::lock_guard<std::mutex> g(m);
        float vg = volumeGenerale.load();
        for (int k = 0; k < PrimoColpoFx; k++) {
            VoceLoop& L = loop[k];
            if (L.vol <= 0.0005f && L.obiettivo <= 0.0005f) { L.vol = 0; continue; }
            const std::vector<float>& d = campioni[k];
            if (d.empty()) continue;
            float passo = (L.obiettivo - L.vol) / n;
            for (int i = 0; i < n; i++) {
                out[i] += d[L.pos] * L.vol * vg;
                L.vol += passo;
                if (++L.pos >= d.size()) L.pos = 0;
            }
            L.vol = L.obiettivo;
        }
        for (auto& c : colpi) {
            for (int i = 0; i < n; i++) {
                if (c.ritardo > 0) { c.ritardo--; continue; }
                size_t p = (size_t)c.pos;
                if (p + 1 >= c.dati->size()) { c.pos = 1e12; break; }
                float f = (float)(c.pos - p);
                out[i] += ((*c.dati)[p] * (1 - f) + (*c.dati)[p + 1] * f) * c.vol * vg;
                c.pos += c.pitch;
            }
        }
        colpi.erase(std::remove_if(colpi.begin(), colpi.end(), [](const VoceColpo& c) { return c.pos >= 1e11 || (c.ritardo <= 0 && (size_t)c.pos + 1 >= c.dati->size()); }), colpi.end());
        // Limitatore morbido: tanti effetti insieme non gracchiano.
        for (int i = 0; i < n; i++) { float x = out[i]; out[i] = x / (1 + std::fabs(x) * 0.6f); }
    }
    void Apri() {
        if (aperto || offline || !IsAudioDeviceReady()) return;
        flusso = LoadAudioStream(SR, 16, 1);
        SetAudioStreamCallback(flusso, [](void* buf, unsigned int n) {
            static std::vector<float> tmp;
            tmp.resize(n);
            IlMixer().Mix(tmp.data(), (int)n);
            short* o = (short*)buf;
            for (unsigned i = 0; i < n; i++) o[i] = (short)(Limita(tmp[i], -1, 1) * 30000);
        });
        PlayAudioStream(flusso);
        aperto = true;
    }
};
Mixer& IlMixer() { static Mixer m; return m; }
}

namespace MixerFx {
void IniziaFotogramma() {
    Mixer& x = IlMixer();
    std::lock_guard<std::mutex> g(x.m);
    for (auto& L : x.loop) L.chiesto = false;
}
void Loop(SuonoFx s, float volume) {
    Mixer& x = IlMixer();
    int i = (int)s;
    if (i >= PrimoColpoFx) return;
    x.Dati(s);
    x.Apri();
    std::lock_guard<std::mutex> g(x.m);
    VoceLoop& L = x.loop[i];
    float v = Limita(volume, 0, 1.5f);
    L.obiettivo = L.chiesto ? std::max(L.obiettivo, v) : v;
    L.chiesto = true;
}
void FineFotogramma(float) {
    Mixer& x = IlMixer();
    std::lock_guard<std::mutex> g(x.m);
    for (auto& L : x.loop) if (!L.chiesto) L.obiettivo = 0;
    float vg = (gAudio.muto ? 0.0f : gAudio.volumeEffetti);
    x.volumeGenerale.store(vg);
}
void Suona(SuonoFx s, float volume, float ritardo, float pitch) {
    Mixer& x = IlMixer();
    const std::vector<float>& d = x.Dati(s);
    x.Apri();
    std::lock_guard<std::mutex> g(x.m);
    if (x.colpi.size() > 24) x.colpi.erase(x.colpi.begin());
    x.colpi.push_back({ &d, 0.0, Limita(volume, 0, 1.5f), Limita(pitch, 0.25f, 4), (long)(ritardo * SR) });
}
void Offline(bool si) { IlMixer().offline = si; }
void Mescola(float* out, int campioni) { IlMixer().Mix(out, campioni); }
void Chiudi() {
    Mixer& x = IlMixer();
    if (x.aperto) { StopAudioStream(x.flusso); UnloadAudioStream(x.flusso); x.aperto = false; }
    std::lock_guard<std::mutex> g(x.m);
    x.colpi.clear();
}
const std::vector<float>& Campioni(SuonoFx s) { return IlMixer().Dati(s); }
}
