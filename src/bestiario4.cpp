// BESTIARIO: il Barrito, l'eroe della piramide: una testa pelosa su due zampe, occhi grandi, naso a tromba (vedi bestiario.h).
#include "bestiario_interni.h"

namespace bestie {
namespace {

// =====================================================================================================
// IL BARRITO: animale inventato. Corpo e testa sono tutt'uno, col pelo folto; due zampe muscolose da saltatore con tre dita,
// orecchie lunghe da deserto, una proboscide rugosa che si apre a campana come una tromba e la usa per farsi sentire.
// =====================================================================================================
namespace ba { enum { BAC, TES, N1, N2, N3, N4, CAM, PAL, ORD, OR2D, ORS, OR2S, CO1, CO2, CDX, SDX, PDX, CSX, SSX, PSX, CIU, TOT }; }
// la linea della proboscide: esce sotto gli occhi, scende appena e risale fino alla campana
const Vector2 NASO[6] = { { 0.150f, 0.585f }, { 0.265f, 0.560f }, { 0.345f, 0.535f }, { 0.420f, 0.532f }, { 0.488f, 0.562f }, { 0.560f, 0.622f } };
void ModellaBarrito(Modello& M, Color ma, Color tr, Color za) {
    using namespace ba;
    M.ossa.assign(TOT, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(BAC, -1, 0, 0.44f); O(TES, BAC, 0, 0.56f); O(N1, TES, 0.190f, 0.578f); O(N2, N1, NASO[1].x, NASO[1].y); O(N3, N2, NASO[2].x, NASO[2].y); O(N4, N3, NASO[3].x, NASO[3].y); O(CAM, N4, NASO[4].x, NASO[4].y);
    O(PAL, TES, 0.145f, 0.735f); O(CO1, BAC, -0.20f, 0.47f); O(CO2, CO1, -0.30f, 0.50f); O(CIU, TES, -0.02f, 0.83f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, o = l ? ORS : ORD;
        O(c, BAC, -0.03f, 0.43f, 0.105f * z); O(c + 1, c, 0.085f, 0.265f, 0.125f * z); O(c + 2, c + 1, -0.055f, 0.115f, 0.125f * z); O(o, TES, -0.085f, 0.785f, 0.105f * z); O(o + 1, o, -0.165f, 0.925f, 0.165f * z); }
    Color crema{ 238, 224, 196, 255 }, sc = Mescola(ma, { 8, 14, 26, 255 }, 0.55f), rosa{ 206, 116, 104, 255 };
    auto dip = [=](Vector3 q, Vector3 n, Color) {
        float r = std::sin(q.x * 31 + 3 * std::sin(q.y * 21)) * std::sin(q.z * 33 + q.y * 17) * 0.03f;
        Color c = Mescola(ma, sc, Lim(n.y * 0.9f - 0.35f - q.x * 1.6f + r * 5, 0, 0.75f));                              // dorso scuro
        float st = std::sin(q.x * 44 - q.y * 12 + r * 30); c = Mescola(c, sc, Lim(st * 3 - 1.2f, 0, 0.7f) * Lim((-0.02f - q.x) * 12, 0, 1) * Lim((q.y - 0.50f) * 12, 0, 1));   // strisce sulla schiena
        float ma_ = std::hypot(std::hypot(q.x - 0.150f, (q.y - 0.700f) * 0.85f), std::fabs(q.z) - 0.105f); c = Mescola(c, sc, Lim((0.112f + r - ma_) * 45, 0, 0.85f) * (q.x > 0.02f ? 1.0f : 0.0f));        // mascherina attorno agli occhi
        float ch = Lim((0.585f - q.y + (q.x - 0.10f) * 0.35f + r * 1.5f) * 22, 0, 1) * Lim((q.x + 0.12f) * 9, 0, 1); return Mescola(c, crema, ch * Lim((ma_ - 0.095f) * 40, 0, 1) * 0.9f);   // guance e gola chiare
    };
    Pelle& p = M.Nuova(scu::PELO, 0.0135f, 0.9f, 1.0f);
    p.Uovo(TES, { -0.005f, 0.635f, 0 }, { 0.218f, 0.205f, 0.200f }, ma, 0.05f, { 0, 0, -8 }); p.Uovo(BAC, { -0.045f, 0.530f, 0 }, { 0.185f, 0.150f, 0.172f }, ma, 0.09f);
    for (float z : { 1.0f, -1.0f }) { p.Uovo(TES, { 0.115f, 0.580f, 0.092f * z }, { 0.092f, 0.070f, 0.070f }, ma, 0.05f); p.Uovo(TES, { 0.110f, 0.775f, 0.090f * z }, { 0.078f, 0.036f, 0.062f }, ma, 0.04f, { 0, 0, -22 }); p.Togli({ 0.185f, 0.700f, 0.118f * z }, { 0.062f, 0.060f, 0.050f }, 0.022f); }
    p.dipingi = dip;
    // pelo: corto sul muso, lungo su schiena e fianchi, un ciuffo in testa
    Pelle& f = M.Nuova(scu::PELO, 0.024f, 0.95f, 1.0f); f.forme = p.forme; f.dipingi = dip; f.DaSolo();
    Pelle::Aculei a{ 8200, 0.040f, 0.0036f, { -0.75f, -0.75f, 0 }, 0.90f, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, nullptr, true };
    a.dove = [](Vector3 q, Vector3) { return q.x > 0.10f ? 0.0f : 1.0f; }; f.aculei.push_back(a);
    a.quanti = 2800; a.lungo = 0.020f; a.raggio = 0.0026f; a.piega = 0.95f; a.verso = { -0.6f, -0.8f, 0 }; a.dove = [](Vector3 q, Vector3) { float d = std::hypot(std::hypot(q.x - 0.165f, q.y - 0.700f), std::fabs(q.z) - 0.105f); return q.x > 0.06f && d > 0.075f && std::hypot(q.y - 0.585f, q.z) > 0.075f ? 1.0f : 0.0f; }; f.aculei.push_back(a);
    Pelle& cf = M.Nuova(scu::PELO, 0.012f, 0.95f, 1.0f); cf.Uovo(CIU, { -0.010f, 0.822f, 0 }, { 0.085f, 0.026f, 0.034f }, sc, 0.02f, { 0, 0, -10 }); a.quanti = 620; a.lungo = 0.085f; a.raggio = 0.0040f; a.verso = { -0.95f, 0.30f, 0 }; a.piega = 0.84f; a.dove = nullptr; a.dove = [](Vector3, Vector3 n) { return n.y > -0.1f ? 1.0f : 0.0f; }; cf.aculei.push_back(a);
    // la coda: un fiocco
    Pelle& k = M.Nuova(scu::PELO, 0.012f, 0.95f, 1.0f); k.Arto(CO1, { -0.17f, 0.465f, 0 }, { -0.30f, 0.500f, 0 }, 0.026f, 0.020f, ma, 0.02f); k.Uovo(CO2, { -0.355f, 0.530f, 0 }, { 0.060f, 0.038f, 0.038f }, sc, 0.03f, { 0, 0, -30 });
    a.quanti = 800; a.lungo = 0.055f; a.raggio = 0.0036f; a.verso = { -1, 0.45f, 0 }; a.piega = 0.85f; a.dove = [](Vector3 q, Vector3) { return q.x < -0.29f ? 1.0f : 0.0f; }; k.aculei.push_back(a);
    // orecchie lunghe
    Pelle& o = M.Nuova(scu::PELO, 0.0095f, 0.9f, 0.8f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int e = l ? ORS : ORD;
        o.Uovo(e, { -0.120f, 0.850f, 0.130f * z }, { 0.040f, 0.095f, 0.058f }, ma, 0.02f, { 24 * z, 0, 28 }); o.Uovo(e + 1, { -0.195f, 0.985f, 0.190f * z }, { 0.030f, 0.105f, 0.046f }, ma, 0.03f, { 24 * z, 0, 30 }); o.Arto(e, { -0.075f, 0.770f, 0.098f * z }, { -0.110f, 0.84f, 0.125f * z }, 0.040f, 0.034f, ma, 0.02f);
        o.Togli({ -0.128f, 0.915f, 0.185f * z }, { 0.034f, 0.125f, 0.036f }, 0.012f, { 24 * z, 0, 28 }); }
    o.dipingi = [=](Vector3 q, Vector3 n, Color) { bool dentro = n.x * 0.75f + std::fabs(n.z) * (q.z * n.z > 0 ? 0.6f : -0.6f) + n.y * -0.1f > 0.45f && q.y > 0.82f; return dentro ? Mescola(rosa, crema, 0.35f) : Mescola(ma, sc, Lim((q.y - 0.93f) * 14, 0, 0.95f)); };
    // la proboscide a tromba: pelle rugosa ad anelli che si apre a campana
    Pelle& t = M.Nuova(scu::PELLE, 0.0082f, 0.55f, 1.3f);
    const float R[6] = { 0.078f, 0.056f, 0.045f, 0.040f, 0.044f, 0.060f }; const int OS[5] = { TES, N1, N2, N3, N4 };
    for (int i = 0; i < 5; i++) t.Arto(i == 0 ? TES : OS[i], { NASO[i].x, NASO[i].y, 0 }, { NASO[i + 1].x, NASO[i + 1].y, 0 }, R[i], R[i + 1], tr, 0.025f);
    for (int i = 1; i < 5; i++) for (int j = 0; j < 3; j++) { float u = (j + 0.2f) / 3; Vector2 A = NASO[i], B = NASO[i + 1]; float an = std::atan2(B.y - A.y, B.x - A.x) * RAD2DEG, r = R[i] + (R[i + 1] - R[i]) * u; t.Uovo(OS[i], { A.x + (B.x - A.x) * u, A.y + (B.y - A.y) * u, 0 }, { 0.0075f, r + 0.0055f, r + 0.0055f }, tr, 0.008f, { 0, 0, an }); }
    Vector2 D{ 0.766f, 0.643f }, C0 = NASO[4];
    for (int i = 0; i < 7; i++) { float u = i / 6.0f, r = 0.043f + 0.092f * u * u, s = 0.170f * u; t.Uovo(CAM, { C0.x + D.x * s, C0.y + D.y * s, 0 }, { 0.022f, r, r }, tr, 0.022f, { 0, 0, 40 }); }
    for (int i = 0; i < 16; i++) { float an = i * TAU / 16, r = 0.133f + 0.006f * std::cos(an * 5); Vector3 q{ C0.x + D.x * 0.178f - D.y * std::cos(an) * r, C0.y + D.y * 0.178f + D.x * std::cos(an) * r, std::sin(an) * r }; t.Uovo(CAM, q, { 0.020f, 0.028f, 0.028f }, tr, 0.022f, { 0, 0, 40 }); }   // il labbro ondulato
    t.Togli({ C0.x + D.x * 0.222f, C0.y + D.y * 0.222f, 0 }, { 0.078f, 0.122f, 0.122f }, 0.016f, { 0, 0, 40 }); t.Togli({ C0.x + D.x * 0.125f, C0.y + D.y * 0.125f, 0 }, { 0.110f, 0.034f, 0.034f }, 0.030f, { 0, 0, 40 });
    t.dipingi = [=](Vector3 q, Vector3 n, Color) {
        float s = (q.x - C0.x) * D.x + (q.y - C0.y) * D.y, h = std::hypot(-(q.x - C0.x) * D.y + (q.y - C0.y) * D.x, q.z), dentro = s > -0.02f ? Lim(((n.x * D.x + n.y * D.y) - 0.15f) * 4, 0, 1) : 0.0f;
        float m = std::sin(q.x * 70 + 4 * std::sin(q.y * 40)) * std::sin(q.z * 62 + q.y * 38); Color fu = Mescola(tr, Mescola(tr, { 40, 14, 22, 255 }, 0.6f), Lim(m * 1.5f - 0.5f + n.y * 0.15f, 0, 0.8f)); fu = Mescola(fu, Mescola(ma, sc, 0.3f), Lim((0.245f - q.x) * 16, 0, 1)); fu = Mescola(fu, crema, Lim(-n.y - 0.35f, 0, 0.5f) * (s < 0.02f ? 1.0f : 0.4f));
        float vene = std::fabs(std::sin(std::atan2(q.z, -(q.x - C0.x) * D.y + (q.y - C0.y) * D.x) * 7 + h * 14)); Color de = Mescola({ 96, 14, 30, 255 }, { 236, 142, 112, 255 }, Lim(h * 8.5f - 0.05f, 0, 1)); de = Mescola(de, { 150, 36, 46, 255 }, Lim(1 - vene * 5, 0, 0.6f)); return Mescola(fu, de, dentro); };
    // la bocca, piccola, sotto il naso
    Pelle& b = M.Nuova(scu::UMIDO, 0.0070f, 0.3f, 0.4f); b.Uovo(TES, { 0.168f, 0.500f, 0 }, { 0.022f, 0.0085f, 0.052f }, { 120, 44, 48, 255 }, 0.004f, { 0, 0, 30 });
    // zampe da saltatore: cosce pelose, stinchi e dita con la pelle a scaglie
    for (int l = 0; l < 2; l++) {
        float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX;
        Pelle& g = M.Nuova(scu::PELO, 0.0125f, 0.9f, 1.0f); g.Uovo(c, { 0.005f, 0.385f, 0.112f * z }, { 0.078f, 0.115f, 0.062f }, ma, 0.03f, { 0, 0, 32 }); g.Arto(c, { -0.02f, 0.41f, 0.108f * z }, { 0.080f, 0.275f, 0.125f * z }, 0.066f, 0.036f, ma, 0.03f);
        g.dipingi = [=](Vector3 q, Vector3 n, Color) { return Mescola(Mescola(ma, sc, Lim(-n.x * 0.6f, 0, 0.6f)), za, Lim((0.300f - q.y) * 24, 0, 1)); };
        Pelle::Aculei e{ 1000, 0.030f, 0.0036f, { -0.35f, -1, 0 }, 0.90f, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, [](Vector3 q, Vector3) { return q.y > 0.29f ? 1.0f : 0.0f; }, false }; g.aculei.push_back(e);
        Pelle& s = M.Nuova(scu::SQUAME, 0.0082f, 0.45f, 0.55f);
        s.Arto(c + 1, { 0.080f, 0.275f, 0.125f * z }, { -0.050f, 0.120f, 0.125f * z }, 0.034f, 0.0225f, za, 0.02f); s.Uovo(c + 1, { 0.028f, 0.225f, 0.125f * z }, { 0.028f, 0.060f, 0.030f }, za, 0.02f, { 0, 0, -40 }); s.Palla(c + 2, { -0.055f, 0.115f, 0.125f * z }, 0.030f, za, 0.015f);
        s.Arto(c + 2, { -0.055f, 0.115f, 0.125f * z }, { 0.012f, 0.036f, 0.127f * z }, 0.0255f, 0.0250f, za, 0.02f); s.Arto(c + 2, { -0.03f, 0.045f, 0.126f * z }, { -0.085f, 0.016f, 0.122f * z }, 0.018f, 0.011f, za, 0.015f);
        for (int d = -1; d <= 1; d++) { Vector3 q{ 0.130f - std::abs(d) * 0.030f, 0.021f, (0.131f + d * 0.056f) * z }, me{ 0.070f - std::abs(d) * 0.018f, 0.034f, (0.129f + d * 0.034f) * z }; s.Arto(c + 2, { 0.010f, 0.030f, (0.127f + d * 0.012f) * z }, me, 0.0230f, 0.0185f, za, 0.012f); s.Arto(c + 2, me, q, 0.0185f, 0.0165f, za, 0.010f); s.Palla(c + 2, q, 0.0195f, za, 0.008f); }
        s.dipingi = [=](Vector3 q, Vector3 n, Color) { float r = std::fabs(std::sin((q.x * 0.75f + q.y) * 95)); return Mescola(Mescola(za, Mescola(za, { 60, 24, 10, 255 }, 0.6f), Lim(0.35f - r, 0, 0.35f) * 1.6f + Lim((0.03f - q.y) * 12, 0, 0.3f)), crema, Lim(-n.x * 0.5f - 0.2f, 0, 0.35f)); };
        Pelle& u = M.Nuova(scu::CORNO, 0.0060f, 0.3f); for (int d = -1; d <= 1; d++) u.Arto(c + 2, { 0.140f - std::abs(d) * 0.030f, 0.026f, (0.132f + d * 0.057f) * z }, { 0.172f - std::abs(d) * 0.031f, 0.010f, (0.133f + d * 0.066f) * z }, 0.0100f, 0.0022f, { 52, 40, 36, 255 }, 0.002f);
    }
    // occhi grandi
    M.Occhi(TES, { 0.148f, 0.700f, 0.100f }, 0.0640f, { 196, 128, 34, 255 }, true);
    Pelle& e = M.Nuova(scu::PELLE, 0.0088f, 0.6f, 0.6f); for (float z : { 1.0f, -1.0f }) e.Palla(PAL, { 0.146f, 0.701f, 0.099f * z }, 0.0695f, sc, 0.001f); e.Togli({ 0.222f, 0.686f, 0 }, { 0.112f, 0.066f, 0.5f }, 0.005f); for (float z : { 1.0f, -1.0f }) e.Togli({ 0.160f, 0.686f, 0.172f * z }, { 0.095f, 0.062f, 0.070f }, 0.005f);
}
class Barrito : public Vivo {
public:
    Barrito(std::shared_ptr<Modello> mo, float s) : M(mo) { scala = s; lunghezzaPasso = 0.95f; giro = 34; pupilla = 0.85f; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { 0.10f, 0.56f }; a.mezzo = 0.78f; }
    void Anima(float dt) override {
        using namespace ba; auto& R = posa.rot; auto& S = posa.sposta; auto& Z = posa.scala; float k = Lim(corsa * 1.5f, 0, 1), w = aria, f = passo * TAU, fermo = (1 - k) * (1 - w), resp = std::sin(t * 2.5f), ta = m.tAzione;
        float su = Lim(salita.x * 0.30f, -1, 1), car = m.azione == CARICA ? Lim(ta / 0.18f, 0, 1) : 0;
        S[BAC].y = -0.012f * k + 0.040f * k * std::cos(f * 2 + 0.6f) + 0.005f * resp * fermo - 0.135f * car; S[BAC].x = -0.02f * car;
        R[BAC].z = -8 * k + 10 * su * w - 9 * car; R[BAC].x = 5 * k * std::cos(f); R[BAC].y = 7 * k * std::sin(f);
        Z[TES] = { 1 + 0.010f * resp, 1 + 0.012f * resp, 1 + 0.022f * resp }; R[TES].z = -R[BAC].z * 0.5f + testaY.x * 12 - 2 * std::sin(f * 2 - 0.8f) * k + 2 * std::sin(t * 0.9f) * fermo; R[TES].x = 5 * std::sin(t * 0.7f) * fermo; R[TES].y = 10 * std::sin(t * 0.55f) * fermo;
        for (int l = 0; l < 2; l++) { float d = l ? 1.0f : -1.0f; Vector2 v{ -0.03f + 0.05f * d - 0.15f * std::max(0.0f, su) + 0.06f * std::max(0.0f, -su), 0.115f - 0.07f * su + 0.05f * (1 - std::fabs(su)) + 0.02f * std::sin(t * 12 + l * 2) }; Zampa(*M, posa, BAC, l ? CSX : CDX, passo + (l ? 0.5f : 0), k, w, 0.20f, 0.13f, v, su > 0 ? -48.0f * su : -10.0f * su, l ? -0.03f : 0.035f); }
        // proboscide: segue con ritardo, si arriccia, annusa; quando esulta o attacca si alza e suona
        n1.Segui(-piega.x * 1.6f - salita.x * 2.6f, dt, 90, 9); n2.Segui(n1.x, dt, 70, 7);
        float suona = m.azione == FESTA || m.azione == RUGGITO ? 1.0f : m.azione == ATTACCO ? std::sin(Lim(ta / 0.4f, 0, 1) * PI) : 0.0f; alza.Segui(suona, dt, 180, 17);
        const int nn[5] = { N1, N2, N3, N4, CAM }; for (int i = 0; i < 5; i++) { float a = i < 2 ? n1.x : n2.x; R[nn[i]].z = Lim(a * (0.5f + 0.18f * i), -20, 20) + fermo * (2 + i) * std::sin(t * 1.6f - i * 0.7f) + k * 4 * std::sin(f * 2 - 0.6f * i) + alza.x * (i < 2 ? 17.0f : i == 4 ? -8.0f : 9.0f) - 9 * car * (i > 1 ? -1.4f : 1.0f); R[nn[i]].y = fermo * (3 + 1.5f * i) * std::sin(t * 0.95f - 0.5f * i); }
        float fiato = fermo * std::max(0.0f, std::sin(t * 3.1f)) * 0.05f, vib = alza.x * (0.20f + 0.06f * std::sin(t * 46)); Z[CAM] = { 1 + vib * 0.3f, 1 + fiato + vib, 1 + fiato + vib }; for (int i = 2; i < 4; i++) { float g = 1 + alza.x * 0.12f * std::sin(t * 24 - i * 1.6f); Z[nn[i]] = { 1, g, g }; }
        or1.Segui(-piega.x * 5 - salita.x * 6, dt, 110, 8); for (int l = 0; l < 2; l++) { int o = l ? ORS : ORD; float d = l ? -1.0f : 1.0f; R[o].z = Lim(or1.x, -34, 34) + 14 * k + 5 * std::sin(t * (l ? 1.9f : 2.3f)) * fermo + (tScatto > 0 && (l == quale) ? 16 * std::sin(tScatto * 40) : 0); R[o + 1].z = Lim(or1.x * 1.2f, -44, 44) + 10 * k * std::sin(f * 2 + 1); R[o].x = d * (6 * std::sin(t * 1.1f) * fermo - 8 * w); }
        tScatto -= dt; if (tScatto < -2.5f) { tScatto = 0.3f; quale = Caso(0, 1) > 0.5f; }
        R[CIU].z = Lim(or1.x * 0.7f, -30, 30); R[CO1].z = Lim(n1.x * 1.4f, -40, 40) + 10 * k * std::sin(f * 2); R[CO2].z = R[CO1].z * 0.5f; R[CO1].y = 20 * std::sin(t * 2.2f) * fermo; rolla = 0;
        if (m.azione == FESTA) { float s = std::sin(ta * 10); S[BAC].y += 0.02f * std::fabs(s); R[CO1].y = 40 * std::sin(ta * 18); R[TES].z += 9; }
        if (m.azione == PRESO || m.azione == COLPITO) { rolla = 24 * std::sin(ta * 5); for (int c : { CDX, CSX }) { R[c].z += 24 * std::sin(ta * 12 + c); R[c + 1].z += 16 * std::sin(ta * 13 + c); } for (int i = 0; i < 5; i++) R[nn[i]].z += 16 * std::sin(ta * 14 - i); }
        R[PAL].z = 4 - 66 * chiusi - 20 * m.ira + (m.azione == SPAVENTO ? 14.0f : 0.0f); pupilla = m.azione == SPAVENTO ? 0.45f : 0.85f;
    }
private:
    std::shared_ptr<Modello> M;
    Molla n1, n2, alza, or1; float tScatto = 1; int quale = 0;
};
}  // namespace

std::unique_ptr<Vivo> CreaBarrito(Color ma, Color tr, Color za, float s) { return std::unique_ptr<Vivo>(new Barrito(Condiviso("barrito" + Chiave(ma) + Chiave(tr) + Chiave(za), [&](Modello& M) { ModellaBarrito(M, ma, tr, za); }), s)); }

}  // namespace bestie
