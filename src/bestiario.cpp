// BESTIARIO: la parte comune delle creature e il drago (vedi bestiario.h).
#include "bestiario_interni.h"
#include <future>

namespace bestie {

std::map<std::string, std::shared_ptr<Modello>>& Archivio() { static std::map<std::string, std::shared_ptr<Modello>> a; return a; }
static std::map<std::string, std::future<std::shared_ptr<Modello>>>& InArrivo() { static std::map<std::string, std::future<std::shared_ptr<Modello>>> a; return a; }
void InAnticipo(const std::string& nome, const std::function<void(Modello&)>& f) {
    if (Archivio().count(nome) || InArrivo().count(nome)) return;
    InArrivo()[nome] = std::async(std::launch::async, [f]() { auto m = std::make_shared<Modello>(); f(*m); m->Calcola(); return m; });
}
std::shared_ptr<Modello> Ritira(const std::string& nome) { auto it = InArrivo().find(nome); if (it == InArrivo().end()) return nullptr; auto m = it->second.get(); InArrivo().erase(it); return m; }
void Congeda() { InArrivo().clear(); for (auto& m : Archivio()) m.second->Libera(); Archivio().clear(); scu::ChiudiScultura(); }

void Vivo::Aggiorna(float dt, const Moto& mo) {
    if (dt <= 0) return;
    if (nuovo) { m = mo; giraM.x = mo.verso > 0 ? 0.0f : 1.0f; giraM.v = 0; eraATerra = mo.aTerra; nuovo = false; seme = (unsigned)(mo.pos.x * 31 + mo.pos.y * 17) + 99; tBatti = Caso(0.5f, 3); t = Caso(0, 5); }
    m = mo;
    t += dt;
    float vx = mo.vel.x / scala, vy = -mo.vel.y / scala;      // in unita' del modello, y in alto
    // passi legati allo spazio percorso: i piedi non scivolano
    float prima = passo;
    if (mo.aTerra) passo += std::fabs(vx) * dt / lunghezzaPasso;
    toccato = mo.aTerra && std::fabs(vx) > 0.3f && std::floor(passo * 2) != std::floor(prima * 2);
    corsa += ((mo.aTerra ? Lim(std::fabs(vx) / 3.2f, 0, 1) : 0.0f) - corsa) * std::min(1.0f, dt * 12);
    aria += ((mo.aTerra ? 0.0f : 1.0f) - aria) * std::min(1.0f, dt * 14);
    tAria = mo.aTerra ? 0 : tAria + dt;
    if (mo.aTerra && !eraATerra) schiaccio.v -= 5.5f;         // atterraggio
    if (!mo.aTerra && eraATerra && vy > 1) schiaccio.v += 3.5f;   // stacco
    eraATerra = mo.aTerra;
    schiaccio.Segui(0, dt, 260, 17);
    piega.Segui(vx * mo.verso, dt, 90, 13);
    salita.Segui(vy, dt, 120, 16);
    giraM.Segui(mo.verso > 0 ? 0.0f : 1.0f, dt, 190, 24);     // si gira passando di fronte a chi guarda
    // sguardo
    Vector2 g{ 0, 0 };
    if (mo.haBersaglio) { float dx = (mo.bersaglio.x - mo.pos.x) * mo.verso, dy = mo.pos.y - scala * 0.9f - mo.bersaglio.y, l = std::max(1.0f, std::hypot(dx, dy)); g = { Lim(dx / l, -0.6f, 1), dy / l }; }
    else g = { 0.3f * std::sin(t * 0.7f), 0.25f * std::sin(t * 0.53f + 1) };
    testaX.Segui(g.x, dt, 60, 13); testaY.Segui(g.y, dt, 60, 13);
    sguardo = { Lim(g.x, -1, 1), Lim(g.y, -1, 1) };
    // battito di ciglia
    tBatti -= dt; if (tBatti < 0) tBatti = Caso(1.6f, 5.0f);
    float cl = tBatti < 0.16f ? 1 - std::fabs(tBatti - 0.08f) / 0.08f : 0;
    if (mo.azione == COLPITO || mo.azione == STORDITO) cl = 0.75f + 0.25f * std::sin(t * 9);
    chiusi += (cl - chiusi) * std::min(1.0f, dt * 40);
    posa.Azzera((int)Mod().ossa.size());
    Anima(dt);
}
scu::Attore Vivo::Attore() const {
    scu::Attore a;
    a.modello = &Mod(); a.posa = posa; a.unita = scala;
    a.giro = giro + giraM.x * (180 - 2 * giro);
    a.rolla = rolla * (giraM.x > 0.5f ? -1.0f : 1.0f);
    float s = Lim(schiaccio.x, -0.28f, 0.28f);
    a.schiaccia = { 1 - s * 0.55f, 1 + s };
    a.sguardo = sguardo; a.pupilla = pupilla;
    a.tinta = Color{ 255, 60, 30, 255 }; a.mischia = m.ira * (0.16f + 0.1f * std::sin(t * 9));
    Riquadro(a);
    return a;
}

// =====================================================================================================
// IL DRAGO: cucciolo di drago su due zampe, collo e coda lunghi, ali di pelle, corna, squame.
// =====================================================================================================
namespace {
enum { BAC, TOR, COL1, COL2, TES, MAN, CO1, CO2, CO3, CO4, CO5, CO6, CDX, SDX, PDX, CSX, SSX, PSX, BDX, ADX, BSX, ASX,
       A0D, A1D, F1D, F2D, F3D, A0S, A1S, F1S, F2S, F3S, PAL, TOTD };

Color Mix(Color a, Color b, float k) { k = Lim(k, 0, 1); return Color{ (unsigned char)(a.r + (b.r - a.r) * k), (unsigned char)(a.g + (b.g - a.g) * k), (unsigned char)(a.b + (b.b - a.b) * k), 255 }; }

void ModellaDrago(Modello& M, const ColoriDrago& C, int corp) {
    M.ossa.assign(TOTD, { -1, { 0, 0, 0 } });
    auto O = [&](int i, int p, float x, float y, float z = 0) { M.ossa[i] = { p, { x, y, z } }; };
    O(BAC, -1, -0.02f, 0.50f); O(TOR, BAC, 0.08f, 0.64f); O(COL1, TOR, 0.17f, 0.80f); O(COL2, COL1, 0.21f, 0.92f); O(TES, COL2, 0.24f, 1.03f); O(MAN, TES, 0.27f, 1.00f);
    const float cx[6] = { -0.14f, -0.28f, -0.43f, -0.58f, -0.73f, -0.88f }, cy[6] = { 0.43f, 0.345f, 0.275f, 0.225f, 0.195f, 0.185f };
    for (int i = 0; i < 6; i++) O(CO1 + i, i ? CO1 + i - 1 : BAC, cx[i], cy[i]);
    for (int l = 0; l < 2; l++) {
        float z = l ? -1.0f : 1.0f; int c = l ? CSX : CDX, b = l ? BSX : BDX, a = l ? A0S : A0D;
        O(c, BAC, -0.02f, 0.46f, 0.115f * z); O(c + 1, c, 0.11f, 0.285f, 0.135f * z); O(c + 2, c + 1, -0.03f, 0.125f, 0.135f * z);
        O(b, TOR, 0.17f, 0.685f, 0.125f * z); O(b + 1, b, 0.135f, 0.555f, 0.165f * z);
        O(a, TOR, 0.02f, 0.785f, 0.075f * z); O(a + 1, a, -0.10f, 1.02f, 0.20f * z);
        O(a + 2, a + 1, -0.10f, 1.02f, 0.20f * z); O(a + 3, a + 1, -0.10f, 1.02f, 0.20f * z); O(a + 4, a + 1, -0.10f, 1.02f, 0.20f * z);
    }
    O(PAL, TES, 0.372f, 1.095f);
    ColoriDrago c = C;
    float ps = 0.0175f;
    auto pittura = [c](Vector3 p, Vector3 n, Color) {
        // dorso scuro con strisce, fianchi vivi, pancia chiara a placche
        float su = n.y * 0.75f + 0.25f - std::max(0.0f, n.x) * 0.55f;
        if (p.x > 0.22f && p.y > 0.93f) su = n.y * 0.9f + 0.22f;                       // muso
        float onda = std::sin(p.x * 21 + p.y * 13 + 1.7f * std::sin(p.z * 14 + p.y * 9));
        float mac = std::max(0.0f, onda - 0.25f) * std::max(0.0f, su + 0.15f) * 1.5f;
        Color b = Mix(c.fianco, c.dorso, su * 1.3f + 0.15f);
        b = Mix(b, c.macchie, mac * 0.85f);
        float pa = 0;
        if (p.x < -0.1f) pa = Lim((-n.y - 0.45f) * 3, 0, 1);                            // sotto la coda
        else if (p.y < 0.93f) pa = Lim((n.x * 0.95f - std::fabs(n.z) * 0.35f - n.y * 0.45f - 0.34f) * 4, 0, 1) * (p.y > 0.36f ? 1.0f : 0.0f) * (std::fabs(p.z) < 0.115f ? 1.0f : 0.0f);
        else pa = Lim((-n.y - 0.35f) * 3, 0, 1);
        float placca = 0.80f + 0.20f * Lim(std::fabs(std::sin((p.y - p.x * 0.5f) * 58)) * 2.2f, 0, 1);
        Color pc{ (unsigned char)(c.pancia.r * placca), (unsigned char)(c.pancia.g * placca * 0.97f), (unsigned char)(c.pancia.b * placca * 0.93f), 255 };
        return Mix(b, pc, pa);
    };
    Color B = C.fianco;
    {   // ---- il corpo: tutta la pelle con le squame ----
        Pelle& p = M.Nuova(scu::SQUAME, ps, 0.42f, 0.85f);
        float g = corp ? 1.12f : 1.0f;
        p.Uovo(BAC, { -0.03f, 0.50f, 0 }, { 0.150f * g, 0.135f * g, 0.120f * g }, B, 0.10f, { 0, 0, 40 });
        p.Uovo(TOR, { 0.075f, 0.655f, 0 }, { 0.150f * g, 0.165f * g, 0.130f * g }, B, 0.13f, { 0, 0, -25 });
        p.Uovo(BAC, { 0.045f, 0.55f, 0 }, { 0.125f * g, 0.15f * g, 0.118f * g }, B, 0.12f, { 0, 0, -15 });
        p.Arto(COL1, { 0.12f, 0.75f, 0 }, { 0.20f, 0.90f, 0 }, 0.098f, 0.074f, B, 0.10f);
        p.Arto(COL2, { 0.20f, 0.90f, 0 }, { 0.25f, 1.03f, 0 }, 0.074f, 0.070f, B, 0.06f);
        // testa: cranio, muso, zigomi, arcate
        p.Uovo(TES, { 0.285f, 1.065f, 0 }, { 0.115f, 0.090f, 0.092f }, B, 0.06f, { 0, 0, -12 });
        p.Arto(TES, { 0.33f, 1.055f, 0 }, { 0.535f, 1.018f, 0 }, 0.075f, 0.043f, B, 0.06f);
        p.Uovo(TES, { 0.53f, 1.025f, 0 }, { 0.052f, 0.036f, 0.050f }, B, 0.035f);
        for (float z : { 1.0f, -1.0f }) {
            p.Arto(TES, { 0.320f, 1.135f, 0.062f * z }, { 0.435f, 1.098f, 0.060f * z }, 0.026f, 0.015f, B, 0.03f);      // arcata dell'occhio
            p.Palla(TES, { 0.565f, 1.047f, 0.027f * z }, 0.017f, B, 0.02f);                                             // narici
            p.Togli({ 0.582f, 1.050f, 0.031f * z }, { 0.011f, 0.007f, 0.008f }, 0.008f);
            p.Uovo(TES, { 0.27f, 1.01f, 0.062f * z }, { 0.060f, 0.052f, 0.036f }, B, 0.05f);                             // guancia
            p.Togli({ 0.375f, 1.088f, 0.092f * z }, { 0.042f, 0.036f, 0.030f }, 0.014f);                                 // orbita
        }
        // coda
        for (int i = 0; i < 6; i++) {
            float x1 = i < 5 ? cx[i + 1] : -1.03f, y1 = i < 5 ? cy[i + 1] : 0.195f;
            static const float r[7] = { 0.108f, 0.082f, 0.061f, 0.046f, 0.034f, 0.024f, 0.011f };
            p.Arto(CO1 + i, { cx[i], cy[i], 0 }, { x1, y1, 0 }, r[i] * g, r[i + 1] * g, B, i ? 0.03f : 0.09f);
        }
        for (int l = 0; l < 2; l++) {
            float z = l ? -1.0f : 1.0f; int cc = l ? CSX : CDX, b = l ? BSX : BDX;
            // coscia robusta, stinco, piede con tre dita
            p.Uovo(cc, { 0.035f, 0.405f, 0.122f * z }, { 0.128f, 0.082f, 0.068f }, B, 0.06f, { 0, 0, -56 });
            p.Arto(cc, { 0.05f, 0.36f, 0.13f * z }, { 0.105f, 0.29f, 0.135f * z }, 0.062f, 0.045f, B, 0.05f);
            p.Arto(cc + 1, { 0.105f, 0.29f, 0.135f * z }, { -0.025f, 0.13f, 0.135f * z }, 0.047f, 0.028f, B, 0.03f);
            p.Uovo(cc + 1, { 0.055f, 0.235f, 0.135f * z }, { 0.062f, 0.036f, 0.036f }, B, 0.03f, { 0, 0, 50 });
            p.Arto(cc + 2, { -0.03f, 0.125f, 0.135f * z }, { 0.035f, 0.036f, 0.137f * z }, 0.028f, 0.033f, B, 0.03f);
            for (int d = -1; d <= 1; d++) p.Arto(cc + 2, { 0.03f, 0.034f, (0.137f + d * 0.018f) * z }, { 0.135f - std::abs(d) * 0.02f, 0.020f, (0.140f + d * 0.042f) * z }, 0.026f, 0.017f, B, 0.014f);
            // braccio
            p.Arto(b, { 0.155f, 0.70f, 0.112f * z }, { 0.135f, 0.555f, 0.165f * z }, 0.048f, 0.030f, B, 0.05f);
            p.Arto(b + 1, { 0.135f, 0.555f, 0.165f * z }, { 0.245f, 0.485f, 0.150f * z }, 0.030f, 0.021f, B, 0.02f);
            for (int d = -1; d <= 1; d++) p.Arto(b + 1, { 0.245f, 0.485f, 0.150f * z }, { 0.292f, 0.462f + d * 0.018f, (0.150f + d * 0.018f) * z }, 0.018f, 0.0105f, B, 0.012f);
            // braccio dell'ala
            int a = l ? A0S : A0D;
            p.Arto(a, { 0.02f, 0.765f, 0.065f * z }, { -0.10f, 1.02f, 0.20f * z }, 0.032f, 0.015f, B, 0.04f);
        }
        p.dipingi = pittura;
    }
    {   // ---- mandibola ----
        Pelle& p = M.Nuova(scu::SQUAME, 0.014f, 0.42f, 0.8f);
        p.Arto(MAN, { 0.255f, 0.995f, 0 }, { 0.505f, 0.968f, 0 }, 0.050f, 0.026f, B, 0.02f);
        for (float z : { 1.0f, -1.0f }) p.Arto(MAN, { 0.265f, 1.00f, 0.040f * z }, { 0.50f, 0.972f, 0.022f * z }, 0.030f, 0.017f, B, 0.025f);
        p.Togli({ 0.42f, 1.012f, 0 }, { 0.14f, 0.026f, 0.030f }, 0.01f);
        p.dipingi = pittura;
    }
    {   // ---- lingua e palato ----
        Pelle& p = M.Nuova(scu::UMIDO, 0.014f, 0.2f, 1.6f);
        Color r{ 200, 74, 78, 255 };
        p.Arto(MAN, { 0.31f, 0.992f, 0 }, { 0.47f, 0.985f, 0 }, 0.024f, 0.013f, r, 0.01f);
    }
    {   // ---- corna, spine, artigli, denti ----
        Pelle& p = M.Nuova(scu::CORNO, 0.0125f, 0.35f);
        Color k = C.corna, s = Mix(C.corna, C.macchie, 0.45f);
        for (int l = 0; l < 2; l++) {
            float z = l ? -1.0f : 1.0f; int cc = l ? CSX : CDX, b = l ? BSX : BDX;
            p.Arto(TES, { 0.235f, 1.125f, 0.055f * z }, { 0.150f, 1.205f, 0.082f * z }, 0.024f, 0.015f, k, 0.004f);
            p.Arto(TES, { 0.150f, 1.205f, 0.082f * z }, { 0.045f, 1.245f, 0.095f * z }, 0.015f, 0.002f, k, 0.012f);
            p.Arto(TES, { 0.225f, 1.035f, 0.082f * z }, { 0.140f, 1.055f, 0.118f * z }, 0.016f, 0.002f, s, 0.002f);
            p.Arto(TES, { 0.235f, 0.995f, 0.080f * z }, { 0.165f, 0.985f, 0.110f * z }, 0.013f, 0.002f, s, 0.002f);
            for (int d = -1; d <= 1; d++) {
                p.Arto(cc + 2, { 0.140f - std::abs(d) * 0.02f, 0.026f, (0.140f + d * 0.044f) * z }, { 0.186f - std::abs(d) * 0.02f, 0.008f, (0.142f + d * 0.050f) * z }, 0.0125f, 0.002f, s, 0.001f);
                p.Arto(b + 1, { 0.290f, 0.463f + d * 0.018f, (0.150f + d * 0.018f) * z }, { 0.322f, 0.440f + d * 0.018f, (0.150f + d * 0.020f) * z }, 0.0095f, 0.0015f, s, 0.001f);
            }
            for (int d = 0; d < 5; d++) p.Arto(TES, { 0.385f + d * 0.036f, 0.985f, (0.046f - d * 0.004f) * z }, { 0.389f + d * 0.036f, 0.958f - (d == 3 ? 0.012f : 0.0f), (0.047f - d * 0.004f) * z }, 0.0075f, 0.0015f, { 246, 240, 222, 255 }, 0.001f);
        }
        // cresta sul collo, sulla schiena e sulla coda
        struct S { int o; float x, y, dx, dy, r; };
        const S q[] = { { TES, 0.205f, 1.115f, -0.055f, 0.050f, 0.020f }, { COL2, 0.150f, 1.02f, -0.070f, 0.040f, 0.021f }, { COL2, 0.118f, 0.935f, -0.075f, 0.036f, 0.023f }, { COL1, 0.075f, 0.85f, -0.075f, 0.045f, 0.024f },
                        { TOR, 0.005f, 0.785f, -0.065f, 0.060f, 0.025f }, { TOR, -0.055f, 0.70f, -0.070f, 0.055f, 0.025f }, { BAC, -0.115f, 0.605f, -0.065f, 0.055f, 0.024f }, { CO1, -0.18f, 0.505f, -0.052f, 0.055f, 0.022f },
                        { CO1, -0.255f, 0.435f, -0.046f, 0.050f, 0.020f }, { CO2, -0.34f, 0.372f, -0.042f, 0.046f, 0.018f }, { CO3, -0.44f, 0.315f, -0.038f, 0.040f, 0.016f }, { CO4, -0.55f, 0.272f, -0.034f, 0.035f, 0.014f },
                        { CO5, -0.67f, 0.236f, -0.030f, 0.030f, 0.012f }, { CO5, -0.79f, 0.215f, -0.026f, 0.025f, 0.010f } };
        for (auto& e : q) p.Arto(e.o, { e.x, e.y, 0 }, { e.x + e.dx, e.y + e.dy, 0 }, e.r, 0.002f, s, 0.002f);
        // punta della coda a lancia
        p.Arto(CO6, { -1.02f, 0.196f, 0 }, { -1.13f, 0.215f, 0 }, 0.020f, 0.002f, s, 0.004f);
        for (float z : { 1.0f, -1.0f }) p.Arto(CO6, { -1.02f, 0.196f, 0 }, { -1.075f, 0.205f + 0.055f * z, 0.012f * z }, 0.016f, 0.002f, s, 0.006f);
    }
    {   // ---- ali: dita e pelle ----
        Pelle& p = M.Nuova(scu::MEMBRANA, 0.02f, 0.5f);
        const float dx[3] = { -0.40f, -0.53f, -0.44f }, dy[3] = { 0.24f, -0.02f, -0.27f }, dz[3] = { 0.10f, 0.14f, 0.09f };
        for (int l = 0; l < 2; l++) {
            float z = l ? -1.0f : 1.0f; int a = l ? A0S : A0D;
            Vector3 w{ -0.10f, 1.02f, 0.20f * z };
            Pelle::Vela v; v.col = C.vela; v.vena = C.macchie; v.incavo = 0.24f;
            for (int f = 0; f < 3; f++) {
                Vector3 e{ w.x + dx[f], w.y + dy[f], w.z + dz[f] * z }, k = Vector3Lerp(w, e, 0.55f); k.y += 0.03f;
                p.Arto(a + 2 + f, w, k, 0.012f, 0.009f, C.fianco, 0.004f); p.Arto(a + 2 + f, k, e, 0.009f, 0.004f, C.fianco, 0.004f);
                v.dita.push_back({ w, k, e }); v.ossa.push_back({ a + 1, a + 2 + f, a + 2 + f });
            }
            Vector3 s{ 0.0f, 0.79f, 0.075f * z }, f{ -0.13f, 0.585f, 0.085f * z };
            v.dita.push_back({ w, Vector3Lerp(s, w, 0.35f), f }); v.ossa.push_back({ a + 1, a, BAC });
            p.vele.push_back(v);
        }
    }
    M.Occhi(TES, { 0.378f, 1.087f, 0.063f }, corp ? 0.030f : 0.037f, C.iride, true);
    {   // ---- palpebre ----
        Pelle& p = M.Nuova(scu::SQUAME, 0.011f, 0.5f, 0.5f);
        float r = corp ? 0.034f : 0.041f;
        for (float z : { 1.0f, -1.0f }) p.Palla(PAL, { 0.376f, 1.089f, 0.062f * z }, r, C.dorso, 0.001f);
        p.Togli({ 0.420f, 1.066f, 0 }, { 0.056f, 0.046f, 0.3f }, 0.004f);
    }
}

class Drago : public Vivo {
public:
    Drago(std::shared_ptr<Modello> mo, float s, int c) : M(mo), corp(c) { scala = s; lunghezzaPasso = 0.95f; giro = 27; pupilla = c ? 0.1f : 0.55f; }
    const Modello& Mod() const override { return *M; }
    void Riquadro(scu::Attore& a) const override { a.centro = { -0.12f, 0.62f }; a.mezzo = 1.12f; }
    void Anima(float dt) override {
        auto& R = posa.rot; auto& S = posa.sposta;
        float f = passo * TAU, k = corsa, w = aria, fermo = (1 - k) * (1 - w);
        float resp = std::sin(t * 2.3f);
        // ---- bacino: due rimbalzi per ciclo, busto piu' orizzontale in corsa ----
        S[BAC].y = -0.018f * k + 0.030f * k * std::cos(f * 2 + 0.6f) + 0.006f * resp * fermo;
        S[BAC].z = 0;
        R[BAC].z = -k * 17 - w * (8 - Lim(salita.x * 2.4f, -14, 16));
        R[BAC].y = k * 7 * std::sin(f); R[BAC].x = k * 3.5f * std::cos(f);
        R[TOR].z = k * 3 + 1.6f * resp * fermo + k * 3 * std::sin(f * 2);
        R[TOR].y = -k * 11 * std::sin(f); posa.scala[TOR] = { 1 + 0.012f * resp * fermo, 1 + 0.012f * resp * fermo, 1 + 0.022f * resp * fermo };
        // il collo tiene la testa ferma mentre il corpo balla
        float su = testaY.x * 16, av = -R[BAC].z - R[TOR].z;
        R[COL1].z = av * 0.35f + su * 0.3f + k * 6; R[COL2].z = av * 0.30f + su * 0.35f; R[TES].z = av * 0.35f + su * 0.45f - k * 5 - 2.0f * std::sin(f * 2 - 0.9f) * k;
        R[COL1].y = -R[TOR].y * 0.5f; R[TES].y = 7 * std::sin(t * 0.61f) * fermo; R[TES].x = 5 * std::sin(t * 0.43f + 2) * fermo;
        // ---- zampe: ciclo di corsa vero (appoggio, spinta, volo, ritorno) ----
        for (int l = 0; l < 2; l++) {
            int c = l ? CSX : CDX; float ph = passo + (l ? 0.5f : 0.0f); ph -= std::floor(ph);
            float ap = 0.46f;                                   // quanta parte del ciclo il piede sta a terra
            float px, py, ang;
            float amp = 0.235f;
            if (ph < ap) { float u = ph / ap; px = amp * (1 - 2 * u); py = 0; ang = -4 + 40 * std::pow(u, 3.0f) * -1; py = 0.045f * std::pow(u, 4.0f); }
            else { float u = (ph - ap) / (1 - ap), e = u * u * (3 - 2 * u); px = -amp + 2 * amp * e; py = 0.045f * (1 - u) + 0.20f * std::sin(PI * std::pow(u, 0.8f)); ang = -44 * (1 - e) - 26 * std::sin(PI * u) + 22 * std::sin(PI * u) * u * 2.0f; }
            Vector2 rip{ -0.03f, 0.125f };                      // caviglia a riposo
            Vector2 meta{ rip.x + (px + 0.03f) * k, rip.y + py * k };
            float fa = ang * k;
            // in aria: raccolte salendo, protese scendendo
            float sal = Lim(salita.x * 0.12f, -1, 1), dv = l ? 1.0f : -1.0f;
            Vector2 volo{ -0.02f + 0.06f * dv - 0.05f * sal, 0.125f + (sal > 0 ? 0.05f + 0.07f * (l ? 1.0f : 0.4f) : -0.02f + 0.03f * dv) };
            volo.x += 0.02f * std::sin(t * 11 + l * 2.5f); volo.y += 0.02f * std::cos(t * 11 + l * 2.5f);
            meta.x += (volo.x - meta.x) * w; meta.y += (volo.y - meta.y) * w; fa += ((sal > 0 ? -38.0f : -8.0f) - fa) * w;
            // a riposo sposta il peso
            meta.x += fermo * (l ? -0.03f : 0.03f);
            // porta la meta nello spazio del bacino (che si e' inclinato e alzato)
            Vector2 A{ M->ossa[c].pos.x, M->ossa[c].pos.y }, G{ M->ossa[c + 1].pos.x, M->ossa[c + 1].pos.y };
            Vector2 b{ M->ossa[BAC].pos.x, M->ossa[BAC].pos.y };
            float an = -R[BAC].z * DEG2RAD, dx = meta.x - b.x, dy = meta.y - b.y - S[BAC].y;
            Vector2 mt{ b.x + dx * std::cos(an) - dy * std::sin(an), b.y + dx * std::sin(an) + dy * std::cos(an) };
            float r1, r2; scu::Gamba(A, G, rip, mt, 1, r1, r2);
            R[c].z = r1; R[c + 1].z = r2; R[c + 2].z = fa - r1 - r2 - R[BAC].z;
            R[c].x = -R[BAC].x;
        }
        // ---- braccia ----
        for (int l = 0; l < 2; l++) {
            int b = l ? BSX : BDX; float sw = std::sin(f + (l ? 0.0f : PI));
            R[b].z = 8 + k * (26 * sw - 12) + fermo * 4 * std::sin(t * 2.3f + l) + w * (38 + 12 * std::sin(t * 13 + l * 2)); R[b + 1].z = 6 + k * (18 + 14 * sw) + w * 22;
            R[b].x = (l ? 1 : -1) * (w * 24.0f + 3);
        }
        // ---- coda: un'onda che parte dal bacino e arriva in punta, con peso ----
        coda1.Segui(-piega.x * 1.6f - salita.x * 3.2f, dt, 70, 9); coda2.Segui(coda1.x, dt, 60, 8);
        for (int i = 0; i < 6; i++) {
            float rit = i * 0.62f, a = i < 3 ? coda1.x : coda2.x;
            R[CO1 + i].z = (i == 0 ? k * 15 + 4 : 0) + k * (3 + i) * std::sin(f * 2 - rit) + fermo * (1.5f + i * 0.9f) * std::sin(t * 1.5f - rit) + Lim(a * (0.5f + i * 0.16f), -17, 17) + (i > 3 ? 4.0f : 0.0f);
            R[CO1 + i].y = k * (4 + 2.2f * i) * std::sin(f - rit) + fermo * (5 + 2.4f * i) * std::sin(t * 1.15f - rit * 0.9f);
        }
        // ---- ali: chiuse sul dorso a riposo, si aprono e battono in volo ----
        float batte = w > 0.05f ? std::sin(t * (salita.x > 0 ? 23.0f : 15.0f)) : 0;
        apre.Segui(m.azione == FESTA || m.azione == RUGGITO ? 1.0f : std::max(w, k * 0.16f), dt, 130, 15);
        float ap = Lim(apre.x, 0, 1.2f), ch = 1 - ap;
        for (int l = 0; l < 2; l++) {
            int a = l ? A0S : A0D; float z = l ? -1.0f : 1.0f;
            R[a].z = 30 * ch + 2 * resp * fermo + 5 * k * std::sin(f * 2 + 1) - 10 * ap; R[a].x = z * (-14 * ch + ap * (26 + 34 * batte));
            R[a + 1].z = 20 * ch; R[a + 1].x = z * ap * 16 * std::sin(t * 23 - 0.9f) * w;
            R[a + 2].z = 62 * ch - 10 * ap; R[a + 3].z = 34 * ch; R[a + 4].z = 8 * ch + 6 * ap;
            for (int q = 2; q < 5; q++) R[a + q].x = z * (10 * ch + ap * 14 * batte);
        }
        // ---- bocca e azioni ----
        float bocca = 2 + 1.5f * std::max(0.0f, resp) * fermo + k * 5;
        rolla = 0;
        float ta = m.tAzione;
        if (m.azione == ATTACCO) {              // soffia: tira indietro il collo, gonfia il petto, scatta in avanti
            float car = Lim(ta / 0.07f, 0, 1), sc = Lim((ta - 0.05f) / 0.07f, 0, 1), fi = 1 - Lim((ta - 0.20f) / 0.16f, 0, 1);
            float tira = car * (1 - sc) * 20, spinge = sc * fi * 17;
            R[COL1].z += tira - spinge * 1.3f; R[COL2].z += tira * 0.8f - spinge * 0.8f; R[TES].z += -tira * 0.8f + spinge * 1.7f; bocca = 4 + 27 * sc * fi; S[COL1].x += 0.03f * spinge / 17;
            posa.scala[TOR].x += 0.07f * tira / 20; posa.scala[TOR].z += 0.07f * tira / 20;
            R[BDX].z -= spinge * 1.6f; R[BSX].z -= spinge * 1.6f;
        } else if (m.azione == COLPITO) {       // preso: si inarca, gira su se stesso e cade
            float g = Lim(ta / 0.25f, 0, 1);
            rolla = -g * 26 * std::sin(ta * 9) * std::exp(-ta * 0.8f) + (ta > 0.35f ? Lim((ta - 0.35f) * 3, 0, 1) * 78 : 0);
            R[COL1].z += 26 * g; R[COL2].z += 20 * g; R[TES].z += 16 * g; bocca = 26 * g;
            for (int c : { CDX, CSX }) { R[c].z += 30 * g * std::sin(ta * 16 + c); R[c + 1].z -= 22 * g; }
            for (int b : { BDX, BSX }) R[b].z += 60 * g + 20 * std::sin(ta * 18 + b);
        } else if (m.azione == FESTA) {         // esulta: petto in fuori, braccia al cielo, ruggito di gioia
            float q = std::fabs(std::sin(ta * 6));
            S[BAC].y += 0.0f; R[TOR].z += 10; R[COL1].z += 12; R[TES].z += 14; bocca = 14 + 12 * q; R[BDX].z = 118 + 22 * std::sin(ta * 12); R[BSX].z = 118 - 22 * std::sin(ta * 12); R[BDX + 1].z = 10; R[BSX + 1].z = 10;
            for (int l = 0; l < 2; l++) R[(l ? A0S : A0D)].x = (l ? -1 : 1) * (20 + 34 * std::sin(ta * 12));
        } else if (m.azione == SPAVENTO) { R[TES].z += 8; bocca = 16; R[BDX].z += 30; R[BSX].z += 30; }
        else if (m.azione == RUGGITO) { float g = std::sin(Lim(ta / 1.2f, 0, 1) * PI); R[COL1].z += 14 * g; R[TES].z += 8 * g; bocca = 34 * g; R[TES].y += 6 * std::sin(ta * 40) * g; }
        R[MAN].z = -bocca;
        R[PAL].z = -6 - 62 * chiusi - 12 * m.ira;
    }
private:
    std::shared_ptr<Modello> M; int corp; Molla coda1, coda2, apre;
};
}  // namespace

std::unique_ptr<Vivo> CreaDrago(const ColoriDrago& c, float scala, int corp) {
    auto mo = Condiviso("drago" + std::to_string(corp) + Chiave(c.dorso) + Chiave(c.fianco) + Chiave(c.pancia) + Chiave(c.vela), [&](Modello& M) { ModellaDrago(M, c, corp); });
    return std::unique_ptr<Vivo>(new Drago(mo, scala, corp));
}

}  // namespace bestie
