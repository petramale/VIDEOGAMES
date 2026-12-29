// BESTIARIO: rospo, pipistrello, scarabeo, riccio, goblin e spettro (vedi bestiario.h).
#include "bestiario_interni.h"

namespace bestie {
namespace {

// =====================================================================================================
// IL ROSPO: corpo pesante, pelle umida e bitorzoluta, gola che pulsa; si muove a balzi.
// =====================================================================================================
namespace ro { enum { BAC, TES, MAN, GOL, CDX, SDX, PDX, CSX, SSX, PSX, BDX, ADX, BSX, ASX, PAL, TOT }; }
void ModellaRospo(Modello& M, Color dorso, Color pancia) {
    using namespace ro;
    M.ossa.assign(TOT, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(BAC, -1, -0.02f, 0.21f); O(TES, BAC, 0.15f, 0.29f); O(MAN, TES, 0.14f, 0.25f); O(GOL, BAC, 0.20f, 0.18f); O(PAL, TES, 0.215f, 0.385f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX;
        O(c, BAC, -0.20f, 0.19f, 0.13f * z); O(c + 1, c, 0.02f, 0.15f, 0.235f * z); O(c + 2, c + 1, -0.17f, 0.045f, 0.235f * z);
        O(b, BAC, 0.13f, 0.19f, 0.145f * z); O(b + 1, b, 0.09f, 0.11f, 0.20f * z); }
    Color B = dorso, ma = Mescola(dorso, BLACK, 0.55f);
    auto dip = [=](Vector3 p, Vector3 n, Color) {
        float m = std::sin(p.x * 19 + 2 * std::sin(p.z * 17)) * std::sin(p.z * 23 + p.x * 11);
        Color b = Mescola(dorso, ma, Lim((m - 0.25f) * 4, 0, 0.75f));
        b = Mescola(b, Mescola(dorso, WHITE, 0.4f), std::exp(-std::pow(p.z / 0.016f, 2.0f)) * Lim(n.y * 2, 0, 1) * 0.7f);     // riga chiara sul dorso
        return Mescola(b, pancia, Lim((-n.y - 0.05f) * 2.2f + (p.x > 0.18f ? 0.25f : 0.0f), 0, 1) * (std::fabs(p.z) < 0.19f ? 1.0f : 0.2f));
    };
    Pelle& p = M.Nuova(scu::UMIDO, 0.0145f, 0.30f, 1.0f);
    p.Uovo(BAC, { -0.05f, 0.205f, 0 }, { 0.235f, 0.145f, 0.180f }, B, 0.08f, { 0, 0, 14 });
    p.Uovo(TES, { 0.17f, 0.295f, 0 }, { 0.165f, 0.092f, 0.155f }, B, 0.10f, { 0, 0, -6 });
    p.Togli({ 0.26f, 0.262f, 0 }, { 0.16f, 0.010f, 0.20f }, 0.008f, { 0, 0, -3 });
    p.Uovo(GOL, { 0.19f, 0.195f, 0 }, { 0.110f, 0.066f, 0.115f }, pancia, 0.06f);
    for (int l = 0; l < 2; l++) {
        float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX;
        p.Palla(TES, { 0.205f, 0.375f, 0.085f * z }, 0.052f, B, 0.05f); p.Togli({ 0.222f, 0.385f, 0.116f * z }, { 0.043f, 0.040f, 0.030f }, 0.008f);
        p.Uovo(BAC, { 0.045f, 0.325f, 0.105f * z }, { 0.072f, 0.026f, 0.030f }, Mescola(B, pancia, 0.25f), 0.03f, { 0, 15 * z, -10 });     // ghiandole
        p.Arto(c, { -0.19f, 0.19f, 0.13f * z }, { 0.01f, 0.155f, 0.225f * z }, 0.080f, 0.056f, B, 0.06f);
        p.Arto(c + 1, { 0.02f, 0.15f, 0.235f * z }, { -0.17f, 0.05f, 0.235f * z }, 0.050f, 0.027f, B, 0.03f);
        for (int d = -1; d <= 2; d++) { p.Arto(c + 2, { -0.17f, 0.038f, 0.235f * z }, { 0.04f - std::abs(d) * 0.03f, 0.014f, (0.245f + d * 0.045f) * z }, 0.025f, 0.009f, B, 0.012f); p.Palla(c + 2, { 0.04f - std::abs(d) * 0.03f, 0.015f, (0.245f + d * 0.045f) * z }, 0.014f, pancia, 0.01f); }
        p.Arto(b, { 0.13f, 0.20f, 0.13f * z }, { 0.09f, 0.115f, 0.20f * z }, 0.052f, 0.034f, B, 0.04f);
        p.Arto(b + 1, { 0.09f, 0.115f, 0.20f * z }, { 0.16f, 0.028f, 0.19f * z }, 0.033f, 0.022f, B, 0.02f);
        for (int d = -1; d <= 1; d++) p.Arto(b + 1, { 0.16f, 0.025f, 0.19f * z }, { 0.225f, 0.013f, (0.19f + d * 0.045f) * z }, 0.018f, 0.009f, B, 0.01f);
    }
    unsigned s = 5; auto H = [&]() { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.0f; };
    for (int i = 0; i < 34; i++) { float a = H() * 5.2f - 2.6f, u = H() * 2 - 1; Vector3 q{ -0.06f + u * 0.18f, 0.215f + std::cos(a * 0.55f) * 0.125f + u * 0.045f, std::sin(a * 0.55f) * 0.165f }; p.Palla(BAC, q, 0.012f + H() * 0.012f, Mescola(B, pancia, 0.2f * H()), 0.022f); }
    p.dipingi = dip;
    Pelle& g = M.Nuova(scu::UMIDO, 0.016f, 0.3f, 1.4f);
    g.Uovo(MAN, { 0.165f, 0.238f, 0 }, { 0.150f, 0.030f, 0.140f }, pancia, 0.02f); g.dipingi = dip;
    M.Occhi(TES, { 0.212f, 0.382f, 0.090f }, 0.040f, { 226, 160, 40, 255 }, true);
    Pelle& e = M.Nuova(scu::UMIDO, 0.011f, 0.35f, 0.7f);
    for (float z : { 1.0f, -1.0f }) e.Palla(PAL, { 0.210f, 0.383f, 0.089f * z }, 0.045f, B, 0.001f);
    e.Togli({ 0.262f, 0.362f, 0 }, { 0.068f, 0.052f, 0.4f }, 0.004f);
}
// LA RAGANELLA: snella, zampe lunghe coi polpastrelli a ventosa, occhi rossi enormi, fianchi a strisce.
void ModellaRaganella(Modello& M, Color dorso, Color fianco, Color dita) {
    using namespace ro;
    M.ossa.assign(TOT, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(BAC, -1, -0.04f, 0.235f); O(TES, BAC, 0.13f, 0.345f); O(MAN, TES, 0.13f, 0.315f); O(GOL, BAC, 0.18f, 0.26f); O(PAL, TES, 0.195f, 0.435f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX;
        O(c, BAC, -0.20f, 0.185f, 0.075f * z); O(c + 1, c, 0.06f, 0.205f, 0.200f * z); O(c + 2, c + 1, -0.19f, 0.045f, 0.190f * z);
        O(b, BAC, 0.13f, 0.265f, 0.095f * z); O(b + 1, b, 0.07f, 0.150f, 0.155f * z); }
    Color crema{ 244, 238, 214, 255 }, sc = Mescola(dorso, { 10, 40, 20, 255 }, 0.45f);
    auto dip = [=](Vector3 p, Vector3 n, Color base) {
        if (base.r == dita.r && base.g == dita.g && base.b == dita.b) return base;
        float m = std::sin(p.x * 23 + 2 * std::sin(p.z * 19)) * std::sin(p.z * 27 + p.x * 9);
        Color b = Mescola(dorso, sc, Lim(m * 1.6f - 0.35f, 0, 0.35f)); b = Mescola(b, WHITE, Lim(n.y * 0.16f, 0, 0.14f));
        float corpo = Lim((0.135f - std::fabs(p.z)) * 40, 0, 1) * Lim((p.y - 0.19f) * 30, 0, 1), arti = Lim((0.02f - n.y) * 5, 0, 1) * (1 - corpo);
        float lato = Lim((0.22f - n.y) * 6, 0, 1) * Lim((0.13f - p.x) * 20, 0, 1) * corpo;
        float st = std::sin(p.x * 105 + p.y * 40 + 2); b = Mescola(b, Mescola(fianco, { 246, 214, 90, 255 }, Lim(st * 5 - 2.4f, 0, 1)), lato); b = Mescola(b, Mescola(fianco, dorso, 0.25f), arti * 0.75f);
        return Mescola(b, crema, Lim((-n.y - 0.38f) * 4.5f, 0, 1));
    };
    Pelle& p = M.Nuova(scu::UMIDO, 0.0125f, 0.22f, 0.55f);
    p.Uovo(BAC, { -0.075f, 0.225f, 0 }, { 0.165f, 0.082f, 0.098f }, dorso, 0.08f, { 0, 0, 26 }); p.Uovo(BAC, { 0.06f, 0.292f, 0 }, { 0.125f, 0.085f, 0.112f }, dorso, 0.08f, { 0, 0, 22 });
    p.Uovo(TES, { 0.165f, 0.352f, 0 }, { 0.122f, 0.062f, 0.112f }, dorso, 0.07f, { 0, 0, -4 }); p.Togli({ 0.23f, 0.335f, 0 }, { 0.10f, 0.0055f, 0.16f }, 0.006f, { 0, 0, -3 });
    p.Uovo(GOL, { 0.165f, 0.290f, 0 }, { 0.085f, 0.050f, 0.084f }, crema, 0.05f);
    for (float z : { 1.0f, -1.0f }) { p.Palla(TES, { 0.185f, 0.420f, 0.078f * z }, 0.050f, dorso, 0.035f); p.Togli({ 0.200f, 0.428f, 0.112f * z }, { 0.044f, 0.042f, 0.028f }, 0.006f); p.Togli({ 0.283f, 0.362f, 0.020f * z }, { 0.006f, 0.005f, 0.005f }, 0.003f); }
    Pelle &g2 = M.Nuova(scu::UMIDO, 0.0115f, 0.22f, 0.55f), &g3 = M.Nuova(scu::UMIDO, 0.0115f, 0.22f, 0.55f), &g4 = M.Nuova(scu::UMIDO, 0.0115f, 0.22f, 0.55f); g2.dipingi = g3.dipingi = g4.dipingi = dip;   // zampe separate: piegandosi non tirano la pelle del corpo
    for (int l = 0; l < 2; l++) {
        float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX; Color ar{ 236, 120, 40, 255 };
        g3.Arto(c, { -0.20f, 0.185f, 0.075f * z }, { 0.06f, 0.205f, 0.200f * z }, 0.046f, 0.029f, dorso, 0.04f); g3.Uovo(c, { -0.09f, 0.195f, 0.135f * z }, { 0.085f, 0.038f, 0.036f }, dorso, 0.03f, { 0, -26 * z, 4 });
        g2.Arto(c + 1, { 0.06f, 0.205f, 0.200f * z }, { -0.19f, 0.045f, 0.190f * z }, 0.028f, 0.016f, dorso, 0.02f); g2.Uovo(c + 1, { -0.03f, 0.150f, 0.200f * z }, { 0.060f, 0.024f, 0.024f }, dorso, 0.02f, { 0, 0, 33 });
        g2.Arto(c + 2, { -0.19f, 0.040f, 0.190f * z }, { -0.05f, 0.020f, 0.205f * z }, 0.0165f, 0.013f, dita, 0.012f);
        for (int d = -2; d <= 2; d++) { Vector3 e{ 0.055f - std::abs(d) * 0.024f, 0.012f, (0.215f + d * 0.036f) * z }; g2.Arto(c + 2, { -0.05f, 0.018f, (0.205f + d * 0.008f) * z }, e, 0.0095f, 0.0062f, dita, 0.008f); g2.Uovo(c + 2, { e.x + 0.006f, 0.0115f, e.z }, { 0.0165f, 0.0095f, 0.0150f }, dita, 0.005f); }
        g4.Arto(b, { 0.13f, 0.265f, 0.095f * z }, { 0.07f, 0.150f, 0.155f * z }, 0.028f, 0.020f, dorso, 0.03f); g4.Arto(b + 1, { 0.07f, 0.150f, 0.155f * z }, { 0.155f, 0.030f, 0.150f * z }, 0.021f, 0.013f, dorso, 0.015f);
        for (int d = -1; d <= 2; d++) { Vector3 e{ 0.225f - std::abs(d) * 0.018f, 0.012f, (0.150f + d * 0.034f) * z }; g4.Arto(b + 1, { 0.155f, 0.025f, 0.150f * z }, e, 0.0105f, 0.0062f, dita, 0.008f); g4.Uovo(b + 1, { e.x + 0.006f, 0.0115f, e.z }, { 0.0160f, 0.0095f, 0.0148f }, dita, 0.005f); }
        (void)ar;
    }
    p.dipingi = dip;
    Pelle& g = M.Nuova(scu::UMIDO, 0.0135f, 0.22f, 0.6f); g.Uovo(MAN, { 0.165f, 0.318f, 0 }, { 0.112f, 0.018f, 0.100f }, crema, 0.02f); g.dipingi = dip;
    M.Occhi(TES, { 0.196f, 0.426f, 0.083f }, 0.0425f, { 226, 24, 16, 255 }, true);
    Pelle& e = M.Nuova(scu::UMIDO, 0.0095f, 0.22f, 0.5f); for (float z : { 1.0f, -1.0f }) e.Palla(PAL, { 0.194f, 0.427f, 0.082f * z }, 0.0470f, dorso, 0.001f); e.Togli({ 0.232f, 0.418f, 0 }, { 0.058f, 0.060f, 0.4f }, 0.004f); for (float z : { 1.0f, -1.0f }) e.Togli({ 0.205f, 0.418f, 0.128f * z }, { 0.060f, 0.046f, 0.045f }, 0.004f);
}
class Rospo : public Vivo {
public:
    Rospo(std::shared_ptr<Modello> mo, float s) : M(mo) { scala = s; lunghezzaPasso = 1.05f; giro = 32; pupilla = 0.35f; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { 0, 0.26f }; a.mezzo = 0.60f; }
    void Anima(float) override {
        using namespace ro;
        auto& R = posa.rot; auto& S = posa.sposta; float k = Lim(corsa * 1.6f, 0, 1), w = aria, fermo = (1 - k) * (1 - w);
        float ph = passo - std::floor(passo), balzo = std::max(0.0f, std::sin(TAU * ph)), rac = std::max(0.0f, -std::sin(TAU * ph));
        float tende = Lim(k * balzo + w * Lim(salita.x * 0.25f + 0.35f, 0, 1), 0, 1), carica = m.azione == CARICA ? Lim(m.tAzione / 0.25f, 0, 1) : 0;
        S[BAC].y = k * (0.13f * balzo - 0.02f * rac) + w * 0.05f - 0.055f * carica; R[BAC].z = 12 * tende * (1 - 2 * Lim((ph - 0.25f) * 4, 0, 1) * k * (1 - w)) - w * Lim(-salita.x * 5, 0, 24) + 9 * carica;
        R[TES].z = -R[BAC].z * 0.55f + testaY.x * 12 + 2 * std::sin(t * 1.3f) * fermo; R[TES].y = 5 * std::sin(t * 0.7f) * fermo;
        for (int l = 0; l < 2; l++) {
            int c = l ? CSX : CDX, b = l ? BSX : BDX;
            Vector2 rip{ M->ossa[c + 2].pos.x, M->ossa[c + 2].pos.y }, meta{ rip.x - 0.20f * tende, rip.y + (0.05f * tende) * (k + w) };
            float an = -R[BAC].z * DEG2RAD, dx = meta.x - M->ossa[BAC].pos.x, dy = meta.y - M->ossa[BAC].pos.y - S[BAC].y * (1 - 0.6f * tende);
            Vector2 mt{ M->ossa[BAC].pos.x + dx * std::cos(an) - dy * std::sin(an), M->ossa[BAC].pos.y + dx * std::sin(an) + dy * std::cos(an) };
            float r1, r2; scu::Gamba({ M->ossa[c].pos.x, M->ossa[c].pos.y }, { M->ossa[c + 1].pos.x, M->ossa[c + 1].pos.y }, rip, mt, 1, r1, r2);
            R[c].z = r1; R[c + 1].z = r2; R[c + 2].z = -r1 - r2 - R[BAC].z - 58 * tende;
            float avanti = k * (0.6f * rac + 0.4f * balzo) + w * 0.8f;
            R[b].z = -R[BAC].z + 34 * avanti - 40 * k * balzo * Lim(0.25f - ph, 0, 1) * 4; R[b + 1].z = 14 * avanti + 10 * tende; R[b].x = (l ? 1 : -1) * 8 * w;
        }
        float g = 0.5f + 0.5f * std::sin(t * 7); posa.scala[GOL] = { 1 + 0.10f * g, 1 + 0.16f * g + 0.4f * carica, 1 + 0.12f * g + 0.25f * carica };
        rolla = 0; float bocca = 0;
        if (m.azione == ATTACCO) bocca = 34 * std::sin(Lim(m.tAzione / 0.35f, 0, 1) * PI);
        if (m.azione == PRESO || m.azione == COLPITO) { rolla = 24 * std::sin(m.tAzione * 5); for (int c : { CDX, CSX }) { R[c].z += 26 * std::sin(m.tAzione * 11 + c); R[c + 1].z += 18 * std::sin(m.tAzione * 13 + c); } for (int b : { BDX, BSX }) R[b].z += 40 * std::sin(m.tAzione * 14 + b); bocca = 14; }
        R[MAN].z = -bocca; R[PAL].z = -4 - 62 * chiusi - 14 * m.ira;
    }
private:
    std::shared_ptr<Modello> M;
};

// =====================================================================================================
// IL PIPISTRELLO: pelo folto, grandi orecchie, ali di pelle con le dita, batte e plana.
// =====================================================================================================
namespace pi { enum { BAC, TES, MAN, A0D, A1D, F1D, F2D, F3D, A0S, A1S, F1S, F2S, F3S, ZDX, ZSX, ORD, ORS, TOT }; }
void ModellaPipistrello(Modello& M, Color pelo, Color ali) {
    using namespace pi;
    M.ossa.assign(TOT, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(BAC, -1, 0, 0.42f); O(TES, BAC, 0.10f, 0.53f); O(MAN, TES, 0.13f, 0.515f);
    const float dx[3] = { 0.10f, -0.16f, -0.30f }, dz[3] = { 0.52f, 0.46f, 0.20f };
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int a = l ? A0S : A0D;
        O(a, BAC, 0.04f, 0.48f, 0.07f * z); O(a + 1, a, 0.13f, 0.53f, 0.32f * z); for (int f = 0; f < 3; f++) O(a + 2 + f, a + 1, 0.13f, 0.53f, 0.32f * z);
        O(l ? ZSX : ZDX, BAC, -0.08f, 0.34f, 0.04f * z); O(l ? ORS : ORD, TES, 0.10f, 0.615f, 0.045f * z); }
    Color chiaro = Mescola(pelo, { 236, 206, 160, 255 }, 0.5f), pelle = Mescola(ali, { 60, 34, 32, 255 }, 0.35f);
    Pelle& p = M.Nuova(scu::PELO, 0.016f, 0.9f, 1.0f);
    p.Uovo(BAC, { -0.01f, 0.42f, 0 }, { 0.105f, 0.135f, 0.092f }, pelo, 0.06f, { 0, 0, -30 }); p.Uovo(BAC, { 0.045f, 0.475f, 0 }, { 0.090f, 0.085f, 0.095f }, pelo, 0.06f);
    p.Palla(TES, { 0.105f, 0.565f, 0 }, 0.076f, pelo, 0.05f); p.Uovo(TES, { 0.165f, 0.545f, 0 }, { 0.046f, 0.036f, 0.040f }, pelo, 0.03f);
    for (float z : { 1.0f, -1.0f }) p.Palla(TES, { 0.185f, 0.560f, 0.014f * z }, 0.016f, pelle, 0.012f);
    p.dipingi = [=](Vector3 q, Vector3 n, Color b) { if (q.x > 0.165f && q.y > 0.53f) return pelle; return Mescola(b, chiaro, Lim((n.x * 0.8f - n.y * 0.6f - 0.2f) * 1.6f, 0, 1)); };
    Pelle::Aculei a{ 2300, 0.052f, 0.0036f, { -0.5f, -0.8f, 0 }, 0.8f, Mescola(pelo, BLACK, 0.35f), Mescola(pelo, { 230, 180, 130, 255 }, 0.35f), nullptr, false };
    a.dove = [](Vector3 q, Vector3) { return q.x > 0.15f ? 0.0f : 1.0f; }; p.aculei.push_back(a);
    Pelle& o = M.Nuova(scu::PELLE, 0.0105f, 0.55f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int e = l ? ORS : ORD, zz = l ? ZSX : ZDX;
        o.Uovo(e, { 0.075f, 0.690f, 0.064f * z }, { 0.044f, 0.092f, 0.022f }, pelle, 0.01f, { 14 * z, 0, 14 }); o.Togli({ 0.098f, 0.690f, 0.074f * z }, { 0.030f, 0.074f, 0.020f }, 0.008f, { 14 * z, 0, 14 });
        o.Arto(zz, { -0.08f, 0.34f, 0.04f * z }, { -0.12f, 0.26f, 0.05f * z }, 0.018f, 0.010f, pelle, 0.01f); for (int d = -1; d <= 1; d++) o.Arto(zz, { -0.12f, 0.26f, 0.05f * z }, { -0.10f + d * 0.022f, 0.225f, (0.05f + d * 0.008f) * z }, 0.007f, 0.002f, { 40, 30, 28, 255 }, 0.004f); }
    o.Arto(MAN, { 0.115f, 0.520f, 0 }, { 0.178f, 0.518f, 0 }, 0.028f, 0.014f, pelle, 0.01f);
    Pelle& d = M.Nuova(scu::CORNO, 0.007f, 0.25f);
    for (float z : { 1.0f, -1.0f }) d.Arto(TES, { 0.183f, 0.532f, 0.018f * z }, { 0.186f, 0.500f, 0.018f * z }, 0.0075f, 0.0015f, { 250, 244, 226, 255 }, 0.001f);
    Pelle& w = M.Nuova(scu::MEMBRANA, 0.015f, 0.5f, 1.0f);
    for (int l = 0; l < 2; l++) {
        float z = l ? -1.0f : 1.0f; int s = l ? A0S : A0D; Vector3 S{ 0.04f, 0.48f, 0.07f * z }, W{ 0.13f, 0.53f, 0.32f * z };
        w.Arto(s, S, W, 0.022f, 0.013f, pelle, 0.01f); w.Arto(s + 1, W, { 0.185f, 0.55f, 0.335f * z }, 0.011f, 0.002f, { 40, 30, 28, 255 }, 0.004f);
        Pelle::Vela v; v.col = ali; v.vena = Mescola(ali, BLACK, 0.55f); v.incavo = 0.26f;
        for (int f = 0; f < 3; f++) { Vector3 e{ W.x + dx[f], W.y - 0.06f - 0.03f * f, W.z + dz[f] * z }, k = Vector3Lerp(W, e, 0.5f); k.y += 0.05f; k.x += f ? 0.0f : 0.05f;
            w.Arto(s + 2 + f, W, k, 0.0095f, 0.007f, pelle, 0.003f); w.Arto(s + 2 + f, k, e, 0.007f, 0.003f, pelle, 0.003f); v.dita.push_back({ W, k, e }); v.ossa.push_back({ s + 1, s + 2 + f, s + 2 + f }); }
        v.dita.push_back({ W, Vector3Lerp(S, W, 0.4f), { -0.09f, 0.33f, 0.05f * z } }); v.ossa.push_back({ s + 1, s, BAC }); w.vele.push_back(v);
    }
    M.Occhi(TES, { 0.150f, 0.592f, 0.042f }, 0.0185f, { 255, 90, 20, 255 }, true);
}
class Pipistrello : public Vivo {
public:
    Pipistrello(std::shared_ptr<Modello> mo, float s) : M(mo) { scala = s; giro = 52; pupilla = 0.8f; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { 0.02f, 0.46f }; a.mezzo = 0.80f; }
    void Anima(float dt) override {
        using namespace pi; auto& R = posa.rot; auto& S = posa.sposta;
        float su = Lim(0.6f + salita.x * 0.25f + m.ira * 0.4f, 0.25f, 1.5f); fase += dt * (7 + 7 * su) * (m.azione == PRESO ? 1.6f : 1);
        float b = std::sin(fase), b2 = std::sin(fase - 0.9f), b3 = std::sin(fase - 1.7f);     // braccio, polso e dita in ritardo
        S[BAC].y = -0.045f * b2; R[BAC].z = -14 - Lim(piega.x * 7, -10, 30) + 5 * b2; R[TES].z = -R[BAC].z * 0.8f + testaY.x * 18; R[TES].y = 6 * std::sin(t * 1.7f);
        float amp = 26 + 16 * su, giu = std::max(0.0f, std::cos(fase));
        for (int l = 0; l < 2; l++) { float z = l ? 1.0f : -1.0f; int a = l ? A0S : A0D;
            R[a].x = z * (amp * b + 8); R[a].y = -z * (14 * giu - 4); R[a + 1].x = z * (24 * b2 - 6); R[a + 1].y = -z * 20 * giu;
            for (int f = 0; f < 3; f++) { R[a + 2 + f].x = z * (20 * b3 - 6); R[a + 2 + f].y = -z * giu * (22 - 9.0f * f); } }
        R[ZDX].z = -20 + 10 * b2; R[ZSX].z = -14 + 10 * b3; R[ORD].z = 6 * std::sin(t * 3.1f); R[ORS].z = 6 * std::sin(t * 2.7f + 1);
        float bocca = 6 + 16 * m.ira; if (m.azione == ATTACCO) { bocca = 38; R[TES].z += 10; }
        rolla = 0; if (m.azione == PRESO || m.azione == COLPITO) { rolla = 22 * std::sin(m.tAzione * 6); bocca = 26; for (int a : { A0S, A0D }) R[a].x *= 0.55f; for (int a : { A1S, A1D }) R[a].y += (a == A1S ? -1 : 1) * 55; }
        R[MAN].z = -bocca;
    }
private:
    std::shared_ptr<Modello> M; float fase = 0;
};

// =====================================================================================================
// LO SCARABEO CORNUTO: corazza lucida, elitre, corno, sei zampe col passo alternato; sputa acido.
// =====================================================================================================
namespace sc { enum { BAC, TOR, TES, ELD, ELS, AND, ANS, Z0, TOT = Z0 + 12 }; }
void ModellaScarabeo(Modello& M, Color g) {
    using namespace sc;
    M.ossa.assign(TOT, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(BAC, -1, -0.06f, 0.20f); O(TOR, BAC, 0.12f, 0.21f); O(TES, TOR, 0.25f, 0.20f);
    O(ELD, BAC, 0.07f, 0.31f, 0.02f); O(ELS, BAC, 0.07f, 0.31f, -0.02f); O(AND, TES, 0.33f, 0.21f, 0.045f); O(ANS, TES, 0.33f, 0.21f, -0.045f);
    Color nero{ 34, 26, 24, 255 }, bruno{ 66, 40, 28, 255 }, lume = Mescola(g, { 220, 190, 90, 255 }, 0.35f);
    Pelle& p = M.Nuova(scu::GUSCIO, 0.014f, 0.16f, 1.0f);
    p.Uovo(TOR, { 0.135f, 0.225f, 0 }, { 0.115f, 0.105f, 0.150f }, g, 0.02f); p.Uovo(TES, { 0.265f, 0.195f, 0 }, { 0.075f, 0.058f, 0.078f }, Mescola(g, nero, 0.5f), 0.02f);
    p.Arto(TES, { 0.30f, 0.225f, 0 }, { 0.395f, 0.30f, 0 }, 0.030f, 0.021f, nero, 0.04f); p.Arto(TES, { 0.395f, 0.30f, 0 }, { 0.420f, 0.405f, 0 }, 0.021f, 0.012f, nero, 0.02f);
    for (float z : { 1.0f, -1.0f }) p.Arto(TES, { 0.420f, 0.405f, 0 }, { 0.415f, 0.445f, 0.035f * z }, 0.012f, 0.005f, nero, 0.01f);
    p.Arto(TOR, { 0.13f, 0.315f, 0 }, { 0.235f, 0.375f, 0 }, 0.030f, 0.007f, nero, 0.04f);
    p.dipingi = [=](Vector3 q, Vector3 n, Color b) { return q.x < 0.25f ? Mescola(b, lume, Lim(n.y * 0.7f, 0, 0.6f)) : b; };
    for (int l = 0; l < 2; l++) {     // elitre: due mezzi gusci
        float z = l ? -1.0f : 1.0f; Pelle& e = M.Nuova(scu::GUSCIO, 0.014f, 0.13f, 1.0f);
        e.Uovo(l ? ELS : ELD, { -0.115f, 0.215f, 0.004f * z }, { 0.225f, 0.142f, 0.182f }, g, 0.01f); e.Togli({ -0.10f, 0.175f, -0.205f * z }, { 0.7f, 0.7f, 0.205f }, 0.012f); e.Togli({ -0.115f, 0.08f, 0 }, { 0.5f, 0.092f, 0.5f }, 0.012f);
        e.dipingi = [=](Vector3 q, Vector3 n, Color b) { float r = std::fabs(std::sin(std::atan2(q.z, q.y - 0.16f) * 13)); return Mescola(Mescola(b, lume, Lim(n.y, 0, 0.7f)), Mescola(b, BLACK, 0.7f), Lim(0.30f - r, 0, 0.3f) * 3); };
    }
    Pelle& v = M.Nuova(scu::GUSCIO, 0.018f, 0.4f); v.Uovo(BAC, { -0.09f, 0.165f, 0 }, { 0.195f, 0.080f, 0.150f }, bruno, 0.02f);
    v.dipingi = [=](Vector3 q, Vector3, Color b) { return Mescola(b, BLACK, 0.5f * (std::sin(q.x * 90) > 0.4f)); };
    Pelle& z0 = M.Nuova(scu::CORNO, 0.0095f, 0.3f);
    for (int k = 0; k < 6; k++) {
        float z = k % 2 ? -1.0f : 1.0f; int r = k / 2, a = Z0 + k * 2; float x = 0.17f - r * 0.13f, v2 = (1 - r) * 0.085f;
        O(a, BAC, x, 0.135f, 0.10f * z); O(a + 1, a, x + v2 * 0.7f, 0.17f, 0.215f * z);
        z0.Arto(a, { x, 0.135f, 0.10f * z }, { x + v2 * 0.7f, 0.17f, 0.215f * z }, 0.025f, 0.018f, nero, 0.01f);
        Vector3 e{ x + v2 * 1.6f, 0.030f, 0.270f * z }; z0.Arto(a + 1, { x + v2 * 0.7f, 0.17f, 0.215f * z }, e, 0.017f, 0.009f, nero, 0.008f); z0.Arto(a + 1, e, { e.x + 0.045f, 0.006f, e.z + 0.012f * z }, 0.0085f, 0.004f, nero, 0.004f);
        for (int s = 1; s < 4; s++) { Vector3 q = Vector3Lerp({ x + v2 * 0.7f, 0.17f, 0.215f * z }, e, s * 0.27f); z0.Arto(a + 1, q, { q.x - 0.018f, q.y - 0.012f, q.z + 0.014f * z }, 0.006f, 0.001f, nero, 0.002f); }
    }
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int a = l ? ANS : AND; z0.Arto(a, { 0.32f, 0.205f, 0.045f * z }, { 0.375f, 0.225f, 0.085f * z }, 0.007f, 0.005f, bruno, 0.003f); for (int f = -1; f <= 1; f++) z0.Arto(a, { 0.375f, 0.225f, 0.085f * z }, { 0.410f, 0.232f + f * 0.014f, (0.092f + f * 0.008f) * z }, 0.007f, 0.006f, { 150, 96, 50, 255 }, 0.003f);
        z0.Arto(TES, { 0.32f, 0.170f, 0.03f * z }, { 0.372f, 0.160f, 0.012f * z }, 0.016f, 0.004f, nero, 0.008f); }
    M.Occhi(TES, { 0.290f, 0.215f, 0.064f }, 0.021f, { 140, 24, 16, 255 }, true);
}
class Scarabeo : public Vivo {
public:
    Scarabeo(std::shared_ptr<Modello> mo, float s) : M(mo) { scala = s; lunghezzaPasso = 0.42f; giro = 30; pupilla = 1; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { 0, 0.24f }; a.mezzo = 0.58f; }
    void Anima(float dt) override {
        using namespace sc; auto& R = posa.rot; auto& S = posa.sposta; float k = Lim(corsa * 3, 0, 1), f = passo * TAU;
        S[BAC].y = 0.007f * k * std::sin(f * 2) + 0.004f * std::sin(t * 2.2f); R[BAC].z = 1.6f * k * std::sin(f * 2 + 1); R[BAC].x = 1.8f * k * std::sin(f);
        R[TES].z = testaY.x * 10 + 2 * std::sin(t * 1.9f); R[TES].y = 5 * std::sin(t * 1.1f); R[TOR].z = 1.5f * std::sin(t * 1.4f);
        for (int i = 0; i < 6; i++) {     // tripode: tre zampe a terra, tre in volo
            float z = i % 2 ? -1.0f : 1.0f, ph = f + ((i / 2 + i % 2) % 2 ? PI : 0) + (i / 2) * 0.25f, su = std::max(0.0f, std::sin(ph)) * k; int a = Z0 + i * 2;
            R[a].y = z * 24 * std::cos(ph) * k * -1.0f + aria * z * (10 - 10.0f * (i / 2)); R[a].x = -z * (24 * su + aria * (18 + 9 * std::sin(t * 25 + i))); R[a + 1].x = z * (12 * su - aria * 20);
        }
        R[AND].y = 14 * std::sin(t * 5); R[ANS].y = 14 * std::sin(t * 4.4f + 1); R[AND].z = 9 * std::sin(t * 3.7f); R[ANS].z = 9 * std::sin(t * 4.1f);
        apre.Segui(aria > 0.4f || m.azione == PRESO || m.azione == COLPITO ? 1.0f : m.azione == CARICA ? 0.45f : m.ira * 0.12f, dt, 140, 14);
        R[ELD].y = -42 * apre.x; R[ELS].y = 42 * apre.x; R[ELD].z = -30 * apre.x; R[ELS].z = -30 * apre.x;
        rolla = 0;
        if (m.azione == CARICA) { float c = Lim(m.tAzione / 0.45f, 0, 1); R[BAC].z += 11 * c + std::sin(t * 60) * 1.3f * c; S[BAC].x -= 0.04f * c; R[TES].z += 14 * c; }
        if (m.azione == ATTACCO) { float c = 1 - Lim(m.tAzione / 0.25f, 0, 1); S[BAC].x -= 0.09f * c; R[BAC].z += 12 * c; R[TES].z -= 10 * c; }
        if (m.azione == PRESO || m.azione == COLPITO) { rolla = 150 + 16 * std::sin(m.tAzione * 7); for (int i = 0; i < 6; i++) { R[Z0 + i * 2].x += 22 * std::sin(m.tAzione * 15 + i * 1.3f); R[Z0 + i * 2 + 1].x += 24 * std::sin(m.tAzione * 17 + i); } }
    }
private:
    std::shared_ptr<Modello> M; Molla apre;
};

// =====================================================================================================
// IL RICCIO: centinaia di aculei veri; quando carica si appallottola e rotola.
// =====================================================================================================
namespace ri { enum { BAC, TES, MAN, CDX, SDX, PDX, CSX, SSX, PSX, BDX, ADX, HDX, BSX, ASX, HSX, TOT }; }
void ModellaRiccio(Modello& M, Color ac) {
    using namespace ri;
    M.ossa.assign(TOT, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(BAC, -1, -0.02f, 0.22f); O(TES, BAC, 0.15f, 0.21f); O(MAN, TES, 0.20f, 0.17f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX;
        O(c, BAC, -0.12f, 0.15f, 0.085f * z); O(c + 1, c, -0.085f, 0.09f, 0.09f * z); O(c + 2, c + 1, -0.13f, 0.035f, 0.09f * z); O(b, BAC, 0.09f, 0.15f, 0.080f * z); O(b + 1, b, 0.07f, 0.09f, 0.085f * z); O(b + 2, b + 1, 0.095f, 0.035f, 0.085f * z); }
    Color pelo{ 196, 158, 112, 255 }, scuro{ 88, 58, 40, 255 };
    Pelle& p = M.Nuova(scu::PELO, 0.015f, 0.9f, 1.0f);
    p.Uovo(BAC, { -0.03f, 0.225f, 0 }, { 0.215f, 0.165f, 0.165f }, scuro, 0.05f); p.Uovo(TES, { 0.175f, 0.205f, 0 }, { 0.105f, 0.090f, 0.092f }, pelo, 0.06f);
    p.Arto(TES, { 0.22f, 0.195f, 0 }, { 0.335f, 0.180f, 0 }, 0.052f, 0.020f, pelo, 0.05f); p.Uovo(BAC, { 0.0f, 0.125f, 0 }, { 0.17f, 0.075f, 0.115f }, pelo, 0.05f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX;
        p.Uovo(TES, { 0.140f, 0.285f, 0.072f * z }, { 0.022f, 0.034f, 0.030f }, scuro, 0.01f, { 20 * z, 0, 0 });
        p.Arto(c, { -0.12f, 0.15f, 0.085f * z }, { -0.085f, 0.09f, 0.09f * z }, 0.045f, 0.030f, pelo, 0.03f); p.Arto(c + 1, { -0.085f, 0.09f, 0.09f * z }, { -0.13f, 0.035f, 0.09f * z }, 0.028f, 0.019f, pelo, 0.02f); p.Arto(c + 2, { -0.135f, 0.024f, 0.09f * z }, { -0.045f, 0.017f, 0.095f * z }, 0.022f, 0.015f, scuro, 0.01f);
        p.Arto(b, { 0.09f, 0.15f, 0.08f * z }, { 0.07f, 0.09f, 0.085f * z }, 0.036f, 0.025f, pelo, 0.03f); p.Arto(b + 1, { 0.07f, 0.09f, 0.085f * z }, { 0.095f, 0.035f, 0.085f * z }, 0.024f, 0.018f, pelo, 0.02f); p.Arto(b + 2, { 0.09f, 0.022f, 0.085f * z }, { 0.155f, 0.016f, 0.09f * z }, 0.020f, 0.013f, scuro, 0.01f); }
    p.dipingi = [=](Vector3 q, Vector3, Color b) { return q.x > 0.2f ? Mescola(b, scuro, Lim((q.x - 0.27f) * 9 + (q.y - 0.20f) * 9, 0, 0.8f)) : b; };
    Pelle::Aculei a{ 1500, 0.118f, 0.0066f, { -0.75f, 0.12f, 0 }, 0.75f, Mescola(ac, { 236, 214, 170, 255 }, 0.65f), Mescola(ac, BLACK, 0.45f), nullptr, false };
    a.dove = [](Vector3 q, Vector3 n) { return q.x < 0.155f && q.y > 0.15f - (q.x < 0 ? 0.03f : 0) ? Lim(n.y * 2 + 1.2f, 0, 1) : 0.0f; }; p.aculei.push_back(a);
    Pelle::Aculei b{ 900, 0.030f, 0.0032f, { -0.7f, -0.5f, 0 }, 1.0f, scuro, pelo, nullptr, false }; b.dove = [](Vector3 q, Vector3) { return q.x > 0.09f && q.x < 0.29f && q.y > 0.09f ? 1.0f : 0.0f; }; p.aculei.push_back(b);
    Pelle& n = M.Nuova(scu::UMIDO, 0.008f, 0.12f, 2); n.Palla(TES, { 0.352f, 0.184f, 0 }, 0.022f, { 34, 24, 24, 255 }, 0.01f);
    Pelle& g = M.Nuova(scu::PELO, 0.012f, 0.9f); g.Arto(MAN, { 0.20f, 0.170f, 0 }, { 0.305f, 0.160f, 0 }, 0.030f, 0.012f, pelo, 0.01f);
    M.Occhi(TES, { 0.243f, 0.232f, 0.044f }, 0.0215f, { 40, 22, 14, 255 }, true);
}
class Riccio : public Vivo {
public:
    Riccio(std::shared_ptr<Modello> mo, float s) : M(mo) { scala = s; lunghezzaPasso = 0.46f; giro = 28; pupilla = 1; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { 0, 0.24f }; a.mezzo = 0.52f; }
    void Anima(float dt) override {
        using namespace ri; auto& R = posa.rot; auto& S = posa.sposta; bool palla = m.azione == ATTACCO;
        chiude.Segui(palla ? 1.0f : 0.0f, dt, 160, 20); float q = Lim(chiude.x, 0, 1), k = Lim(corsa * 2.4f, 0, 1) * (1 - q), f = passo * TAU;
        S[BAC].y = 0.012f * k * std::sin(f * 2) + 0.004f * std::sin(t * 3) - 0.035f * q; R[BAC].z = 3 * k * std::sin(f * 2 + 1); R[TES].z = testaY.x * 12 + 4 * k * std::sin(f * 2) + 3 * std::sin(t * 2.6f) * (1 - k); R[TES].y = 6 * std::sin(t * 1.4f) * (1 - k);
        for (int l = 0; l < 2; l++) { Zampa(*M, posa, BAC, l ? CSX : CDX, passo + (l ? 0.5f : 0), k, aria * (1 - q), 0.085f, 0.055f, { -0.15f, 0.05f }, -30, 0); Zampa(*M, posa, BAC, l ? BSX : BDX, passo + (l ? 0.0f : 0.5f), k, aria * (1 - q), 0.075f, 0.05f, { 0.14f, 0.06f }, 10, 0, -1); }
        if (q > 0.01f) {
            float s = 1 - 0.62f * q; posa.scala[TES] = { s, s, s }; R[TES].z -= 70 * q; S[TES].x -= 0.09f * q;
            for (int c : { CDX, CSX, BDX, BSX }) { posa.scala[c] = { s, s, s }; S[c].y += 0.05f * q; }
            posa.scala[BAC] = { 1 - 0.10f * q, 1 + 0.14f * q, 1 }; rot += dt * m.vel.x * m.verso / scala / 0.27f * RAD2DEG * -1.0f; if (std::fabs(m.vel.x) < 10) rot -= dt * 900 * q; R[BAC].z = rot;
        } else rot = 0;
        rolla = 0; if (m.azione == CARICA) { S[BAC].x -= 0.03f; R[BAC].z += 2 * std::sin(t * 55); }
        if (m.azione == PRESO || m.azione == COLPITO || m.azione == STORDITO) { rolla = m.azione == STORDITO ? 172.0f : 150 + 18 * std::sin(m.tAzione * 6); for (int c : { CDX, CSX, BDX, BSX }) { R[c].z += 28 * std::sin(m.tAzione * 15 + c); } }
        R[MAN].z = m.azione == PRESO ? -20.0f : -3.0f;
    }
private:
    std::shared_ptr<Modello> M; Molla chiude; float rot = 0;
};

// =====================================================================================================
// IL GOBLIN: umanoide curvo, muscoli, orecchie a punta, corpetto di cuoio, bisaccia; lancia pietre.
// =====================================================================================================
namespace go { enum { BAC, TOR, COL, TES, MAN, CDX, SDX, PDX, CSX, SSX, PSX, BDX, ADX, HDX, BSX, ASX, HSX, ORD, ORS, FAL, PIE, PAL, TOT }; }
void ModellaGoblin(Modello& M, Color pe, Color cu) {
    using namespace go;
    M.ossa.assign(TOT, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(BAC, -1, 0, 0.42f); O(TOR, BAC, 0.02f, 0.52f); O(COL, TOR, 0.09f, 0.72f); O(TES, COL, 0.13f, 0.77f); O(MAN, TES, 0.14f, 0.76f); O(FAL, BAC, 0.05f, 0.41f); O(PAL, TES, 0.225f, 0.865f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX;
        O(c, BAC, 0, 0.40f, 0.075f * z); O(c + 1, c, 0.045f, 0.225f, 0.090f * z); O(c + 2, c + 1, -0.005f, 0.055f, 0.092f * z);
        O(b, TOR, 0.045f, 0.68f, 0.135f * z); O(b + 1, b, 0.03f, 0.525f, 0.185f * z); O(b + 2, b + 1, 0.10f, 0.385f, 0.175f * z); O(l ? ORS : ORD, TES, 0.12f, 0.86f, 0.095f * z); }
    O(PIE, HDX, 0.155f, 0.345f, 0.175f);
    Color chi = Mescola(pe, { 214, 190, 130, 255 }, 0.35f), scu_ = Mescola(pe, { 50, 40, 24, 255 }, 0.45f), un{ 60, 46, 30, 255 };
    Pelle& p = M.Nuova(scu::PELLE, 0.0155f, 0.46f, 1.0f);
    p.Uovo(TOR, { 0.03f, 0.585f, 0 }, { 0.110f, 0.140f, 0.125f }, pe, 0.06f, { 0, 0, -14 }); p.Uovo(TOR, { 0.045f, 0.655f, 0 }, { 0.098f, 0.078f, 0.150f }, pe, 0.06f); p.Uovo(BAC, { 0.012f, 0.44f, 0 }, { 0.095f, 0.080f, 0.105f }, pe, 0.06f);
    p.Arto(COL, { 0.07f, 0.70f, 0 }, { 0.13f, 0.79f, 0 }, 0.060f, 0.052f, pe, 0.05f);
    p.Uovo(TES, { 0.135f, 0.875f, 0 }, { 0.112f, 0.098f, 0.098f }, pe, 0.05f, { 0, 0, -10 }); p.Uovo(TES, { 0.180f, 0.815f, 0 }, { 0.072f, 0.045f, 0.066f }, pe, 0.05f);
    p.Arto(TES, { 0.225f, 0.875f, 0 }, { 0.325f, 0.815f, 0 }, 0.024f, 0.027f, pe, 0.02f); p.Arto(TES, { 0.325f, 0.815f, 0 }, { 0.345f, 0.790f, 0 }, 0.022f, 0.012f, pe, 0.01f);
    for (int l = 0; l < 2; l++) {
        float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX, o = l ? ORS : ORD;
        p.Arto(TES, { 0.175f, 0.915f, 0.055f * z }, { 0.240f, 0.895f, 0.022f * z }, 0.023f, 0.018f, scu_, 0.03f); p.Uovo(TES, { 0.195f, 0.835f, 0.058f * z }, { 0.040f, 0.024f, 0.024f }, pe, 0.03f); p.Togli({ 0.222f, 0.868f, 0.056f * z }, { 0.028f, 0.022f, 0.022f }, 0.012f);
        p.Uovo(o, { 0.055f, 0.905f, 0.150f * z }, { 0.105f, 0.032f, 0.015f }, chi, 0.03f, { 0, 48 * z, -26 }); p.Togli({ 0.075f, 0.905f, 0.150f * z }, { 0.060f, 0.017f, 0.014f }, 0.008f, { 0, 48 * z, -26 });
        p.Arto(c, { 0, 0.40f, 0.075f * z }, { 0.045f, 0.225f, 0.09f * z }, 0.066f, 0.043f, pe, 0.04f); p.Arto(c + 1, { 0.045f, 0.225f, 0.09f * z }, { -0.005f, 0.06f, 0.092f * z }, 0.042f, 0.026f, pe, 0.02f); p.Uovo(c + 1, { 0.0f, 0.165f, 0.092f * z }, { 0.032f, 0.060f, 0.034f }, pe, 0.03f);
        p.Arto(c + 2, { -0.02f, 0.032f, 0.092f * z }, { 0.085f, 0.022f, 0.098f * z }, 0.029f, 0.024f, pe, 0.02f); for (int d = -1; d <= 1; d++) p.Arto(c + 2, { 0.085f, 0.022f, (0.098f + d * 0.018f) * z }, { 0.135f, 0.015f, (0.10f + d * 0.026f) * z }, 0.017f, 0.011f, pe, 0.01f);
        p.Palla(b, { 0.045f, 0.68f, 0.140f * z }, 0.060f, pe, 0.05f); p.Arto(b, { 0.045f, 0.67f, 0.145f * z }, { 0.03f, 0.53f, 0.185f * z }, 0.044f, 0.031f, pe, 0.03f); p.Uovo(b, { 0.055f, 0.60f, 0.165f * z }, { 0.030f, 0.050f, 0.032f }, pe, 0.03f);
        p.Arto(b + 1, { 0.03f, 0.525f, 0.185f * z }, { 0.10f, 0.39f, 0.175f * z }, 0.036f, 0.022f, pe, 0.02f); p.Uovo(b + 2, { 0.115f, 0.365f, 0.175f * z }, { 0.030f, 0.034f, 0.022f }, pe, 0.02f);
        for (int d = 0; d < 4; d++) { float dz = (d - 1.5f) * 0.014f; p.Arto(b + 2, { 0.125f, 0.350f, (0.175f + dz) * z }, { 0.165f - d * 0.004f, 0.315f, (0.175f + dz * 1.3f) * z }, 0.0115f, 0.008f, pe, 0.006f); } p.Arto(b + 2, { 0.12f, 0.375f, 0.16f * z }, { 0.155f, 0.362f, 0.140f * z }, 0.012f, 0.008f, pe, 0.008f);
    }
    p.dipingi = [=](Vector3 q, Vector3 n, Color b) { float m = std::sin(q.x * 31 + q.y * 17) * std::sin(q.y * 27 + q.z * 33); b = Mescola(b, scu_, Lim(m * 0.8f + n.y * 0.15f, 0, 0.55f)); if (q.x > 0.29f && q.y > 0.75f) b = Mescola(b, { 150, 96, 66, 255 }, 0.30f); return Mescola(b, chi, Lim(n.x * 0.5f - n.y * 0.3f, 0, 0.5f)); };
    Pelle& j = M.Nuova(scu::PELLE, 0.013f, 0.5f); j.Uovo(MAN, { 0.185f, 0.775f, 0 }, { 0.070f, 0.026f, 0.050f }, pe, 0.02f); j.Palla(MAN, { 0.240f, 0.772f, 0 }, 0.022f, chi, 0.02f);
    Pelle& d = M.Nuova(scu::CORNO, 0.007f, 0.4f);
    for (float z : { 1.0f, -1.0f }) { d.Arto(MAN, { 0.225f, 0.785f, 0.028f * z }, { 0.232f, 0.822f, 0.032f * z }, 0.0095f, 0.002f, { 232, 216, 170, 255 }, 0.001f); for (int k = 0; k < 3; k++) for (int l = 0; l < 1; l++) d.Arto(z > 0 ? PDX : PSX, { 0.135f, 0.018f, (0.10f + (k - 1) * 0.026f) * z }, { 0.158f, 0.010f, (0.10f + (k - 1) * 0.027f) * z }, 0.009f, 0.003f, un, 0.001f); }
    Pelle& v = M.Nuova(scu::CUOIO, 0.0155f, 0.5f, 1.0f);      // corpetto, cintura, bracciali, bisaccia
    v.Uovo(TOR, { 0.032f, 0.590f, 0 }, { 0.126f, 0.150f, 0.139f }, cu, 0.05f, { 0, 0, -14 }); v.Uovo(TOR, { 0.04f, 0.655f, 0 }, { 0.112f, 0.078f, 0.146f }, cu, 0.05f); v.Togli({ 0.15f, 0.70f, 0 }, { 0.12f, 0.17f, 0.045f }, 0.02f); v.Togli({ 0.05f, 0.795f, 0 }, { 0.2f, 0.075f, 0.13f }, 0.02f);
    v.dipingi = [=](Vector3 q, Vector3, Color b) { return std::fabs(q.y - 0.475f) < 0.022f ? Mescola(b, { 30, 20, 14, 255 }, 0.7f) : b; };
    v.Uovo(BAC, { -0.075f, 0.42f, 0.10f }, { 0.055f, 0.062f, 0.045f }, Mescola(cu, { 150, 110, 70, 255 }, 0.4f), 0.01f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int b = l ? BSX : BDX, c = l ? CSX : CDX; v.Arto(b + 1, { 0.045f, 0.495f, 0.184f * z }, { 0.088f, 0.415f, 0.177f * z }, 0.042f, 0.032f, cu, 0.004f); v.Arto(c + 1, { 0.022f, 0.15f, 0.091f * z }, { 0.0f, 0.075f, 0.092f * z }, 0.041f, 0.036f, cu, 0.004f); }
    Pelle& s = M.Nuova(scu::STOFFA, 0.0145f, 0.9f); Color st{ 104, 84, 62, 255 };
    s.Cassa(FAL, { 0.062f, 0.350f, 0 }, { 0.022f, 0.085f, 0.068f }, 0.014f, st, 0.01f, { 0, 0, 6 }); s.Cassa(FAL, { -0.065f, 0.350f, 0 }, { 0.022f, 0.085f, 0.074f }, 0.014f, st, 0.01f, { 0, 0, -6 }); s.Uovo(BAC, { 0.005f, 0.42f, 0 }, { 0.108f, 0.055f, 0.118f }, st, 0.03f);
    Pelle& mt = M.Nuova(scu::METALLO, 0.0105f, 0.35f); mt.Cassa(TOR, { 0.128f, 0.476f, 0 }, { 0.010f, 0.026f, 0.030f }, 0.006f, { 176, 150, 96, 255 }, 0.004f, { 0, 0, -10 });
    Pelle& pi = M.Nuova(scu::PELLE, 0.0135f, 0.8f, 0.8f); pi.Uovo(PIE, { 0.158f, 0.325f, 0.175f }, { 0.052f, 0.044f, 0.048f }, { 120, 116, 112, 255 }, 0.02f, { 20, 10, 30 }); pi.Palla(PIE, { 0.182f, 0.345f, 0.188f }, 0.030f, { 134, 128, 120, 255 }, 0.02f);
    Pelle& h = M.Nuova(scu::PELLE, 0.02f, 0.8f); h.Uovo(TES, { 0.115f, 0.880f, 0 }, { 0.100f, 0.090f, 0.088f }, pe, 0.02f);
    Pelle::Aculei a{ 420, 0.105f, 0.0042f, { -0.9f, 0.1f, 0 }, 0.9f, { 26, 20, 18, 255 }, { 84, 64, 48, 255 }, nullptr, true }; a.dove = [](Vector3 q, Vector3 n) { return std::fabs(q.z) < 0.045f && n.y > 0.1f && q.x < 0.17f ? 1.0f : (q.x < 0.04f && q.y > 0.84f ? 0.5f : 0.0f); }; h.aculei.push_back(a); h.DaSolo();
    M.Occhi(TES, { 0.212f, 0.872f, 0.045f }, 0.0225f, { 240, 200, 50, 255 }, true);
    Pelle& e = M.Nuova(scu::PELLE, 0.0075f, 0.5f); for (float z : { 1.0f, -1.0f }) e.Palla(PAL, { 0.211f, 0.873f, 0.044f * z }, 0.0258f, scu_, 0.001f); e.Togli({ 0.242f, 0.860f, 0 }, { 0.040f, 0.026f, 0.3f }, 0.003f);
}
class Goblin : public Vivo {
public:
    Goblin(std::shared_ptr<Modello> mo, float s) : M(mo) { scala = s; lunghezzaPasso = 0.78f; giro = 30; pupilla = 0.45f; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { 0.05f, 0.52f }; a.mezzo = 0.74f; }
    void Anima(float) override {
        using namespace go; auto& R = posa.rot; auto& S = posa.sposta; float k = Lim(corsa * 1.5f, 0, 1), w = aria, f = passo * TAU, fermo = (1 - k) * (1 - w), resp = std::sin(t * 2.6f);
        S[BAC].y = -0.018f - 0.012f * k + 0.024f * k * std::cos(f * 2 + 0.5f) + 0.004f * resp * fermo; R[BAC].z = -6 * k; R[BAC].y = 10 * k * std::sin(f); R[BAC].x = 3 * k * std::cos(f);
        R[TOR].z = -9 - 9 * k + 2 * resp * fermo + Lim(-salita.x * 2, -8, 14) * w; R[TOR].y = -20 * k * std::sin(f); R[COL].z = 6 + 8 * k; R[TES].z = 9 + 6 * k + testaY.x * 16; R[TES].y = 13 * k * std::sin(f) + 10 * std::sin(t * 0.9f) * fermo; R[TES].x = 5 * std::sin(t * 0.7f) * fermo;
        posa.scala[TOR] = { 1 + 0.015f * resp, 1, 1 + 0.02f * resp };
        for (int l = 0; l < 2; l++) {
            int c = l ? CSX : CDX, b = l ? BSX : BDX; float dv = l ? 1.0f : -1.0f; Zampa(*M, posa, BAC, c, passo + (l ? 0.5f : 0), k, w, 0.175f, 0.115f, { 0.02f + 0.08f * dv, 0.13f + 0.04f * dv }, -22, l ? -0.03f : 0.035f);
            float sw = std::sin(f + (l ? 0.0f : PI)); R[b].z = 6 + 36 * sw * k + 4 * resp * fermo + w * (60 + 14 * std::sin(t * 12 + l)); R[b + 1].z = 14 + 26 * k + 12 * sw * k + 20 * w; R[b].x = (l ? 1 : -1) * (6 + 26 * w); R[b + 2].z = 8 * std::sin(f - 1) * k;
        }
        R[FAL].z = 10 * k * std::sin(f * 2) + Lim(-piega.x * 5 + salita.x * 3, -28, 28); R[ORD].y = 9 * std::sin(t * 2.1f) - 16 * m.ira; R[ORS].y = -9 * std::sin(t * 1.9f) + 16 * m.ira;
        float bocca = 4 + 9 * m.ira; bool pietra = true; rolla = 0; float ta = m.tAzione;
        if (m.azione == CARICA) { float c = Lim(ta / 0.35f, 0, 1), e = c * c * (3 - 2 * c); R[BDX].z = 6 - 172 * e; R[BDX].x = -20 * e; R[BDX + 1].z = 14 + 66 * e; R[TOR].y = 34 * e; R[TOR].z += 14 * e; R[BSX].z = 60 * e; R[BSX + 1].z = 20; R[TES].y = -24 * e; }
        if (m.azione == ATTACCO) { float c = Lim(ta / 0.12f, 0, 1), r = 1 - Lim((ta - 0.22f) / 0.25f, 0, 1); pietra = ta < 0.05f; R[BDX].z = (-166 + 262 * c) * r; R[BDX].x = -14 * r; R[BDX + 1].z = 80 - 72 * c; R[TOR].y = (34 - 66 * c) * r; R[TOR].z += (14 - 34 * c) * r; R[BSX].z = (60 - 90 * c) * r; bocca = 26; }
        if (m.azione == PRESO || m.azione == COLPITO) { rolla = 28 * std::sin(ta * 4); for (int c : { CDX, CSX }) { R[c].z = 30 + 34 * std::sin(ta * 12 + c); R[c + 1].z = -50; } for (int b : { BDX, BSX }) { R[b].z = 120 + 30 * std::sin(ta * 15 + b); R[b + 1].z = 30; } bocca = 26; }
        if (m.azione == RUGGITO) { R[BDX].z = 100 + 20 * std::sin(ta * 20); R[BSX].z = 100 - 20 * std::sin(ta * 20); bocca = 24; R[TES].z += 12; }
        if (!pietra) posa.scala[PIE] = { 0.01f, 0.01f, 0.01f };
        R[MAN].z = -bocca; R[PAL].z = -4 - 60 * chiusi - 14 * m.ira;
    }
private:
    std::shared_ptr<Modello> M;
};

// =====================================================================================================
// LO SPETTRO: teschio e mani d'ossa in un manto di nebbia che ondeggia.
// =====================================================================================================
namespace sp { enum { BAC, M1, M2, M3, M4, TES, MAN, BDX, ADX, BSX, ASX, TOT }; }
void ModellaSpettro(Modello& M, Color c) {
    using namespace sp;
    M.ossa.assign(TOT, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(BAC, -1, 0, 0.72f); O(M1, BAC, 0, 0.56f); O(M2, M1, -0.03f, 0.40f); O(M3, M2, -0.08f, 0.25f); O(M4, M3, -0.15f, 0.12f); O(TES, BAC, 0.04f, 0.90f); O(MAN, TES, 0.07f, 0.90f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int b = l ? BSX : BDX; O(b, BAC, 0.03f, 0.77f, 0.14f * z); O(b + 1, b, 0.13f, 0.62f, 0.21f * z); }
    Color osso{ 226, 218, 196, 255 }, buio{ 10, 12, 18, 255 };
    Pelle& p = M.Nuova(scu::SPETTRO, 0.02f, 0.8f);
    p.Uovo(BAC, { 0, 0.72f, 0 }, { 0.125f, 0.16f, 0.170f }, c, 0.08f); p.Uovo(TES, { 0.005f, 0.965f, 0 }, { 0.135f, 0.155f, 0.125f }, c, 0.08f); p.Togli({ 0.14f, 0.95f, 0 }, { 0.12f, 0.115f, 0.088f }, 0.03f);
    p.Arto(M1, { 0, 0.62f, 0 }, { -0.02f, 0.42f, 0 }, 0.145f, 0.155f, c, 0.08f); p.Arto(M2, { -0.02f, 0.42f, 0 }, { -0.08f, 0.26f, 0 }, 0.150f, 0.120f, c, 0.08f); p.Arto(M3, { -0.08f, 0.26f, 0 }, { -0.15f, 0.12f, 0 }, 0.115f, 0.065f, c, 0.06f); p.Arto(M4, { -0.15f, 0.12f, 0 }, { -0.24f, 0.0f, 0 }, 0.062f, 0.008f, c, 0.05f);
    for (int k = 0; k < 6; k++) { float a = k * TAU / 6; p.Arto(k % 2 ? M3 : M2, { -0.05f + 0.10f * std::cos(a), 0.30f, 0.11f * std::sin(a) }, { -0.11f + 0.14f * std::cos(a), 0.08f + 0.05f * (k % 3), 0.15f * std::sin(a) }, 0.045f, 0.006f, c, 0.05f); }
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int b = l ? BSX : BDX; p.Arto(b, { 0.02f, 0.78f, 0.13f * z }, { 0.13f, 0.62f, 0.21f * z }, 0.060f, 0.062f, c, 0.06f); p.Arto(b + 1, { 0.13f, 0.62f, 0.21f * z }, { 0.22f, 0.58f, 0.20f * z }, 0.060f, 0.075f, c, 0.03f); }
    p.dipingi = [=](Vector3 q, Vector3, Color b) { return Mescola(b, { 70, 90, 150, 255 }, Lim(0.6f - q.y, 0, 0.5f)); };
    Pelle& s = M.Nuova(scu::CORNO, 0.0115f, 0.5f, 1.2f);
    s.Uovo(TES, { 0.055f, 0.975f, 0 }, { 0.088f, 0.080f, 0.072f }, osso, 0.03f); s.Uovo(TES, { 0.100f, 0.925f, 0 }, { 0.045f, 0.040f, 0.044f }, osso, 0.03f);
    for (float z : { 1.0f, -1.0f }) { s.Togli({ 0.128f, 0.967f, 0.030f * z }, { 0.026f, 0.023f, 0.021f }, 0.008f); s.Arto(TES, { 0.10f, 0.945f, 0.050f * z }, { 0.03f, 0.940f, 0.062f * z }, 0.013f, 0.010f, osso, 0.02f); } s.Togli({ 0.146f, 0.935f, 0 }, { 0.014f, 0.017f, 0.009f }, 0.005f);
    s.Uovo(MAN, { 0.088f, 0.878f, 0 }, { 0.048f, 0.017f, 0.038f }, osso, 0.01f);
    s.dipingi = [=](Vector3 q, Vector3, Color b) { bool denti = q.x > 0.115f && q.y > 0.874f && q.y < 0.912f; if (denti && std::sin(q.z * 330) > 0.35f) return buio; float o = std::min(std::hypot(q.y - 0.967f, std::fabs(q.z) - 0.030f), std::hypot(q.y - 0.935f, q.z) * 1.6f); return Mescola(b, buio, q.x > 0.09f ? Lim((0.024f - o) * 90, 0, 1) : 0.0f); };
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int b = l ? ASX : ADX; s.Uovo(b, { 0.255f, 0.565f, 0.195f * z }, { 0.028f, 0.020f, 0.024f }, osso, 0.01f); for (int d = 0; d < 4; d++) { float dz = (d - 1.5f) * 0.017f; s.Arto(b, { 0.27f, 0.560f, (0.195f + dz) * z }, { 0.315f, 0.558f, (0.195f + dz * 1.5f) * z }, 0.0085f, 0.007f, osso, 0.003f); s.Arto(b, { 0.315f, 0.558f, (0.195f + dz * 1.5f) * z }, { 0.350f, 0.525f, (0.195f + dz * 1.7f) * z }, 0.007f, 0.0025f, osso, 0.003f); } }
    Pelle& e = M.Nuova(scu::LUCE, 0.006f); for (float z : { 1.0f, -1.0f }) e.Palla(TES, { 0.122f, 0.967f, 0.030f * z }, 0.0115f, { 255, 90, 40, 255 }, 0.001f);
}
class Spettro : public Vivo {
public:
    Spettro(std::shared_ptr<Modello> mo, float s) : M(mo) { scala = s; giro = 34; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { 0, 0.55f }; a.mezzo = 0.72f; }
    void Anima(float) override {
        using namespace sp; auto& R = posa.rot; auto& S = posa.sposta; float v = Lim(piega.x, -3, 3);
        S[BAC].y = 0.035f * std::sin(t * 1.9f); R[BAC].z = -5 * v; R[TES].z = 3 * v + testaY.x * 18 + 4 * std::sin(t * 1.3f); R[TES].y = 8 * std::sin(t * 0.8f); R[TES].x = 6 * std::sin(t * 0.6f);
        for (int k = 0; k < 4; k++) { R[M1 + k].z = -5 * v + (3 + 4.0f * k) * std::sin(t * 2.6f - k * 0.8f) - salita.x * 3; R[M1 + k].x = (2 + 4.0f * k) * std::sin(t * 1.9f - k * 0.9f); }
        float af = m.azione == ATTACCO ? 1.0f : 0.45f; for (int l = 0; l < 2; l++) { int b = l ? BSX : BDX; R[b].z = 34 * af + 9 * std::sin(t * 2.2f + l * 2); R[b + 1].z = 16 * af + 12 * std::sin(t * 2.2f - 0.8f + l * 2); }
        R[MAN].z = -9 - 9 * std::sin(t * 3.1f) - 14 * af; rolla = 0;
    }
private:
    std::shared_ptr<Modello> M;
};

template <class C> std::unique_ptr<Vivo> Fa(const std::string& n, float s, const std::function<void(Modello&)>& f) { return std::unique_ptr<Vivo>(new C(Condiviso(n, f), s)); }
}  // namespace

std::unique_ptr<Vivo> CreaRospo(Color d, Color p, float s) { return Fa<Rospo>("rospo" + Chiave(d) + Chiave(p), s, [&](Modello& M) { ModellaRospo(M, d, p); }); }
std::unique_ptr<Vivo> CreaRaganella(Color d, Color f, Color z, float s) { return Fa<Rospo>("raganella" + Chiave(d) + Chiave(f) + Chiave(z), s, [&](Modello& M) { ModellaRaganella(M, d, f, z); }); }
std::unique_ptr<Vivo> CreaPipistrello(Color p, Color a, float s) { return Fa<Pipistrello>("pipi" + Chiave(p) + Chiave(a), s, [&](Modello& M) { ModellaPipistrello(M, p, a); }); }
std::unique_ptr<Vivo> CreaScarabeo(Color g, float s) { return Fa<Scarabeo>("scarabeo" + Chiave(g), s, [&](Modello& M) { ModellaScarabeo(M, g); }); }
std::unique_ptr<Vivo> CreaRiccio(Color a, float s) { return Fa<Riccio>("riccio" + Chiave(a), s, [&](Modello& M) { ModellaRiccio(M, a); }); }
std::unique_ptr<Vivo> CreaGoblin(Color p, Color c, float s) { return Fa<Goblin>("goblin" + Chiave(p) + Chiave(c), s, [&](Modello& M) { ModellaGoblin(M, p, c); }); }
std::unique_ptr<Vivo> CreaSpettro(Color m, float s) { return Fa<Spettro>("spettro" + Chiave(m), s, [&](Modello& M) { ModellaSpettro(M, m); }); }

}  // namespace bestie
