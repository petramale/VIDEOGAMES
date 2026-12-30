// BESTIARIO: la volpe, il Mollosso (mastino di ferro su una molla) e le persone (vedi bestiario.h).
#include "bestiario_interni.h"

namespace bestie {
namespace {

// =====================================================================================================
// LA VOLPE: pelo folto, zampe scure, coda grande; cammina, galoppa, salta raccolta e atterra sulle zampe davanti.
// =====================================================================================================
void ModellaVolpe(Modello& M, Color ma) {
    using namespace vo;
    M.ossa.assign(TOT, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(BAC, -1, -0.25f, 0.42f); O(SCH, BAC, -0.06f, 0.435f); O(TOR, SCH, 0.13f, 0.43f); O(COL, TOR, 0.24f, 0.49f); O(TES, COL, 0.355f, 0.625f); O(MAN, TES, 0.385f, 0.585f); O(PAL, TES, 0.435f, 0.645f);
    O(K1, BAC, -0.33f, 0.43f); O(K2, K1, -0.45f, 0.385f); O(K3, K2, -0.58f, 0.325f); O(K4, K3, -0.71f, 0.285f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX;
        O(c, BAC, -0.25f, 0.405f, 0.062f * z); O(c + 1, c, -0.165f, 0.265f, 0.075f * z); O(c + 2, c + 1, -0.315f, 0.150f, 0.072f * z);
        O(b, TOR, 0.175f, 0.375f, 0.066f * z); O(b + 1, b, 0.125f, 0.245f, 0.070f * z); O(b + 2, b + 1, 0.165f, 0.085f, 0.066f * z); O(l ? ORS : ORD, TES, 0.345f, 0.695f, 0.046f * z); }
    Color bia{ 240, 230, 212, 255 }, ne{ 34, 26, 24, 255 }, scu_ = Mescola(ma, { 90, 30, 14, 255 }, 0.5f);
    auto dip = [=](Vector3 q, Vector3 n, Color) {
        float r = std::sin(q.x * 37 + 3 * std::sin(q.y * 23)) * std::sin(q.z * 41 + q.y * 19) * 0.03f;
        Color c = Mescola(ma, scu_, Lim(n.y * 0.75f - 0.25f + r * 6, 0, 0.6f));
        if (q.x < -0.34f) { c = Mescola(c, ne, Lim((-0.45f - q.x) * 3 + r * 8, 0, 0.35f)); return Mescola(c, bia, Lim((-0.72f - q.x + r) * 30, 0, 1)); }
        // muso, guance, gola, petto e pancia bianchi
        float gola = 0; if (q.x > 0.36f && q.y > 0.52f) gola = Lim((0.606f - (q.x - 0.36f) * 0.10f - q.y + r + std::fabs(q.z) * 0.35f) * 60, 0, 1); else if (q.x > 0.14f && q.y > 0.27f) gola = Lim((n.x * 0.9f - n.y * 0.9f - 0.25f) * 4, 0, 1); else if (q.y > 0.30f) gola = Lim((-n.y - 0.55f) * 5, 0, 1);
        c = Mescola(c, bia, gola);
        return Mescola(c, ne, q.y < 0.32f ? Lim((0.205f - q.y + r) * 26, 0, 1) : 0.0f);      // calze nere
    };
    Pelle& p = M.Nuova(scu::PELO, 0.0125f, 0.9f, 1.0f);
    p.Uovo(BAC, { -0.235f, 0.405f, 0 }, { 0.115f, 0.092f, 0.082f }, ma, 0.07f); p.Uovo(SCH, { -0.06f, 0.405f, 0 }, { 0.170f, 0.074f, 0.074f }, ma, 0.08f, { 0, 0, 3 }); p.Uovo(TOR, { 0.115f, 0.395f, 0 }, { 0.135f, 0.112f, 0.086f }, ma, 0.07f, { 0, 0, 12 });
    p.Arto(COL, { 0.17f, 0.435f, 0 }, { 0.315f, 0.600f, 0 }, 0.088f, 0.062f, ma, 0.06f);
    p.Uovo(TES, { 0.360f, 0.640f, 0 }, { 0.078f, 0.062f, 0.066f }, ma, 0.03f, { 0, 0, -8 }); p.Arto(TES, { 0.405f, 0.622f, 0 }, { 0.505f, 0.590f, 0 }, 0.036f, 0.0165f, ma, 0.035f);
    for (float z : { 1.0f, -1.0f }) { p.Uovo(TES, { 0.352f, 0.606f, 0.050f * z }, { 0.046f, 0.042f, 0.030f }, bia, 0.03f, { 0, 20 * z, -24 }); p.Togli({ 0.437f, 0.648f, 0.046f * z }, { 0.022f, 0.013f, 0.018f }, 0.010f, { 0, 0, -22 }); }
    for (int l = 0; l < 2; l++) {
        float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX;
        p.Uovo(c, { -0.225f, 0.350f, 0.062f * z }, { 0.082f, 0.105f, 0.040f }, ma, 0.04f, { 0, 0, 24 }); p.Arto(c, { -0.23f, 0.36f, 0.066f * z }, { -0.165f, 0.265f, 0.075f * z }, 0.056f, 0.032f, ma, 0.03f); p.Arto(c + 1, { -0.165f, 0.265f, 0.075f * z }, { -0.310f, 0.155f, 0.072f * z }, 0.034f, 0.0155f, ma, 0.02f);
        p.Arto(c + 2, { -0.315f, 0.150f, 0.072f * z }, { -0.268f, 0.030f, 0.072f * z }, 0.0165f, 0.0150f, ma, 0.012f); p.Uovo(c + 2, { -0.244f, 0.019f, 0.072f * z }, { 0.034f, 0.0185f, 0.022f }, ma, 0.012f); for (int d = -1; d <= 1; d++) p.Uovo(c + 2, { -0.215f - std::abs(d) * 0.007f, 0.014f, (0.072f + d * 0.0125f) * z }, { 0.014f, 0.0125f, 0.0082f }, ma, 0.004f);
        p.Uovo(b, { 0.155f, 0.360f, 0.062f * z }, { 0.055f, 0.092f, 0.032f }, ma, 0.04f, { 0, 0, -18 }); p.Arto(b, { 0.165f, 0.34f, 0.066f * z }, { 0.125f, 0.245f, 0.070f * z }, 0.040f, 0.024f, ma, 0.025f); p.Arto(b + 1, { 0.125f, 0.245f, 0.070f * z }, { 0.165f, 0.085f, 0.066f * z }, 0.0235f, 0.0145f, ma, 0.012f);
        p.Arto(b + 2, { 0.165f, 0.085f, 0.066f * z }, { 0.178f, 0.026f, 0.066f * z }, 0.0145f, 0.0145f, ma, 0.010f); p.Uovo(b + 2, { 0.192f, 0.018f, 0.066f * z }, { 0.032f, 0.0175f, 0.021f }, ma, 0.012f); for (int d = -1; d <= 1; d++) p.Uovo(b + 2, { 0.219f - std::abs(d) * 0.007f, 0.014f, (0.066f + d * 0.012f) * z }, { 0.014f, 0.012f, 0.008f }, ma, 0.004f);
    }
    // la coda
    p.Arto(K1, { -0.32f, 0.435f, 0 }, { -0.45f, 0.385f, 0 }, 0.036f, 0.056f, ma, 0.04f); p.Arto(K2, { -0.45f, 0.385f, 0 }, { -0.58f, 0.325f, 0 }, 0.058f, 0.070f, ma, 0.04f); p.Arto(K3, { -0.58f, 0.325f, 0 }, { -0.71f, 0.285f, 0 }, 0.070f, 0.056f, ma, 0.04f); p.Arto(K4, { -0.71f, 0.285f, 0 }, { -0.83f, 0.268f, 0 }, 0.054f, 0.010f, ma, 0.03f);
    p.dipingi = dip;
    // pelo vero: ciuffi sottili coricati all'indietro, piu' lunghi su collo, petto e coda
    Pelle& f = M.Nuova(scu::PELO, 0.024f, 0.95f, 1.0f); f.forme = p.forme; f.dipingi = dip; f.DaSolo();
    Pelle::Aculei a{ 4600, 0.030f, 0.0040f, { -1.0f, -0.35f, 0 }, 0.93f, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, nullptr, true }; a.dove = [](Vector3 q, Vector3) { return q.y < 0.25f || (q.x > 0.42f) || q.x < -0.36f || (q.x > 0.14f && q.y > 0.36f && q.y < 0.58f) ? 0.0f : 1.0f; }; f.aculei.push_back(a);
    a.quanti = 2600; a.lungo = 0.068f; a.radice = a.punta = Color{ 0, 0, 0, 0 }; a.raggio = 0.0052f; a.piega = 0.88f; a.verso = { -1.0f, -0.12f, 0 }; a.dove = [](Vector3 q, Vector3) { return q.x < -0.37f ? 1.0f : 0.0f; }; f.aculei.push_back(a);
    a.quanti = 1500; a.lungo = 0.050f; a.verso = { -0.35f, -1.0f, 0 }; a.dove = [](Vector3 q, Vector3) { return q.x > 0.14f && q.x < 0.40f && q.y > 0.34f && q.y < 0.60f ? 1.0f : 0.0f; }; f.aculei.push_back(a);
    Pelle& o = M.Nuova(scu::PELO, 0.0085f, 0.9f, 0.8f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int e = l ? ORS : ORD; o.Arto(e, { 0.338f, 0.690f, 0.046f * z }, { 0.332f, 0.790f, 0.066f * z }, 0.036f, 0.0045f, ma, 0.01f); o.Togli({ 0.372f, 0.735f, 0.060f * z }, { 0.026f, 0.052f, 0.022f }, 0.006f, { 10 * z, 0, 3 }); }
    o.dipingi = [=](Vector3 q, Vector3 n, Color) { return n.x > 0.35f && q.y > 0.695f ? Mescola(bia, { 190, 140, 120, 255 }, 0.35f) : Mescola(ma, ne, Lim((q.y - 0.70f) * 22, 0, 0.95f)); };
    Pelle& j = M.Nuova(scu::PELO, 0.010f, 0.9f, 0.7f); j.Arto(MAN, { 0.395f, 0.588f, 0 }, { 0.482f, 0.567f, 0 }, 0.023f, 0.0095f, bia, 0.01f);
    Pelle& u = M.Nuova(scu::UMIDO, 0.0065f, 0.15f, 0.4f); u.Uovo(TES, { 0.519f, 0.595f, 0 }, { 0.0125f, 0.0110f, 0.0135f }, { 18, 16, 18, 255 }, 0.004f); u.Arto(MAN, { 0.41f, 0.594f, 0 }, { 0.470f, 0.578f, 0 }, 0.009f, 0.007f, { 170, 70, 74, 255 }, 0.004f);
    Pelle& d = M.Nuova(scu::CORNO, 0.0055f, 0.3f); for (float z : { 1.0f, -1.0f }) d.Arto(TES, { 0.487f, 0.580f, 0.0105f * z }, { 0.489f, 0.560f, 0.0105f * z }, 0.0045f, 0.001f, { 246, 240, 224, 255 }, 0.001f);
    M.Occhi(TES, { 0.4185f, 0.6430f, 0.0385f }, 0.0148f, { 224, 142, 32, 255 }, true);
    Pelle& e = M.Nuova(scu::PELO, 0.0055f, 0.8f, 0.6f); for (float z : { 1.0f, -1.0f }) e.Palla(PAL, { 0.4180f, 0.6435f, 0.0382f * z }, 0.0172f, Mescola(ma, ne, 0.75f), 0.001f); e.Togli({ 0.440f, 0.6385f, 0 }, { 0.030f, 0.0145f, 0.3f }, 0.002f);
}
class Volpe : public Vivo {
public:
    Volpe(std::shared_ptr<Modello> mo, float s) : M(mo) { scala = s; lunghezzaPasso = 1.25f; giro = 30; pupilla = 0.45f; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { cx, cy }; a.mezzo = mz; }
    void Taglia(float passo_, bool r, float alt, float lun) { lunghezzaPasso = passo_; ritto = r; cx = -0.10f; cy = r ? 0.62f : alt * 0.55f; mz = std::max(lun, r ? 1.05f : alt); kz = alt / 0.80f; }
    // zampa davanti: spalla, gomito (piega indietro), polso
    void Davanti(int b, float ph, float k, float w, float amp, Vector2 volo, float ang) {
        using namespace vo; ph -= std::floor(ph); float px, py, a;
        if (ph < 0.45f) { float u = ph / 0.45f; px = amp * (1 - 2 * u); py = 0; a = -20 * u * u; } else { float u = (ph - 0.45f) / 0.55f, e = u * u * (3 - 2 * u); px = -amp + 2 * amp * e; py = 0.13f * std::sin(PI * u); a = -62 * std::sin(PI * std::pow(u, 0.7f)); }
        Vector2 S{ M->ossa[b].pos.x, M->ossa[b].pos.y }, G{ M->ossa[b + 1].pos.x, M->ossa[b + 1].pos.y }, P{ M->ossa[b + 2].pos.x, M->ossa[b + 2].pos.y };
        Vector2 me{ P.x + px * k, P.y + py * k }; a *= k; me.x += (volo.x + P.x - me.x) * w; me.y += (volo.y + P.y - me.y) * w; a += (ang - a) * w;
        // riporta la meta nel riferimento del torace (che ruota col bacino e la schiena)
        std::vector<Matrix> W; M->Matrici(posa, W); Vector3 t = M->PuntoOsso(W, TOR), t0 = M->ossa[TOR].pos; float rz = posa.rot[BAC].z + posa.rot[SCH].z + posa.rot[TOR].z, an = -rz * DEG2RAD, dx = me.x - t.x, dy = me.y - t.y;
        float r1, r2; scu::Gamba(S, G, P, { t0.x + dx * std::cos(an) - dy * std::sin(an), t0.y + dx * std::sin(an) + dy * std::cos(an) }, -1, r1, r2);
        posa.rot[b].z = r1; posa.rot[b + 1].z = r2; posa.rot[b + 2].z = a - r1 - r2 - rz;
    }
    void Anima(float) override {
        using namespace vo; auto& R = posa.rot; auto& S = posa.sposta; float k = Lim(corsa * 1.5f, 0, 1), w = aria, f = passo * TAU, fermo = (1 - k) * (1 - w), resp = std::sin(t * 2.4f), g = Lim(corsa * 2 - 0.7f, 0, 1);   // g = galoppo
        float su = Lim(salita.x * 0.35f, -1, 1), car = m.azione == CARICA ? Lim(m.tAzione / 0.18f, 0, 1) : 0;
        float fl = std::sin(f + 0.6f) * g;                               // la schiena si inarca e si distende
        S[BAC].y = 0.035f * g * std::sin(f + 1.2f) - 0.06f * k * g * 0.3f + 0.003f * resp * fermo - 0.085f * car;
        R[BAC].z = 9 * fl * k + w * (24 * su) - 4 * car; R[SCH].z = -13 * fl * k - w * (6 + 6 * su); R[TOR].z = -5 * fl * k - w * 6 * su + 3 * car; posa.scala[TOR] = { 1, 1 + 0.018f * resp, 1 + 0.03f * resp };
        float rt = R[BAC].z + R[SCH].z + R[TOR].z;
        R[COL].z = -rt * 0.6f - 26 * g * k - 10 * w + 2.5f * std::sin(t * 1.1f) * fermo; R[TES].z = -rt * 0.4f + 22 * g * k + 8 * w + testaY.x * 20 - 4 * car; R[TES].y = 12 * std::sin(t * 0.8f) * fermo; R[TES].x = 6 * std::sin(t * 0.6f + 1) * fermo;
        for (int l = 0; l < 2; l++) {
            float d = l ? 1.0f : 0.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX; float pc = passo + (g > 0.4f ? 0.13f * d : 0.5f * d), pb = passo + (g > 0.4f ? 0.52f + 0.14f * d : 0.75f + 0.5f * d);
            float am = 0.12f + 0.13f * g; Vector2 v{ -0.315f - 0.16f * su - 0.05f + 0.03f * d + 0.10f * (1 - su), 0.215f - 0.03f * su }; Zampa(*M, posa, BAC, c, pc, k, w, am, 0.10f, v, -34 * su - 10, 0.02f * (l ? -1 : 1));
            Davanti(b, pb, k, w, am * 0.95f, { 0.08f + 0.10f * std::fabs(su) - (su > 0 ? 0.03f : 0.0f), su > 0 ? 0.15f : 0.02f }, su > 0 ? -48.0f + 20 * d : 6.0f);
        }
        float dond = std::sin(t * 1.7f); for (int i = 0; i < 4; i++) { R[K1 + i].z = (i == 0 ? 10 : 7) * dond * fermo * 0.6f - 7 * k + 9 * k * std::sin(f - 0.7f * i) + w * (-su * 15) - (i == 0 ? 10 * m.ira : 0); R[K1 + i].y = (8 + 5 * i) * std::sin(t * 1.35f - 0.6f * i) * (0.35f + 0.65f * fermo); }
        R[ORD].z = 6 * std::sin(t * 2.3f) * fermo + 24 * g * k + 16 * w; R[ORS].z = -5 * std::sin(t * 1.9f + 1) * fermo + 24 * g * k + 16 * w; R[ORD].y = 14 * std::sin(t * 0.9f); R[ORS].y = -12 * std::sin(t * 1.1f);
        float bocca = 5 * k + 2; rolla = 0;
        if (m.azione == ATTACCO) bocca = 34 * std::sin(Lim(m.tAzione / 0.3f, 0, 1) * PI); if (m.azione == RUGGITO) bocca = 26;
        if (m.azione == FESTA) { float s = std::fabs(std::sin(m.tAzione * 7)); S[BAC].y -= 0.02f; R[K1].y += 28 * std::sin(m.tAzione * 16); R[TES].z += 14 * s; bocca = 16; }
        if (m.azione == PRESO || m.azione == COLPITO) { rolla = 20 * std::sin(m.tAzione * 5); for (int c : { CDX, CSX, BDX, BSX }) R[c].z += 26 * std::sin(m.tAzione * 12 + c); bocca = 20; }
        if (ritto && (m.azione == RUGGITO || m.azione == ATTACCO || m.azione == CARICA || m.azione == FESTA)) {      // in piedi sulle zampe di dietro
            float u = Lim(m.tAzione / 0.35f, 0, 1), e = u * u * (3 - 2 * u), q = m.azione == ATTACCO ? std::sin(Lim(m.tAzione / 0.5f, 0, 1) * PI) : 0.5f + 0.5f * std::sin(m.tAzione * 6);
            R[BAC].z = 58 * e; R[SCH].z = 10 * e; R[TOR].z = (8 - (m.azione == ATTACCO ? 26 * q : 0)) * e; S[BAC] = { 0.02f * e, 0.03f * e + 0.006f * resp, 0 };
            for (int c : { CDX, CSX }) { Zampa(*M, posa, BAC, c, 0, 0, 0, 0, 0, { 0, 0 }, 0, (c == CDX ? 0.07f : -0.03f)); }
            R[COL].z = -48 * e; R[TES].z = -20 * e + 6 * q; bocca = m.azione == CARICA ? 8 : 30;
            for (int l = 0; l < 2; l++) { int b = l ? BSX : BDX; float z = l ? -1.0f : 1.0f; R[b].z = (m.azione == ATTACCO ? 60 - 90 * q : m.azione == CARICA ? 10.0f + 12 * q : 70 + 22 * std::sin(m.tAzione * 7 + l * 1.6f)) * e; R[b].x = -22 * z * e; R[b + 1].z = (24 + 26 * q) * e; R[b + 2].z = -26 * e; }
        }
        R[MAN].z = -bocca; R[PAL].z = -2 - 58 * chiusi - 14 * m.ira;
    }
private:
    bool ritto = false; float cx = -0.14f, cy = 0.40f, mz = 0.92f, kz = 1;
    std::shared_ptr<Modello> M;
};

// =====================================================================================================
// IL MOLLOSSO: testa di mastino in ferro battuto, collare con le punte, corpo a molla d'acciaio, piede d'ottone artigliato.
// =====================================================================================================
namespace mo { enum { PIE, G0, G1, G2, G3, G4, G5, COL, TES, MAN, PAL, ORD, ORS, TOT }; const int GIRI = 6; const float Y0 = 0.095f, YH = 0.44f; }
void ModellaMollosso(Modello& M, Color fe, Color ot) {
    using namespace mo;
    M.ossa.assign(TOT, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(PIE, -1, 0, 0.05f); for (int i = 0; i < GIRI; i++) O(G0 + i, -1, 0, Y0 + YH * i / GIRI); O(COL, -1, 0, Y0 + YH); O(TES, COL, 0.03f, 0.64f); O(MAN, TES, 0.05f, 0.655f); O(PAL, TES, 0.135f, 0.785f); for (int l = 0; l < 2; l++) O(l ? ORS : ORD, TES, -0.01f, 0.83f, (l ? -1 : 1) * 0.085f);
    Color rug{ 112, 58, 32, 255 }, ac{ 176, 182, 190, 255 }, sc = Mescola(fe, BLACK, 0.45f);
    auto ruggine = [=](Vector3 q, Vector3 n, Color b) { float r = std::sin(q.x * 31 + 2 * std::sin(q.y * 27)) * std::sin(q.z * 29 + q.y * 21); return Mescola(b, rug, Lim(r * 1.3f - 0.30f - n.y * 0.25f, 0, 0.7f)); };
    // la molla: un filo d'acciaio a elica
    Pelle& m = M.Nuova(scu::METALLO, 0.0125f, 0.26f, 1.0f); const int N = 84;
    auto E = [&](int i) { float u = i / (float)N, a = u * TAU * 5.5f; float R = 0.118f - 0.022f * std::sin(u * PI); return Vector3{ R * std::cos(a), Y0 + YH * u, R * std::sin(a) }; };
    for (int i = 0; i < N; i++) m.Arto(G0 + std::min(GIRI - 1, i * GIRI / N), E(i), E(i + 1), 0.0205f, 0.0205f, ac, 0.004f);
    m.dipingi = [=](Vector3 q, Vector3 n, Color b) { return Mescola(ruggine(q, n, b), { 60, 66, 76, 255 }, Lim(-n.y * 0.5f, 0, 0.4f)); };
    // piede: campana d'ottone con quattro artigli
    Pelle& p = M.Nuova(scu::METALLO, 0.013f, 0.34f, 1.0f); p.Uovo(PIE, { 0, 0.055f, 0 }, { 0.135f, 0.058f, 0.135f }, ot, 0.02f); p.Cassa(PIE, { 0, 0.093f, 0 }, { 0.112f, 0.012f, 0.112f }, 0.010f, ot, 0.01f);
    for (int i = 0; i < 4; i++) { float a = (i + 0.5f) * TAU / 4; Vector3 u{ std::cos(a), 0, std::sin(a) }; p.Arto(PIE, { u.x * 0.10f, 0.060f, u.z * 0.10f }, { u.x * 0.180f, 0.040f, u.z * 0.180f }, 0.034f, 0.026f, ot, 0.02f); p.Arto(PIE, { u.x * 0.180f, 0.040f, u.z * 0.180f }, { u.x * 0.225f, 0.008f, u.z * 0.225f }, 0.023f, 0.004f, ac, 0.01f); }
    p.dipingi = ruggine;
    // collare
    Pelle& c = M.Nuova(scu::METALLO, 0.012f, 0.32f, 1.0f); c.Uovo(COL, { 0, 0.560f, 0 }, { 0.150f, 0.040f, 0.150f }, ot, 0.01f); c.Uovo(COL, { 0.005f, 0.590f, 0 }, { 0.118f, 0.040f, 0.118f }, sc, 0.02f);
    for (int i = 0; i < 12; i++) { float a = i * TAU / 12; c.Arto(COL, { 0.132f * std::cos(a), 0.560f, 0.132f * std::sin(a) }, { 0.196f * std::cos(a), 0.566f, 0.196f * std::sin(a) }, 0.0185f, 0.0025f, ac, 0.004f); }
    c.dipingi = ruggine;
    // testa di mastino: cranio largo, muso corto, labbra pendenti, rughe, piastre e bulloni
    Pelle& t = M.Nuova(scu::METALLO, 0.0125f, 0.40f, 1.0f);
    t.Arto(TES, { 0.005f, 0.600f, 0 }, { 0.025f, 0.740f, 0 }, 0.098f, 0.100f, fe, 0.05f); t.Uovo(TES, { 0.035f, 0.775f, 0 }, { 0.125f, 0.105f, 0.120f }, fe, 0.05f, { 0, 0, -8 });
    t.Uovo(TES, { 0.145f, 0.735f, 0 }, { 0.088f, 0.056f, 0.075f }, fe, 0.04f, { 0, 0, -6 }); t.Uovo(TES, { 0.085f, 0.835f, 0 }, { 0.070f, 0.030f, 0.092f }, fe, 0.04f, { 0, 0, -26 });
    for (float z : { 1.0f, -1.0f }) {
        t.Uovo(TES, { 0.160f, 0.698f, 0.050f * z }, { 0.066f, 0.050f, 0.030f }, fe, 0.02f, { 0, 0, -12 });        // labbra pendenti
        t.Uovo(TES, { 0.040f, 0.720f, 0.092f * z }, { 0.060f, 0.060f, 0.036f }, fe, 0.03f); t.Arto(TES, { 0.105f, 0.835f, 0.075f * z }, { 0.158f, 0.808f, 0.026f * z }, 0.021f, 0.017f, fe, 0.02f);
        t.Togli({ 0.150f, 0.785f, 0.056f * z }, { 0.030f, 0.020f, 0.026f }, 0.010f); t.Togli({ 0.235f, 0.752f, 0.017f * z }, { 0.012f, 0.008f, 0.009f }, 0.004f);
        for (int i = 0; i < 4; i++) { float a = i * 1.5f + 0.4f; t.Palla(TES, { 0.030f + 0.058f * std::cos(a), 0.775f + 0.055f * std::sin(a), (0.121f - 0.006f * std::fabs(std::sin(a))) * z }, 0.0115f, ot, 0.003f); }
    }
    for (int i = 0; i < 3; i++) t.Togli({ 0.180f - i * 0.026f, 0.792f + i * 0.020f, 0 }, { 0.005f, 0.018f, 0.050f }, 0.006f, { 0, 0, -30 });     // rughe
    t.Uovo(TES, { 0.232f, 0.760f, 0 }, { 0.022f, 0.022f, 0.034f }, sc, 0.012f); t.Cassa(TES, { 0.01f, 0.878f, 0 }, { 0.085f, 0.008f, 0.011f }, 0.004f, ot, 0.004f, { 0, 0, 0 });
    t.dipingi = ruggine;
    Pelle& o = M.Nuova(scu::METALLO, 0.0095f, 0.42f, 1.0f); for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; o.Arto(l ? ORS : ORD, { -0.01f, 0.850f, 0.080f * z }, { 0.005f, 0.905f, 0.120f * z }, 0.030f, 0.012f, sc, 0.01f); o.Arto(l ? ORS : ORD, { 0.005f, 0.905f, 0.120f * z }, { 0.055f, 0.870f, 0.145f * z }, 0.015f, 0.004f, sc, 0.008f); } o.dipingi = ruggine;
    Pelle& j = M.Nuova(scu::METALLO, 0.0115f, 0.40f, 1.0f); j.Uovo(MAN, { 0.125f, 0.668f, 0 }, { 0.108f, 0.032f, 0.066f }, fe, 0.02f, { 0, 0, 4 }); j.Uovo(MAN, { 0.215f, 0.680f, 0 }, { 0.030f, 0.032f, 0.046f }, fe, 0.02f); j.dipingi = ruggine;
    Pelle& d = M.Nuova(scu::METALLO, 0.0075f, 0.22f, 1.0f); for (float z : { 1.0f, -1.0f }) { d.Arto(MAN, { 0.212f, 0.695f, 0.034f * z }, { 0.226f, 0.752f, 0.040f * z }, 0.0130f, 0.002f, ac, 0.001f); for (int i = 0; i < 4; i++) { d.Arto(TES, { 0.205f - i * 0.028f, 0.700f, (0.030f + 0.007f * i) * z }, { 0.205f - i * 0.028f, 0.668f, (0.030f + 0.007f * i) * z }, 0.0095f, 0.0015f, ac, 0.001f); } } for (int i = -1; i <= 1; i++) d.Arto(MAN, { 0.236f, 0.698f, i * 0.015f }, { 0.240f, 0.720f, i * 0.015f }, 0.0068f, 0.002f, ac, 0.001f);
    Pelle& l = M.Nuova(scu::LUCE, 0.0085f, 0.5f); for (float z : { 1.0f, -1.0f }) l.Palla(TES, { 0.142f, 0.784f, 0.052f * z }, 0.0185f, { 255, 96, 16, 255 }, 0.001f); l.Uovo(TES, { 0.09f, 0.712f, 0 }, { 0.05f, 0.022f, 0.035f }, { 200, 44, 8, 255 }, 0.002f);
    Pelle& e = M.Nuova(scu::METALLO, 0.0075f, 0.4f); for (float z : { 1.0f, -1.0f }) e.Palla(PAL, { 0.141f, 0.785f, 0.052f * z }, 0.0225f, sc, 0.001f); e.Togli({ 0.168f, 0.777f, 0 }, { 0.036f, 0.0170f, 0.3f }, 0.002f);
}
class Mollosso : public Vivo {
public:
    Mollosso(std::shared_ptr<Modello> x, float s) : M(x) { scala = s; giro = 34; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { 0.02f, 0.55f }; a.mezzo = 0.80f; }
    void Anima(float dt) override {
        using namespace mo; auto& R = posa.rot; auto& S = posa.sposta; auto& Z = posa.scala;
        // la molla vera: si comprime per caricare, scatta, vibra in volo e si schiaccia all'atterraggio
        if (m.aTerra && !prima) lun.v -= 7.5f; if (!m.aTerra && prima) lun.v += 7.0f; prima = m.aTerra;
        float meta = 1 + 0.025f * std::sin(t * 2.6f); if (m.azione == CARICA) meta = 1 - 0.52f * Lim(m.tAzione / 0.22f, 0, 1); if (!m.aTerra) meta = 1.12f; if (m.azione == ATTACCO) meta = 1.35f; if (m.azione == STORDITO) meta = 0.72f;
        lun.Segui(meta, dt, 420, 11); float L = Lim(lun.x, 0.42f, 1.65f);
        pg.Segui(Lim(-piega.x * 7 + 5 * std::sin(t * 1.7f) * (m.aTerra ? 1.0f : 0.2f) - (m.azione == ATTACCO ? 34.0f : 0) - (m.azione == CARICA ? -9.0f : 0), -46, 46), dt, 240, 12); lat.Segui(4 * std::sin(t * 1.3f), dt, 160, 10);
        // la schiena curva: si percorre dal basso e si mettono in fila i sei tratti
        float x = 0, y = Y0, zz = 0, h = YH / GIRI * L; if (!m.aTerra) { R[PIE].z = Lim(-salita.x * 4, -16, 22); }
        for (int i = 0; i <= GIRI; i++) { int b = i < GIRI ? G0 + i : COL; float a = pg.x * (i / (float)GIRI), al = lat.x * (i / (float)GIRI); Vector3 r = M->ossa[b].pos; R[b].z = a; R[b].x = al; S[b] = { x - r.x, y - r.y, zz - r.z }; float d = 1 - (L - 1) * 0.16f; if (i < GIRI) Z[b] = { d, L, d }; x += -std::sin(a * DEG2RAD) * h; y += std::cos(a * DEG2RAD) * h; zz += std::sin(al * DEG2RAD) * h; }
        R[TES].z = -pg.x * 0.75f + testaY.x * 18 + 3 * std::sin(t * 1.9f); R[TES].y = 9 * std::sin(t * 0.8f) + (m.azione == STORDITO ? 24 * std::sin(t * 9) : 0); R[TES].x = 5 * std::sin(t * 0.7f);
        float bocca = 5 + 4 * std::sin(t * 3); if (!m.aTerra) bocca = 20; if (m.azione == ATTACCO) bocca = 34 * (1 - Lim((m.tAzione - 0.14f) / 0.08f, 0, 1)); if (m.azione == CARICA || m.azione == RUGGITO) bocca = 24; if (m.azione == COLPITO || m.azione == PRESO) bocca = 30;
        R[MAN].z = -bocca; R[PAL].z = -6 - 50 * chiusi - 12 * m.ira; float or_ = m.aTerra ? 0 : 22; R[ORD].z = or_ + 7 * std::sin(t * 2.7f); R[ORS].z = or_ - 7 * std::sin(t * 2.2f); rolla = (m.azione == PRESO || m.azione == COLPITO) ? 22 * std::sin(m.tAzione * 6) : 0;
    }
private:
    std::shared_ptr<Modello> M; Molla lun{ 1, 0 }, pg, lat; bool prima = true;
};

// =====================================================================================================
// LE PERSONE
// =====================================================================================================
void ModellaUmano(Modello& M, const Aspetto& A) {
    using namespace um; const float dn = A.donna ? 1.0f : 0.0f, sp = A.donna ? 0.090f : 0.106f;     // spalle
    M.ossa.assign(TOT, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(BAC, -1, 0, 0.525f); O(ADD, BAC, 0, 0.595f); O(TOR, ADD, -0.005f, 0.680f); O(COL, TOR, -0.008f, 0.825f); O(TES, COL, 0.004f, 0.872f); O(MAN, TES, 0.012f, 0.908f); O(PAL, TES, 0.045f, 0.940f);
    O(Q1, TES, -0.052f, 0.955f); O(Q2, Q1, -0.082f, 0.885f); O(SC1, COL, -0.045f, 0.815f, 0.03f); O(SC2, SC1, -0.080f, 0.745f, 0.035f); O(BOR, BAC, -0.02f, 0.56f, 0.085f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX;
        O(c, BAC, 0, 0.505f, 0.044f * z); O(c + 1, c, 0.012f, 0.285f, 0.047f * z); O(c + 2, c + 1, -0.012f, 0.062f, 0.047f * z); O(b, TOR, -0.008f, 0.790f, sp * z); O(b + 1, b, -0.018f, 0.638f, (sp + 0.018f) * z); O(b + 2, b + 1, 0.010f, 0.505f, (sp + 0.022f) * z); }
    if (A.scheletro) {      // solo ossa: teschio, costole, vertebre, giunture nodose
        const Color os{ 226, 214, 184, 255 }, sc{ 168, 150, 112, 255 }; Pelle& p = M.Nuova(scu::CORNO, 0.0058f, 0.65f, 0.9f); p.dipingi = [=](Vector3 q, Vector3 n, Color b) { float v = std::sin(q.x * 90 + 2 * std::sin(q.y * 60)) * std::sin(q.y * 80 + q.z * 70); return Mescola(Mescola(b, sc, 0.35f + 0.35f * v), { 90, 74, 48, 255 }, Lim(-n.y * 0.35f, 0, 0.35f)); };
        Pelle& t = M.Nuova(scu::CORNO, 0.0040f, 0.6f, 0.7f); t.dipingi = p.dipingi; t.Uovo(TES, { -0.002f, 0.955f, 0 }, { 0.062f, 0.055f, 0.050f }, os, 0.01f); t.Uovo(TES, { 0.034f, 0.918f, 0 }, { 0.032f, 0.028f, 0.034f }, os, 0.016f); for (float z : { 1.0f, -1.0f }) { t.Togli({ 0.058f, 0.938f, 0.020f * z }, { 0.020f, 0.0150f, 0.0135f }, 0.004f); t.Uovo(TES, { 0.030f, 0.922f, 0.036f * z }, { 0.022f, 0.008f, 0.008f }, os, 0.006f); } t.Togli({ 0.070f, 0.915f, 0 }, { 0.014f, 0.011f, 0.007f }, 0.003f);
        for (int i = 0; i < 7; i++) { float z = -0.0195f + 0.0065f * i, x = 0.062f - 9 * z * z; t.Arto(TES, { x, 0.900f, z }, { x, 0.890f, z }, 0.0040f, 0.0034f, WHITE, 0.001f); t.Arto(MAN, { x - 0.004f, 0.885f, z * 0.95f }, { x - 0.004f, 0.876f, z * 0.95f }, 0.0036f, 0.0040f, WHITE, 0.001f); } t.Uovo(MAN, { 0.036f, 0.868f, 0 }, { 0.026f, 0.010f, 0.026f }, os, 0.006f); for (float z : { 1.0f, -1.0f }) { t.Arto(MAN, { 0.028f, 0.868f, 0.026f * z }, { 0.002f, 0.905f, 0.036f * z }, 0.0085f, 0.0070f, os, 0.006f); Pelle& l = M.Nuova(scu::LUCE, 0.004f, 0.1f); l.Palla(TES, { 0.044f, 0.938f, 0.020f * z }, 0.0070f, { 255, 90, 40, 255 }, 0.001f); }
        for (int i = 0; i < 15; i++) { float y = 0.560f + 0.0215f * i; int b = y < 0.60f ? BAC : y < 0.69f ? ADD : y < 0.82f ? TOR : COL; p.Uovo(b, { -0.020f + 0.012f * std::sin(i * 0.4f), y, 0 }, { 0.0150f, 0.0085f, 0.0150f }, os, 0.002f); } for (int i = 0; i < 6; i++) { float y = 0.795f - 0.026f * i, r = 0.070f - 0.0035f * std::fabs(i - 2.0f), rz = 0.076f + 0.006f * std::sin(i * 0.7f); for (int k = 0; k < 18; k++) { if (k == 17) continue; auto Q = [&](int j) { float a = 0.24f + j * (TAU - 0.48f) / 18; return Vector3{ 0.004f + r * std::cos(a), y - 0.020f * std::cos(a), rz * std::sin(a) }; }; p.Arto(TOR, Q(k), Q(k + 1), 0.0062f, 0.0062f, os, 0.001f); } } p.Cassa(TOR, { 0.070f, 0.745f, 0 }, { 0.006f, 0.062f, 0.011f }, 0.004f, os, 0.004f); p.Uovo(BAC, { -0.004f, 0.545f, 0 }, { 0.040f, 0.030f, 0.066f }, os, 0.01f); p.Togli({ 0.02f, 0.560f, 0 }, { 0.040f, 0.026f, 0.036f }, 0.006f);
        for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX; auto Osso = [&](int o, Vector3 a, Vector3 e, float r) { p.Arto(o, a, e, r, r * 0.9f, os, 0.003f); p.Palla(o, a, r * 1.7f, os, 0.006f); p.Palla(o, e, r * 1.6f, os, 0.006f); }; p.Arto(TOR, { 0.030f, 0.815f, 0.010f * z }, { -0.008f, 0.805f, sp * z }, 0.0080f, 0.0085f, os, 0.003f); Osso(b, { -0.008f, 0.790f, sp * z }, { -0.018f, 0.645f, (sp + 0.018f) * z }, 0.0110f); Osso(b + 1, { -0.018f, 0.632f, (sp + 0.018f) * z }, { 0.010f, 0.512f, (sp + 0.022f) * z }, 0.0085f); p.Uovo(b + 2, { 0.016f, 0.482f, (sp + 0.022f) * z }, { 0.0150f, 0.0210f, 0.0080f }, os, 0.004f); for (int d = 0; d < 4; d++) { float dx = (d - 1.5f) * 0.0085f; p.Arto(b + 2, { 0.018f + dx, 0.464f, (sp + 0.022f) * z }, { 0.026f + dx, 0.438f, (sp + 0.014f) * z }, 0.0045f, 0.0036f, os, 0.002f); }
            Osso(c, { 0, 0.505f, 0.044f * z }, { 0.012f, 0.295f, 0.047f * z }, 0.0130f); Osso(c + 1, { 0.012f, 0.278f, 0.047f * z }, { -0.010f, 0.070f, 0.047f * z }, 0.0110f); p.Uovo(c + 2, { -0.006f, 0.034f, 0.047f * z }, { 0.024f, 0.020f, 0.017f }, os, 0.008f); for (int d = 0; d < 4; d++) p.Arto(c + 2, { 0.010f, 0.028f, (0.040f + 0.005f * d) * z }, { 0.076f - 0.004f * d, 0.012f, (0.034f + 0.010f * d) * z }, 0.0075f, 0.0050f, os, 0.003f); }
        Pelle& st = M.Nuova(scu::STOFFA, 0.0085f, 1, 1); st.Uovo(BAC, { -0.004f, 0.525f, 0 }, { 0.056f, 0.032f, 0.076f }, A.pantaloni, 0.01f); for (int i = 0; i < 7; i++) { float a = i * 0.9f; st.Cassa(BAC, { 0.046f * std::cos(a), 0.470f - 0.012f * (i % 3), 0.062f * std::sin(a) }, { 0.018f, 0.042f, 0.018f }, 0.008f, A.pantaloni, 0.01f, { 0, 30.0f * i, 0 }); }
        Corredo(M, A); return;
    }
    Color pe = A.pelle, ro_ = Mescola(pe, { 196, 82, 66, 255 }, 0.35f), la = Mescola(pe, { 168, 52, 50, 255 }, A.donna ? 0.55f : 0.30f), cs = Mescola(A.capelli, BLACK, 0.35f);
    // ---- pelle: testa, collo, avambracci, mani
    Pelle &p = M.Nuova(scu::PELLE, 0.0066f, 0.45f, 0.7f), &v = M.Nuova(scu::PELLE, 0.0030f, 0.42f, 0.5f);     // v = viso, molto piu' fine
    v.Uovo(TES, { 0.004f, 0.947f, 0 }, { 0.058f, 0.053f, 0.047f }, pe, 0.02f); v.Uovo(TES, { 0.022f, 0.912f, 0 }, { 0.036f, 0.040f, 0.036f }, pe, 0.025f); v.Uovo(TES, { 0.040f, 0.884f, 0 }, { 0.0150f, 0.0125f, 0.0165f - 0.0015f * dn }, pe, 0.018f);
    v.Arto(TES, { 0.0555f, 0.939f, 0 }, { 0.0685f, 0.917f, 0 }, 0.0050f, 0.0068f, pe, 0.008f); v.Arto(COL, { -0.004f, 0.845f, 0 }, { 0.002f, 0.885f, 0 }, 0.030f - 0.005f * dn, 0.029f - 0.005f * dn, pe, 0.012f); p.Arto(COL, { -0.010f, 0.815f, 0 }, { 0.002f, 0.885f, 0 }, 0.031f - 0.005f * dn, 0.029f - 0.005f * dn, pe, 0.015f); p.Uovo(TOR, { 0.0f, 0.795f, 0 }, { 0.040f, 0.030f, 0.060f }, pe, 0.02f);
    for (int l = 0; l < 2; l++) {
        float z = l ? -1.0f : 1.0f; int b = l ? BSX : BDX;
        v.Arto(TES, { 0.050f, 0.9515f, 0.0080f * z }, { 0.040f, 0.9525f, 0.0330f * z }, 0.0068f, 0.0060f, pe, 0.010f); v.Uovo(TES, { 0.037f, 0.921f, 0.0275f * z }, { 0.0140f, 0.0105f, 0.0110f }, pe, 0.014f); v.Togli({ 0.0565f, 0.937f, 0.0195f * z }, { 0.0120f, 0.0062f, 0.0100f }, 0.006f); v.Palla(TES, { 0.0640f, 0.9155f, 0.0062f * z }, 0.0042f, pe, 0.004f);
        v.Uovo(TES, { -0.006f, 0.931f, 0.0475f * z }, { 0.0105f, 0.0165f, 0.0055f }, pe, 0.004f, { 0, 18 * z, 10 }); v.Togli({ -0.004f, 0.932f, 0.0525f * z }, { 0.0060f, 0.0100f, 0.0030f }, 0.002f, { 0, 18 * z, 10 });
        p.Arto(b + 1, { -0.018f, 0.638f, (sp + 0.018f) * z }, { 0.010f, 0.510f, (sp + 0.022f) * z }, 0.0225f, 0.0135f, pe, 0.01f); p.Uovo(b + 1, { -0.010f, 0.600f, (sp + 0.020f) * z }, { 0.0240f, 0.0380f, 0.0220f }, pe, 0.01f);
        p.Uovo(b + 2, { 0.016f, 0.480f, (sp + 0.022f) * z }, { 0.0170f, 0.0235f, 0.0105f }, pe, 0.008f); for (int d = 0; d < 4; d++) { float dx = (d - 1.5f) * 0.0085f; p.Arto(b + 2, { 0.018f + dx, 0.464f, (sp + 0.022f) * z }, { 0.024f + dx, 0.440f - (d == 1 || d == 2 ? 0.005f : 0), (sp + 0.016f) * z }, 0.0055f, 0.0045f, pe, 0.003f); } p.Arto(b + 2, { 0.028f, 0.492f, (sp + 0.018f) * z }, { 0.040f, 0.466f, (sp + 0.010f) * z }, 0.0062f, 0.0048f, pe, 0.004f);
    }
    p.dipingi = [=](Vector3 q, Vector3 n, Color b) {
        if (A.conGuanti && q.y < 0.522f && q.y > 0.40f) return Mescola(A.guanti, BLACK, Lim(-n.y * 0.2f, 0, 0.2f));
        if (A.sporco && q.y > 0.86f) b = Mescola(b, { 34, 30, 28, 255 }, Lim((std::sin(q.x * 90 + 2) * std::sin(q.y * 80) + std::sin(q.z * 85 + q.y * 40) - 0.4f) * 0.9f, 0, 0.55f));
        if (q.y > 0.87f && q.x > 0.02f) { float az = std::fabs(q.z);
            b = Mescola(b, ro_, 0.55f * std::exp(-(std::pow((q.y - 0.915f) / 0.012f, 2.0f) + std::pow((az - 0.027f) / 0.011f, 2.0f)))); b = Mescola(b, ro_, 0.35f * std::exp(-(std::pow((q.y - 0.915f) / 0.007f, 2.0f) + std::pow(az / 0.008f, 2.0f))) * (q.x > 0.06f));
            float lb = 0.8975f - 0.0006f + az * 0.10f; if (q.x > 0.045f && az < 0.0150f) { float d = std::fabs(q.y - lb); b = Mescola(b, la, Lim((0.0062f * (1 - az * 38) - d) * 900, 0, 1)); b = Mescola(b, { 70, 22, 22, 255 }, Lim((0.0010f - std::fabs(q.y - 0.8975f)) * 1600, 0, 0.8f)); }
            float so = 0.9535f + 0.0022f * std::sin(Lim((az - 0.008f) / 0.026f, 0, 1) * 2.4f); if (az > 0.0085f && az < 0.036f && q.x > 0.03f) b = Mescola(b, cs, Lim(((A.donna ? 0.0015f : 0.0024f) * (1.15f - Lim((az - 0.012f) * 30, 0, 0.7f)) - std::fabs(q.y - so)) * 1500, 0, 0.85f)); }
        return Mescola(b, ro_, Lim(-n.y * 0.20f, 0, 0.2f)); };
    v.dipingi = p.dipingi;
    M.Occhi(TES, { 0.0452f, 0.9365f, 0.0190f }, 0.0096f, A.iride, false);
    Pelle& pa = M.Nuova(scu::PELLE, 0.0022f, 0.5f, 0.5f); for (float z : { 1.0f, -1.0f }) pa.Palla(PAL, { 0.0452f, 0.9366f, 0.0190f * z }, 0.0106f, Mescola(pe, { 90, 44, 36, 255 }, 0.40f), 0.001f); pa.Togli({ 0.0600f, 0.9358f, 0 }, { 0.0170f, 0.0050f, 0.2f }, 0.0008f);
    // ---- capelli
    Pelle& h = M.Nuova(scu::PELO, 0.0074f, 0.55f, 0.45f); Color ca = A.capelli;
    const int taglio = A.taglio >= 0 ? A.taglio : A.donna ? 1 : 0; const bool folti = taglio == 1 || taglio == 2, elmo = A.cappello == "cavaliere";
    if (taglio != 4 && !elmo) {
    h.Uovo(TES, { -0.006f, 0.957f, 0 }, { 0.0640f, 0.0545f, 0.0545f }, ca, 0.01f); if (folti) h.Uovo(TES, { -0.028f, 0.925f, 0 }, { 0.040f, 0.050f, 0.049f }, ca, 0.02f); h.Togli({ 0.070f, 0.918f, 0 }, { 0.056f, 0.052f, 0.056f }, 0.006f, { 0, 0, 10 }); for (float z : { 1.0f, -1.0f }) h.Togli({ 0.018f, 0.905f, 0.062f * z }, { 0.040f, 0.042f, 0.022f }, 0.005f);
    if (taglio == 2) { h.Uovo(Q1, { -0.050f, 0.900f, 0 }, { 0.034f, 0.070f, 0.052f }, ca, 0.02f); h.Uovo(Q2, { -0.058f, 0.835f, 0 }, { 0.022f, 0.050f, 0.046f }, ca, 0.02f); }
    if (taglio == 1) { h.Palla(Q1, { -0.062f, 0.962f, 0 }, 0.018f, ca, 0.012f); h.Arto(Q1, { -0.066f, 0.960f, 0 }, { -0.092f, 0.890f, 0 }, 0.019f, 0.026f, ca, 0.012f); h.Arto(Q2, { -0.092f, 0.890f, 0 }, { -0.088f, 0.790f, 0 }, 0.026f, 0.006f, ca, 0.012f); }
    h.dipingi = [=](Vector3 q, Vector3 n, Color b) { float s = std::sin((std::atan2(q.z, q.x + 0.02f) + q.y * 6) * 46); return Mescola(Mescola(b, cs, 0.25f + 0.25f * s), WHITE, Lim(n.y * 0.10f, 0, 0.1f)); };
    Pelle::Aculei ac{ 1500, 0.034f, 0.0010f, { -0.75f, -0.8f, 0 }, 4.5f, cs, Mescola(ca, { 255, 200, 140, 255 }, 0.15f), [](Vector3 q, Vector3) { return q.x < 0.012f ? 1.0f : 0.0f; }, false }; if (taglio == 3) { ac.quanti = 900; ac.lungo = 0.050f; ac.raggio = 0.0022f; ac.verso = { -0.3f, 0.6f, 0 }; ac.piega = 1.2f; ac.dove = [](Vector3 q, Vector3) { return q.y > 0.935f ? 1.0f : 0.25f; }; } h.aculei.push_back(ac); }
    // ---- camicia, calzoni
    Pelle& s = M.Nuova(scu::STOFFA, 0.0092f, 0.9f, 0.35f); Color cm = A.camicia, pz = A.pantaloni;
    s.Uovo(TOR, { -0.004f, 0.735f, 0 }, { 0.060f, 0.080f, 0.084f + 0.012f * (1 - dn) }, cm, 0.03f); s.Uovo(ADD, { 0, 0.640f, 0 }, { 0.049f, 0.070f, 0.063f + 0.010f * (1 - dn) }, cm, 0.04f); if (A.donna) for (float z : { 1.0f, -1.0f }) s.Uovo(TOR, { 0.036f, 0.728f, 0.034f * z }, { 0.032f, 0.032f, 0.034f }, cm, 0.02f);
    s.Togli({ 0.055f, 0.825f, 0 }, { 0.050f, 0.050f, 0.022f }, 0.006f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int b = l ? BSX : BDX; const Color ma_ = A.bracciaNude ? pe : cm; s.Palla(b, { -0.008f, 0.785f, sp * z }, A.bracciaNude ? 0.031f : 0.036f, ma_, 0.02f); s.Arto(b, { -0.008f, 0.785f, sp * z }, { -0.018f, 0.650f, (sp + 0.018f) * z }, 0.034f, 0.027f, ma_, 0.015f); s.Arto(b, { -0.017f, 0.664f, (sp + 0.017f) * z }, { -0.019f, 0.645f, (sp + 0.018f) * z }, 0.0305f, 0.0305f, ma_, 0.004f); }
    Pelle& c = M.Nuova(scu::STOFFA, 0.0096f, 0.95f, 0.4f); c.Uovo(BAC, { -0.006f, 0.535f, 0 }, { 0.060f, 0.052f, 0.074f + 0.004f * dn }, pz, 0.03f); c.Uovo(BAC, { -0.022f, 0.505f, 0 }, { 0.050f, 0.046f, 0.070f }, pz, 0.03f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int k = l ? CSX : CDX; const Color pz2 = A.gambeNude ? pe : pz; Pelle& c = M.Nuova(scu::STOFFA, 0.0092f, 0.95f, 0.4f); c.Arto(k, { -0.002f, 0.500f, 0.044f * z }, { 0.012f, 0.285f, 0.047f * z }, 0.049f, 0.034f, pz, 0.02f); c.Uovo(k, { 0.008f, 0.410f, 0.047f * z }, { 0.046f, 0.085f, 0.043f }, pz, 0.02f); c.Arto(k + 1, { 0.012f, 0.285f, 0.047f * z }, { -0.006f, 0.160f, 0.047f * z }, 0.034f, 0.031f, pz2, 0.012f); c.Cassa(k, { 0.0f, 0.385f, 0.088f * z }, { 0.024f, 0.030f, 0.007f }, 0.006f, Mescola(pz2, BLACK, 0.15f), 0.004f); }
    if (A.conSciarpa) { Color r = A.sciarpa; Pelle& f = M.Nuova(scu::STOFFA, 0.0082f, 0.95f, 0.35f); for (int i = 0; i < 12; i++) { float a = i * TAU / 12, b = (i + 1) * TAU / 12; auto Q = [&](float u) { return Vector3{ -0.004f + 0.042f * std::cos(u), 0.826f - 0.010f * std::cos(u) + 0.004f * std::sin(u * 3), 0.046f * std::sin(u) }; }; f.Arto(COL, Q(a), Q(b), 0.0165f, 0.0165f, r, 0.008f); }
        f.Cassa(SC1, { -0.066f, 0.785f, 0.030f }, { 0.007f, 0.045f, 0.022f }, 0.006f, r, 0.012f, { 0, 0, -24 }); f.Cassa(SC2, { -0.094f, 0.710f, 0.033f }, { 0.006f, 0.046f, 0.024f }, 0.005f, r, 0.012f, { 0, 0, -16 }); }
    // ---- cuoio: giacca aperta, cintura, stivali, borsa
    Pelle& g = M.Nuova(scu::CUOIO, 0.0098f, 0.45f, 0.9f); Color gi = A.giacca, st = A.stivali;
    if (A.conGiacca) { g.Uovo(TOR, { -0.008f, 0.737f, 0 }, { 0.070f, 0.088f, 0.093f + 0.012f * (1 - dn) }, gi, 0.03f); if (A.donna) for (float z : { 1.0f, -1.0f }) g.Uovo(TOR, { 0.040f, 0.728f, 0.038f * z }, { 0.040f, 0.040f, 0.042f }, gi, 0.02f); g.Uovo(ADD, { -0.004f, 0.655f, 0 }, { 0.058f, 0.060f, 0.073f + 0.010f * (1 - dn) }, gi, 0.03f); g.Togli({ 0.075f, 0.720f, 0 }, { 0.090f, 0.150f, 0.024f }, 0.006f); g.Togli({ 0.0f, 0.855f, 0 }, { 0.075f, 0.052f, 0.062f }, 0.008f); for (float z : { 1.0f, -1.0f }) { g.Togli({ -0.008f, 0.770f, 0.125f * z }, { 0.036f, 0.050f, 0.030f }, 0.006f); g.Cassa(TOR, { 0.046f, 0.700f, 0.060f * z }, { 0.008f, 0.020f, 0.017f }, 0.006f, Mescola(gi, BLACK, 0.12f), 0.004f, { 0, -30 * z, 0 }); } }
    g.dipingi = [=](Vector3 q, Vector3, Color b) { return Mescola(b, { 196, 150, 100, 255 }, Lim(std::sin(q.x * 70 + q.y * 53) * std::sin(q.z * 61 + q.y * 31) - 0.45f, 0, 0.3f)); };
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int k = (l ? CSX : CDX) + 1; Pelle& sv = M.Nuova(scu::CUOIO, 0.0098f, 0.45f, 0.9f); sv.dipingi = g.dipingi;      // uno stivale per pelle: cosi' una gamba non tira l'altra
        sv.Arto(k, { 0.004f, 0.205f, 0.047f * z }, { -0.010f, 0.070f, 0.047f * z }, 0.0365f, 0.0265f, st, 0.006f); sv.Arto(k, { 0.005f, 0.212f, 0.047f * z }, { 0.004f, 0.200f, 0.047f * z }, 0.0400f, 0.0400f, Mescola(st, { 200, 150, 100, 255 }, 0.2f), 0.004f);
        sv.Uovo(k + 1, { -0.010f, 0.045f, 0.047f * z }, { 0.031f, 0.038f, 0.026f }, st, 0.012f); sv.Arto(k + 1, { 0.0f, 0.036f, 0.047f * z }, { 0.066f, 0.024f, 0.051f * z }, 0.0265f, 0.0225f, st, 0.014f); sv.Cassa(k + 1, { 0.024f, 0.0070f, 0.049f * z }, { 0.066f, 0.0070f, 0.026f }, 0.006f, Mescola(st, BLACK, 0.6f), 0.004f); }
    Pelle& ci = M.Nuova(scu::CUOIO, 0.0088f, 0.4f, 0.8f); Color cc = A.conCintura ? A.cintura : Mescola(st, { 150, 96, 50, 255 }, 0.35f); ci.Uovo(BAC, { -0.004f, 0.578f, 0 }, { 0.0605f, 0.0150f, 0.0730f }, cc, 0.004f);
    if (A.conBorsa) { ci.Cassa(BOR, { -0.030f, 0.500f, 0.098f }, { 0.046f, 0.038f, 0.017f }, 0.012f, cc, 0.006f); ci.Cassa(BOR, { -0.030f, 0.518f, 0.113f }, { 0.048f, 0.024f, 0.007f }, 0.006f, Mescola(cc, BLACK, 0.18f), 0.004f); for (int i = 0; i < 10; i++) { auto Q = [&](float u) { float a = u * PI; return Vector3{ (i < 99 ? 0.074f : 0) * std::sin(a) * 1.0f - 0.004f, 0.560f + 0.250f * u, 0.090f - 0.150f * u }; }; if (A.conGiacca) ci.Arto(i < 3 ? ADD : TOR, Q(i / 10.0f), Q((i + 1) / 10.0f), 0.0065f, 0.0065f, cc, 0.003f); } }
    Pelle& mt = M.Nuova(scu::METALLO, 0.0060f, 0.3f); mt.Cassa(BAC, { 0.060f, 0.578f, 0 }, { 0.0035f, 0.0115f, 0.0130f }, 0.003f, { 200, 166, 92, 255 }, 0.002f); if (A.conBorsa) mt.Cassa(BOR, { -0.030f, 0.500f, 0.122f }, { 0.006f, 0.008f, 0.003f }, 0.002f, { 200, 166, 92, 255 }, 0.002f);
    if (A.bende) {      // la mummia: strisce di lino avvolte di traverso, sporche negli incavi
        for (auto& p : M.pelli) if (p.materia != scu::OCCHIO) { p.materia = scu::STOFFA; p.dipingi = [](Vector3 q, Vector3, Color c) { float h = q.y * 34 + q.x * 5.5f + 1.2f * std::sin(q.y * 9 + q.z * 6), f = h - std::floor(h), k = std::sin(std::floor(h) * 12.9898f) * 43758.5f; k -= std::floor(k); c = Mescola(c, Color{ 120, 98, 60, 255 }, 0.10f + 0.28f * k); return f < 0.16f ? Mescola(c, Color{ 58, 42, 26, 255 }, 0.75f * (1 - f / 0.16f) + 0.1f) : f > 0.88f ? Mescola(c, Color{ 250, 244, 220, 255 }, 0.4f) : c; }; }
    }
    Corredo(M, A);
}
class Umano : public Vivo {
public:
    Umano(std::shared_ptr<Modello> x, float s) : M(x) { scala = s; lunghezzaPasso = 1.05f; giro = 32; pupilla = 0.5f; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { 0, 0.52f }; a.mezzo = 0.72f; }
    void Anima(float) override {
        using namespace um; auto& R = posa.rot; auto& S = posa.sposta; float k = Lim(corsa * 1.5f, 0, 1), w = aria, f = passo * TAU, fermo = (1 - k) * (1 - w), resp = std::sin(t * 2.0f), peso = std::sin(t * 0.7f);
        float car = m.azione == CARICA ? Lim(m.tAzione / 0.18f, 0, 1) : 0, su = Lim(salita.x * 0.4f, -1, 1);
        S[BAC].y = -0.012f - 0.016f * k + 0.026f * k * std::cos(f * 2 + 0.5f) + 0.0015f * resp * fermo - 0.085f * car; S[BAC].z = 0.006f * peso * fermo; R[BAC].z = -5 * k - 16 * car; R[BAC].y = 9 * k * std::sin(f); R[BAC].x = 2.5f * k * std::cos(f) + 1.6f * peso * fermo;
        R[ADD].z = -3 * k - 6 * car - 3 * w; R[ADD].y = -9 * k * std::sin(f); R[ADD].x = -1.8f * peso * fermo; R[TOR].z = -5 * k + 0.8f * resp * fermo - 8 * car + (su > 0 ? 3.0f : -5.0f) * w; R[TOR].y = -14 * k * std::sin(f); posa.scala[TOR] = { 1 + 0.012f * resp, 1, 1 + 0.012f * resp };
        R[COL].z = 5 * k + 14 * car; R[TES].z = 5 * k + testaY.x * 18 + 10 * car - 4 * w; R[TES].y = 12 * k * std::sin(f) + 9 * std::sin(t * 0.6f) * fermo; R[TES].x = 2.5f * std::sin(t * 0.5f) * fermo;
        for (int l = 0; l < 2; l++) {
            int c = l ? CSX : CDX, b = l ? BSX : BDX; float d = l ? 1.0f : -1.0f; Vector2 v = l ? Vector2{ 0.115f + 0.03f * su, 0.215f + 0.05f * su } : Vector2{ -0.150f - 0.05f * su, 0.125f }; if (su < 0) { v.x *= 1 + 0.4f * su; v.y *= 1 + 0.35f * su; }
            Zampa(*M, posa, BAC, c, passo + (l ? 0.5f : 0), k, w, 0.215f, 0.135f, v, l ? -14.0f : -52.0f, l ? 0.022f : -0.022f);
            float sw = std::sin(f + (l ? 0.0f : PI)); R[b].z = 3 + 40 * sw * k + 1.5f * resp * fermo + w * (l ? -52.0f : 78.0f) * (0.5f + 0.5f * std::max(0.0f, su)) + w * (su < 0 ? -su * 34 : 0) - 44 * car; R[b + 1].z = 9 + 62 * k + 14 * sw * k + 34 * w + 26 * car; R[b].x = -d * (-5 - 30 * w * (su < 0 ? 1.3f : 0.6f) - 3 * k); R[b + 2].z = 6 + 5 * std::sin(t * 1.1f + l) * fermo;
        }
        float co = -Lim(piega.x, 0, 4) * 13 + salita.x * -9; R[Q1].z = Lim(co, -72, 40) + 4 * std::sin(f * 2) * k + 2 * std::sin(t * 1.6f) - R[TES].z * 0.5f; R[Q2].z = Lim(co * 0.7f, -48, 40) + 9 * std::sin(f * 2 - 1) * k; R[Q1].x = 9 * std::sin(f) * k;
        R[SC1].z = Lim(co, -80, 60) + 5 * std::sin(t * 2.1f) + 8 * std::sin(f * 2) * k; R[SC2].z = Lim(co * 0.5f, -40, 50) + 11 * std::sin(t * 2.9f - 1) * (0.3f + k + w); R[BOR].x = 6 * std::sin(f * 2) * k + 14 * w;
        rolla = 0; float ta = m.tAzione;
        if (m.azione == FESTA) { float s = std::sin(ta * 9); R[BDX].z = 165 + 12 * s; R[BSX].z = 160 - 12 * s; R[BDX].x = 16; R[BSX].x = -16; R[BDX + 1].z = 16; R[BSX + 1].z = 16; R[TES].z += 10; S[BAC].y += 0.02f * std::fabs(s); }
        if (m.azione == ATTACCO) { float c = Lim(ta / 0.10f, 0, 1), r = 1 - Lim((ta - 0.20f) / 0.2f, 0, 1); R[BDX].z = 88 * c * r; R[BDX + 1].z = 70 * (1 - c); R[TOR].y = -26 * c * r; R[ADD].y = -14 * c * r; }
        if (m.mira < 500) {      // punta l'arma: il busto si volta poco e le braccia restano ferme sul bersaglio
            float tr = R[BAC].z + R[ADD].z + R[TOR].z, g = m.mira + 10 * m.rinculo; R[TES].z += Lim(m.mira * 0.35f, -30, 28); R[ADD].z += Lim(m.mira * 0.10f, -6, 9); tr += Lim(m.mira * 0.10f, -6, 9); R[BAC].y *= 0.3f; R[ADD].y *= 0.3f; R[TOR].y = m.dueMani ? 24.0f : -16.0f;
            float pi = m.dueMani ? 58.0f + 14 * m.rinculo : 6.0f + 12 * m.rinculo; R[BDX] = { 0, 0, 90 + g - tr - pi }; R[BDX + 1] = { 0, 0, pi }; R[BDX + 2] = { 0, 0, 0 };
            if (m.dueMani) { R[BSX] = { -20, 0, 90 + g - tr - 24 }; R[BSX + 1] = { -10, 0, 18 }; R[BSX + 2] = { 0, 0, 10 }; }
        }
        if (m.azione == PRESO || m.azione == COLPITO) { rolla = 24 * std::sin(ta * 4); for (int c : { CDX, CSX }) { R[c].z = 20 + 32 * std::sin(ta * 11 + c); R[c + 1].z = -46; } for (int b : { BDX, BSX }) { R[b].z = 110 + 34 * std::sin(ta * 14 + b); R[b + 1].z = 26; } R[TES].z += 14; }
        if (m.azione == SALE) {      // sulla scala: una mano e il piede opposto alla volta
            float s = std::sin(ta * TAU); S[BAC] = { 0.02f, 0.006f * std::fabs(s), 0 }; for (int b : { BAC, ADD, TOR, COL }) R[b] = { 0, 0, 0 }; R[TES] = { 0, 0, 12 };
            for (int l = 0; l < 2; l++) { float q = l ? -s : s; int c = l ? CSX : CDX, b = l ? BSX : BDX; R[c] = { 0, 0, 34 + 26 * q }; R[c + 1] = { 0, 0, -48 - 36 * q }; R[c + 2] = { 0, 0, 14 + 10 * q }; R[b] = { 0, 0, 118 - 26 * q }; R[b + 1] = { 0, 0, 42 + 26 * q }; }
        }
        if (m.azione == SEDUTO) {
            S[BAC] = { -0.05f, -0.215f, 0 }; R[BAC] = { 0, 0, 0 };
            for (int l = 0; l < 2; l++) { int c = l ? CSX : CDX, b = l ? BSX : BDX; R[c] = { 0, 0, 84 }; R[c + 1] = { 0, 0, -82 }; R[c + 2] = { 0, 0, 0 }; R[b] = { 0, 0, 34 + 2 * resp }; R[b + 1] = { 0, 0, 48 }; }
        }
        R[PAL].z = -3 - 40 * chiusi;
    }
private:
    std::shared_ptr<Modello> M;
};
template <class C> std::unique_ptr<Vivo> Fa(const std::string& n, float s, const std::function<void(Modello&)>& f) { return std::unique_ptr<Vivo>(new C(Condiviso(n, f), s)); }
}  // namespace
std::unique_ptr<Vivo> CreaVolpe(Color m, float s) { return Fa<Volpe>("volpe" + Chiave(m), s, [&](Modello& M) { ModellaVolpe(M, m); }); }
std::unique_ptr<Vivo> SuQuattroZampe(std::shared_ptr<Modello> m, float s, float passo_, bool ritto, float alt, float lun) { auto v = new Volpe(m, s); v->Taglia(passo_, ritto, alt, lun); return std::unique_ptr<Vivo>(v); }
std::unique_ptr<Vivo> CreaMollosso(Color f, Color o, float s) { return Fa<Mollosso>("mollosso" + Chiave(f) + Chiave(o), s, [&](Modello& M) { ModellaMollosso(M, f, o); }); }
static std::string NomeUmano(const Aspetto& a) {
    std::string n = "umano"; for (Color c : { a.pelle, a.capelli, a.iride, a.camicia, a.giacca, a.pantaloni, a.stivali, a.sciarpa }) n += Chiave(c); n += std::string(a.donna ? "d" : "u") + (a.conGiacca ? "g" : "") + (a.conSciarpa ? "s" : "") + (a.conBorsa ? "b" : ""); n += a.Firma(); return n;
}
void PreparaUmano(const Aspetto& a) { InAnticipo(NomeUmano(a), [a](Modello& M) { ModellaUmano(M, a); }); }
std::unique_ptr<Vivo> CreaUmano(const Aspetto& a, float s) {
    return Fa<Umano>(NomeUmano(a), s, [&](Modello& M) { ModellaUmano(M, a); });
}
}  // namespace bestie
