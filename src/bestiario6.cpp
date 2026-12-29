// BESTIARIO: gli animali a quattro zampe (orso, cane, topo, gatto, lupo, cinghiale, pantera), gli uccelli, il ragno, il serpente.
#include "bestiario_interni.h"

namespace bestie {
namespace {
float Rumore(Vector3 q) { return std::sin(q.x * 37 + 3 * std::sin(q.y * 23)) * std::sin(q.z * 41 + q.y * 19); }
// =====================================================================================================
// QUATTRO ZAMPE: uno scheletro solo (quello della volpe), corporature diverse.
// =====================================================================================================
struct Forma {
    float h, dietro, davanti;             // altezza delle anche, dove stanno zampe di dietro e davanti
    float fianchi, vita, petto;           // raggi del tronco
    float zampa, garretto, piede;         // grossezza delle zampe, altezza della caviglia, lunghezza del piede
    float colloX, colloY, colloR;         // dove sta la testa rispetto alla spalla, grossezza del collo
    float cranio, muso, musoR, musoGiu;   // testa
    int orecchie; float orecchio;         // 0 tonde, 1 a punta, 2 pendenti, 3 grandi e nude
    float coda, codaR, codaPunta;         // lunghezza e grossezza
    float pelo, folto, occhio, passo;     // pelo (0 = raso), occhi, falcata
    Color iride; bool zanne, artigli;
};
Forma FormaDi(int a) {
    switch (a) {
    case ORSO:      return { 0.44f, 0.30f, 0.24f, 0.170f, 0.175f, 0.185f, 0.080f, 0.075f, 0.075f, 0.20f, 0.13f, 0.125f, 0.115f, 0.100f, 0.050f, 0.030f, 0, 0.055f, 0.06f, 0.045f, 0.030f, 0.055f, 1.25f, 0.0150f, 1.05f, { 120, 70, 30, 255 }, true, true };
    case CANE:      return { 0.44f, 0.26f, 0.20f, 0.088f, 0.080f, 0.118f, 0.040f, 0.140f, 0.040f, 0.18f, 0.20f, 0.070f, 0.078f, 0.120f, 0.036f, 0.020f, 2, 0.095f, 0.34f, 0.026f, 0.010f, 0.018f, 1, 0.0165f, 1.25f, { 110, 66, 26, 255 }, true, false };
    case TOPO:      return { 0.20f, 0.20f, 0.17f, 0.125f, 0.115f, 0.100f, 0.030f, 0.045f, 0.038f, 0.15f, 0.055f, 0.075f, 0.074f, 0.105f, 0.026f, 0.022f, 3, 0.062f, 0.66f, 0.022f, 0.005f, 0.030f, 1, 0.0165f, 0.70f, { 30, 14, 14, 255 }, false, false };
    case GATTO:     return { 0.35f, 0.24f, 0.17f, 0.080f, 0.076f, 0.084f, 0.034f, 0.110f, 0.034f, 0.15f, 0.16f, 0.052f, 0.082f, 0.044f, 0.034f, 0.016f, 1, 0.080f, 0.56f, 0.026f, 0.020f, 0.026f, 1.2f, 0.0175f, 1.05f, { 150, 190, 60, 255 }, false, false };
    case LUPO:      return { 0.50f, 0.28f, 0.21f, 0.100f, 0.090f, 0.130f, 0.044f, 0.160f, 0.046f, 0.20f, 0.19f, 0.092f, 0.088f, 0.135f, 0.036f, 0.022f, 1, 0.100f, 0.44f, 0.058f, 0.020f, 0.050f, 1.3f, 0.0150f, 1.35f, { 240, 190, 50, 255 }, true, true };
    case CINGHIALE: return { 0.34f, 0.27f, 0.22f, 0.145f, 0.155f, 0.180f, 0.040f, 0.095f, 0.030f, 0.20f, 0.00f, 0.135f, 0.112f, 0.165f, 0.050f, 0.055f, 1, 0.075f, 0.20f, 0.014f, 0.016f, 0.062f, 1.1f, 0.0135f, 1.00f, { 130, 50, 24, 255 }, true, false };
    default:        return { 0.42f, 0.32f, 0.24f, 0.100f, 0.094f, 0.118f, 0.046f, 0.120f, 0.044f, 0.20f, 0.13f, 0.082f, 0.092f, 0.062f, 0.044f, 0.022f, 0, 0.046f, 0.74f, 0.028f, 0.024f, 0.010f, 1, 0.0165f, 1.35f, { 230, 200, 60, 255 }, true, true };
    }
}
void ModellaAnimale(Modello& M, int an, Color ma, Color se) {
    using namespace vo; const Forma F = FormaDi(an);
    M.ossa.assign(TOT, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, Vector3 q) { M.ossa[i] = { p, q }; };
    const float h = F.h, hd = h * 0.94f; const Vector3 T{ F.davanti + F.colloX, h + F.colloY + F.petto * 0.25f, 0 };       // il centro della testa
    const float cr = F.cranio;
    O(BAC, -1, { -F.dietro, h, 0 }); O(SCH, BAC, { -F.dietro * 0.2f, h + 0.02f, 0 }); O(TOR, SCH, { F.davanti * 0.7f, h, 0 }); O(COL, TOR, { F.davanti + F.colloX * 0.25f, h + F.petto * 0.35f, 0 });
    O(TES, COL, { T.x - cr * 0.3f, T.y - cr * 0.1f, 0 }); O(MAN, TES, { T.x + cr * 0.35f, T.y - cr * 0.5f, 0 }); O(PAL, TES, { T.x + cr * 0.7f, T.y + cr * 0.2f, 0 });
    // la coda: un arco che scende (o sale, per cane e gatto)
    Vector3 kd[5]; float su = an == GATTO || an == CANE ? 1.0f : an == PANTERA ? 0.2f : -0.5f;
    for (int i = 0; i < 5; i++) { float u = i / 4.0f; kd[i] = { -F.dietro - F.fianchi * 0.75f - F.coda * u * (1 - 0.25f * u), h + F.fianchi * 0.30f + F.coda * (su > 0 ? 0.75f * u * u * su - 0.10f * u : su * (0.85f * u - 0.30f * u * u)), 0 }; if (an == TOPO) kd[i].y = std::max(0.028f, h + F.fianchi * 0.1f - 0.42f * u); }
    O(K1, BAC, kd[0]); O(K2, K1, kd[1]); O(K3, K2, kd[2]); O(K4, K3, kd[3]);
    const float zc = F.fianchi * 0.66f, zb = F.petto * 0.60f, s = h / 0.405f; Vector3 A[2], G[2], C[2], S[2], E[2], Q[2];
    for (int l = 0; l < 2; l++) {
        float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX; bool pla = an == ORSO;      // l'orso poggia tutto il piede
        A[l] = { -F.dietro, h * 0.96f, zc * z }; G[l] = { -F.dietro + 0.085f * s, h * 0.62f, (zc + 0.012f) * z }; C[l] = { -F.dietro - (pla ? 0.01f : 0.065f) * s, F.garretto, zc * z };
        S[l] = { F.davanti, hd, zb * z }; E[l] = { F.davanti - 0.05f * s, hd * 0.62f, (zb + 0.004f) * z }; Q[l] = { F.davanti - 0.005f * s, F.garretto * (pla ? 1.0f : 0.62f), zb * z };
        O(c, BAC, A[l]); O(c + 1, c, G[l]); O(c + 2, c + 1, C[l]); O(b, TOR, S[l]); O(b + 1, b, E[l]); O(b + 2, b + 1, Q[l]);
        O(l ? ORS : ORD, TES, { T.x - cr * 0.10f, T.y + cr * 0.72f, cr * 0.62f * z });
    }
    const Color nero{ 26, 22, 22, 255 }, scuro = Mescola(ma, BLACK, 0.45f), chiaro = Mescola(ma, { 236, 220, 196, 255 }, 0.55f); const float musoX = T.x + cr * 0.75f;
    auto dip = [=](Vector3 q, Vector3 n, Color) {
        float r = Rumore(q) * 0.03f + 0.02f * std::sin(q.x * 90) * std::sin(q.y * 83 + q.z * 71);
        Color c = Mescola(ma, scuro, Lim(n.y * 0.55f - 0.15f + r * 6, 0, 0.55f)); c = Mescola(c, chiaro, Lim((-n.y - 0.45f) * 2.2f, 0, an == ORSO || an == PANTERA ? 0.20f : 0.85f) * (q.y > h * 0.6f ? 1.0f : 0.0f));
        bool testa = q.x > T.x - cr * 0.8f && q.y > T.y - cr * 1.2f;
        if (an == ORSO && testa) c = Mescola(c, se, Lim((q.x - musoX + 0.02f + r) * 26, 0, 1));                               // muso chiaro
        if (an == ORSO && !testa && q.x > F.davanti && q.y > h * 0.7f) c = Mescola(c, se, Lim((n.x - 0.55f + r * 3) * 5, 0, 0.8f));
        if (an == CANE) { c = Mescola(c, se, Lim((0.45f - std::fabs(q.x + 0.05f) * 2.6f + r * 4) * 8 * Lim(n.y + 0.4f, 0, 1), 0, 1)); if (testa) c = Mescola(c, se, Lim((std::fabs(q.z) / cr - 0.30f + (T.y - q.y) * 2 + r * 3) * 7, 0, 1) * Lim((musoX + 0.02f - q.x) * 30, 0, 1)); }
        if (an == GATTO) { float st = std::sin(q.x * 58 + 3 * std::sin(q.y * 11) + (testa ? q.z * 40 : 0)); if (q.y < h * 0.6f) st = std::sin(q.y * 95); c = Mescola(c, se, Lim((st - 0.35f) * 3, 0, 0.85f) * Lim(n.y + 0.75f, 0, 1)); if (testa) c = Mescola(c, { 244, 236, 222, 255 }, Lim((q.x - musoX + 0.012f) * 50, 0, 1) * Lim((T.y + cr * 0.05f - q.y) * 40, 0, 1)); }
        if (an == LUPO) { c = Mescola(c, se, Lim((-n.y + 0.15f + r * 4) * 2.2f, 0, 1)); if (testa) c = Mescola(c, se, Lim((T.y + cr * 0.05f - q.y + std::fabs(q.z) * 0.3f) * 30, 0, 1)); }
        if (an == TOPO && q.x < -F.dietro - F.fianchi * 0.95f) return Mescola({ 196, 132, 124, 255 }, { 120, 74, 70, 255 }, Lim(0.5f + 0.5f * std::sin(q.x * 160), 0, 0.5f));
        if (an == TOPO && q.y < 0.045f) return Color{ 206, 146, 136, 255 };
        if (an == PANTERA) { float mc = std::sin(q.x * 44 + 2 * std::sin(q.z * 30)) * std::sin(q.y * 46 + q.z * 30); c = Mescola(c, se, Lim((mc - 0.45f) * 5, 0, 0.8f)); }
        return an == ORSO || an == CINGHIALE ? Mescola(c, scuro, q.y < h * 0.42f ? Lim((h * 0.42f - q.y) * 6, 0, 0.8f) : 0.0f) : c;
    };
    const float fine = an == TOPO ? 0.0105f : 0.0135f;
    Pelle& p = M.Nuova(scu::PELO, fine, 0.9f, 1.0f);
    // tronco
    p.Uovo(BAC, { -F.dietro + 0.01f, h, 0 }, { F.fianchi * 1.15f, F.fianchi, F.fianchi * 0.92f }, ma, 0.08f); p.Uovo(SCH, { (F.davanti - F.dietro) * 0.5f, h, 0 }, { (F.dietro + F.davanti) * 0.42f, F.vita, F.vita * 0.92f }, ma, 0.10f);
    p.Uovo(TOR, { F.davanti * 0.75f, h - 0.01f, 0 }, { F.petto * 1.20f, F.petto, F.petto * 0.86f }, ma, 0.09f, { 0, 0, 10 }); if (an == ORSO || an == CINGHIALE) p.Uovo(TOR, { F.davanti * 0.80f, h + F.petto * 0.62f, 0 }, { F.petto * 0.95f, F.petto * 0.48f, F.petto * 0.50f }, ma, 0.08f);
    // collo e testa
    p.Arto(COL, { F.davanti * 0.95f, h + F.petto * 0.25f, 0 }, { T.x - cr * 0.35f, T.y - cr * 0.15f, 0 }, F.colloR * 1.25f, F.colloR, ma, 0.07f);
    p.Uovo(TES, T, { cr * 1.10f, cr * 0.94f, cr * 0.98f }, ma, 0.03f); p.Arto(TES, { T.x + cr * 0.55f, T.y - cr * 0.15f - F.musoGiu * 0.2f, 0 }, { T.x + cr * 0.75f + F.muso, T.y - cr * 0.15f - F.musoGiu, 0 }, F.musoR * 1.35f, F.musoR * 0.86f, ma, 0.035f);
    p.Uovo(TES, { T.x + cr * 0.62f, T.y + cr * 0.34f, 0 }, { cr * 0.42f, cr * 0.26f, cr * 0.66f }, ma, 0.03f, { 0, 0, -28 });      // arcata delle sopracciglia
    // occhi: sulla superficie del cranio
    Vector3 d{ 0.80f, 0.20f, 0.52f }; float q0 = 1 / std::sqrt(d.x * d.x / (1.21f * cr * cr) + d.y * d.y / (0.8836f * cr * cr) + d.z * d.z / (0.9604f * cr * cr)); Vector3 oc{ T.x + d.x * q0, T.y + d.y * q0, d.z * q0 }; float ro = F.occhio;
    for (float z : { 1.0f, -1.0f }) p.Togli({ oc.x + ro * 0.6f, oc.y, oc.z * z + ro * 0.3f * z }, { ro * 1.3f, ro * 0.95f, ro * 1.2f }, 0.012f);
    for (int l = 0; l < 2; l++) {
        float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX; float g = F.zampa;
        p.Uovo(c, { A[l].x + 0.02f * s, h * 0.86f, zc * z }, { g * 1.65f, g * 2.1f, g * 0.95f }, ma, 0.05f, { 0, 0, 22 }); p.Arto(c, { A[l].x, A[l].y - 0.03f, A[l].z }, G[l], g * 1.25f, g * 0.80f, ma, 0.03f); p.Arto(c + 1, G[l], C[l], g * 0.84f, g * 0.46f, ma, 0.02f);
        Vector3 pi{ C[l].x + F.piede * 0.5f, F.piede * 0.30f, C[l].z }; p.Arto(c + 2, C[l], pi, g * 0.46f, g * 0.44f, ma, 0.014f); p.Uovo(c + 2, { pi.x + F.piede * 0.55f, pi.y * 0.95f, pi.z }, { F.piede * 1.02f, F.piede * 0.42f, F.piede * 0.60f }, ma, 0.014f);
        p.Uovo(b, { S[l].x - 0.01f, hd * 0.90f, S[l].z }, { g * 1.30f, g * 2.0f, g * 0.85f }, ma, 0.05f, { 0, 0, -16 }); p.Arto(b, { S[l].x, S[l].y - 0.03f, S[l].z }, E[l], g * 1.0f, g * 0.70f, ma, 0.025f); p.Arto(b + 1, E[l], Q[l], g * 0.70f, g * 0.44f, ma, 0.014f);
        Vector3 pb{ Q[l].x + F.piede * 0.35f, F.piede * 0.30f, Q[l].z }; p.Arto(b + 2, Q[l], pb, g * 0.44f, g * 0.44f, ma, 0.012f); p.Uovo(b + 2, { pb.x + F.piede * 0.45f, pb.y * 0.95f, pb.z }, { F.piede * 0.98f, F.piede * 0.42f, F.piede * 0.60f }, ma, 0.012f);
        for (int k = -1; k <= 1; k++) { p.Uovo(c + 2, { pi.x + F.piede * (1.35f - 0.15f * std::abs(k)), F.piede * 0.26f, pi.z + k * F.piede * 0.36f }, { F.piede * 0.38f, F.piede * 0.28f, F.piede * 0.21f }, ma, 0.005f); p.Uovo(b + 2, { pb.x + F.piede * (1.22f - 0.15f * std::abs(k)), F.piede * 0.26f, pb.z + k * F.piede * 0.36f }, { F.piede * 0.38f, F.piede * 0.28f, F.piede * 0.21f }, ma, 0.005f); }
    }
    for (int i = 0; i < 4; i++) { float u = i / 4.0f, v = (i + 1) / 4.0f; float ra = F.codaR + (F.codaPunta - F.codaR) * u, rb = F.codaR + (F.codaPunta - F.codaR) * v; if (an == LUPO) { ra *= 0.6f + 0.6f * std::sin(u * PI); rb *= 0.6f + 0.6f * std::sin(v * 2.6f); } p.Arto(K1 + i, kd[i], kd[i + 1], std::max(0.004f, ra), std::max(0.004f, rb), ma, 0.03f); }
    p.dipingi = dip;
    // il pelo vero
    Pelle& f = M.Nuova(scu::PELO, 0.024f, 0.95f, 1.0f); f.forme = p.forme; f.dipingi = dip; f.DaSolo();
    const float codaX = -F.dietro - F.fianchi * 0.95f; bool nuda = an == TOPO;
    Pelle::Aculei a{ (int)(4200 * F.folto), F.pelo, 0.0042f, { -1.0f, -0.45f, 0 }, 0.92f, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, nullptr, true };
    a.dove = [=](Vector3 q, Vector3) { return q.y < F.garretto + 0.03f || q.x > T.x + cr * 0.35f || (nuda && q.x < codaX) || (q.x > T.x - cr && q.y > T.y + cr * 0.2f) ? 0.0f : 1.0f; }; f.aculei.push_back(a);
    if (an == ORSO || an == LUPO || an == CINGHIALE) { a.quanti = 1500; a.lungo = F.pelo * 1.45f; a.raggio = 0.0055f; a.verso = { -1.0f, an == CINGHIALE ? 0.7f : -0.15f, 0 }; a.piega = 0.80f; a.dove = [=](Vector3 q, Vector3 n) { return q.x > -F.dietro && q.x < T.x - cr * 0.4f && n.y > 0.2f && std::fabs(q.z) < F.petto * 0.6f ? 1.0f : 0.0f; }; f.aculei.push_back(a); }
    // orecchie
    Pelle& o = M.Nuova(F.orecchie == 3 ? scu::PELLE : scu::PELO, 0.0085f, 0.9f, 0.8f); const float eo = F.orecchio; Color dentro{ 196, 136, 124, 255 };
    for (int l = 0; l < 2; l++) {
        float z = l ? -1.0f : 1.0f; int e = l ? ORS : ORD; Vector3 b = M.ossa[e].pos; Color co = F.orecchie == 3 ? Color{ 190, 134, 124, 255 } : an == CANE ? se : ma;
        if (F.orecchie == 0) { o.Uovo(e, { b.x, b.y + eo * 0.45f, b.z + eo * 0.25f * z }, { eo * 0.42f, eo * 0.85f, eo * 0.80f }, co, 0.012f, { 0, 0, 6 }); o.Togli({ b.x + eo * 0.42f, b.y + eo * 0.55f, b.z + eo * 0.25f * z }, { eo * 0.30f, eo * 0.55f, eo * 0.52f }, 0.01f); }
        if (F.orecchie == 1) { o.Arto(e, { b.x, b.y, b.z }, { b.x - 0.01f, b.y + eo, b.z + eo * 0.25f * z }, eo * 0.42f, 0.004f, co, 0.01f); o.Togli({ b.x + eo * 0.42f, b.y + eo * 0.42f, b.z + eo * 0.14f * z }, { eo * 0.30f, eo * 0.55f, eo * 0.25f }, 0.006f, { 12 * z, 0, 3 }); }
        if (F.orecchie == 2) { o.Uovo(e, { b.x - 0.004f, b.y - eo * 0.42f, b.z + eo * 0.36f * z }, { eo * 0.42f, eo * 0.72f, eo * 0.15f }, co, 0.02f, { -14 * z, 0, 10 }); o.Palla(e, b, eo * 0.24f, co, 0.03f); }
        if (F.orecchie == 3) { o.Uovo(e, { b.x, b.y + eo * 0.55f, b.z + eo * 0.35f * z }, { eo * 0.22f, eo * 0.95f, eo * 0.80f }, co, 0.012f, { 14 * z, -26 * z, 0 }); o.Togli({ b.x + eo * 0.26f, b.y + eo * 0.60f, b.z + eo * 0.42f * z }, { eo * 0.20f, eo * 0.70f, eo * 0.55f }, 0.006f, { 14 * z, -26 * z, 0 }); }
    }
    o.dipingi = [=](Vector3 q, Vector3 n, Color b) { return F.orecchie != 2 && n.x > 0.45f ? Mescola(b, dentro, 0.7f) : Mescola(b, scuro, F.orecchie == 1 ? Lim((q.y - T.y - cr * 1.1f) * 9, 0, 0.7f) : 0.15f); };
    // mandibola, naso, lingua, denti
    const float mx = T.x + cr * 0.75f + F.muso, my = T.y - cr * 0.15f - F.musoGiu;
    Pelle& j = M.Nuova(scu::PELO, 0.010f, 0.9f, 0.7f); j.Arto(MAN, { T.x + cr * 0.40f, T.y - cr * 0.55f, 0 }, { mx - F.musoR * 0.7f, my - F.musoR * 0.80f, 0 }, F.musoR * 0.95f, F.musoR * 0.48f, ma, 0.01f); j.dipingi = [=](Vector3 q, Vector3 n, Color b) { return an == ORSO || an == CANE || an == LUPO ? Mescola(b, an == CANE ? ma : se, 0.7f) : an == CINGHIALE ? scuro : Mescola(b, chiaro, 0.6f + 0.0f * n.x * q.x); };
    Pelle& u = M.Nuova(scu::UMIDO, 0.0070f, 0.15f, 0.4f); Color na = an == TOPO || an == GATTO ? Color{ 214, 128, 124, 255 } : an == CINGHIALE ? Color{ 128, 84, 78, 255 } : Color{ 20, 17, 18, 255 };
    u.Uovo(TES, { mx + F.musoR * 0.62f, my + F.musoR * 0.30f, 0 }, { F.musoR * (an == CINGHIALE ? 0.32f : 0.42f), F.musoR * (an == CINGHIALE ? 0.85f : 0.40f), F.musoR * (an == CINGHIALE ? 0.92f : 0.52f) }, na, 0.004f); if (an == CINGHIALE) for (float z : { 1.0f, -1.0f }) u.Togli({ mx + F.musoR * 0.95f, my + F.musoR * 0.3f, F.musoR * 0.36f * z }, { 0.016f, 0.016f, 0.011f }, 0.004f);
    u.Arto(MAN, { T.x + cr * 0.55f, T.y - cr * 0.45f, 0 }, { mx - F.musoR * 0.5f, my - F.musoR * 0.42f, 0 }, F.musoR * 0.40f, F.musoR * 0.26f, { 176, 70, 76, 255 }, 0.004f);
    Pelle& dn = M.Nuova(scu::CORNO, 0.0055f, 0.3f); Color av{ 244, 236, 214, 255 };
    for (float z : { 1.0f, -1.0f }) {
        if (an == TOPO) dn.Arto(TES, { mx + 0.006f, my - F.musoR * 0.5f, 0.005f * z }, { mx + 0.008f, my - F.musoR * 1.6f, 0.005f * z }, 0.0058f, 0.0040f, { 236, 206, 130, 255 }, 0.001f);
        else if (an == CINGHIALE) dn.Arto(MAN, { mx - 0.05f, my - F.musoR * 0.4f, F.musoR * 0.95f * z }, { mx - 0.01f, my + F.musoR * 1.30f, F.musoR * 1.35f * z }, 0.0145f, 0.0035f, av, 0.001f);
        else dn.Arto(TES, { mx - F.musoR * 0.1f, my - F.musoR * 0.40f, F.musoR * 0.50f * z }, { mx, my - F.musoR * (F.zanne ? 1.45f : 1.0f), F.musoR * 0.50f * z }, F.musoR * 0.20f, 0.0015f, av, 0.001f);
        if (F.zanne && an != CINGHIALE) dn.Arto(MAN, { mx - F.musoR * 0.7f, my - F.musoR * 0.65f, F.musoR * 0.40f * z }, { mx - F.musoR * 0.6f, my + F.musoR * 0.1f, F.musoR * 0.42f * z }, F.musoR * 0.16f, 0.0015f, av, 0.001f);
    }
    if (F.artigli) for (int l = 0; l < 2; l++) for (int k = -1; k <= 1; k++) { int c = l ? CSX : CDX, b = l ? BSX : BDX; float g = F.piede * (an == ORSO ? 0.75f : 0.35f); Vector3 x{ C[l].x + F.piede * 2.05f, F.piede * 0.24f, C[l].z + k * F.piede * 0.37f }, y{ Q[l].x + F.piede * 1.78f, F.piede * 0.24f, Q[l].z + k * F.piede * 0.37f }; dn.Arto(c + 2, x, { x.x + g, 0.004f, x.z }, 0.0080f, 0.0015f, { 46, 38, 34, 255 }, 0.001f); dn.Arto(b + 2, y, { y.x + g, 0.004f, y.z }, 0.0085f, 0.0015f, { 46, 38, 34, 255 }, 0.001f); }
    if (an == GATTO || an == TOPO || an == PANTERA) { Pelle& ba = M.Nuova(scu::CORNO, 0.0040f, 0.5f); for (float z : { 1.0f, -1.0f }) for (int k = 0; k < 3; k++) ba.Arto(TES, { mx + F.musoR * 0.1f, my + 0.004f * k, F.musoR * 0.8f * z }, { mx - 0.02f, my + 0.030f * (k - 1), (F.musoR * 0.8f + 0.085f) * z }, 0.0021f, 0.0008f, { 236, 230, 222, 255 }, 0.001f); }
    M.Occhi(TES, oc, ro, F.iride, an == GATTO || an == LUPO || an == PANTERA);
    Pelle& e = M.Nuova(scu::PELO, 0.0055f, 0.8f, 0.6f); for (float z : { 1.0f, -1.0f }) e.Palla(PAL, { oc.x, oc.y, oc.z * z }, ro * 1.17f, Mescola(ma, nero, 0.65f), 0.001f); e.Togli({ oc.x + ro * 1.4f, oc.y - ro * 0.25f, 0 }, { ro * 2.0f, ro * 0.98f, 0.4f }, 0.002f);
}

// =====================================================================================================
// L'UCCELLO: penne vere, una per una; in volo batte le ali e plana, a terra le chiude e saltella.
// =====================================================================================================
namespace uc { enum { COR, COL, TES, BEC, PAL, COD, A1, A2, A3, B1, B2, B3, ZD, PD, ZS, PS, TOT }; }
void ModellaUccello(Modello& M, Color pi, Color al, Color be) {
    using namespace uc; M.ossa.assign(TOT, { -1, { 0, 0, 0 } }); auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(COR, -1, 0, 0.34f); O(COL, COR, 0.12f, 0.42f); O(TES, COL, 0.19f, 0.50f); O(BEC, TES, 0.245f, 0.485f); O(PAL, TES, 0.23f, 0.52f); O(COD, COR, -0.17f, 0.32f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int a = l ? B1 : A1; O(a, COR, 0.07f, 0.40f, 0.075f * z); O(a + 1, a, 0.10f, 0.41f, 0.24f * z); O(a + 2, a + 1, 0.06f, 0.41f, 0.42f * z); O(l ? ZS : ZD, COR, -0.02f, 0.24f, 0.05f * z); O(l ? PS : PD, l ? ZS : ZD, 0.0f, 0.10f, 0.055f * z); }
    Color sc = Mescola(pi, BLACK, 0.4f), lu = Mescola(al, WHITE, 0.25f);
    auto dip = [=](Vector3 q, Vector3 n, Color b) { float r = Rumore(q); return Mescola(Mescola(b, sc, Lim(n.y * 0.4f + r * 0.2f, 0, 0.5f)), lu, Lim(-n.y * 0.4f + 0.12f * std::sin(q.x * 120 + q.y * 90), 0, 0.3f)); };
    Pelle& p = M.Nuova(scu::PELO, 0.0115f, 0.75f, 0.8f); p.Uovo(COR, { 0.0f, 0.345f, 0 }, { 0.185f, 0.098f, 0.090f }, pi, 0.05f, { 0, 0, 20 }); p.Uovo(COR, { 0.075f, 0.365f, 0 }, { 0.095f, 0.095f, 0.085f }, pi, 0.05f); p.Arto(COL, { 0.10f, 0.42f, 0 }, { 0.185f, 0.505f, 0 }, 0.066f, 0.050f, pi, 0.04f); p.Uovo(TES, { 0.20f, 0.518f, 0 }, { 0.062f, 0.052f, 0.049f }, pi, 0.02f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int a = l ? B1 : A1; p.Arto(a, M.ossa[a].pos, M.ossa[a + 1].pos, 0.036f, 0.024f, al, 0.03f); p.Arto(a + 1, M.ossa[a + 1].pos, M.ossa[a + 2].pos, 0.024f, 0.016f, al, 0.02f); p.Arto(a + 2, M.ossa[a + 2].pos, { 0.0f, 0.41f, 0.56f * z }, 0.016f, 0.006f, al, 0.02f); p.Uovo(l ? ZS : ZD, { -0.02f, 0.235f, 0.05f * z }, { 0.040f, 0.060f, 0.032f }, pi, 0.03f); }
    p.dipingi = dip;
    // le penne: lunghe lamine sovrapposte
    Pelle& f = M.Nuova(scu::PELO, 0.0085f, 0.6f, 0.6f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int a = l ? B1 : A1;
        for (int i = 0; i < 15; i++) { float u = i / 14.0f; int os = u < 0.33f ? a : u < 0.62f ? a + 1 : a + 2; float zz = 0.10f + 0.46f * u, L = u < 0.6f ? 0.19f : 0.19f + 0.10f * (u - 0.6f) / 0.4f, an = u < 0.55f ? 0 : (u - 0.55f) * 95; float cx = std::cos(an * DEG2RAD), sx = std::sin(an * DEG2RAD), x0 = 0.07f - (u > 0.62f ? (u - 0.62f) * 0.16f : 0);
            f.Uovo(os, { x0 - L * 0.5f * cx, 0.402f - 0.004f * (i % 2), (zz + L * 0.5f * sx) * z }, { L * 0.56f, 0.0068f, 0.0270f }, i % 2 ? al : Mescola(al, BLACK, 0.22f), 0.001f, { 0, an * z, 0 }); }
        for (int i = 0; i < 9; i++) { float u = i / 8.0f; int os = u < 0.45f ? a : a + 1; f.Uovo(os, { 0.035f, 0.414f, (0.10f + 0.34f * u) * z }, { 0.062f, 0.0075f, 0.022f }, Mescola(al, pi, 0.5f), 0.001f); } }
    for (int i = -3; i <= 3; i++) f.Uovo(COD, { -0.27f, 0.300f - 0.003f * std::abs(i), i * 0.020f }, { 0.115f, 0.0070f, 0.019f }, i % 2 ? al : Mescola(al, BLACK, 0.2f), 0.001f, { 0, (float)(i * 7), 10 });
    f.dipingi = dip;
    Pelle& b = M.Nuova(scu::CORNO, 0.0060f, 0.3f); b.Arto(TES, { 0.245f, 0.515f, 0 }, { 0.330f, 0.497f, 0 }, 0.0225f, 0.0055f, be, 0.004f); b.Arto(TES, { 0.322f, 0.500f, 0 }, { 0.337f, 0.480f, 0 }, 0.0075f, 0.002f, be, 0.008f); b.Arto(BEC, { 0.240f, 0.492f, 0 }, { 0.318f, 0.485f, 0 }, 0.0140f, 0.0040f, Mescola(be, BLACK, 0.2f), 0.004f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int c = l ? ZS : ZD; b.Arto(c, { -0.02f, 0.20f, 0.05f * z }, { 0.0f, 0.10f, 0.055f * z }, 0.0120f, 0.0085f, be, 0.004f); b.Arto(c + 1, { 0.0f, 0.10f, 0.055f * z }, { 0.0f, 0.016f, 0.055f * z }, 0.0090f, 0.0085f, be, 0.004f); for (int k = -1; k <= 1; k++) b.Arto(c + 1, { 0.0f, 0.014f, 0.055f * z }, { 0.060f, 0.008f, (0.055f + k * 0.026f) * z }, 0.0090f, 0.003f, be, 0.004f); b.Arto(c + 1, { 0, 0.014f, 0.055f * z }, { -0.035f, 0.008f, 0.055f * z }, 0.008f, 0.003f, be, 0.004f); }
    M.Occhi(TES, { 0.2300f, 0.5290f, 0.0385f }, 0.0125f, { 230, 170, 40, 255 }, false);
    Pelle& e = M.Nuova(scu::PELLE, 0.0050f, 0.7f); for (float z : { 1.0f, -1.0f }) e.Palla(PAL, { 0.2296f, 0.5294f, 0.0382f * z }, 0.0146f, sc, 0.001f); e.Togli({ 0.245f, 0.527f, 0 }, { 0.026f, 0.0125f, 0.3f }, 0.002f);
}
class Uccello : public Vivo {
public:
    Uccello(std::shared_ptr<Modello> mo, float s) : M(mo) { scala = s; lunghezzaPasso = 0.5f; giro = 34; pupilla = 0.9f; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { -0.02f, 0.40f }; a.mezzo = 0.72f; }
    void Anima(float dt) override {
        using namespace uc; auto& R = posa.rot; auto& S = posa.sposta; volo += ((m.aTerra ? 0.0f : 1.0f) - volo) * std::min(1.0f, dt * 9); bat += dt * (m.vel.y < 40 ? 15.0f : 5.0f);
        float w = volo, k = Lim(corsa * 1.5f, 0, 1) * (1 - w), f = passo * TAU, b = std::sin(bat), pl = Lim(m.vel.y / 300, 0, 0.7f);
        S[COR].y = w * (-0.035f * b) + k * 0.05f * std::fabs(std::sin(f)); R[COR].z = w * (-14 + 10 * Lim(-m.vel.y / 400, -1, 1)) + (1 - w) * 6 * std::sin(f) * k; S[COD].x = 0;
        R[COL].z = -R[COR].z * 0.6f + (1 - w) * 5 * std::sin(t * 3.1f); R[TES].z = -R[COR].z * 0.4f - 6 * w; R[TES].y = (1 - w) * 26 * std::sin(t * 1.3f) * std::sin(t * 0.7f);
        for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int a = l ? B1 : A1; float s1 = (48 * b * (1 - pl) + 12) * w, s2 = (34 * std::sin(bat - 0.9f) * (1 - pl) - 4) * w, s3 = 24 * std::sin(bat - 1.5f) * (1 - pl) * w;
            R[a] = { -s1 * z + (1 - w) * 6 * z, (1 - w) * -80 * z + w * 6 * std::cos(bat) * z, 0 }; R[a + 1] = { -s2 * z, (1 - w) * 6 * z, (1 - w) * 62 }; R[a + 2] = { -s3 * z, (1 - w) * -8 * z, 0 };
            int c = l ? ZS : ZD; float q = f + l * PI; R[c].z = w * 70 + k * 28 * std::sin(q); R[c + 1].z = -w * 30 - k * 34 * std::max(0.0f, std::cos(q)); S[c].y = 0; }
        R[COD].z = -8 * w * b * 0.4f + 5 * std::sin(t * 2) * (1 - w); float be = m.azione == ATTACCO ? 26 * std::sin(Lim(m.tAzione / 0.25f, 0, 1) * PI) : m.azione == RUGGITO || m.azione == COLPITO ? 24.0f : 3 + 3 * std::sin(t * 1.9f); R[BEC].z = -be; rolla = m.azione == COLPITO || m.azione == PRESO ? 26 * std::sin(m.tAzione * 9) : 0; R[PAL].z = -2 - 60 * chiusi;
    }
private:
    std::shared_ptr<Modello> M; float volo = 0, bat = 0;
};

// =====================================================================================================
// IL RAGNO: otto zampe pelose che camminano a gruppi, addome lucido con il disegno, otto occhi, cheliceri.
// =====================================================================================================
namespace ra { enum { COR, ADD, CHE, Z0, TOT = Z0 + 24 }; }
void ModellaRagno(Modello& M, Color co, Color se) {
    using namespace ra; M.ossa.assign(TOT, { -1, { 0, 0, 0 } }); M.ossa[COR] = { -1, { 0.08f, 0.26f, 0 } }; M.ossa[ADD] = { COR, { -0.04f, 0.27f, 0 } }; M.ossa[CHE] = { COR, { 0.20f, 0.25f, 0 } };
    Color sc = Mescola(co, BLACK, 0.5f), pe = Mescola(co, { 210, 180, 140, 255 }, 0.35f); Pelle& z = M.Nuova(scu::PELO, 0.0085f, 0.7f, 0.8f);
    for (int i = 0; i < 8; i++) { int l = i / 4, k = i % 4; float zz = l ? -1.0f : 1.0f, an = (62 - 41 * k) * DEG2RAD; Vector3 d{ std::sin(an), 0, std::cos(an) * zz }; Vector3 a{ 0.09f + 0.08f * std::sin(an), 0.25f, 0.075f * zz }, b{ a.x + d.x * 0.22f, 0.44f, a.z + d.z * 0.20f }, c{ a.x + d.x * 0.42f, 0.17f, a.z + d.z * 0.36f }, e{ a.x + d.x * 0.52f, 0.006f, a.z + d.z * 0.44f };
        int o = Z0 + i * 3; M.ossa[o] = { COR, a }; M.ossa[o + 1] = { o, b }; M.ossa[o + 2] = { o + 1, c }; z.Arto(o, a, b, 0.024f, 0.022f, co, 0.010f); z.Arto(o + 1, b, c, 0.021f, 0.013f, co, 0.008f); z.Arto(o + 2, c, e, 0.013f, 0.0045f, sc, 0.006f); }
    z.dipingi = [=](Vector3 q, Vector3, Color b) { return Mescola(b, se, Lim((std::sin(q.y * 62) - 0.55f) * 3, 0, 0.55f)); };
    z.aculei.push_back({ 2600, 0.026f, 0.0024f, { 0, -1, 0 }, 0.45f, { 0, 0, 0, 0 }, pe, [](Vector3, Vector3) { return 1.0f; } });
    Pelle& p = M.Nuova(scu::PELO, 0.011f, 0.5f, 0.9f); p.Uovo(COR, { 0.105f, 0.265f, 0 }, { 0.115f, 0.070f, 0.095f }, co, 0.03f); p.Uovo(ADD, { -0.20f, 0.325f, 0 }, { 0.195f, 0.150f, 0.155f }, co, 0.012f, { 0, 0, -12 }); p.Arto(CHE, { 0.195f, 0.255f, 0.030f }, { 0.235f, 0.195f, 0.026f }, 0.030f, 0.021f, sc, 0.012f); p.Arto(CHE, { 0.195f, 0.255f, -0.030f }, { 0.235f, 0.195f, -0.026f }, 0.030f, 0.021f, sc, 0.012f);
    p.dipingi = [=](Vector3 q, Vector3 n, Color b) { Color c = Mescola(b, sc, Lim(-n.y * 0.6f + 0.2f * Rumore(q), 0, 0.6f)); if (q.x < -0.03f) { float u = (q.x + 0.20f) / 0.19f, w = 0.055f + 0.030f * std::sin(u * 14); c = Mescola(c, se, Lim((w * (1 - u * u) - std::fabs(q.z)) * 90, 0, 1) * Lim(n.y * 4, 0, 1)); } return c; };
    p.aculei.push_back({ 2400, 0.030f, 0.0028f, { -0.8f, 0.2f, 0 }, 0.5f, { 0, 0, 0, 0 }, pe, [](Vector3, Vector3) { return 1.0f; } });
    Pelle& e = M.Nuova(scu::UMIDO, 0.0055f, 0.05f, 0.3f); for (float s : { 1.0f, -1.0f }) { e.Palla(COR, { 0.196f, 0.302f, 0.022f * s }, 0.0175f, { 12, 8, 10, 255 }, 0.001f); e.Palla(COR, { 0.178f, 0.312f, 0.050f * s }, 0.0125f, { 12, 8, 10, 255 }, 0.001f); e.Palla(COR, { 0.150f, 0.328f, 0.026f * s }, 0.0105f, { 12, 8, 10, 255 }, 0.001f); e.Palla(COR, { 0.140f, 0.322f, 0.058f * s }, 0.0100f, { 12, 8, 10, 255 }, 0.001f); }
    Pelle& d = M.Nuova(scu::CORNO, 0.0055f, 0.2f); for (float s : { 1.0f, -1.0f }) d.Arto(CHE, { 0.238f, 0.190f, 0.026f * s }, { 0.226f, 0.135f, 0.010f * s }, 0.0125f, 0.002f, { 40, 14, 12, 255 }, 0.002f);
}
class Ragno : public Vivo {
public:
    Ragno(std::shared_ptr<Modello> mo, float s) : M(mo) { scala = s; lunghezzaPasso = 0.34f; giro = 38; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { 0, 0.26f }; a.mezzo = 0.76f; a.inclina = 16; }
    void Anima(float) override {
        using namespace ra; auto& R = posa.rot; float k = Lim(corsa * 2, 0, 1), f = passo * TAU, w = aria; posa.sposta[COR].y = 0.010f * std::sin(t * 2.6f) + 0.012f * std::sin(f * 2) * k - (m.azione == CARICA ? 0.07f : 0); R[COR].z = m.azione == ATTACCO || m.azione == RUGGITO ? 22 * std::sin(Lim(m.tAzione / 0.3f, 0, 1) * PI * 0.5f) : 0; R[ADD].z = 5 * std::sin(t * 1.7f); posa.scala[ADD] = { 1, 1 + 0.02f * std::sin(t * 3), 1 + 0.02f * std::sin(t * 3) };
        for (int i = 0; i < 8; i++) { int l = i / 4, q = i % 4; float z = l ? -1.0f : 1.0f, ph = f + ((q + l) % 2 ? PI : 0) + q * 0.35f; int o = Z0 + i * 3; float su = std::max(0.0f, std::cos(ph)) * k; bool alza = (m.azione == ATTACCO || m.azione == RUGGITO || m.azione == FESTA) && q == 0;
            R[o] = { -(16 * su + 14 * w + (alza ? 46 + 10 * std::sin(m.tAzione * 14 + l) : 0)) * z, 24 * std::sin(ph) * k * z * -1.0f, alza ? 20.0f : 0.0f }; R[o + 1] = { (18 * su + 26 * w) * z, 0, 0 }; if (m.azione == COLPITO || m.azione == STORDITO) R[o + 1].x = (60 + 10 * std::sin(m.tAzione * 20 + i)) * z; }
        R[CHE].z = 8 * std::sin(t * 5) - (m.azione == ATTACCO ? 26 : 0); rolla = m.azione == STORDITO || m.azione == COLPITO ? 180 * Lim(m.tAzione / 0.3f, 0, 1) : 0;
    }
private:
    std::shared_ptr<Modello> M;
};

// =====================================================================================================
// IL SERPENTE: sedici vertebre, squame, collo alzato che ondeggia, lingua biforcuta; striscia davvero a onde.
// =====================================================================================================
namespace se_ { enum { N = 18, MAN = N, LIN, PAL, TOT };
    // le vertebre: 0 = testa ... 6 collo, 7 = la base (radice), poi il corpo. Le ossa vanno numerate dai genitori ai figli.
    inline int V(int i) { return i == 7 ? 0 : i < 7 ? 7 - i : i; } }
void ModellaSerpente(Modello& M, Color dor, Color pan, Color seg) {
    using namespace se_; M.ossa.assign(TOT, { -1, { 0, 0, 0 } }); Vector3 q[N + 1]; auto R = [](float u) { return 0.050f * std::pow(std::sin(std::min(1.0f, 0.12f + u * 1.0f) * PI * 0.62f + 0.12f), 0.8f) * (u > 0.55f ? 1 - 0.92f * (u - 0.55f) / 0.45f : 1); };
    // dalla testa (0) alla coda: il collo sale a S, poi il corpo a terra
    for (int i = 0; i <= N; i++) { float u = i / (float)N; float x, y; if (i <= 6) { float v = i / 6.0f; x = 0.34f - 0.15f * std::sin(v * PI) * 1.0f - 0.10f * v; y = 0.40f - 0.355f * v * v * (3 - 2 * v); } else { x = 0.24f - 0.088f * (i - 6); y = R(u) * 0.95f; } q[i] = { x, y, 0 }; }
    for (int i = 0; i < N; i++) M.ossa[V(i)] = { i == 7 ? -1 : i < 7 ? V(i + 1) : V(i - 1), q[i] };
    M.ossa[MAN] = { V(0), { 0.335f, 0.385f, 0 } }; M.ossa[LIN] = { V(0), { 0.43f, 0.385f, 0 } }; M.ossa[PAL] = { V(0), { 0.385f, 0.425f, 0 } };
    Pelle& p = M.Nuova(scu::SQUAME, 0.0100f, 0.35f, 0.55f); for (int i = 0; i < N; i++) p.Arto(V(i < 7 ? std::max(0, i == 0 ? 0 : i + 1) : i), q[i], q[i + 1], i == 0 ? 0.034f : R(i / (float)N), std::max(0.005f, R((i + 1) / (float)N)), dor, 0.03f);
    p.Uovo(V(0), { 0.370f, 0.408f, 0 }, { 0.068f, 0.034f, 0.046f }, dor, 0.02f, { 0, 0, -6 }); p.Uovo(V(0), { 0.425f, 0.400f, 0 }, { 0.040f, 0.022f, 0.030f }, dor, 0.02f, { 0, 0, -8 }); for (float z : { 1.0f, -1.0f }) p.Uovo(V(0), { 0.388f, 0.428f, 0.026f * z }, { 0.028f, 0.013f, 0.013f }, dor, 0.012f, { 0, 0, -8 });
    p.dipingi = [=](Vector3 a, Vector3 n, Color b) { float v = n.y; if (a.x > 0.20f && a.y > 0.09f) v = -n.x * 0.9f + n.y * 0.4f; if (a.x > 0.32f) v = n.y + 0.4f; Color c = Mescola(pan, b, Lim((v + 0.50f) * 4, 0, 1)); float di = std::sin(a.x * 52 + (a.x > 0.18f ? a.y * 40 : 0)); return Mescola(c, seg, Lim((di - 0.15f - std::fabs(n.z) * 0.6f) * 5, 0, 1) * Lim((v - 0.1f) * 5, 0, 1)); };
    Pelle& j = M.Nuova(scu::SQUAME, 0.0085f, 0.4f, 0.4f); j.Uovo(MAN, { 0.395f, 0.376f, 0 }, { 0.060f, 0.013f, 0.034f }, pan, 0.01f, { 0, 0, -4 });
    Pelle& l = M.Nuova(scu::UMIDO, 0.0040f, 0.2f, 0.3f); l.Arto(LIN, { 0.40f, 0.385f, 0 }, { 0.52f, 0.385f, 0 }, 0.0050f, 0.0042f, { 190, 30, 44, 255 }, 0.002f); for (float z : { 1.0f, -1.0f }) l.Arto(LIN, { 0.518f, 0.385f, 0 }, { 0.560f, 0.392f, 0.020f * z }, 0.0040f, 0.0014f, { 190, 30, 44, 255 }, 0.002f);
    Pelle& d = M.Nuova(scu::CORNO, 0.0040f, 0.2f); for (float z : { 1.0f, -1.0f }) d.Arto(V(0), { 0.438f, 0.388f, 0.014f * z }, { 0.434f, 0.352f, 0.014f * z }, 0.0052f, 0.001f, { 248, 244, 228, 255 }, 0.001f);
    M.Occhi(V(0), { 0.4050f, 0.4170f, 0.0315f }, 0.0125f, { 236, 180, 30, 255 }, true); Pelle& e = M.Nuova(scu::SQUAME, 0.0050f, 0.5f, 0.3f); for (float z : { 1.0f, -1.0f }) e.Palla(PAL, { 0.4046f, 0.4176f, 0.0312f * z }, 0.0145f, Mescola(dor, BLACK, 0.3f), 0.001f); e.Togli({ 0.420f, 0.413f, 0 }, { 0.026f, 0.0125f, 0.3f }, 0.002f);
}
class Serpente : public Vivo {
public:
    Serpente(std::shared_ptr<Modello> mo, float s) : M(mo) { scala = s; lunghezzaPasso = 0.55f; giro = 24; pupilla = 0.3f; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { -0.13f, 0.28f }; a.mezzo = 0.74f; a.inclina = 17; }
    void Anima(float) override {
        using namespace se_; auto& R = posa.rot; float k = 0.35f + 0.65f * Lim(corsa * 2, 0, 1), f = passo * TAU + t * 0.7f * (1 - k); float at = m.azione == ATTACCO ? std::sin(Lim(m.tAzione / 0.30f, 0, 1) * PI) : 0, ca = m.azione == CARICA ? Lim(m.tAzione / 0.3f, 0, 1) : 0;
        for (int i = 7; i < N; i++) R[V(i)] = { 0, (i == 7 ? 10.0f : 34.0f) * k * std::cos(f + (i - 7) * 0.95f) * (i == 7 ? 1 : 1.0f), 0 };
        for (int i = 6; i >= 0; i--) { float u = (6 - i) / 6.0f; R[V(i)].z = 3.0f * std::sin(t * 1.9f + i * 0.5f) - 13 * at + 9 * ca * (i > 2 ? 1.0f : -1.6f); R[V(i)].y = -R[V(7)].y / 7 + 4 * std::sin(t * 1.3f + i * 0.6f) * u; }
        R[V(0)].z += 62 * at * 0.8f - 0; float li = std::max(0.0f, std::sin(t * 2.3f)) > 0.6f ? 1.0f : 0.05f; posa.scala[LIN] = { li, 1, 1 }; R[LIN].z = 14 * std::sin(t * 32); R[MAN].z = -(at * 44 + (m.azione == RUGGITO || m.azione == CARICA ? 34 : 0) + 2); R[PAL].z = -2 - 50 * chiusi - 12 * m.ira; rolla = m.azione == COLPITO ? 16 * std::sin(m.tAzione * 14) : 0;
    }
private:
    std::shared_ptr<Modello> M;
};
template <class C> std::unique_ptr<Vivo> Fa(const std::string& n, float s, const std::function<void(Modello&)>& f) { return std::unique_ptr<Vivo>(new C(Condiviso(n, f), s)); }

// =====================================================================================================
// LA FOCA: pelo raso e bagnato a macchie, pinne, baffi, occhioni scuri e una sciarpa di lana. Avanza a balzi sulla pancia.
// =====================================================================================================
namespace fo { enum { COR, DIE, COD, PET, COL, TES, MAN, PAL, PD, PD2, PS, PS2, TOT }; }
void ModellaFoca(Modello& M, Color ma, Color sci) {
    using namespace fo; M.ossa.assign(TOT, { -1, { 0, 0, 0 } }); auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(COR, -1, 0, 0.17f); O(DIE, COR, -0.18f, 0.14f); O(COD, DIE, -0.40f, 0.075f); O(PET, COR, 0.12f, 0.20f); O(COL, PET, 0.20f, 0.33f); O(TES, COL, 0.235f, 0.46f); O(MAN, TES, 0.27f, 0.445f); O(PAL, TES, 0.30f, 0.51f);
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; O(l ? PS : PD, PET, 0.13f, 0.13f, 0.125f * z); O(l ? PS2 : PD2, l ? PS : PD, 0.17f, 0.045f, 0.20f * z); }
    const Color scuro = Mescola(ma, { 40, 44, 54, 255 }, 0.62f), chiaro = Mescola(ma, { 250, 246, 236, 255 }, 0.62f);
    auto dip = [=](Vector3 q, Vector3 n, Color) {
        float r = Rumore(q), mc = std::sin(q.x * 31 + 2.2f * std::sin(q.z * 27 + q.y * 9)) * std::sin(q.y * 33 + 2 * std::sin(q.x * 21) + q.z * 24);
        Color c = Mescola(ma, scuro, Lim(n.y * 0.45f + 0.05f + r * 0.05f, 0, 0.42f)); c = Mescola(c, scuro, Lim((mc - 0.52f) * 5, 0, 0.75f) * Lim(n.y + 0.55f, 0, 1)); c = Mescola(c, chiaro, Lim((-n.y - 0.10f) * 1.6f, 0, 0.9f));
        if (q.x > 0.20f && q.y > 0.40f) c = Mescola(c, chiaro, Lim((0.475f - q.y) * 24, 0, 0.7f)); return c;
    };
    Pelle& p = M.Nuova(scu::PELO, 0.0130f, 0.42f, 0.9f);
    p.Uovo(COR, { -0.02f, 0.165f, 0 }, { 0.250f, 0.160f, 0.168f }, ma, 0.10f, { 0, 0, 5 }); p.Uovo(PET, { 0.13f, 0.215f, 0 }, { 0.140f, 0.170f, 0.150f }, ma, 0.10f, { 0, 0, -12 });
    p.Arto(DIE, { -0.18f, 0.135f, 0 }, { -0.42f, 0.065f, 0 }, 0.118f, 0.042f, ma, 0.08f); p.Arto(COL, { 0.165f, 0.29f, 0 }, { 0.235f, 0.45f, 0 }, 0.122f, 0.096f, ma, 0.08f);
    p.Uovo(TES, { 0.250f, 0.500f, 0 }, { 0.115f, 0.104f, 0.108f }, ma, 0.03f); p.Uovo(TES, { 0.345f, 0.472f, 0.026f }, { 0.050f, 0.038f, 0.038f }, ma, 0.022f); p.Uovo(TES, { 0.345f, 0.472f, -0.026f }, { 0.050f, 0.038f, 0.038f }, ma, 0.022f);
    p.Uovo(TES, { 0.315f, 0.548f, 0 }, { 0.050f, 0.026f, 0.080f }, ma, 0.03f, { 0, 0, -30 });
    for (float z : { 1.0f, -1.0f }) p.Togli({ 0.342f, 0.520f, 0.066f * z }, { 0.026f, 0.020f, 0.022f }, 0.014f);
    // pinne davanti (con le dita) e di dietro
    for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int a = l ? PS : PD;
        p.Arto(a, { 0.12f, 0.14f, 0.115f * z }, { 0.165f, 0.050f, 0.195f * z }, 0.046f, 0.032f, ma, 0.03f);
        for (int k = 0; k < 5; k++) p.Arto(a + 1, { 0.150f + 0.010f * k, 0.040f, 0.195f * z }, { 0.115f + 0.050f * k, 0.013f, (0.300f - 0.010f * std::abs(k - 1)) * z }, 0.019f, 0.010f, ma, 0.020f);
        for (int k = 0; k < 4; k++) p.Arto(COD, { -0.405f, 0.062f, 0.018f * z }, { -0.535f + 0.012f * k, 0.040f + 0.010f * k, (0.030f + 0.034f * k) * z }, 0.022f, 0.009f, ma, 0.018f); }
    p.dipingi = dip;
    Pelle& j = M.Nuova(scu::PELO, 0.0085f, 0.45f, 0.7f); j.Uovo(MAN, { 0.325f, 0.438f, 0 }, { 0.044f, 0.020f, 0.036f }, chiaro, 0.01f); j.dipingi = [=](Vector3, Vector3, Color b) { return b; };
    Pelle& u = M.Nuova(scu::UMIDO, 0.0062f, 0.10f, 0.4f); u.Uovo(TES, { 0.388f, 0.497f, 0 }, { 0.018f, 0.015f, 0.024f }, { 26, 22, 24, 255 }, 0.003f); u.Uovo(MAN, { 0.335f, 0.449f, 0 }, { 0.034f, 0.007f, 0.022f }, { 186, 84, 92, 255 }, 0.003f);
    Pelle& b = M.Nuova(scu::CORNO, 0.0040f, 0.4f); for (float z : { 1.0f, -1.0f }) for (int k = 0; k < 5; k++) b.Arto(TES, { 0.362f + 0.004f * (k % 2), 0.486f - 0.008f * k, 0.052f * z }, { 0.345f - 0.006f * k, 0.500f - 0.024f * k, 0.150f * z }, 0.0024f, 0.0008f, { 240, 236, 226, 255 }, 0.001f);
    for (float z : { 1.0f, -1.0f }) u.Palla(TES, { 0.3290f, 0.5200f, 0.0650f * z }, 0.0245f, { 18, 13, 14, 255 }, 0.001f);      // occhi tutti neri e lucidi, come le foche vere
    Pelle& e = M.Nuova(scu::PELO, 0.0055f, 0.6f, 0.6f); for (float z : { 1.0f, -1.0f }) e.Palla(PAL, { 0.3275f, 0.5205f, 0.0645f * z }, 0.0268f, scuro, 0.001f); e.Togli({ 0.354f, 0.517f, 0 }, { 0.042f, 0.0245f, 0.4f }, 0.002f);
    // la sciarpa: due giri di lana e un capo che pende con la frangia
    Pelle& w = M.Nuova(scu::PELO, 0.0080f, 0.95f, 1.1f); const Color s2 = Mescola(sci, WHITE, 0.55f);
    for (int g = 0; g < 2; g++) for (int i = 0; i < 16; i++) { float a = i * TAU / 16, c = (i + 1) * TAU / 16, R = 0.128f - 0.012f * g, y = 0.335f + 0.042f * g, xx = 0.183f + 0.020f * g; w.Arto(COL, { xx + R * std::cos(a), y - 0.035f * std::cos(a), R * std::sin(a) }, { xx + R * std::cos(c), y - 0.035f * std::cos(c), R * std::sin(c) }, 0.030f, 0.030f, sci, 0.010f); }
    for (int i = 0; i < 4; i++) w.Uovo(COL, { 0.285f + 0.006f * i, 0.285f - 0.040f * i, 0.062f + 0.004f * i }, { 0.016f, 0.030f, 0.036f }, sci, 0.008f, { 0, 0, 6 }); for (int i = -2; i <= 2; i++) w.Arto(COL, { 0.306f, 0.142f, 0.075f + i * 0.013f }, { 0.308f, 0.105f, 0.076f + i * 0.015f }, 0.0055f, 0.003f, s2, 0.002f);
    w.dipingi = [=](Vector3 q, Vector3, Color c) { float ma2 = std::sin(q.y * 260 + 2 * std::sin(q.x * 200 + q.z * 200)); c = Mescola(c, BLACK, Lim(-ma2 * 0.22f, 0, 0.22f)); return q.y < 0.255f && std::sin(q.y * 78) > 0.35f ? s2 : c; };
}
class Foca : public Vivo {
public:
    Foca(std::shared_ptr<Modello> mo, float s) : M(mo) { scala = s; lunghezzaPasso = 0.42f; giro = 32; pupilla = 1.25f; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { -0.05f, 0.31f }; a.mezzo = 0.62f; a.inclina = 9; }
    void Anima(float) override {
        using namespace fo; auto& R = posa.rot; auto& S = posa.sposta; float k = Lim(corsa * 1.6f, 0, 1), f = passo * TAU, on = std::sin(f), att = m.azione == ATTACCO ? std::sin(Lim(m.tAzione / 0.3f, 0, 1) * PI) : 0, ko = m.azione == STORDITO || m.azione == COLPITO ? 1.0f : 0, fe = m.azione == FESTA ? 1.0f : 0;
        S[COR] = { 0.05f * att, k * 0.045f * std::max(0.0f, on) + 0.05f * fe * std::fabs(std::sin(m.tAzione * 9)), 0 }; R[COR].z = k * 7 * std::cos(f) + 14 * fe - 5 * att; posa.scala[COR] = { 1, 1 + 0.018f * std::sin(t * 2.4f), 1 + 0.018f * std::sin(t * 2.4f) };
        R[PET].z = -k * 10 * std::cos(f - 0.6f) + 3 * std::sin(t * 2.0f) + 8 * fe; R[COL].z = k * 8 * std::cos(f - 1.1f) - 26 * att - 30 * ko + 3 * std::sin(t * 1.6f); R[TES].z = -R[COL].z * 0.5f + 12 * fe; R[TES].y = (1 - k) * 16 * std::sin(t * 0.9f); R[TES].x = ko * 16 * std::sin(m.tAzione * 7);
        R[DIE].z = -k * 14 * std::cos(f - 1.6f) - 6 * fe; R[COD].z = 12 * std::sin(t * 2.2f) + k * 30 * std::cos(f - 2.4f); R[COD].y = 9 * std::sin(t * 1.7f);
        for (int l = 0; l < 2; l++) { float z = l ? -1.0f : 1.0f; int a = l ? PS : PD; R[a] = { (k * 20 * std::max(0.0f, on) + fe * (45 + 25 * std::sin(m.tAzione * 18)) + 14 * aria) * -z, 0, k * 34 * std::cos(f) + 62 * att }; R[a + 1] = { -k * 14 * on * z, 0, k * 12 * std::cos(f - 0.7f) + 20 * att }; }
        R[MAN].z = m.azione == RUGGITO || fe > 0 ? -22.0f : ko > 0 ? -12.0f : -2 - 2 * std::sin(t * 2.4f); R[PAL].z = -2 - 58 * std::max(chiusi, ko * 0.75f);
    }
private:
    std::shared_ptr<Modello> M;
};
}  // namespace
std::unique_ptr<Vivo> CreaAnimale(int q, Color ma, Color se, float s) {
    const Forma F = FormaDi(q); auto M = Condiviso("animale" + std::to_string(q) + Chiave(ma) + Chiave(se), [&](Modello& M) { ModellaAnimale(M, q, ma, se); });
    return SuQuattroZampe(M, s, F.passo, q == ORSO, F.h + F.colloY + F.petto * 0.25f + F.cranio + F.orecchio, std::max(F.dietro + F.fianchi + F.coda * 0.8f, F.davanti + F.colloX + F.cranio + F.muso) * 1.05f);
}
std::unique_ptr<Vivo> CreaUccello(Color p, Color a, Color b, float s) { return Fa<Uccello>("uccello" + Chiave(p) + Chiave(a) + Chiave(b), s, [&](Modello& M) { ModellaUccello(M, p, a, b); }); }
std::unique_ptr<Vivo> CreaRagno(Color c, Color g, float s) { return Fa<Ragno>("ragno" + Chiave(c) + Chiave(g), s, [&](Modello& M) { ModellaRagno(M, c, g); }); }
std::unique_ptr<Vivo> CreaFoca(Color c, Color sc, float s) { return Fa<Foca>("foca" + Chiave(c) + Chiave(sc), s, [&](Modello& M) { ModellaFoca(M, c, sc); }); }
std::unique_ptr<Vivo> CreaSerpente(Color d, Color p, Color g, float s) { return Fa<Serpente>("serpente" + Chiave(d) + Chiave(p) + Chiave(g), s, [&](Modello& M) { ModellaSerpente(M, d, p, g); }); }
}  // namespace bestie
