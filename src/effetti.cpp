// Motore degli effetti speciali realistici (vedi effetti.h).
#include "effetti_interni.h"
#include "rlgl.h"
#include "audio.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace {

enum TipoPt : unsigned char { P_NORMALE, P_GOCCIA, P_GRANDINE, P_ROCCIA, P_SCINTILLA, P_LAVA, P_NEVE, P_FIAMMA };

struct Pt {
    Vector2 pos{ 0, 0 }, vel{ 0, 0 };
    float vita = 0, durata = 1, dim0 = 4, dim1 = 4, rot = 0, vrot = 0, meta = 0.3f;
    Color c0{ 255, 255, 255, 255 }, c1{ 255, 255, 255, 255 }, c2{ 255, 255, 255, 0 };
    float grav = 0, attrito = 0, vento = 0, turb = 0, fase = 0, allunga = 0, aspetto = 1, gira = 0;
    unsigned char tex = T_GLOW, add = 0, strato = 1, tipo = P_NORMALE, rimbalzi = 0;
};

struct Seg { Vector2 a, b; float forza; };
struct Orb { Vector2 p{ 0, 0 }, v{ 0, 0 }; float ang = 0, h = 0, r = 0, vel = 0, dim = 0, fase = 0, vita = 0; int tex = T_FUMO0; Color c{ 255, 255, 255, 255 }; };
struct Impronta { Vector2 p; float t; };
struct BollaL { Vector2 p; float t, durata, r; };
struct Cristallo { Vector2 p; float h, ang, nato; };

float Lung(Vector2 v) { return std::sqrt(v.x * v.x + v.y * v.y); }
Color C(int r, int g, int b, int a = 255) { return Color{ (unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)Limita((float)a, 0, 255) }; }
Color Alfa(Color c, int a) { c.a = (unsigned char)Limita((float)a, 0, 255); return c; }
Color Scala(Color c, float k) { return C((int)Limita(c.r * k, 0, 255), (int)Limita(c.g * k, 0, 255), (int)Limita(c.b * k, 0, 255), c.a); }
float Liscio(float a, float b, float x) { float t = Limita((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
}

struct Ist {
    int id = 0, tipo = 0;
    std::string nome;
    Rectangle zona{ 0, 0, 64, 48 };
    ParamFx p;
    bool acceso = true, posato = false, finito = false, iniziato = false;
    float t = 0, durata = 0, acc = 0, acc2 = 0, acc3 = 0, acc4 = 0, prossimo = 0, progresso = 0, vol = 0;
    std::vector<Seg> segs;
    float tScarica = 0;
    Vector2 colpo{ 0, 0 };
    std::vector<std::vector<Vector2>> crepe;
    std::vector<Impronta> impronte;
    float passo = 0, tSchizzo = 0;
    Vector2 ultimo{ 0, 0 };
    bool eroeDentro = false;
    std::vector<Orb> orb;
    std::vector<BollaL> bolle;
    std::vector<Cristallo> cristalli;
    Vector2 Base() const { return { zona.x + zona.width / 2, zona.y + zona.height }; }
    Vector2 Centro() const { return { zona.x + zona.width / 2, zona.y + zona.height / 2 }; }
};

struct MotoreEffetti::Stato {
    std::vector<Pt> pt;
    std::vector<Ist> ist;
    int prossimoId = 1;
    VistaFx v;
    float tempo = 0;
    Rectangle vista{ 0, 0, VW, VH };
    // Colore della scena (si avvicina dolcemente all'obiettivo)
    Vector3 tinta{ 1, 1, 1 }, tintaOb{ 1, 1, 1 };
    float sat = 1, satOb = 1, contr = 1, contrOb = 1, luce = 1, luceOb = 1, vign = 0, vignOb = 0;
    struct Onda { Vector2 c; float r, vel, forza, t, durata; };
    std::vector<Onda> onde;
    std::vector<LuceFx> luci;
    float lampo = 0;
    Color coloreLampo = WHITE;
    float scossa = 0;
    float ventoScena = 0, nebbiaSchermo = 0;
    // telecamera del disegno (con la scossa)
    float camX = 0, camY = 0, zoom = 1;

    Pt* Nuova() {
        if (pt.size() >= 9000) return nullptr;
        pt.emplace_back();
        return &pt.back();
    }
};

namespace {
using Stato = MotoreEffetti::Stato;

int Quanti(float& acc, float rate, float dt) {
    acc += rate * dt;
    int n = (int)acc;
    acc -= n;
    return std::min(n, 400);
}

bool Solido(const Stato& s, float x, float y) { return s.v.solido && s.v.solido(x, y); }
// Il primo punto solido sotto (x, y): cerca a passi di 4 pixel fino a 'max'.
float TerraSotto(const Stato& s, float x, float y, float max) {
    if (!s.v.terreno) return 1e9f;
    return s.v.terreno(x, y) <= y + max ? s.v.terreno(x, y) : 1e9f;
}

float Vicinanza(const Stato& s, Rectangle z, float portata = 520) {
    float cx = s.vista.x + s.vista.width / 2, cy = s.vista.y + s.vista.height / 2;
    float dx = std::max({ z.x - cx, 0.0f, cx - (z.x + z.width) });
    float dy = std::max({ z.y - cy, 0.0f, cy - (z.y + z.height) });
    return Limita(1 - std::sqrt(dx * dx + dy * dy) / portata, 0, 1);
}
bool Visibile(const Stato& s, Rectangle z, float margine = 160) {
    return !(z.x > s.vista.x + s.vista.width + margine || z.x + z.width < s.vista.x - margine ||
             z.y > s.vista.y + s.vista.height + margine || z.y + z.height < s.vista.y - margine);
}
Color ColoreO(const ParamFx& p, Color naturale) { return p.colore.a ? p.colore : naturale; }

// --- Fulmini e archi: linea spezzata con rami (spostamento del punto medio) -----------------------------
void Saetta(std::vector<Seg>& out, Vector2 a, Vector2 b, float spost, int livello, float forza, int maxLiv = 2) {
    std::vector<Vector2> p = { a, b };
    float sp = spost;
    for (int it = 0; it < 6; it++) {
        std::vector<Vector2> q;
        for (size_t i = 0; i + 1 < p.size(); i++) {
            Vector2 m = { (p[i].x + p[i + 1].x) / 2, (p[i].y + p[i + 1].y) / 2 };
            Vector2 d = { p[i + 1].x - p[i].x, p[i + 1].y - p[i].y };
            float l = Lung(d) + 0.001f;
            Vector2 n = { -d.y / l, d.x / l };
            float k = Casuale(-1, 1) * sp;
            m.x += n.x * k; m.y += n.y * k;
            q.push_back(p[i]); q.push_back(m);
        }
        q.push_back(p.back());
        p.swap(q);
        sp *= 0.52f;
    }
    for (size_t i = 0; i + 1 < p.size(); i++) out.push_back({ p[i], p[i + 1], forza });
    if (livello >= maxLiv) return;
    float tot = Lung({ b.x - a.x, b.y - a.y });
    for (size_t i = 3; i + 4 < p.size(); i += 2) {
        if (Casuale(0, 1) > (livello == 0 ? 0.13f : 0.07f)) continue;
        Vector2 d = { p[i + 1].x - p[i].x, p[i + 1].y - p[i].y };
        float ang = std::atan2(d.y, d.x) + Casuale(0.35f, 0.9f) * (Casuale(0, 1) < 0.5f ? -1 : 1);
        float l = tot * Casuale(0.15f, 0.4f) * (1 - (float)i / p.size() * 0.5f);
        Saetta(out, p[i], { p[i].x + std::cos(ang) * l, p[i].y + std::sin(ang) * l }, l * 0.22f, livello + 1, forza * 0.45f, maxLiv);
    }
}
float LuceScarica(float t) {   // i colpi di ritorno di un fulmine: si riaccende due o tre volte
    float L = 0;
    const float colpi[] = { 0.0f, 0.085f, 0.18f, 0.31f };
    const float forze[] = { 1.0f, 0.75f, 0.9f, 0.45f };
    for (int k = 0; k < 4; k++) if (t >= colpi[k]) L = std::max(L, forze[k] * std::exp(-(t - colpi[k]) * 22));
    return L * Liscio(0.65f, 0.45f, t);
}

// --- Creatori di particelle -----------------------------------------------------------------------------
Pt* Fumo(Stato& s, Vector2 pos, Vector2 vel, float d0, float d1, float durata, Color c, int alfa, int strato = 1) {
    Pt* p = s.Nuova();
    if (!p) return nullptr;
    p->pos = pos; p->vel = vel; p->durata = durata * Casuale(0.8f, 1.2f);
    p->dim0 = d0; p->dim1 = d1; p->rot = Casuale(0, 360); p->vrot = Casuale(-40, 40);
    p->c0 = Alfa(c, 0); p->c1 = Alfa(c, alfa); p->c2 = Alfa(Scala(c, 1.15f), 0); p->meta = 0.2f;
    p->tex = (unsigned char)(T_FUMO0 + GetRandomValue(0, 3)); p->vento = 1; p->turb = 6; p->fase = Casuale(0, 6.28f);
    p->attrito = 0.6f; p->strato = (unsigned char)strato;
    return p;
}
Pt* Luccica(Stato& s, Vector2 pos, Vector2 vel, float dim, float durata, Color a, Color b, int tex = T_PUNTO) {
    Pt* p = s.Nuova();
    if (!p) return nullptr;
    p->pos = pos; p->vel = vel; p->durata = durata * Casuale(0.8f, 1.2f);
    p->dim0 = dim; p->dim1 = dim * 0.4f; p->c0 = a; p->c1 = b; p->c2 = Alfa(b, 0); p->meta = 0.3f;
    p->tex = (unsigned char)tex; p->add = 1;
    return p;
}
Pt* Scintilla(Stato& s, Vector2 pos, Vector2 vel, float durata, float grav, float dim = 1.2f) {
    Pt* p = s.Nuova();
    if (!p) return nullptr;
    p->pos = pos; p->vel = vel; p->durata = durata * Casuale(0.7f, 1.2f);
    p->dim0 = dim; p->dim1 = dim * 0.6f; p->c0 = C(255, 250, 215); p->c1 = C(255, 185, 70); p->c2 = C(220, 60, 15, 0); p->meta = 0.35f;
    p->tex = T_GOCCIA; p->add = 1; p->allunga = 0.028f; p->grav = grav; p->attrito = 0.4f; p->tipo = P_SCINTILLA;
    return p;
}
Pt* Roccia(Stato& s, Vector2 pos, Vector2 vel, float dim, Color c, float durata = 3) {
    Pt* p = s.Nuova();
    if (!p) return nullptr;
    p->pos = pos; p->vel = vel; p->durata = durata;
    p->dim0 = p->dim1 = dim; p->rot = Casuale(0, 360); p->vrot = Casuale(-360, 360);
    p->c0 = c; p->c1 = c; p->c2 = Alfa(c, 0); p->meta = 0.85f;
    p->tex = (unsigned char)(T_ROCCIA0 + GetRandomValue(0, 1)); p->grav = 520; p->tipo = P_ROCCIA;
    return p;
}
void Polverone(Stato& s, Vector2 pos, int n, float forza, Color c) {
    for (int i = 0; i < n; i++)
        Fumo(s, { pos.x + Casuale(-4, 4), pos.y - Casuale(0, 4) }, { Casuale(-1, 1) * Casuale(30, 90) * forza, -Casuale(5, 25) * forza },
             Casuale(5, 9) * forza, Casuale(18, 32) * forza, Casuale(1.0f, 1.8f), c, 150);
}
void Schizzi(Stato& s, Vector2 pos, int n, Color c, float forza = 1) {
    for (int i = 0; i < n; i++) {
        Pt* p = s.Nuova();
        if (!p) return;
        p->pos = pos; p->vel = { Casuale(-55, 55) * forza, -Casuale(40, 130) * forza }; p->durata = Casuale(0.25f, 0.5f);
        p->dim0 = Casuale(1.0f, 1.8f); p->dim1 = 0.8f; p->c0 = c; p->c1 = c; p->c2 = Alfa(c, 0); p->meta = 0.6f;
        p->tex = T_PUNTO; p->grav = 520;
    }
}
void Anello(Stato& s, Vector2 pos, float d0, float d1, float durata, Color c, float aspetto, bool additivo) {
    Pt* p = s.Nuova();
    if (!p) return;
    p->pos = pos; p->durata = durata; p->dim0 = d0; p->dim1 = d1; p->aspetto = aspetto;
    p->c0 = c; p->c1 = Alfa(c, c.a / 2); p->c2 = Alfa(c, 0); p->meta = 0.4f; p->tex = T_ANELLO; p->add = additivo;
}

// --- Gli effetti, uno per uno ----------------------------------------------------------------------------

void AggFuoco(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    float k = p.dimensione, w = std::max(6.0f, e.zona.width);
    int var = p.variante;
    if (var == 1) { k *= 0.55f; w = std::min(w, 10.0f * p.dimensione); }
    if (var == 2) { k *= 1.25f; }
    Vector2 b = e.Base();
    if (var == 1) b.y -= 0;   // la torcia sta dove la si posa
    if (!Visibile(s, e.zona, 200)) return;
    Color c1 = var == 3 ? ColoreO(p, C(70, 130, 255)) : ColoreO(p, C(245, 105, 22));
    Color c0 = var == 3 ? C(200, 235, 255) : C(255, 214, 110);
    Color c2 = var == 3 ? C(60, 20, 170, 0) : C(150, 22, 6, 0);
    int n = Quanti(e.acc, (34 + w * 1.4f) * p.intensita * (var == 2 ? 1.8f : 1), dt);
    for (int i = 0; i < n; i++) {
        Pt* q = s.Nuova();
        if (!q) break;
        float dx = Casuale(-0.5f, 0.5f) * w;
        float centro = 1 - std::fabs(dx) / (w * 0.5f + 0.01f);
        q->pos = { b.x + dx, b.y - Casuale(0, 3) * k };
        q->vel = { Casuale(-5, 5) - dx * 0.8f, -Casuale(30, 52) * k * p.velocita };
        q->durata = Casuale(0.45f, 0.8f) * std::sqrt(k) * (0.5f + 0.7f * centro) * (var == 2 ? 1.3f : 1);
        q->dim0 = Casuale(6, 10) * k * (0.75f + 0.4f * centro); q->dim1 = 1.5f * k; q->aspetto = 2.3f;
        q->c0 = Alfa(c0, 150); q->c1 = Alfa(c1, 130); q->c2 = c2; q->meta = 0.28f;
        q->tex = T_FIAMMA; q->add = 1; q->turb = 30 * k; q->fase = Casuale(0, 6.28f); q->grav = -45 * k; q->vento = 0.7f;
        q->attrito = 1.2f; q->tipo = P_FIAMMA;
    }
    // il nucleo caldo alla base delle fiamme
    int nc = Quanti(e.acc3, (18 + w * 0.8f) * p.intensita, dt);
    for (int i = 0; i < nc; i++) {
        Pt* q = s.Nuova();
        if (!q) break;
        q->pos = { b.x + Casuale(-0.3f, 0.3f) * w, b.y - Casuale(0, 2) * k };
        q->vel = { Casuale(-3, 3), -Casuale(14, 24) * k };
        q->durata = Casuale(0.2f, 0.35f); q->dim0 = Casuale(5, 8) * k; q->dim1 = 3 * k; q->aspetto = 1.5f;
        q->c0 = var == 3 ? C(230, 245, 255, 130) : C(255, 248, 215, 140); q->c1 = Alfa(c0, 100); q->c2 = Alfa(c1, 0); q->meta = 0.4f;
        q->tex = T_FIAMMA; q->add = 1; q->tipo = P_FIAMMA; q->grav = -20;
    }
    // fumo
    if (var != 3) {
        Color cf = var == 2 ? C(38, 34, 32) : C(82, 78, 74);
        int nf = Quanti(e.acc2, (var == 1 ? 3 : 9) * p.intensita * (0.6f + w / 40) * (var == 2 ? 2.2f : 1), dt);
        for (int i = 0; i < nf; i++)
            Fumo(s, { b.x + Casuale(-0.3f, 0.3f) * w, b.y - 22 * k }, { Casuale(-5, 5), -Casuale(16, 26) * k }, 6 * k, 34 * k * (var == 2 ? 1.5f : 1),
                 Casuale(2.4f, 3.8f), cf, var == 2 ? 170 : 105, 1);
    } else {
        int ns = Quanti(e.acc2, 14 * p.intensita, dt);
        for (int i = 0; i < ns; i++) Luccica(s, { b.x + Casuale(-0.5f, 0.5f) * w, b.y - Casuale(5, 20) * k }, { Casuale(-10, 10), -Casuale(20, 50) }, Casuale(1.5f, 2.5f), Casuale(0.6f, 1.2f), WHITE, c1, T_FIOCCO);
    }
    // braci
    int nb = Quanti(e.acc4, 5 * p.intensita * (0.6f + w / 30), dt);
    for (int i = 0; i < nb; i++) {
        Pt* q = Luccica(s, { b.x + Casuale(-0.4f, 0.4f) * w, b.y - Casuale(4, 14) * k }, { Casuale(-15, 15), -Casuale(40, 95) * k }, Casuale(1.2f, 2.2f), Casuale(1.0f, 2.0f), C(255, 215, 120), var == 3 ? c1 : C(255, 110, 25));
        if (q) { q->turb = 70; q->fase = Casuale(0, 6.28f); q->vento = 1; q->grav = -10; q->attrito = 0.8f; }
    }
    if (p.luce) {
        float f = 1 + 0.12f * std::sin(s.tempo * 13 + e.id) + 0.08f * std::sin(s.tempo * 29 + e.id * 2);
        s.luci.push_back({ { b.x, b.y - 10 * k }, (95 + w) * k * f * std::sqrt(p.intensita), var == 3 ? c1 : C(255, 160, 70), 1.0f });
    }
    if (p.suono) e.vol = Vicinanza(s, e.zona, 380) * std::min(1.0f, 0.4f + w / 60) * (var == 1 ? 0.5f : 1);
}

void DisFuocoBase(const Stato& s, const Ist& e) {
    const ParamFx& p = e.p;
    float k = p.dimensione * (p.variante == 1 ? 0.55f : 1), w = std::max(6.0f, e.zona.width);
    Vector2 b = e.Base();
    float f = 1 + 0.1f * std::sin(s.tempo * 11 + e.id) + 0.06f * std::sin(s.tempo * 27);
    Color c = p.variante == 3 ? ColoreO(p, C(80, 150, 255)) : ColoreO(p, C(255, 120, 30));
    const Texture2D& g = RisorseFx::Tex(T_GLOW);
    float d = (w * 2.2f + 40 * k) * f;
    DrawTexturePro(g, { 0, 0, (float)g.width, (float)g.height }, { b.x - d / 2, b.y - 12 * k - d / 2, d, d }, { 0, 0 }, 0, Alfa(c, (int)(45 * p.intensita)));
    float d2 = (w + 10 * k) * f;
    DrawTexturePro(g, { 0, 0, (float)g.width, (float)g.height }, { b.x - d2 / 2, b.y - 3 * k - d2 * 0.25f, d2, d2 * 0.5f }, { 0, 0 }, 0, Alfa(Mescola(c, C(255, 220, 120), 0.6f), (int)(90 * p.intensita)));
}

void AggEsplosione(Stato& s, Ist& e, float) {
    if (e.iniziato) return;
    e.iniziato = true;
    const ParamFx& p = e.p;
    float k = p.dimensione * (p.variante == 0 ? 0.6f : (p.variante == 1 ? 1.3f : 1.0f));
    Vector2 c = e.Centro();
    Color col = ColoreO(p, C(255, 140, 40));
    s.onde.push_back({ c, 4, 260 * k, 6 * std::min(1.5f, k), 0, 0.55f });
    for (int i = 0; i < (int)(46 * k * p.intensita); i++) {
        Pt* q = s.Nuova();
        if (!q) break;
        float a = Casuale(0, 6.28f), v = Casuale(15, 150) * k;
        q->pos = { c.x + std::cos(a) * 4 * k, c.y + std::sin(a) * 4 * k };
        q->vel = { std::cos(a) * v, std::sin(a) * v - 25 * k };
        q->durata = Casuale(0.45f, 0.95f); q->dim0 = Casuale(8, 14) * k; q->dim1 = Casuale(26, 40) * k;
        q->c0 = C(255, 250, 220, 255); q->c1 = Alfa(col, 230); q->c2 = C(80, 18, 8, 0); q->meta = 0.28f;
        q->tex = (unsigned char)(T_FUMO0 + GetRandomValue(0, 3)); q->add = 1; q->attrito = 3.2f; q->rot = Casuale(0, 360); q->vrot = Casuale(-90, 90); q->grav = -30;
    }
    int nf = (int)((p.variante == 2 ? 40 : 22) * k * p.intensita);
    for (int i = 0; i < nf; i++) {
        float a = Casuale(0, 6.28f), v = Casuale(15, 75) * k;
        Pt* q = Fumo(s, { c.x + std::cos(a) * 6 * k, c.y + std::sin(a) * 6 * k }, { std::cos(a) * v, std::sin(a) * v * 0.6f - 12 }, 14 * k, Casuale(45, 70) * k,
                     Casuale(2.5f, 4.5f) * (p.variante == 2 ? 1.4f : 1), p.variante == 2 ? C(25, 22, 20) : C(52, 47, 44), p.variante == 2 ? 230 : 190);
        if (q) { q->attrito = 2.2f; q->grav = -14; q->meta = 0.12f; }
    }
    for (int i = 0; i < (int)(16 * k); i++) {
        float a = Casuale(-PI * 0.95f, -PI * 0.05f), v = Casuale(90, 240) * k;
        Roccia(s, c, { std::cos(a) * v, std::sin(a) * v }, Casuale(2.5f, 6) * std::sqrt(k), C(95, 82, 70), 3.5f);
    }
    for (int i = 0; i < (int)(50 * k * p.intensita); i++) {
        float a = Casuale(0, 6.28f), v = Casuale(140, 420) * k;
        Scintilla(s, c, { std::cos(a) * v, std::sin(a) * v - 60 }, Casuale(0.4f, 1.0f), 340);
    }
    float terra = TerraSotto(s, c.x, c.y, 50 * k);
    if (terra < 1e8f) for (int i = 0; i < 18; i++) {
        float dir = i % 2 ? 1.0f : -1.0f;
        Fumo(s, { c.x + dir * Casuale(0, 10), terra - 3 }, { dir * Casuale(50, 170) * k, -Casuale(4, 18) }, 7 * k, 30 * k, Casuale(1.2f, 2.0f), C(150, 130, 112), 170);
    }
    Anello(s, c, 6 * k, 120 * k, 0.45f, C(255, 220, 160, 90), 1, true);
    s.scossa = std::max(s.scossa, 0.55f * std::min(1.6f, k));
    if (p.suono) MixerFx::Suona(SuonoFx::Esplosione, (0.5f + 0.5f * Vicinanza(s, e.zona, 700)) * std::min(1.2f, 0.6f + 0.4f * k), 0, p.variante == 0 ? 1.25f : (p.variante == 1 ? 0.85f : 1));
}

void AggLava(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle z = e.zona;
    if (!Visibile(s, z, 220)) return;
    float sup = z.y + 3;
    int n = Quanti(e.acc, z.width / 100.0f * 1.4f * p.intensita, dt);
    for (int i = 0; i < n; i++) e.bolle.push_back({ { z.x + Casuale(8, z.width - 8), sup + Casuale(0, 2) }, 0, Casuale(0.5f, 1.2f), Casuale(2.5f, 6) * p.dimensione });
    for (auto& b : e.bolle) {
        b.t += dt;
        if (b.t >= b.durata) {
            for (int i = 0; i < (int)(6 + b.r * 1.5f); i++) {
                Pt* q = Luccica(s, b.p, { Casuale(-50, 50), -Casuale(60, 150) * std::sqrt(b.r / 4) }, Casuale(1.4f, 2.6f), Casuale(0.6f, 1.0f), C(255, 230, 130), C(255, 90, 15), T_GLOW);
                if (q) { q->grav = 420; q->tipo = P_LAVA; q->dim1 = q->dim0 * 0.7f; }
            }
            Fumo(s, b.p, { Casuale(-4, 4), -Casuale(12, 22) }, 4, 18, Casuale(1.2f, 2.0f), C(90, 80, 75), 80);
            if (p.suono && Casuale(0, 1) < 0.25f) MixerFx::Suona(SuonoFx::Fango, 0.25f * Vicinanza(s, z, 300), 0, 0.5f);
        }
    }
    e.bolle.erase(std::remove_if(e.bolle.begin(), e.bolle.end(), [](const BollaL& b) { return b.t >= b.durata; }), e.bolle.end());
    int nb = Quanti(e.acc2, z.width / 100.0f * 3.0f * p.intensita, dt);
    for (int i = 0; i < nb; i++) {
        Pt* q = Luccica(s, { z.x + Casuale(0, z.width), sup - Casuale(0, 4) }, { Casuale(-8, 8), -Casuale(18, 45) }, Casuale(1.0f, 2.0f), Casuale(1.5f, 3.0f), C(255, 200, 110), C(255, 90, 20));
        if (q) { q->turb = 30; q->fase = Casuale(0, 6.28f); q->vento = 0.8f; }
    }
    if (p.variante == 2) {    // eruzione: fontane di lava a intervalli
        e.prossimo -= dt;
        if (e.prossimo <= 0) {
            e.prossimo = Casuale(2.0f, 4.0f) / std::max(0.2f, p.velocita);
            Vector2 o = { z.x + Casuale(0.2f, 0.8f) * z.width, sup };
            for (int i = 0; i < (int)(34 * p.intensita * p.dimensione); i++) {
                Pt* q = Luccica(s, o, { Casuale(-70, 70), -Casuale(180, 340) * p.dimensione }, Casuale(3, 6), Casuale(1.0f, 1.6f), C(255, 235, 150), C(255, 80, 10), T_GLOW);
                if (q) { q->grav = 430; q->tipo = P_LAVA; q->dim1 = q->dim0 * 0.8f; q->meta = 0.6f; }
            }
            for (int i = 0; i < 10; i++) Fumo(s, { o.x + Casuale(-8, 8), o.y - 10 }, { Casuale(-10, 10), -Casuale(30, 60) }, 10, 50, Casuale(2.5f, 4.0f), C(60, 52, 48), 170);
            s.scossa = std::max(s.scossa, 0.18f * Vicinanza(s, z, 400));
            if (p.suono) MixerFx::Suona(SuonoFx::Esplosione, 0.45f * Vicinanza(s, z, 500), 0, 0.6f);
        }
    }
    if (p.luce)
        for (float x = z.x + 24; x < z.x + z.width; x += 56) {
            float f = 0.85f + 0.15f * std::sin(s.tempo * 1.7f + x * 0.05f);
            s.luci.push_back({ { x, sup + 4 }, 70 * f * std::sqrt(p.dimensione), ColoreO(p, C(255, 110, 30)), 0.9f });
        }
    if (p.suono) e.vol = Vicinanza(s, z, 420);
}

void DisLava(const Stato& s, const Ist& e) {
    Rectangle z = e.zona;
    Shader sh = RisorseFx::Lava();
    const Texture2D& w = RisorseFx::Tex(T_BIANCO);
    BeginShaderMode(sh);
    float tempo = s.tempo, vel = e.p.velocita;
    Vector2 o = { z.x, z.y }, d = { z.width, z.height };
    Vector4 col = { e.p.colore.r / 255.0f, e.p.colore.g / 255.0f, e.p.colore.b / 255.0f, e.p.colore.a ? 1.0f : 0.0f };
    int var = e.p.variante;
    SetShaderValue(sh, RisorseFx::Loc(sh, "uTempo"), &tempo, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uOrigine"), &o, SHADER_UNIFORM_VEC2);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uDim"), &d, SHADER_UNIFORM_VEC2);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uColore"), &col, SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uVel"), &vel, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uVariante"), &var, SHADER_UNIFORM_INT);
    DrawTexturePro(w, { 0, 0, (float)w.width, (float)w.height }, z, { 0, 0 }, 0, WHITE);
    EndShaderMode();
    // bagliore sopra la superficie e bolle
    BeginBlendMode(BLEND_ADDITIVE);
    Color c = ColoreO(e.p, C(255, 100, 25));
    DrawRectangleGradientV((int)z.x, (int)(z.y - 34), (int)z.width, 37, Alfa(c, 0), Alfa(c, 70));
    const Texture2D& g = RisorseFx::Tex(T_GLOW);
    for (auto& b : e.bolle) {
        float k = Limita(b.t / b.durata, 0, 1), r = b.r * (0.3f + 0.7f * k);
        DrawTexturePro(g, { 0, 0, 64, 64 }, { b.p.x - r * 1.6f, b.p.y - r * 1.6f, r * 3.2f, r * 3.2f }, { 0, 0 }, 0, Alfa(C(255, 190, 80), 150));
    }
    const Texture2D& bo = RisorseFx::Tex(T_BOLLA);
    for (auto& b : e.bolle) {
        float k = Limita(b.t / b.durata, 0, 1), r = b.r * (0.3f + 0.7f * k);
        DrawTexturePro(bo, { 0, 0, 32, 32 }, { b.p.x - r, b.p.y - r * 0.9f, r * 2, r * 1.4f }, { 0, 0 }, 0, C(255, 170, 70, 170));
    }
    EndBlendMode();
}

void AggScintille(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    if (!Visibile(s, e.zona)) return;
    Vector2 c = e.Centro();
    float k = p.dimensione;
    if (p.variante == 0) {
        int n = Quanti(e.acc, 60 * p.intensita, dt);
        for (int i = 0; i < n; i++) {
            float a = -PI / 2 + Casuale(-0.6f, 0.6f), v = Casuale(110, 250) * k * p.velocita;
            Pt* q = Scintilla(s, c, { std::cos(a) * v, std::sin(a) * v }, Casuale(0.7f, 1.3f), 430);
            if (q && p.colore.a) q->c1 = p.colore;
        }
    } else if (p.variante == 1) {
        if (Casuale(0, 1) < 0.85f) {
            int n = Quanti(e.acc, 150 * p.intensita, dt);
            for (int i = 0; i < n; i++) {
                float a = Casuale(-PI * 0.9f, PI * 0.1f), v = Casuale(70, 220) * k;
                Pt* q = Scintilla(s, c, { std::cos(a) * v, std::sin(a) * v }, Casuale(0.3f, 0.7f), 520, 1.0f);
                if (q) q->c0 = C(230, 245, 255);
            }
        }
        if (p.luce) s.luci.push_back({ c, Casuale(50, 85) * k, C(190, 220, 255), Casuale(0.6f, 1.2f) });
    } else {
        int n = Quanti(e.acc, 14 * p.intensita, dt);
        for (int i = 0; i < n; i++) {
            Pt* q = Luccica(s, { c.x + Casuale(-0.5f, 0.5f) * e.zona.width, c.y + Casuale(-0.2f, 0.5f) * e.zona.height }, { Casuale(-10, 10), -Casuale(12, 35) }, Casuale(1.3f, 2.4f), Casuale(2, 4), C(255, 210, 120), ColoreO(p, C(255, 100, 25)));
            if (q) { q->turb = 40; q->fase = Casuale(0, 6.28f); q->vento = 1; }
        }
    }
    if (p.luce && p.variante != 1) s.luci.push_back({ c, 45 * k, C(255, 170, 80), 0.6f });
    if (p.suono) e.vol = Vicinanza(s, e.zona, 300) * 0.8f;
}

void AggPioggia(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle V = s.vista;
    const float base[] = { 330, 900, 1800 };
    float W = s.ventoScena + p.vento * 300;
    int n = Quanti(e.acc, base[std::min(2, p.variante)] * p.intensita * (V.width / VW), dt);
    for (int i = 0; i < n; i++) {
        Pt* q = s.Nuova();
        if (!q) break;
        float r = Casuale(0, 1);
        int z = r < 0.45f ? 0 : (r < 0.82f ? 1 : 2);
        const float vel[] = { 330, 470, 640 }, spess[] = { 0.55f, 0.85f, 1.3f }, alfa[] = { 60, 95, 135 };
        float v = vel[z] * Casuale(0.9f, 1.1f) * p.velocita;
        float wx = W * (0.6f + 0.25f * z);
        float anticipo = -wx / v * (V.height + 40);
        q->pos = { V.x + Casuale(-30, V.width + 30) + anticipo * 0.5f + (anticipo > 0 ? 0 : 0), V.y - Casuale(5, 50) };
        q->pos.x += anticipo * 0.5f;
        q->vel = { wx, v };
        q->dim0 = q->dim1 = spess[z] * p.dimensione;
        Color c = ColoreO(p, C(205, 218, 238));
        q->c0 = q->c1 = q->c2 = Alfa(c, (int)alfa[z]);
        q->c2.a = (unsigned char)(alfa[z] * 0.7f);
        q->meta = 0.5f;
        q->tex = T_GOCCIA; q->allunga = 0.026f + z * 0.004f;
        if (z == 0) { q->durata = Casuale(0.2f, 1.0f) * (V.height + 60) / v; q->tipo = P_NORMALE; }
        else { q->durata = (V.height + 120) / v * 1.3f; q->tipo = P_GOCCIA; }
        q->strato = 1;
    }
    if (p.variante == 2) {   // temporale: lampi lontani da soli
        e.prossimo -= dt;
        if (e.prossimo <= 0 && e.t > 1.5f) {
            e.prossimo = Casuale(6, 14);
            float L = Casuale(0.35f, 0.7f);
            s.lampo = std::max(s.lampo, L);
            e.tScarica = 0.0001f;
            e.segs.clear();
            if (Casuale(0, 1) < 0.6f) {
                Vector2 a = { V.x + Casuale(0.1f, 0.9f) * V.width, V.y + Casuale(-10, 20) };
                Saetta(e.segs, a, { a.x + Casuale(-140, 140), a.y + Casuale(40, 110) }, 30, 0, 0.55f, 1);
            }
            if (p.suono) MixerFx::Suona(SuonoFx::TuonoLontano, 0.55f * p.intensita, Casuale(0.8f, 2.4f), Casuale(0.85f, 1.1f));
        }
        if (e.tScarica > 0) { e.tScarica += dt; float L = LuceScarica(e.tScarica) * 0.6f; s.lampo = std::max(s.lampo, L); if (e.tScarica > 0.7f) { e.tScarica = 0; e.segs.clear(); } }
        s.luceOb *= 0.72f; s.satOb *= 0.72f; s.tintaOb = { s.tintaOb.x * 0.88f, s.tintaOb.y * 0.93f, s.tintaOb.z * 1.04f }; s.vignOb = std::max(s.vignOb, 0.45f);
    } else if (p.variante == 1) { s.luceOb *= 0.9f; s.satOb *= 0.88f; s.vignOb = std::max(s.vignOb, 0.25f); }
    s.nebbiaSchermo = std::max(s.nebbiaSchermo, (0.15f + 0.2f * p.variante) * p.intensita);
    if (p.suono) e.vol = (0.35f + 0.35f * p.variante) * std::min(1.3f, p.intensita);
}

void AggNeve(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle V = s.vista;
    float W = s.ventoScena + p.vento * 120 + (p.variante == 1 ? 160 : 0);
    if (p.variante == 2) {   // grandine
        int n = Quanti(e.acc, 380 * p.intensita * (V.width / VW), dt);
        for (int i = 0; i < n; i++) {
            Pt* q = s.Nuova();
            if (!q) break;
            q->pos = { V.x + Casuale(-30, V.width + 30) - W * 0.5f, V.y - Casuale(5, 40) };
            q->vel = { W * 0.4f, Casuale(420, 560) };
            q->dim0 = q->dim1 = Casuale(1.6f, 2.6f) * p.dimensione;
            q->c0 = q->c1 = q->c2 = C(235, 242, 255, 230); q->tex = T_PUNTO; q->grav = 300;
            q->durata = 2.5f; q->tipo = P_GRANDINE; q->allunga = 0.012f;
        }
        if (p.suono) e.vol = 0.8f * p.intensita;
        s.satOb *= 0.85f; s.luceOb *= 0.9f;
        return;
    }
    float rate = (p.variante == 1 ? 900 : 260) * p.intensita * (V.width / VW);
    int n = Quanti(e.acc, rate, dt);
    for (int i = 0; i < n; i++) {
        Pt* q = s.Nuova();
        if (!q) break;
        float r = Casuale(0, 1);
        int z = r < 0.45f ? 0 : (r < 0.82f ? 1 : 2);
        const float vel[] = { 22, 36, 55 }, dim[] = { 2.0f, 3.2f, 4.8f }, alfa[] = { 170, 215, 245 };
        float v = vel[z] * Casuale(0.8f, 1.2f) * (p.variante == 1 ? 1.8f : 1) * p.velocita;
        float wx = W * (0.5f + 0.25f * z);
        q->pos = { V.x + Casuale(-40, V.width + 40) - wx * 1.5f, V.y - Casuale(5, 30) };
        q->vel = { wx, v };
        q->dim0 = q->dim1 = dim[z] * p.dimensione * Casuale(0.8f, 1.2f);
        Color c = ColoreO(p, C(245, 248, 255));
        q->c0 = q->c1 = q->c2 = Alfa(c, (int)alfa[z]);
        q->tex = T_FIOCCO; q->turb = 22 + 8 * z; q->fase = Casuale(0, 6.28f); q->vento = 0.0f;
        q->durata = (V.height + 60) / v * 1.15f;
        q->tipo = z == 0 ? P_NORMALE : P_NEVE;
    }
    if (p.variante == 1) { s.nebbiaSchermo = std::max(s.nebbiaSchermo, 0.35f * p.intensita); s.satOb *= 0.8f; s.tintaOb = { s.tintaOb.x * 0.95f, s.tintaOb.y, s.tintaOb.z * 1.06f }; }
    if (p.suono) e.vol = (p.variante == 1 ? 0.9f : 0.25f) * p.intensita;
}

void AggVento(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle V = s.vista;
    float verso = p.vento < 0 ? -1.0f : 1.0f;
    const float forza[] = { 55, 130, 240 };
    float W = verso * forza[std::min(2, p.variante)] * std::max(0.2f, std::fabs(p.vento) / 0.6f) * p.intensita;
    s.ventoScena += W;
    int n = Quanti(e.acc, (8 + 18 * p.variante) * p.intensita * (V.width / VW), dt);
    for (int i = 0; i < n; i++) {
        Pt* q = s.Nuova();
        if (!q) break;
        q->pos = { verso > 0 ? V.x - 60 + Casuale(0, V.width * 0.6f) : V.x + V.width + 60 - Casuale(0, V.width * 0.6f), V.y + Casuale(0, V.height) };
        q->vel = { W * Casuale(2.2f, 3.2f), Casuale(-8, 8) };
        q->durata = Casuale(0.5f, 1.0f); q->dim0 = q->dim1 = Casuale(0.5f, 0.9f);
        Color c = ColoreO(p, C(235, 242, 245));
        q->c0 = Alfa(c, 0); q->c1 = Alfa(c, 26 + 10 * p.variante); q->c2 = Alfa(c, 0); q->meta = 0.5f;
        q->tex = T_GOCCIA; q->allunga = 0.09f; q->turb = 25; q->fase = Casuale(0, 6.28f);
    }
    int nf = Quanti(e.acc2, (1.2f + 3.0f * p.variante) * p.intensita * (V.width / VW), dt);
    const Color foglie[] = { C(190, 120, 45), C(170, 70, 35), C(205, 170, 70), C(110, 140, 55) };
    for (int i = 0; i < nf; i++) {
        Pt* q = s.Nuova();
        if (!q) break;
        q->pos = { verso > 0 ? V.x - 20 : V.x + V.width + 20, V.y + Casuale(0, V.height * 0.85f) };
        q->vel = { W * Casuale(0.9f, 1.3f), Casuale(-20, 10) };
        q->durata = Casuale(3, 5); q->dim0 = q->dim1 = Casuale(3, 5);
        Color c = foglie[GetRandomValue(0, 3)];
        q->c0 = q->c1 = c; q->c2 = Alfa(c, 0); q->meta = 0.8f;
        q->tex = T_FOGLIA; q->rot = Casuale(0, 360); q->vrot = Casuale(-300, 300); q->turb = 45; q->fase = Casuale(0, 6.28f);
        q->grav = 15; q->vento = 1; q->gira = Casuale(3, 6);
    }
    if (p.variante >= 1) {
        int np = Quanti(e.acc3, 4 * p.variante * p.intensita, dt);
        for (int i = 0; i < np; i++) {
            float x = V.x + Casuale(0, V.width);
            float y = TerraSotto(s, x, V.y + V.height * 0.3f, V.height);
            if (y > 1e8f) continue;
            Pt* q = Fumo(s, { x, y - 2 }, { W * 0.8f, -Casuale(3, 12) }, 6, 26, Casuale(1.2f, 2), C(185, 170, 145), 70);
            if (q) q->vento = 0.5f;
        }
    }
    if (p.suono) e.vol = (0.3f + 0.35f * p.variante) * std::min(1.3f, p.intensita);
}

void AggFulmine(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    if (!e.iniziato) {
        e.iniziato = true;
        e.segs.clear();
        Rectangle V = s.vista;
        float k = p.dimensione;
        if (p.variante == 1) {
            Vector2 a = { e.zona.x + Casuale(-40, 40), V.y + Casuale(5, 40) };
            Saetta(e.segs, a, { a.x + Casuale(-1, 1) * 220 * k, a.y + Casuale(20, 80) }, 40 * k, 0, 0.9f, 2);
            e.colpo = { -1e9f, -1e9f };
        } else {
            Vector2 b = e.Base();
            float terra = TerraSotto(s, b.x, b.y - e.zona.height, 400);
            if (terra < 1e8f && terra > b.y - e.zona.height - 2) b.y = terra;
            Vector2 a = { b.x + Casuale(-70, 70) * k, std::min(V.y - 20, b.y - 160) };
            Saetta(e.segs, a, b, Lung({ b.x - a.x, b.y - a.y }) * 0.2f, 0, 1.0f, 2);
            e.colpo = b;
            for (int i = 0; i < 40; i++) { float an = Casuale(-PI, 0); float v = Casuale(80, 260); Pt* q = Scintilla(s, b, { std::cos(an) * v, std::sin(an) * v }, Casuale(0.4f, 0.9f), 400); if (q) { q->c1 = C(190, 215, 255); q->c0 = WHITE; } }
            Polverone(s, b, 10, 1, C(120, 115, 110));
            Pt* q = Luccica(s, b, { 0, 0 }, 60 * k, 1.4f, C(255, 240, 200, 200), C(255, 120, 40, 120), T_GLOW);
            if (q) { q->dim1 = 30 * k; q->durata = 1.4f; q->meta = 0.15f; }
            s.onde.push_back({ b, 4, 220, 3.5f, 0, 0.4f });
            s.scossa = std::max(s.scossa, 0.45f);
        }
        if (p.suono) {
            float vic = Vicinanza(s, e.zona, 900);
            MixerFx::Suona(SuonoFx::Fulmine, 0.6f + 0.4f * vic);
            MixerFx::Suona(SuonoFx::TuonoVicino, 0.9f, 0.35f + (1 - vic) * 0.8f, Casuale(0.9f, 1.05f));
        }
    }
    e.tScarica += dt;
    float L = LuceScarica(e.tScarica);
    s.lampo = std::max(s.lampo, L * 0.85f * std::min(1.0f, p.intensita));
    s.coloreLampo = ColoreO(p, C(215, 228, 255));
    if (e.colpo.x > -1e8f && L > 0.02f && p.luce) s.luci.push_back({ e.colpo, 260 * L + 80, C(200, 220, 255), 1.6f * L });
    if (e.tScarica > 0.7f) e.finito = true;
}

void DisSegmenti(const std::vector<Seg>& segs, float L, Color col, float k) {
    if (L <= 0.01f || segs.empty()) return;
    const Texture2D& g = RisorseFx::Tex(T_GLOW);
    BeginBlendMode(BLEND_ADDITIVE);
    for (const Seg& sg : segs) {
        float dx = sg.b.x - sg.a.x, dy = sg.b.y - sg.a.y, l = std::sqrt(dx * dx + dy * dy) + 0.01f;
        float ang = std::atan2(dy, dx) * RAD2DEG;
        Vector2 m = { (sg.a.x + sg.b.x) / 2, (sg.a.y + sg.b.y) / 2 };
        float f = sg.forza * L;
        float w1 = 22 * k * sg.forza;
        DrawTexturePro(g, { 0, 0, 64, 64 }, { m.x, m.y, l + w1, w1 }, { (l + w1) / 2, w1 / 2 }, ang, Alfa(col, (int)(70 * f)));
        float w2 = 6 * k * sg.forza;
        DrawTexturePro(g, { 0, 0, 64, 64 }, { m.x, m.y, l + w2, w2 }, { (l + w2) / 2, w2 / 2 }, ang, Alfa(Mescola(col, WHITE, 0.5f), (int)(200 * f)));
    }
    for (const Seg& sg : segs) DrawLineEx(sg.a, sg.b, std::max(0.5f, 1.3f * k * sg.forza), Alfa(WHITE, (int)(255 * std::min(1.0f, sg.forza * L * 1.4f))));
    EndBlendMode();
}

void AggTuono(Stato& s, Ist& e, float) {
    const ParamFx& p = e.p;
    bool vicino = p.variante == 0;
    if (!e.iniziato) {
        e.iniziato = true;
        if (p.suono) MixerFx::Suona(vicino ? SuonoFx::TuonoVicino : SuonoFx::TuonoLontano, std::min(1.2f, 0.8f * p.intensita + 0.2f), 0, Casuale(0.9f, 1.05f));
    }
    float t = e.t;
    float env = 0;
    const float rotoli[] = { 0.0f, 0.35f, 0.8f, 1.4f };
    for (int k = 0; k < 4; k++) if (t > rotoli[k] + (vicino ? 0 : 0.2f)) env = std::max(env, std::exp(-(t - rotoli[k]) * 1.8f) * (1 - k * 0.18f));
    s.scossa = std::max(s.scossa, env * (vicino ? 0.42f : 0.14f) * p.intensita);
    if (vicino && t < 1.0f && Casuale(0, 1) < 0.3f) {
        Rectangle V = s.vista;
        Pt* q = Fumo(s, { V.x + Casuale(0, V.width), V.y + Casuale(0, 10) }, { 0, Casuale(10, 30) }, 2, 8, 1.5f, C(140, 130, 120), 90);
        if (q) q->grav = 60;
    }
}

void AggNebbia(Stato& s, Ist& e, float) { (void)s; (void)e; }

void DisVolume(const Stato& s, Rectangle z, int modo, Color col, float densita, float scala, Vector2 vel, float bordo, int variante, float progresso, bool additivo, Vector2 origine) {
    Shader sh = RisorseFx::Volume();
    const Texture2D& w = RisorseFx::Tex(T_BIANCO);
    if (additivo) BeginBlendMode(BLEND_ADDITIVE);
    BeginShaderMode(sh);
    float tempo = s.tempo;
    Vector2 d = { z.width, z.height };
    Vector4 c = { col.r / 255.0f, col.g / 255.0f, col.b / 255.0f, col.a / 255.0f };
    SetShaderValue(sh, RisorseFx::Loc(sh, "uTempo"), &tempo, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uOrigine"), &origine, SHADER_UNIFORM_VEC2);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uDim"), &d, SHADER_UNIFORM_VEC2);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uColore"), &c, SHADER_UNIFORM_VEC4);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uDensita"), &densita, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uScala"), &scala, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uVel"), &vel, SHADER_UNIFORM_VEC2);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uBordo"), &bordo, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uModo"), &modo, SHADER_UNIFORM_INT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uVariante"), &variante, SHADER_UNIFORM_INT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uProgresso"), &progresso, SHADER_UNIFORM_FLOAT);
    DrawTexturePro(w, { 0, 0, (float)w.width, (float)w.height }, z, { 0, 0 }, 0, WHITE);
    EndShaderMode();
    if (additivo) EndBlendMode();
}
void DisVolume(const Stato& s, Rectangle z, int modo, Color col, float densita, float scala, Vector2 vel, float bordo, int variante = 0, float progresso = 1, bool additivo = false) {
    DisVolume(s, z, modo, col, densita, scala, vel, bordo, variante, progresso, additivo, { z.x, z.y });
}

void AggTornado(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    bool mulinello = p.variante == 1;
    float k = p.dimensione * (mulinello ? 0.45f : 1);
    Rectangle z = e.zona;
    float cx = z.x + z.width / 2 + std::sin(e.t * 0.35f * p.velocita) * std::max(0.0f, z.width / 2 - 20);
    float terra = TerraSotto(s, cx, z.y, z.height + 40);
    float by = terra < 1e8f ? terra : z.y + z.height;
    e.colpo = { cx, by };
    int voluti = (int)((mulinello ? 90 : 220) * p.intensita);
    while ((int)e.orb.size() < voluti) {
        Orb o; o.h = Casuale(0, 1); o.ang = Casuale(0, 6.28f); o.vel = Casuale(4.5f, 7.5f); o.dim = Casuale(10, 18); o.fase = Casuale(0, 6.28f);
        o.tex = T_FUMO0 + GetRandomValue(0, 3);
        int g = 120 + GetRandomValue(-15, 15);
        o.c = mulinello ? C(g + 50, g + 30, g) : C(g, g - 4, g - 12);
        if (GetRandomValue(0, 12) == 0) { o.tex = GetRandomValue(0, 1) ? T_ROCCIA0 : T_FOGLIA; o.dim = Casuale(2.5f, 4.5f); o.c = o.tex == T_FOGLIA ? C(120, 140, 60) : C(90, 80, 70); }
        e.orb.push_back(o);
    }
    if ((int)e.orb.size() > voluti) e.orb.resize(voluti);
    for (Orb& o : e.orb) {
        o.ang += o.vel * dt * p.velocita * (1.3f - o.h * 0.5f);
        o.h += dt * Casuale(0.12f, 0.3f) * p.velocita;
        if (o.h > 1) o.h -= 1;
    }
    int n = Quanti(e.acc, 26 * p.intensita, dt);
    for (int i = 0; i < n; i++) {
        float dir = Casuale(0, 1) < 0.5f ? -1.0f : 1.0f;
        Fumo(s, { cx + dir * Casuale(2, 12) * k, by - 2 }, { dir * Casuale(40, 100) * k, -Casuale(5, 30) }, 6 * k, 30 * k, Casuale(0.9f, 1.5f), mulinello ? C(190, 165, 120) : C(130, 120, 105), 130);
    }
    if (p.suono) e.vol = Vicinanza(s, z, 500) * (mulinello ? 0.5f : 1);
}

void DisTornado(const Stato& s, const Ist& e) {
    const ParamFx& p = e.p;
    bool mulinello = p.variante == 1;
    float k = p.dimensione * (mulinello ? 0.45f : 1);
    float H = 170 * k;
    for (int i = 0; i < 46; i++) {
        float h = i / 45.0f;
        float r = (4 + 50 * std::pow(h, 1.7f)) * k;
        float piega = std::sin(s.tempo * 0.9f + h * 2.2f) * 14 * h * k;
        float x = e.colpo.x + piega, y = e.colpo.y - h * H;
        const Texture2D& t = RisorseFx::Tex(T_FUMO0 + (i % 4));
        float w = r * 2.3f + 8 * k, hh = (9 + 10 * h) * k;
        Color c = mulinello ? C(205, 180, 135) : C(112, 106, 98);
        float a = 0.30f * Liscio(0.0f, 0.05f, h) * Liscio(1.0f, 0.8f, h) + 0.08f;
        DrawTexturePro(t, { 0, 0, 128, 128 }, { x, y, w, hh }, { w / 2, hh / 2 }, std::sin(s.tempo * 2.5f + i) * 6 + (i * 37 % 180), Alfa(Scala(c, 0.8f + 0.3f * h), (int)(255 * a)));
    }
    for (const Orb& o : e.orb) {
        float r = (4 + 50 * std::pow(o.h, 1.7f)) * k;
        float piega = std::sin(s.tempo * 0.9f + o.h * 2.2f) * 14 * o.h * k;
        float x = e.colpo.x + std::cos(o.ang) * r + piega;
        float y = e.colpo.y - o.h * H + std::sin(o.ang) * r * 0.22f;
        bool davanti = std::sin(o.ang) > 0;
        const Texture2D& t = RisorseFx::Tex(o.tex);
        float d = o.dim * (0.35f + o.h * 0.6f) * (o.tex == T_ROCCIA0 || o.tex == T_FOGLIA ? 1 : k);
        float a = (davanti ? 0.30f : 0.16f) * Liscio(0.0f, 0.08f, o.h) * Liscio(1.0f, 0.85f, o.h);
        if (o.tex == T_ROCCIA0 || o.tex == T_FOGLIA) a = 0.95f;
        DrawTexturePro(t, { 0, 0, (float)t.width, (float)t.height }, { x, y, d, d }, { d / 2, d / 2 }, o.ang * 57 + o.fase * 30, Alfa(davanti ? o.c : Scala(o.c, 0.8f), (int)(255 * a)));
    }
}

void AggTerremoto(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    float forte = p.variante == 1 ? 1.0f : 0.55f;
    float dur = e.durata > 0 ? e.durata : 3;
    Rectangle V = s.vista;
    if (!e.iniziato) {
        e.iniziato = true;
        for (int c = 0; c < (p.variante == 1 ? 4 : 2); c++) {
            float x = V.x + Casuale(0.15f, 0.85f) * V.width;
            float y = TerraSotto(s, x, V.y + V.height * 0.25f, V.height);
            if (y > 1e8f) continue;
            y = std::floor(y / TILE) * TILE;
            for (int ramo = 0; ramo < 2; ramo++) {
                std::vector<Vector2> linea = { { x, y } };
                float dir = ramo ? 1.0f : -1.0f;
                Vector2 q = { x, y };
                for (int i = 0; i < 8; i++) {
                    q.x += dir * Casuale(-1, 5) * p.dimensione; q.y += Casuale(2.5f, 5.5f) * p.dimensione;
                    linea.push_back(q);
                    if (i == 3 && Casuale(0, 1) < 0.7f) {   // un ramo
                        std::vector<Vector2> r = { q };
                        Vector2 w = q;
                        for (int k = 0; k < 4; k++) { w.x += dir * Casuale(3, 6); w.y += Casuale(1, 3); r.push_back(w); }
                        e.crepe.push_back(r);
                    }
                }
                e.crepe.push_back(linea);
            }
        }
        if (p.suono) MixerFx::Suona(SuonoFx::Terremoto, std::min(1.2f, 0.6f + 0.4f * forte * p.intensita));
    }
    e.progresso = std::min(1.0f, e.t / 0.6f);
    float env = Liscio(0, 0.3f, e.t) * Liscio(dur, dur - 0.8f, e.t);
    s.scossa = std::max(s.scossa, env * forte * p.intensita * (0.75f + 0.25f * std::sin(e.t * 13)));
    if (env > 0.05f) {
        int n = Quanti(e.acc, 35 * forte * p.intensita * env, dt);
        for (int i = 0; i < n; i++) {
            float x = V.x + Casuale(0, V.width);
            float y = TerraSotto(s, x, V.y + V.height * 0.2f, V.height);
            if (y < 1e8f) Fumo(s, { x, y - 1 }, { Casuale(-20, 20), -Casuale(8, 25) }, 5, 22, Casuale(1, 1.8f), C(150, 135, 115), 120);
        }
        int nr = Quanti(e.acc2, 7 * forte * p.intensita * env, dt);
        for (int i = 0; i < nr; i++) Roccia(s, { V.x + Casuale(0, V.width), V.y - 8 }, { Casuale(-20, 20), Casuale(0, 40) }, Casuale(2, 5), C(110, 98, 85), 3);
    }
    if (p.suono && e.t > 3.8f && env > 0.1f) e.vol = env;
    if (e.t > dur + 2.5f) e.finito = true;
}

void DisCrepe(const Ist& e) {
    float vis = std::min(1.0f, Liscio(e.durata + 2.5f, e.durata + 1.0f, e.t) + 0.0f);
    if (e.durata <= 0) vis = Liscio(5.5f, 4.0f, e.t);
    for (const auto& l : e.crepe) {
        int n = (int)(e.progresso * (l.size() - 1));
        for (int i = 0; i < n; i++) {
            float spess = 3.2f * (1 - (float)i / l.size()) + 0.7f;
            DrawLineEx({ l[i].x + 0.8f, l[i].y }, { l[i + 1].x + 0.8f, l[i + 1].y }, spess + 1.0f, C(210, 190, 160, (int)(90 * vis)));
            DrawLineEx(l[i], l[i + 1], spess, C(20, 14, 10, (int)(240 * vis)));
            DrawCircleV(l[i + 1], spess * 0.5f, C(20, 14, 10, (int)(240 * vis)));
        }
    }
}

void AggSabbia(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle V = s.vista;
    float verso = p.vento < 0 ? -1.0f : 1.0f;
    float W = verso * (p.variante == 1 ? 230 : 80) * p.intensita;
    s.ventoScena += W;
    int n = Quanti(e.acc, (p.variante == 1 ? 900 : 260) * p.intensita * (V.width / VW), dt);
    Color c = ColoreO(p, C(214, 186, 128));
    for (int i = 0; i < n; i++) {
        Pt* q = s.Nuova();
        if (!q) break;
        q->pos = { verso > 0 ? V.x - 10 - Casuale(0, 60) : V.x + V.width + 10 + Casuale(0, 60), V.y + Casuale(0, V.height) };
        q->vel = { W * Casuale(1.6f, 2.6f), Casuale(-10, 14) };
        q->durata = (V.width + 80) / std::fabs(q->vel.x);
        q->dim0 = q->dim1 = Casuale(0.6f, 1.5f); q->c0 = q->c1 = q->c2 = Alfa(Scala(c, Casuale(0.8f, 1.1f)), 200);
        q->tex = T_PUNTO; q->turb = 30; q->fase = Casuale(0, 6.28f); q->allunga = 0.012f;
    }
    int nw = Quanti(e.acc2, (p.variante == 1 ? 24 : 8) * p.intensita, dt);
    for (int i = 0; i < nw; i++) {
        Pt* q = Fumo(s, { verso > 0 ? V.x - 40 : V.x + V.width + 40, V.y + Casuale(0.2f, 1.0f) * V.height }, { W * Casuale(1.0f, 1.6f), Casuale(-6, 6) }, 30, 80, Casuale(2.5f, 4), c, p.variante == 1 ? 120 : 60);
        if (q) q->vento = 0;
    }
    s.tintaOb = { s.tintaOb.x * 1.08f, s.tintaOb.y * 0.97f, s.tintaOb.z * (p.variante == 1 ? 0.72f : 0.88f) };
    s.satOb *= p.variante == 1 ? 0.75f : 0.9f; s.contrOb *= p.variante == 1 ? 0.85f : 0.95f;
    if (p.suono) e.vol = (p.variante == 1 ? 1.0f : 0.45f) * p.intensita;
}

void AggFrana(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    float dur = e.durata > 0 ? e.durata : 3;
    bool grande = p.variante == 1;
    if (!e.iniziato) { e.iniziato = true; if (p.suono) MixerFx::Suona(SuonoFx::Frana, 0.5f + 0.5f * Vicinanza(s, e.zona, 600)); }
    if (e.t < dur * 0.75f) {
        int n = Quanti(e.acc, (grande ? 18 : 7) * p.intensita, dt);
        for (int i = 0; i < n; i++) {
            float x = e.zona.x + Casuale(0, e.zona.width);
            float y = std::max(e.zona.y, s.vista.y - 10);
            Roccia(s, { x, y }, { Casuale(-30, 30), Casuale(0, 50) }, Casuale(3, grande ? 13 : 7) * p.dimensione, Scala(C(120, 104, 88), Casuale(0.7f, 1.1f)), 4);
        }
        int np = Quanti(e.acc2, 10, dt);
        for (int i = 0; i < np; i++) Fumo(s, { e.zona.x + Casuale(0, e.zona.width), std::max(e.zona.y, s.vista.y) }, { Casuale(-10, 10), Casuale(5, 20) }, 8, 30, 2, C(140, 125, 108), 70);
        s.scossa = std::max(s.scossa, (grande ? 0.3f : 0.12f) * Vicinanza(s, e.zona, 500));
    }
    if (e.t > dur + 1) e.finito = true;
}

void AggFango(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle z = e.zona;
    Vector2 h = s.v.eroe;
    bool dentro = h.x > z.x && h.x < z.x + z.width && h.y > z.y - 6 && h.y < z.y + z.height;
    e.tSchizzo -= dt;
    if (dentro && s.v.eroeATerra) {
        float d = std::fabs(h.x - e.ultimo.x);
        if (!e.eroeDentro) { e.ultimo = h; d = 0; }
        if (d > 11) {
            e.ultimo = h;
            e.passo += 1;
            e.impronte.push_back({ { h.x + ((int)e.passo % 2 ? 2.0f : -2.0f), z.y + 3.5f }, 0 });
            if (e.impronte.size() > 60) e.impronte.erase(e.impronte.begin());
            Schizzi(s, { h.x, z.y + 2 }, 5, ColoreO(p, C(80, 58, 36)), 0.7f);
            if (p.suono && e.tSchizzo <= 0) { MixerFx::Suona(SuonoFx::Fango, 0.55f, 0, Casuale(0.85f, 1.2f)); e.tSchizzo = 0.22f; }
        }
    }
    if (dentro && !e.eroeDentro && s.v.eroeVel.y > 80) {
        Schizzi(s, { h.x, z.y + 2 }, 16, ColoreO(p, C(80, 58, 36)), 1.2f);
        if (p.suono) MixerFx::Suona(SuonoFx::Fango, 0.8f, 0, 0.8f);
    }
    e.eroeDentro = dentro;
    for (auto& im : e.impronte) im.t += dt;
    e.impronte.erase(std::remove_if(e.impronte.begin(), e.impronte.end(), [](const Impronta& i) { return i.t > 25; }), e.impronte.end());
    if (p.variante == 1) {
        int n = Quanti(e.acc, z.width / 100.0f * 0.8f * p.intensita, dt);
        for (int i = 0; i < n; i++) e.bolle.push_back({ { z.x + Casuale(6, z.width - 6), z.y + 3 }, 0, Casuale(0.8f, 1.6f), Casuale(2, 4) });
        for (auto& b : e.bolle) {
            b.t += dt;
            if (b.t >= b.durata) {
                Fumo(s, b.p, { 0, -Casuale(5, 12) }, 3, 14, 1.6f, C(150, 170, 110), 70);
                if (p.suono && Casuale(0, 1) < 0.4f) MixerFx::Suona(SuonoFx::Fango, 0.25f * Vicinanza(s, z, 300), 0, 0.6f);
            }
        }
        e.bolle.erase(std::remove_if(e.bolle.begin(), e.bolle.end(), [](const BollaL& b) { return b.t >= b.durata; }), e.bolle.end());
    }
}

void DisFango(const Stato& s, const Ist& e) {
    Color c = ColoreO(e.p, e.p.variante == 1 ? C(70, 72, 42) : C(92, 66, 40));
    DisVolume(s, e.zona, 4, c, 1, 1, { 0, 0 }, 0, e.p.variante);
    const Texture2D& g = RisorseFx::Tex(T_GLOW);
    for (const Impronta& im : e.impronte) {
        float a = Liscio(25, 18, im.t);
        DrawTexturePro(g, { 0, 0, 64, 64 }, { im.p.x - 4, im.p.y - 1.6f, 8, 3.2f }, { 0, 0 }, 0, C(30, 20, 12, (int)(200 * a)));
        DrawTexturePro(g, { 0, 0, 64, 64 }, { im.p.x - 3, im.p.y + 0.6f, 6, 1.4f }, { 0, 0 }, 0, C(200, 180, 150, (int)(60 * a)));
    }
    const Texture2D& bo = RisorseFx::Tex(T_BOLLA);
    for (auto& b : e.bolle) {
        float k = Limita(b.t / b.durata, 0, 1), r = b.r * (0.3f + 0.7f * k);
        DrawTexturePro(bo, { 0, 0, 32, 32 }, { b.p.x - r, b.p.y - r * 1.1f, r * 2, r * 1.5f }, { 0, 0 }, 0, Scala(c, 1.4f));
    }
}

void AggIncantesimo(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Vector2 c = e.Centro();
    float k = p.dimensione;
    Color col = ColoreO(p, C(176, 112, 255));
    if (!Visibile(s, e.zona)) return;
    if (p.variante == 2) {
        e.prossimo -= dt;
        if (e.prossimo <= 0) {
            e.prossimo = 2.5f / std::max(0.2f, p.velocita);
            Anello(s, c, 4 * k, 110 * k, 0.7f, Alfa(col, 220), 1, true);
            Anello(s, c, 4 * k, 70 * k, 0.5f, C(255, 255, 255, 200), 1, true);
            for (int i = 0; i < (int)(60 * p.intensita); i++) {
                float a = Casuale(0, 6.28f), v = Casuale(40, 160) * k;
                Pt* q = Luccica(s, c, { std::cos(a) * v, std::sin(a) * v }, Casuale(1.5f, 3), Casuale(0.6f, 1.2f), WHITE, col, i % 3 ? T_PUNTO : T_FIOCCO);
                if (q) q->attrito = 2.5f;
            }
            e.acc3 = 0.5f;
            if (p.suono) MixerFx::Suona(SuonoFx::Magia, 0.4f + 0.5f * Vicinanza(s, e.zona, 400), 0, Casuale(0.95f, 1.1f));
        }
        e.acc3 = std::max(0.0f, e.acc3 - dt);
        if (p.luce) s.luci.push_back({ c, 60 * k + 160 * e.acc3, col, 0.6f + 1.2f * e.acc3 });
        return;
    }
    float base = p.variante == 1 ? e.zona.y + e.zona.height : c.y;
    int n = Quanti(e.acc, 26 * p.intensita, dt);
    for (int i = 0; i < n; i++) {
        float a = Casuale(0, 6.28f), r = (p.variante == 1 ? 30 : 12) * k * Casuale(0.3f, 1);
        Vector2 o = { c.x + std::cos(a) * r, base + std::sin(a) * r * (p.variante == 1 ? 0.3f : 1) };
        Pt* q = Luccica(s, o, { Casuale(-6, 6), -Casuale(18, 45) * p.velocita }, Casuale(1.2f, 2.6f), Casuale(0.9f, 1.6f), WHITE, col, GetRandomValue(0, 4) ? T_PUNTO : T_FIOCCO);
        if (q) { q->turb = 20; q->fase = Casuale(0, 6.28f); q->rot = Casuale(0, 90); }
    }
    if (p.luce) s.luci.push_back({ { c.x, base - 6 }, (70 + 8 * std::sin(s.tempo * 3)) * k, col, 0.9f });
    if (p.suono) e.vol = Vicinanza(s, e.zona, 320) * 0.6f;
}

void DisIncantesimo(const Stato& s, const Ist& e) {
    const ParamFx& p = e.p;
    if (p.variante == 2) return;
    Vector2 c = e.Centro();
    float k = p.dimensione;
    Color col = ColoreO(p, C(176, 112, 255));
    const Texture2D& g = RisorseFx::Tex(T_GLOW);
    BeginBlendMode(BLEND_ADDITIVE);
    float pul = 1 + 0.12f * std::sin(s.tempo * 3.1f);
    if (p.variante == 0) {
        float d = 56 * k * pul;
        DrawTexturePro(g, { 0, 0, 64, 64 }, { c.x - d / 2, c.y - d / 2, d, d }, { 0, 0 }, 0, Alfa(col, (int)(120 * p.intensita)));
        float d2 = 22 * k * pul;
        DrawTexturePro(g, { 0, 0, 64, 64 }, { c.x - d2 / 2, c.y - d2 / 2, d2, d2 }, { 0, 0 }, 0, Alfa(Mescola(col, WHITE, 0.6f), (int)(170 * p.intensita)));
    } else {
        float base = e.zona.y + e.zona.height;
        const Texture2D& ru = RisorseFx::Tex(T_RUNE);
        for (int strato = 0; strato < 2; strato++) {
            float d = (strato ? 58 : 76) * k;
            rlPushMatrix();
            rlTranslatef(c.x, base - 2, 0);
            rlScalef(1, 0.3f, 1);
            rlRotatef(s.tempo * (strato ? -40.0f : 25.0f), 0, 0, 1);
            DrawTexturePro(ru, { 0, 0, 256, 256 }, { 0, 0, d, d }, { d / 2, d / 2 }, 0, Alfa(strato ? Mescola(col, WHITE, 0.4f) : col, (int)(220 * p.intensita)));
            rlPopMatrix();
        }
        float h = 90 * k;
        DrawTexturePro(g, { 0, 0, 64, 64 }, { c.x - 34 * k, base - h, 68 * k, h * 1.1f }, { 0, 0 }, 0, Alfa(col, (int)(45 * p.intensita * pul)));
        DrawTexturePro(g, { 0, 0, 64, 64 }, { c.x - 40 * k, base - 10 * k, 80 * k, 20 * k }, { 0, 0 }, 0, Alfa(col, (int)(110 * p.intensita)));
    }
    EndBlendMode();
}

void AggGhiaccio(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle z = e.zona;
    if (!e.iniziato) {
        e.iniziato = true;
        e.progresso = 0;
        if (p.variante >= 1) {
            for (float x = z.x + 3; x < z.x + z.width - 3; x += Casuale(5, 12)) {
                int grappolo = GetRandomValue(1, 3);
                for (int g = 0; g < grappolo; g++)
                    e.cristalli.push_back({ { x + Casuale(-2, 2), z.y + 2 }, Casuale(5, p.variante == 2 ? 20.0f : 14.0f) * p.dimensione, Casuale(-28, 28), 0 });
            }
        }
        if (p.suono) MixerFx::Suona(SuonoFx::Ghiaccio, 0.4f + 0.5f * Vicinanza(s, z, 500));
    }
    float prima = e.progresso;
    e.progresso = std::min(1.0f, e.progresso + dt * 0.45f * p.velocita);
    for (auto& c : e.cristalli) {
        float fx = (c.p.x - z.x) / std::max(1.0f, z.width);
        if (c.nato <= 0 && fx <= e.progresso) c.nato = 0.0001f;
        if (c.nato > 0) c.nato = std::min(1.0f, c.nato + dt * 2.5f);
    }
    if (prima < 1 && e.progresso >= 1 && p.suono) MixerFx::Suona(SuonoFx::Ghiaccio, 0.25f * Vicinanza(s, z, 400), 0, 1.3f);
    if (!Visibile(s, z)) return;
    int n = Quanti(e.acc, z.width / 100.0f * 4 * p.intensita, dt);
    for (int i = 0; i < n; i++) {
        float x = z.x + Casuale(0, z.width * e.progresso);
        Pt* q = Fumo(s, { x, z.y + Casuale(-2, 4) }, { Casuale(-6, 6), -Casuale(4, 12) }, 5, 22, Casuale(1.8f, 3), C(235, 245, 255), 55);
        if (q) q->vento = 0.6f;
    }
    if (Casuale(0, 1) < dt * 6 && !e.cristalli.empty()) {
        const Cristallo& c = e.cristalli[GetRandomValue(0, (int)e.cristalli.size() - 1)];
        if (c.nato >= 1) {
            float a = (c.ang - 90) * DEG2RAD;
            Pt* q = Luccica(s, { c.p.x + std::cos(a) * c.h, c.p.y + std::sin(a) * c.h }, { 0, 0 }, Casuale(3, 5), 0.5f, WHITE, C(200, 235, 255), T_FIOCCO);
            if (q) { q->vrot = 120; q->dim1 = 0.5f; }
        }
    }
}

void DisGhiaccio(const Stato& s, const Ist& e) {
    DisVolume(s, e.zona, 8, e.p.colore, std::min(1.0f, 0.75f * e.p.intensita + 0.25f), 1, { 0, 0 }, 3, e.p.variante, e.progresso);
    const Texture2D& t = RisorseFx::Tex(T_CRISTALLO);
    for (const Cristallo& c : e.cristalli) {
        if (c.nato <= 0) continue;
        float h = c.h * Liscio(0, 1, c.nato), w = h * 0.42f;
        Color col = e.p.colore.a ? Mescola(e.p.colore, WHITE, 0.5f) : C(205, 235, 255);
        DrawTexturePro(t, { 0, 0, 32, 64 }, { c.p.x, c.p.y + 2, w, h }, { w / 2, h }, c.ang, Alfa(col, 225));
    }
}

void AggElettricita(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle z = e.zona;
    if (!Visibile(s, z)) { e.segs.clear(); return; }
    Color col = ColoreO(p, C(140, 200, 255));
    if (p.variante == 1) {
        if (Casuale(0, 1) < dt * 5) {
            float a = Casuale(0, 6.28f);
            Vector2 o = { z.x + z.width / 2 + std::cos(a) * z.width / 2, z.y + z.height / 2 + std::sin(a) * z.height / 2 };
            for (int i = 0; i < 6; i++) Luccica(s, o, { Casuale(-40, 40), Casuale(-40, 40) }, Casuale(1.2f, 2), 0.35f, WHITE, col);
        }
        if (p.luce) s.luci.push_back({ e.Centro(), std::max(z.width, z.height) * 0.7f, col, 0.5f });
        if (p.suono) e.vol = Vicinanza(s, z, 320) * 0.5f;
        return;
    }
    e.prossimo -= dt;
    if (e.prossimo <= 0) {
        e.prossimo = Casuale(0.04f, 0.11f) / std::max(0.3f, p.velocita);
        e.segs.clear();
        if (Casuale(0, 1) < 0.85f * std::min(1.0f, p.intensita + 0.2f)) {
            int archi = GetRandomValue(1, 1 + (int)(2 * p.intensita));
            for (int i = 0; i < archi; i++) {
                Vector2 a = { z.x + Casuale(0, z.width), z.y + Casuale(0, z.height) };
                Vector2 b = { z.x + Casuale(0, z.width), z.y + Casuale(0, z.height) };
                if (z.width > z.height) { a.x = z.x + Casuale(0, 0.15f) * z.width; b.x = z.x + Casuale(0.85f, 1) * z.width; }
                else { a.y = z.y + Casuale(0, 0.15f) * z.height; b.y = z.y + Casuale(0.85f, 1) * z.height; }
                Saetta(e.segs, a, b, Lung({ b.x - a.x, b.y - a.y }) * 0.18f, 1, Casuale(0.5f, 1.0f), 2);
                for (int k = 0; k < 4; k++) { Pt* q = Scintilla(s, Casuale(0, 1) < 0.5f ? a : b, { Casuale(-90, 90), Casuale(-120, 40) }, 0.35f, 300, 0.9f); if (q) { q->c0 = WHITE; q->c1 = col; } }
            }
        }
    }
    if (!e.segs.empty() && p.luce) {
        Vector2 m = { (e.segs.front().a.x + e.segs.back().b.x) / 2, (e.segs.front().a.y + e.segs.back().b.y) / 2 };
        s.luci.push_back({ m, Casuale(60, 95) * p.dimensione, col, Casuale(0.7f, 1.2f) });
    }
    if (p.suono) e.vol = Vicinanza(s, z, 320) * 0.8f;
}

void AggGas(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle z = e.zona;
    if (!Visibile(s, z)) return;
    Color col = ColoreO(p, p.variante == 1 ? C(170, 190, 60) : C(115, 230, 70));
    int n = Quanti(e.acc, z.width / 100.0f * 5 * p.intensita, dt);
    for (int i = 0; i < n; i++) {
        Pt* q = s.Nuova();
        if (!q) break;
        q->pos = { z.x + Casuale(0, z.width), z.y + z.height - Casuale(0, 4) };
        q->vel = { Casuale(-4, 4), -Casuale(10, 25) }; q->durata = Casuale(1.5f, 3);
        q->dim0 = Casuale(1.5f, 3); q->dim1 = q->dim0 * 1.6f; q->c0 = Alfa(col, 0); q->c1 = Alfa(Mescola(col, WHITE, 0.3f), 200); q->c2 = Alfa(col, 0); q->meta = 0.2f;
        q->tex = T_BOLLA; q->turb = 14; q->fase = Casuale(0, 6.28f);
    }
    if (p.variante == 2) {
        int nb = Quanti(e.acc2, z.width / 100.0f * 2 * p.intensita, dt);
        for (int i = 0; i < nb; i++) e.bolle.push_back({ { z.x + Casuale(4, z.width - 4), z.y + z.height - 4 }, 0, Casuale(0.4f, 0.9f), Casuale(2, 4) });
        for (auto& b : e.bolle) {
            b.t += dt;
            if (b.t >= b.durata) { Schizzi(s, b.p, 4, Alfa(col, 220), 0.6f); Fumo(s, b.p, { 0, -10 }, 3, 16, 1.5f, col, 60); }
        }
        e.bolle.erase(std::remove_if(e.bolle.begin(), e.bolle.end(), [](const BollaL& b) { return b.t >= b.durata; }), e.bolle.end());
    }
    if (p.luce && p.variante == 2) s.luci.push_back({ { z.x + z.width / 2, z.y + z.height - 4 }, z.width * 0.6f, col, 0.5f });
    if (p.suono) e.vol = Vicinanza(s, z, 300) * 0.7f;
}

void DisGas(const Stato& s, const Ist& e) {
    Color col = ColoreO(e.p, e.p.variante == 1 ? C(170, 190, 60) : C(115, 230, 70));
    Rectangle z = e.zona;
    if (e.p.variante == 2) {   // acido: pozza che brilla sul fondo
        Rectangle pozza = { z.x, z.y + z.height - 6, z.width, 6 };
        DrawRectangleRec(pozza, Alfa(Scala(col, 0.55f), 230));
        BeginBlendMode(BLEND_ADDITIVE);
        DrawRectangleGradientV((int)z.x, (int)(z.y + z.height - 26), (int)z.width, 21, Alfa(col, 0), Alfa(col, 90));
        DrawRectangle((int)z.x, (int)(z.y + z.height - 6), (int)z.width, 1, Alfa(Mescola(col, WHITE, 0.5f), 200));
        const Texture2D& g = RisorseFx::Tex(T_GLOW);
        for (auto& b : e.bolle) { float k = Limita(b.t / b.durata, 0, 1), r = b.r * (0.4f + 0.6f * k); DrawTexturePro(g, { 0, 0, 64, 64 }, { b.p.x - r * 1.5f, b.p.y - r * 1.5f, r * 3, r * 3 }, { 0, 0 }, 0, Alfa(col, 180)); }
        EndBlendMode();
    }
    DisVolume(s, e.p.variante == 2 ? Rectangle{ z.x, z.y, z.width, z.height - 4 } : z, 3, col, (e.p.variante == 2 ? 0.45f : 0.85f) * e.p.intensita, e.p.dimensione, { 0, 0 }, 18);
}

void AggPortale(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Vector2 c = e.Centro();
    float R = 24 * p.dimensione;
    Color col = ColoreO(p, C(96, 160, 255));
    if (!Visibile(s, e.zona)) return;
    if (p.variante == 1) {
        int n = Quanti(e.acc, 50 * p.intensita, dt);
        float base = e.zona.y + e.zona.height;
        for (int i = 0; i < n; i++) {
            Pt* q = Luccica(s, { c.x + Casuale(-14, 14) * p.dimensione, base - Casuale(0, 10) }, { 0, -Casuale(60, 160) }, Casuale(1.2f, 2.6f), Casuale(0.6f, 1.2f), WHITE, col, GetRandomValue(0, 3) ? T_PUNTO : T_FIOCCO);
            if (q) q->attrito = 0;
        }
        if (p.luce) s.luci.push_back({ { c.x, base - 40 }, 110 * p.dimensione, col, 1.0f });
        if (p.suono) e.vol = Vicinanza(s, e.zona, 350) * 0.7f;
        return;
    }
    int voluti = (int)(70 * p.intensita);
    while ((int)e.orb.size() < voluti) { Orb o; o.ang = Casuale(0, 6.28f); o.r = R * Casuale(1.3f, 2.6f); o.vel = Casuale(2, 4); o.dim = Casuale(1.2f, 2.6f); o.vita = Casuale(0, 1); e.orb.push_back(o); }
    for (Orb& o : e.orb) {
        o.ang += o.vel * dt * p.velocita * (1 + 30 / (o.r + 5));
        o.r -= dt * (12 + 40 / (o.r + 2)) * p.velocita;
        if (o.r < R * 0.15f) { o.r = R * Casuale(1.6f, 2.6f); o.ang = Casuale(0, 6.28f); }
    }
    if (p.luce) s.luci.push_back({ c, 120 * p.dimensione * (1 + 0.1f * std::sin(s.tempo * 4)), col, 1.0f });
    if (p.suono) e.vol = Vicinanza(s, e.zona, 350) * 0.8f;
}

void DisPortale(const Stato& s, const Ist& e) {
    const ParamFx& p = e.p;
    Vector2 c = e.Centro();
    float R = 24 * p.dimensione;
    Color col = ColoreO(p, C(96, 160, 255));
    const Texture2D& g = RisorseFx::Tex(T_GLOW);
    if (p.variante == 1) {
        float base = e.zona.y + e.zona.height, h = 170 * p.dimensione;
        BeginBlendMode(BLEND_ADDITIVE);
        float pul = 1 + 0.15f * std::sin(s.tempo * 6);
        DrawTexturePro(g, { 0, 0, 64, 64 }, { c.x - 22 * p.dimensione * pul, base - h, 44 * p.dimensione * pul, h * 1.05f }, { 0, 0 }, 0, Alfa(col, 150));
        DrawTexturePro(g, { 0, 0, 64, 64 }, { c.x - 7 * p.dimensione, base - h, 14 * p.dimensione, h }, { 0, 0 }, 0, Alfa(WHITE, 170));
        DrawTexturePro(g, { 0, 0, 64, 64 }, { c.x - 36 * p.dimensione, base - 8 * p.dimensione, 72 * p.dimensione, 16 * p.dimensione }, { 0, 0 }, 0, Alfa(col, 200));
        EndBlendMode();
        return;
    }
    DrawTexturePro(g, { 0, 0, 64, 64 }, { c.x - R * 1.3f, c.y - R * 1.3f, R * 2.6f, R * 2.6f }, { 0, 0 }, 0, C(5, 5, 20, 235));
    BeginBlendMode(BLEND_ADDITIVE);
    for (int k = 0; k < 4; k++) {
        const Texture2D& f = RisorseFx::Tex(T_FUMO0 + k);
        float d = R * (2.4f - k * 0.3f);
        DrawTexturePro(f, { 0, 0, 128, 128 }, { c.x, c.y, d, d }, { d / 2, d / 2 }, s.tempo * (120 + k * 50) * (k % 2 ? -1 : 1), Alfa(k == 3 ? WHITE : col, k == 3 ? 60 : 110));
    }
    const Texture2D& an = RisorseFx::Tex(T_ANELLO);
    float d = R * 2.5f * (1 + 0.04f * std::sin(s.tempo * 5));
    DrawTexturePro(an, { 0, 0, 128, 128 }, { c.x - d / 2, c.y - d / 2, d, d }, { 0, 0 }, 0, Alfa(Mescola(col, WHITE, 0.4f), 230));
    const Texture2D& pu = RisorseFx::Tex(T_PUNTO);
    for (const Orb& o : e.orb) {
        float x = c.x + std::cos(o.ang) * o.r, y = c.y + std::sin(o.ang) * o.r;
        float a = Limita(o.r / (R * 0.6f), 0, 1) * Limita((R * 2.6f - o.r) / (R * 0.5f), 0, 1);
        DrawTexturePro(pu, { 0, 0, 32, 32 }, { x - o.dim * 1.5f, y - o.dim * 1.5f, o.dim * 3, o.dim * 3 }, { 0, 0 }, 0, Alfa(Mescola(col, WHITE, 0.5f), (int)(230 * a)));
    }
    EndBlendMode();
}

void AggCielo(Stato& s, Ist& e, float) {
    const ParamFx& p = e.p;
    float k = Liscio(0, 2.0f, e.t) * Limita(p.intensita, 0, 1.5f);
    Vector3 t{ 1, 1, 1 };
    float sat = 1, luce = 1, contr = 1, vig = 0.15f;
    switch (p.variante) {
        case 0: t = { 1.12f, 0.93f, 0.95f }; luce = 0.96f; sat = 1.05f; vig = 0.3f; break;              // alba
        case 1: t = { 1.04f, 1.02f, 0.96f }; sat = 1.12f; contr = 1.05f; vig = 0.12f; break;             // giorno
        case 2: t = { 1.22f, 0.86f, 0.66f }; luce = 0.92f; sat = 1.12f; contr = 1.06f; vig = 0.4f; break; // tramonto
        default: t = { 0.55f, 0.68f, 1.05f }; luce = 0.62f; sat = 0.55f; contr = 1.05f; vig = 0.55f; break;// notte
    }
    if (p.colore.a) t = { p.colore.r / 200.0f, p.colore.g / 200.0f, p.colore.b / 200.0f };
    s.tintaOb = { s.tintaOb.x * Lerp1(1, t.x, k), s.tintaOb.y * Lerp1(1, t.y, k), s.tintaOb.z * Lerp1(1, t.z, k) };
    s.satOb *= Lerp1(1, sat, k); s.luceOb *= Lerp1(1, luce, k); s.contrOb *= Lerp1(1, contr, k); s.vignOb = std::max(s.vignOb, vig * k);
}

void AggNatura(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle z = e.zona;
    if (!Visibile(s, z)) return;
    if (p.variante == 0) {
        int voluti = (int)std::min(60.0f, z.width * z.height / 2200 * p.intensita + 3);
        while ((int)e.orb.size() < voluti) { Orb o; o.p = { z.x + Casuale(0, z.width), z.y + Casuale(0, z.height) }; o.fase = Casuale(0, 6.28f); o.vel = Casuale(0.6f, 1.6f); o.ang = Casuale(0, 6.28f); e.orb.push_back(o); }
        int luci = 0;
        for (Orb& o : e.orb) {
            o.ang += (Rumore1(s.tempo * 0.7f + o.fase * 10) - 0.5f) * 4 * dt;
            o.p.x += std::cos(o.ang) * 9 * dt * p.velocita; o.p.y += std::sin(o.ang) * 6 * dt * p.velocita;
            if (o.p.x < z.x || o.p.x > z.x + z.width) o.ang = PI - o.ang;
            if (o.p.y < z.y || o.p.y > z.y + z.height) o.ang = -o.ang;
            o.p.x = Limita(o.p.x, z.x, z.x + z.width); o.p.y = Limita(o.p.y, z.y, z.y + z.height);
            float b = std::pow(std::max(0.0f, std::sin(s.tempo * o.vel + o.fase)), 3.0f);
            o.vita = b;
            if (p.luce && b > 0.5f && luci < 12) { s.luci.push_back({ o.p, 26, ColoreO(p, C(210, 255, 110)), b * 0.7f }); luci++; }
        }
        if (p.suono) e.vol = Vicinanza(s, z, 400) * 0.5f;
        return;
    }
    bool petali = p.variante == 2;
    int n = Quanti(e.acc, z.width / 100.0f * (petali ? 5 : 3) * p.intensita, dt);
    const Color foglie[] = { C(200, 125, 45), C(178, 72, 34), C(214, 176, 70), C(140, 150, 60) };
    const Color pet[] = { C(255, 190, 210), C(255, 225, 235), C(250, 160, 190) };
    for (int i = 0; i < n; i++) {
        Pt* q = s.Nuova();
        if (!q) break;
        q->pos = { z.x + Casuale(0, z.width), z.y + Casuale(0, 10) };
        q->vel = { Casuale(-6, 6), Casuale(12, 22) * p.velocita };
        q->durata = z.height / q->vel.y + 1;
        q->dim0 = q->dim1 = Casuale(petali ? 2.5f : 3.0f, petali ? 4.0f : 5.5f) * p.dimensione;
        Color c = p.colore.a ? p.colore : (petali ? pet[GetRandomValue(0, 2)] : foglie[GetRandomValue(0, 3)]);
        q->c0 = Alfa(c, 0); q->c1 = c; q->c2 = Alfa(c, 0); q->meta = 0.1f;
        q->tex = petali ? T_PETALO : T_FOGLIA; q->rot = Casuale(0, 360); q->vrot = Casuale(-200, 200);
        q->turb = 40; q->fase = Casuale(0, 6.28f); q->vento = 0.8f; q->gira = Casuale(2, 5);
    }
}

void DisLucciole(const Stato& s, const Ist& e) {
    const Texture2D& g = RisorseFx::Tex(T_GLOW);
    const Texture2D& pu = RisorseFx::Tex(T_PUNTO);
    Color col = ColoreO(e.p, C(210, 255, 110));
    BeginBlendMode(BLEND_ADDITIVE);
    for (const Orb& o : e.orb) {
        float b = o.vita;
        if (b < 0.02f) continue;
        DrawTexturePro(g, { 0, 0, 64, 64 }, { o.p.x - 7, o.p.y - 7, 14, 14 }, { 0, 0 }, 0, Alfa(col, (int)(110 * b)));
        DrawTexturePro(pu, { 0, 0, 32, 32 }, { o.p.x - 2, o.p.y - 2, 4, 4 }, { 0, 0 }, 0, Alfa(Mescola(col, WHITE, 0.6f), (int)(255 * b)));
    }
    EndBlendMode();
    (void)s;
}

void AggFumo(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    if (!Visibile(s, e.zona, 200)) return;
    Vector2 b = e.Base();
    float k = p.dimensione;
    bool vapore = p.variante == 1, nero = p.variante == 2;
    Color c = ColoreO(p, vapore ? C(236, 240, 245) : (nero ? C(30, 28, 27) : C(96, 92, 88)));
    int n = Quanti(e.acc, (vapore ? 16 : 10) * p.intensita * (0.6f + e.zona.width / 40), dt);
    for (int i = 0; i < n; i++) {
        Pt* q = Fumo(s, { b.x + Casuale(-0.4f, 0.4f) * e.zona.width, b.y - Casuale(0, 4) }, { Casuale(-5, 5), -Casuale(18, 32) * k * p.velocita * (vapore ? 1.4f : 1) },
                     5 * k, (vapore ? 26 : 42) * k, vapore ? Casuale(1.3f, 2.2f) : Casuale(3, 5), c, vapore ? 120 : (nero ? 200 : 140));
        if (q) { q->meta = 0.12f; q->grav = -6; }
    }
    if (p.suono && vapore) e.vol = Vicinanza(s, e.zona, 300) * 0.4f;
}

void AggRaggi(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle z = e.zona;
    if (!Visibile(s, z)) return;
    int voluti = (int)std::min(50.0f, z.width * z.height / 1800 * p.intensita);
    while ((int)e.orb.size() < voluti) { Orb o; o.p = { z.x + Casuale(0, z.width), z.y + Casuale(0, z.height) }; o.fase = Casuale(0, 6.28f); o.dim = Casuale(0.6f, 1.4f); e.orb.push_back(o); }
    for (Orb& o : e.orb) {
        o.p.x += (std::sin(s.tempo * 0.3f + o.fase) * 3 + s.ventoScena * 0.05f) * dt;
        o.p.y += (std::cos(s.tempo * 0.2f + o.fase * 2) * 2 + 1.5f) * dt;
        if (o.p.y > z.y + z.height) o.p.y = z.y;
        if (o.p.x > z.x + z.width) o.p.x = z.x;
        if (o.p.x < z.x) o.p.x = z.x + z.width;
    }
}

void DisRaggi(const Stato& s, const Ist& e) {
    Color col = ColoreO(e.p, C(255, 240, 185));
    DisVolume(s, e.zona, 7, col, 0.55f * e.p.intensita, 1, { 0, 0 }, 20, e.p.variante, 1, true);
    const Texture2D& pu = RisorseFx::Tex(T_PUNTO);
    BeginBlendMode(BLEND_ADDITIVE);
    for (const Orb& o : e.orb) {
        float b = 0.4f + 0.6f * std::sin(s.tempo * 1.5f + o.fase);
        DrawTexturePro(pu, { 0, 0, 32, 32 }, { o.p.x - o.dim, o.p.y - o.dim, o.dim * 2, o.dim * 2 }, { 0, 0 }, 0, Alfa(col, (int)(170 * std::max(0.0f, b))));
    }
    EndBlendMode();
}

void AggAcqua(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle z = e.zona;
    Vector2 h = s.v.eroe;
    bool dentro = h.x > z.x && h.x < z.x + z.width && h.y > z.y + 2 && h.y < z.y + z.height + 20;
    if (dentro != e.eroeDentro && std::fabs(s.v.eroeVel.y) > 50) {
        Color c = C(220, 238, 255, 230);
        for (int i = 0; i < 22; i++) {
            Pt* q = s.Nuova();
            if (!q) break;
            q->pos = { h.x + Casuale(-5, 5), z.y + 2 }; q->vel = { Casuale(-70, 70), -Casuale(80, 230) * std::min(1.5f, std::fabs(s.v.eroeVel.y) / 200) };
            q->durata = Casuale(0.4f, 0.8f); q->dim0 = Casuale(1.2f, 2.4f); q->dim1 = 0.8f; q->c0 = c; q->c1 = c; q->c2 = Alfa(c, 0); q->meta = 0.7f;
            q->tex = T_PUNTO; q->grav = 520;
        }
        Anello(s, { h.x, z.y + 3 }, 4, 34, 0.6f, C(235, 245, 255, 160), 0.25f, false);
        if (p.suono) MixerFx::Suona(SuonoFx::Splash, 0.8f, 0, Casuale(0.9f, 1.1f));
    }
    e.eroeDentro = dentro;
    if (dentro && std::fabs(s.v.eroeVel.x) > 20) {
        e.passo += std::fabs(s.v.eroeVel.x) * dt;
        if (e.passo > 18) { e.passo = 0; Anello(s, { h.x, z.y + 3 }, 3, 20, 0.8f, C(235, 245, 255, 110), 0.25f, false); }
    }
    if (Visibile(s, z)) {
        int n = Quanti(e.acc, z.width / 100.0f * 1.2f * p.intensita, dt);
        for (int i = 0; i < n; i++) {
            Pt* q = s.Nuova();
            if (!q) break;
            q->pos = { z.x + Casuale(0, z.width), z.y + z.height - Casuale(0, 8) };
            q->vel = { 0, -Casuale(18, 35) }; q->durata = (z.height - 6) / 26.0f;
            q->dim0 = Casuale(1.2f, 2.5f); q->dim1 = q->dim0 * 1.4f; q->c0 = C(220, 240, 255, 0); q->c1 = C(220, 240, 255, 150); q->c2 = C(220, 240, 255, 0); q->meta = 0.2f;
            q->tex = T_BOLLA; q->turb = 12; q->fase = Casuale(0, 6.28f); q->strato = 0;
        }
    }
    if (p.suono) e.vol = Vicinanza(s, z, 420) * (p.variante == 2 ? 1.0f : 0.55f);
}

void AggCascata(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle z = e.zona;
    if (!Visibile(s, z, 200)) return;
    bool piccola = p.variante == 1;
    float base = z.y + z.height;
    float terra = TerraSotto(s, z.x + z.width / 2, z.y + z.height * 0.5f, z.height);
    if (terra < 1e8f) base = std::min(base, terra);
    e.colpo = { z.x + z.width / 2, base };
    int n = Quanti(e.acc, (piccola ? 7 : 20) * p.intensita * (z.width / 32), dt);
    for (int i = 0; i < n; i++) {
        Pt* q = Fumo(s, { z.x + Casuale(0, z.width), base - Casuale(0, 6) }, { Casuale(-22, 22), -Casuale(8, 30) }, 8, piccola ? 22.0f : 44.0f, Casuale(1.3f, 2.4f), C(235, 243, 250), piccola ? 70 : 95, 1);
        if (q) q->vento = 0.8f;
    }
    int ns = Quanti(e.acc2, (piccola ? 18 : 45) * p.intensita * (z.width / 32), dt);
    for (int i = 0; i < ns; i++) {
        Pt* q = s.Nuova();
        if (!q) break;
        q->pos = { z.x + Casuale(0, z.width), base - 2 }; q->vel = { Casuale(-70, 70), -Casuale(40, 130) };
        q->durata = Casuale(0.4f, 0.8f); q->dim0 = Casuale(1, 1.8f); q->dim1 = 0.7f;
        q->c0 = q->c1 = C(235, 245, 255, 220); q->c2 = C(235, 245, 255, 0); q->meta = 0.6f; q->tex = T_PUNTO; q->grav = 380;
    }
    if (p.suono) e.vol = Vicinanza(s, z, 450) * (piccola ? 0.5f : 1);
}

void DisCascata(const Stato& s, const Ist& e) {
    Rectangle z = e.zona;
    float base = e.colpo.y > 0 ? e.colpo.y : z.y + z.height;
    Rectangle r = { z.x, z.y, z.width, std::max(4.0f, base - z.y) };
    DisVolume(s, r, 6, ColoreO(e.p, C(110, 165, 215)), 1.0f, 1, { 0, 0 }, 0, e.p.variante);
    const Texture2D& g = RisorseFx::Tex(T_GLOW);
    float w = z.width * 1.8f + 20;
    DrawTexturePro(g, { 0, 0, 64, 64 }, { z.x + z.width / 2 - w / 2, base - 9, w, 16 }, { 0, 0 }, 0, C(245, 250, 255, 210));
}

void AggSubacqueo(Stato& s, Ist& e, float dt) {
    const ParamFx& p = e.p;
    Rectangle z = e.zona;
    if (!Visibile(s, z)) return;
    Rectangle V = s.vista;
    float x0 = std::max(z.x, V.x), x1 = std::min(z.x + z.width, V.x + V.width);
    if (x1 <= x0) return;
    int n = Quanti(e.acc, (x1 - x0) / 100.0f * 6 * p.intensita, dt);
    for (int i = 0; i < n; i++) {
        Pt* q = s.Nuova();
        if (!q) break;
        q->pos = { Casuale(x0, x1), std::min(z.y + z.height, V.y + V.height + 5) };
        q->vel = { 0, -Casuale(18, 42) }; q->durata = (q->pos.y - z.y) / 30.0f;
        q->dim0 = Casuale(1.2f, 3.5f); q->dim1 = q->dim0 * 1.3f; q->c0 = C(220, 245, 255, 0); q->c1 = C(220, 245, 255, 170); q->c2 = C(220, 245, 255, 0); q->meta = 0.1f;
        q->tex = T_BOLLA; q->turb = 18; q->fase = Casuale(0, 6.28f);
    }
    if (p.variante == 1) {
        int nn = Quanti(e.acc2, (x1 - x0) / 100.0f * 4, dt);
        for (int i = 0; i < nn; i++) {
            Pt* q = s.Nuova();
            if (!q) break;
            q->pos = { Casuale(x0, x1), Casuale(V.y, V.y + V.height) }; q->vel = { Casuale(-3, 3), Casuale(2, 6) }; q->durata = Casuale(4, 7);
            q->dim0 = q->dim1 = Casuale(0.6f, 1.2f); q->c0 = C(200, 230, 240, 0); q->c1 = C(200, 230, 240, 120); q->c2 = C(200, 230, 240, 0); q->tex = T_PUNTO;
        }
    }
    if (p.suono) e.vol = Vicinanza(s, z, 200) * 0.6f;
}

void AggNuvole(Stato& s, Ist& e, float) {
    if (e.p.variante == 1) { s.luceOb *= 0.86f; s.satOb *= 0.85f; s.contrOb *= 0.95f; }
    else s.luceOb *= 0.97f;
}

// --- Particelle -------------------------------------------------------------------------------------------
void AggiornaParticelle(Stato& s, float dt) {
    float W = s.ventoScena;
    // Gli schizzi nascono in un elenco a parte: aggiungerli a s.pt mentre lo si scorre
    // sposterebbe la memoria sotto i piedi del ciclo (gioco che si chiude da solo con la pioggia).
    std::vector<Pt> nuove;
    for (Pt& p : s.pt) {
        p.vita += dt;
        p.vel.y += p.grav * dt;
        if (p.attrito > 0) { float k = std::max(0.0f, 1 - p.attrito * dt); p.vel.x *= k; if (p.grav == 0 || p.tipo == P_FIAMMA) p.vel.y *= k; }
        if (p.vento > 0) p.vel.x += (W * p.vento - p.vel.x) * std::min(1.0f, 1.2f * p.vento * dt) * (W != 0);
        if (p.turb > 0) p.vel.x += std::sin(p.vita * 5.5f + p.fase) * p.turb * dt * 3;
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        p.rot += p.vrot * dt;
        if (p.tipo == P_FIAMMA) p.rot = std::atan2(p.vel.x, -p.vel.y) * RAD2DEG * 0.8f;
        if (p.tipo == P_NORMALE || p.tipo == P_FIAMMA || !s.v.solido) continue;
        if (!Solido(s, p.pos.x, p.pos.y)) continue;
        float sup = std::floor(p.pos.y / TILE) * TILE;
        switch (p.tipo) {
            case P_GOCCIA: {
                p.vita = p.durata;
                if (s.pt.size() + nuove.size() > 8000) break;
                Vector2 o = { p.pos.x, sup };
                Color c = Alfa(p.c1, 170);
                for (int i = 0; i < 2; i++) {
                    Pt q; q.pos = o; q.vel = { Casuale(-40, 40) + p.vel.x * 0.1f, -Casuale(25, 70) }; q.durata = Casuale(0.15f, 0.3f);
                    q.dim0 = 1.0f; q.dim1 = 0.6f; q.c0 = c; q.c1 = c; q.c2 = Alfa(c, 0); q.tex = T_PUNTO; q.grav = 500;
                    nuove.push_back(q);
                }
                Pt r; r.pos = { o.x, o.y + 0.5f }; r.durata = 0.22f; r.dim0 = 1.5f; r.dim1 = 7; r.aspetto = 0.3f;
                r.c0 = Alfa(c, 150); r.c1 = Alfa(c, 70); r.c2 = Alfa(c, 0); r.tex = T_ANELLO;
                nuove.push_back(r);
                break;
            }
            case P_GRANDINE:
                p.pos.y = sup - 1; p.vel.y = -std::fabs(p.vel.y) * Casuale(0.25f, 0.4f); p.vel.x += Casuale(-40, 40);
                if (++p.rimbalzi > 2) p.vita = p.durata;
                break;
            case P_ROCCIA:
                p.pos.y = sup - p.dim0 * 0.4f;
                if (std::fabs(p.vel.y) > 60 && s.pt.size() < 8000) {
                    for (int i = 0; i < 2; i++) { Pt q; q.pos = p.pos; q.vel = { Casuale(-30, 30), -Casuale(4, 16) }; q.durata = Casuale(0.8f, 1.4f); q.dim0 = p.dim0 * 1.2f; q.dim1 = p.dim0 * 3.5f; q.c0 = C(150, 135, 118, 0); q.c1 = C(150, 135, 118, 110); q.c2 = C(150, 135, 118, 0); q.meta = 0.2f; q.tex = (unsigned char)(T_FUMO0 + i); q.rot = Casuale(0, 360); nuove.push_back(q); }
                }
                p.vel.y = -std::fabs(p.vel.y) * 0.32f; p.vel.x = p.vel.x * 0.6f + Casuale(-25, 25); p.vrot *= 0.6f;
                if (++p.rimbalzi > 2 || std::fabs(p.vel.y) < 20) { p.vel = { 0, 0 }; p.grav = 0; p.vrot = 0; p.tipo = P_NORMALE; p.durata = std::min(p.durata, p.vita + 1.0f); }
                break;
            case P_SCINTILLA:
                p.pos.y = sup - 0.5f;
                if (p.rimbalzi++ == 0) { p.vel.y = -std::fabs(p.vel.y) * 0.3f; p.vel.x *= 0.5f; }
                else p.vita = p.durata;
                break;
            case P_LAVA:
                p.vita = p.durata;
                break;
            case P_NEVE:
                p.pos.y = sup - 0.5f; p.vel = { 0, 0 }; p.turb = 0; p.tipo = P_NORMALE; p.durata = p.vita + Casuale(1.0f, 2.5f); p.c1 = p.c0;
                break;
            default: break;
        }
    }
    s.pt.insert(s.pt.end(), nuove.begin(), nuove.end());
    s.pt.erase(std::remove_if(s.pt.begin(), s.pt.end(), [](const Pt& p) { return p.vita >= p.durata; }), s.pt.end());
}

void DisParticelle(const Stato& s, int strato) {
    for (int modo = 0; modo < 2; modo++) {
        if (modo == 1) BeginBlendMode(BLEND_ADDITIVE);
        for (const Pt& p : s.pt) {
            // le fiamme (luce che si somma) hanno anche un "corpo" normale: cosi' si vedono pure davanti al cielo bianco
            bool corpo = modo == 0 && p.add == 1 && p.tex == T_FIAMMA;
            if ((p.add != modo && !corpo) || p.strato != strato) continue;
            float k = Limita(p.vita / p.durata, 0, 1);
            Color c = k < p.meta ? Mescola(p.c0, p.c1, k / std::max(0.001f, p.meta)) : Mescola(p.c1, p.c2, (k - p.meta) / std::max(0.001f, 1 - p.meta));
            if (corpo) c = { (unsigned char)std::min(255.0f, c.r * 1.0f), (unsigned char)(c.g * 0.48f), (unsigned char)(c.b * 0.18f), (unsigned char)std::min(255.0f, c.a * 0.9f) };
            if (c.a == 0) continue;
            float d = Lerp1(p.dim0, p.dim1, k);
            const Texture2D& t = RisorseFx::Tex(p.tex);
            Rectangle src = { 0, 0, (float)t.width, (float)t.height };
            if (p.allunga > 0) {
                float v = Lung(p.vel);
                float L = std::max(d * 2, v * p.allunga);
                float ang = std::atan2(p.vel.y, p.vel.x) * RAD2DEG - 90;
                DrawTexturePro(t, src, { p.pos.x, p.pos.y, d, L }, { d / 2, L }, ang, c);
            } else {
                float h = d * p.aspetto;
                float w = d;
                if (p.gira > 0) w *= 0.25f + 0.75f * std::fabs(std::sin(p.vita * p.gira + p.fase));
                if (p.tex == T_FIAMMA) DrawTexturePro(t, src, { p.pos.x, p.pos.y, w, h }, { w / 2, h * 0.8f }, p.rot, c);
                else DrawTexturePro(t, src, { p.pos.x, p.pos.y, w, h }, { w / 2, h / 2 }, p.rot, c);
            }
        }
        if (modo == 1) EndBlendMode();
    }
}

bool ShaderOk(Shader s) { return s.id != 0 && s.id != rlGetShaderIdDefault(); }

SuonoFx LoopDi(const Ist& e) {
    switch ((Fx)e.tipo) {
        case Fx::Fuoco: return SuonoFx::Fuoco;
        case Fx::Lava: return SuonoFx::Lava;
        case Fx::Scintille: return SuonoFx::Sfrigolio;
        case Fx::Pioggia: return SuonoFx::Pioggia;
        case Fx::Acqua: return SuonoFx::Acqua;
        case Fx::Cascata: return SuonoFx::Cascata;
        case Fx::Subacqueo: return SuonoFx::Bolle;
        case Fx::Neve: return e.p.variante == 2 ? SuonoFx::Grandine : SuonoFx::Vento;
        case Fx::Vento: return SuonoFx::Vento;
        case Fx::Tornado: return SuonoFx::Tornado;
        case Fx::Terremoto: return SuonoFx::TerremotoLoop;
        case Fx::Sabbia: return SuonoFx::Sabbia;
        case Fx::Incantesimo: return SuonoFx::Aura;
        case Fx::Elettricita: return SuonoFx::Elettrico;
        case Fx::Gas: return SuonoFx::Gas;
        case Fx::Portale: return SuonoFx::Portale;
        case Fx::Natura: return SuonoFx::Grilli;
        case Fx::Fumo: return SuonoFx::Gas;
        default: return SuonoFx::Totale;
    }
}

int Priorita(int tipo) {   // ordine di disegno dietro: prima l'acqua e la lava, poi cio' che ci sta sopra
    switch ((Fx)tipo) {
        case Fx::Raggi: return 0;
        case Fx::Cascata: return 1;
        case Fx::Lava: return 2;
        case Fx::Fango: return 2;
        case Fx::Ghiaccio: return 3;
        default: return 4;
    }
}

RenderTexture2D& TexturaPost(int w, int h) {
    static RenderTexture2D rt{};
    if (rt.id == 0 || rt.texture.width != w || rt.texture.height != h) {
        if (rt.id) UnloadRenderTexture(rt);
        rt = LoadRenderTexture(w, h);
    }
    return rt;
}
}

// --- MotoreEffetti ------------------------------------------------------------------------------------

MotoreEffetti::MotoreEffetti() : s(new Stato) {}
MotoreEffetti::~MotoreEffetti() = default;
MotoreEffetti::MotoreEffetti(const MotoreEffetti& o) : s(new Stato(*o.s)) { audio = o.audio; volume = o.volume; scossa = o.scossa; lampo = o.lampo; ventoScena = o.ventoScena; }
MotoreEffetti& MotoreEffetti::operator=(const MotoreEffetti& o) {
    if (this != &o) { s.reset(new Stato(*o.s)); audio = o.audio; volume = o.volume; scossa = o.scossa; lampo = o.lampo; ventoScena = o.ventoScena; }
    return *this;
}

void MotoreEffetti::Imposta(const std::vector<EffettoMappa>& lista) {
    s->pt.clear();
    s->ist.clear();
    s->onde.clear();
    for (const auto& m : lista) {
        Ist e;
        e.id = s->prossimoId++;
        e.tipo = Limita((float)m.tipo, 0, NumeroEffetti() - 1) == m.tipo ? m.tipo : 0;
        e.nome = m.nome; e.zona = m.zona; e.p = m.p; e.acceso = m.attivo; e.posato = true;
        const InfoFx& inf = InfoEffetto(e.tipo);
        e.durata = m.p.durata > 0 ? m.p.durata : inf.durata;
        // i Colpi posati partono solo se hanno "ogni" (o se la Logica li accende)
        if (inf.forma == FormaFx::Colpo) { e.prossimo = m.p.ogni > 0 ? Casuale(0.5f, 1.0f) * m.p.ogni : 0; if (m.p.ogni <= 0) e.acceso = false; }
        s->ist.push_back(e);
    }
}

void MotoreEffetti::Ritocca(const std::vector<EffettoMappa>& lista) {
    std::vector<Ist*> posati;
    for (Ist& e : s->ist) if (e.posato) posati.push_back(&e);
    bool uguali = posati.size() == lista.size();
    for (size_t i = 0; uguali && i < lista.size(); i++) if (posati[i]->tipo != lista[i].tipo) uguali = false;
    if (!uguali) { Imposta(lista); return; }
    for (size_t i = 0; i < lista.size(); i++) {
        Ist& e = *posati[i];
        const EffettoMappa& m = lista[i];
        const InfoFx& inf = InfoEffetto(e.tipo);
        bool cambiaVariante = e.p.variante != m.p.variante;
        e.nome = m.nome; e.zona = m.zona; e.p = m.p;
        e.durata = m.p.durata > 0 ? m.p.durata : inf.durata;
        if (inf.forma == FormaFx::Colpo) {
            if (m.p.ogni > 0 && !e.acceso) { e.acceso = true; e.finito = false; e.t = 0; e.iniziato = false; e.prossimo = 0.5f; }
            if (m.p.ogni <= 0 && e.prossimo > 0) e.prossimo = 0;
        } else if (e.acceso != m.attivo) {
            if (m.attivo) { e.t = 0; e.iniziato = false; e.progresso = 0; e.cristalli.clear(); }
            e.acceso = m.attivo;
        }
        if (cambiaVariante) { e.iniziato = false; e.cristalli.clear(); e.orb.clear(); e.bolle.clear(); }
    }
}

void MotoreEffetti::Ritocca(int id, const ParamFx& p, Rectangle zona) {
    for (Ist& e : s->ist) if (e.id == id) {
        if (e.p.variante != p.variante) { e.iniziato = false; e.cristalli.clear(); e.orb.clear(); e.bolle.clear(); }
        e.p = p; e.zona = zona;
        if (InfoEffetto(e.tipo).forma != FormaFx::Colpo) e.durata = p.durata > 0 ? p.durata : 0;
    }
}

bool MotoreEffetti::Esiste(int id) const {
    for (const Ist& e : s->ist) if (e.id == id && !e.finito) return true;
    return false;
}

void MotoreEffetti::Silenzio() { MixerFx::IniziaFotogramma(); MixerFx::FineFotogramma(0); gAudio.smorzaMusica = 1; }

int MotoreEffetti::Avvia(int tipo, Vector2 pos, const ParamFx& p, float durata, Vector2 dim) {
    if (tipo < 0 || tipo >= NumeroEffetti()) return -1;
    Ist e;
    e.id = s->prossimoId++;
    e.tipo = tipo; e.p = p;
    const InfoFx& inf = InfoEffetto(tipo);
    float w = dim.x > 0 ? dim.x : 0, h = dim.y > 0 ? dim.y : 0;
    switch (inf.forma) {
        case FormaFx::Punto: if (w <= 0) w = 24; if (h <= 0) h = 24; e.zona = { pos.x - w / 2, pos.y - h, w, h }; break;
        case FormaFx::Zona: if (w <= 0) w = 96; if (h <= 0) h = 48; e.zona = { pos.x - w / 2, pos.y - h, w, h }; break;
        default: if (w <= 0) w = 16; if (h <= 0) h = 16; e.zona = { pos.x - w / 2, pos.y - h, w, h }; break;
    }
    e.durata = durata > 0 ? durata : (p.durata > 0 ? p.durata : inf.durata);
    s->ist.push_back(e);
    return e.id;
}

void MotoreEffetti::Accendi(const std::string& nome, bool acceso) {
    // per nome; se nessun effetto ha quel nome vale il tipo ("fuoco" = tutti i fuochi della mappa)
    bool perNome = nome == "tutti";
    for (const Ist& e : s->ist) if (e.nome == nome) perNome = true;
    int tipo = -1, variante = -1;
    if (!perNome && !EffettoDaTesto(nome, tipo, variante)) return;
    for (Ist& e : s->ist) {
        if (perNome ? (nome != "tutti" && e.nome != nome) : e.tipo != tipo) continue;
        if (InfoEffetto(e.tipo).forma == FormaFx::Colpo) {
            if (acceso) { e.t = 0; e.iniziato = false; e.finito = false; e.acceso = true; e.segs.clear(); e.crepe.clear(); e.tScarica = 0; e.prossimo = e.p.ogni > 0 ? e.p.ogni : 0; }
            else e.acceso = false;
            continue;
        }
        if (acceso && !e.acceso) { e.t = 0; e.iniziato = false; e.progresso = 0; e.cristalli.clear(); }
        e.acceso = acceso;
    }
}

void MotoreEffetti::Ferma(int id) {
    for (Ist& e : s->ist) if (e.id == id) e.finito = true;
}

void MotoreEffetti::Svuota() { s->pt.clear(); s->ist.clear(); s->onde.clear(); s->luci.clear(); scossa = lampo = ventoScena = 0; }
bool MotoreEffetti::Vuoto() const { return s->ist.empty() && s->pt.empty(); }

void MotoreEffetti::Aggiorna(float dt, const VistaFx& v) {
    Stato& S = *s;
    S.v = v;
    S.tempo += dt;
    S.vista = { v.cx + VW / 2.0f - VW / (2 * v.zoom), v.cy + VH / 2.0f - VH / (2 * v.zoom), VW / v.zoom, VH / v.zoom };
    S.luci.clear();
    S.ventoScena = 0;
    S.nebbiaSchermo = 0;
    S.tintaOb = { 1, 1, 1 }; S.satOb = 1; S.contrOb = 1; S.luceOb = 1; S.vignOb = 0;
    S.lampo = std::max(0.0f, S.lampo - dt * 6);
    S.scossa = std::max(0.0f, S.scossa - dt * 2.2f);
    // prima il vento (piega tutto il resto)
    for (Ist& e : S.ist) if (e.acceso && !e.finito && (e.tipo == (int)Fx::Vento)) AggVento(S, e, dt);
    for (Ist& e : S.ist) if (e.acceso && !e.finito && e.tipo == (int)Fx::Sabbia) AggSabbia(S, e, dt);
    for (Ist& e : S.ist) {
        e.vol = 0;
        const InfoFx& inf = InfoEffetto(e.tipo);
        // i Colpi che si ripetono da soli ("ogni tot secondi")
        if (inf.forma == FormaFx::Colpo && e.posato && e.p.ogni > 0 && e.acceso) {
            if (e.finito || !e.iniziato) {
                e.prossimo -= dt;
                if (e.prossimo <= 0) { e.t = 0; e.iniziato = false; e.finito = false; e.segs.clear(); e.crepe.clear(); e.tScarica = 0; e.prossimo = e.p.ogni * Casuale(0.6f, 1.4f); }
                else if (e.finito) continue;
            }
        }
        if (!e.acceso || e.finito) continue;
        e.t += dt;
        switch ((Fx)e.tipo) {
            case Fx::Fuoco: AggFuoco(S, e, dt); break;
            case Fx::Esplosione: AggEsplosione(S, e, dt); if (e.t > e.durata) e.finito = true; break;
            case Fx::Lava: AggLava(S, e, dt); break;
            case Fx::Calore: break;
            case Fx::Scintille: AggScintille(S, e, dt); break;
            case Fx::Pioggia: AggPioggia(S, e, dt); break;
            case Fx::Acqua: AggAcqua(S, e, dt); break;
            case Fx::Cascata: AggCascata(S, e, dt); break;
            case Fx::Subacqueo: AggSubacqueo(S, e, dt); break;
            case Fx::Neve: AggNeve(S, e, dt); break;
            case Fx::Vento: case Fx::Sabbia: break;
            case Fx::Fulmine: AggFulmine(S, e, dt); break;
            case Fx::Lampo: {
                if (!e.iniziato) { e.iniziato = true; }
                float t = e.t, L = std::exp(-t * 9) + (t > 0.13f ? 0.7f * std::exp(-(t - 0.13f) * 11) : 0);
                S.lampo = std::max(S.lampo, Limita(L, 0, 1) * std::min(1.0f, e.p.intensita));
                S.coloreLampo = ColoreO(e.p, e.p.variante == 1 ? C(200, 160, 255) : C(225, 232, 255));
                if (e.t > (e.durata > 0 ? e.durata : 0.5f)) e.finito = true;
                break;
            }
            case Fx::Tuono: AggTuono(S, e, dt); if (e.t > (e.durata > 0 ? e.durata : 3.5f)) e.finito = true; break;
            case Fx::Nebbia: AggNebbia(S, e, dt); break;
            case Fx::Nuvole: AggNuvole(S, e, dt); break;
            case Fx::Tornado: AggTornado(S, e, dt); break;
            case Fx::Terremoto: AggTerremoto(S, e, dt); break;
            case Fx::Frana: AggFrana(S, e, dt); break;
            case Fx::Fango: AggFango(S, e, dt); break;
            case Fx::Incantesimo: AggIncantesimo(S, e, dt); break;
            case Fx::Ghiaccio: AggGhiaccio(S, e, dt); break;
            case Fx::Elettricita: AggElettricita(S, e, dt); break;
            case Fx::Gas: AggGas(S, e, dt); break;
            case Fx::Portale: AggPortale(S, e, dt); break;
            case Fx::Cielo: AggCielo(S, e, dt); break;
            case Fx::Natura: AggNatura(S, e, dt); break;
            case Fx::Fumo: AggFumo(S, e, dt); break;
            case Fx::Raggi: AggRaggi(S, e, dt); break;
            default: break;
        }
        // effetti a tempo (accesi dalla Logica con una durata)
        if (inf.forma != FormaFx::Colpo && e.durata > 0 && e.t > e.durata) e.finito = true;
    }
    // via gli effetti comandati e finiti (quelli posati restano per essere riaccesi)
    S.ist.erase(std::remove_if(S.ist.begin(), S.ist.end(), [](const Ist& e) { return e.finito && !e.posato; }), S.ist.end());
    for (auto& o : S.onde) { o.t += dt; o.r += o.vel * dt; }
    S.onde.erase(std::remove_if(S.onde.begin(), S.onde.end(), [](const Stato::Onda& o) { return o.t >= o.durata; }), S.onde.end());
    AggiornaParticelle(S, dt);
    if (std::getenv("FX_DEBUG")) { static int k = 0; if (++k % 15 == 0) { int tipi[8] = {}; for (auto& q : S.pt) tipi[q.tipo]++; std::fprintf(stderr, "pt %d ist %d vista %.0f,%.0f %.0fx%.0f norm %d neve %d\n", (int)S.pt.size(), (int)S.ist.size(), S.vista.x, S.vista.y, S.vista.width, S.vista.height, tipi[0], tipi[6]); } }
    // colore della scena: si avvicina dolcemente
    float k = std::min(1.0f, dt * 2.5f);
    S.tinta = { Lerp1(S.tinta.x, S.tintaOb.x, k), Lerp1(S.tinta.y, S.tintaOb.y, k), Lerp1(S.tinta.z, S.tintaOb.z, k) };
    S.sat = Lerp1(S.sat, S.satOb, k); S.contr = Lerp1(S.contr, S.contrOb, k); S.luce = Lerp1(S.luce, S.luceOb, k); S.vign = Lerp1(S.vign, S.vignOb, k);
    // suoni
    if (audio) {
        MixerFx::IniziaFotogramma();
        for (const Ist& e : S.ist) {
            if (!e.acceso || e.finito || !e.p.suono || e.vol <= 0.001f) continue;
            SuonoFx l = LoopDi(e);
            if (l != SuonoFx::Totale) MixerFx::Loop(l, e.vol * volume);
        }
        MixerFx::FineFotogramma(dt);
    }
    scossa = Limita(S.scossa, 0, 1.5f);
    lampo = Limita(S.lampo, 0, 1);
    coloreLampo = S.coloreLampo;
    ventoScena = S.ventoScena;
}

void MotoreEffetti::Camera(float cx, float cy, float zoom) const { s->camX = cx; s->camY = cy; s->zoom = zoom; }

void MotoreEffetti::DisegnaDietro() const {
    if (!RisorseFx::Pronte()) RisorseFx::Prepara();
    if (!RisorseFx::Pronte()) return;
    const Stato& S = *s;
    for (int pr = 0; pr <= 4; pr++)
        for (const Ist& e : S.ist) {
            if (!e.acceso || e.finito || Priorita(e.tipo) != pr) continue;
            if (!Visibile(S, e.zona, 60) && InfoEffetto(e.tipo).forma != FormaFx::Scena) continue;
            switch ((Fx)e.tipo) {
                case Fx::Raggi: break;
                case Fx::Cascata: DisCascata(S, e); break;
                case Fx::Lava: DisLava(S, e); break;
                case Fx::Fango: DisFango(S, e); break;
                case Fx::Ghiaccio: DisGhiaccio(S, e); break;
                case Fx::Fuoco: { BeginBlendMode(BLEND_ADDITIVE); DisFuocoBase(S, e); EndBlendMode(); break; }
                case Fx::Incantesimo: DisIncantesimo(S, e); break;
                case Fx::Tornado: DisTornado(S, e); break;
                default: break;
            }
        }
    for (const Ist& e : S.ist) if (e.tipo == (int)Fx::Terremoto && !e.crepe.empty()) DisCrepe(e);
    DisParticelle(S, 0);
}

void MotoreEffetti::DisegnaDavanti() const {
    if (!RisorseFx::Pronte()) return;
    const Stato& S = *s;
    DisParticelle(S, 1);
    bool postOk = ShaderOk(RisorseFx::Post());
    for (const Ist& e : S.ist) {
        if (!e.acceso || e.finito) continue;
        bool vis = InfoEffetto(e.tipo).forma == FormaFx::Scena || Visibile(S, e.zona, 60);
        switch ((Fx)e.tipo) {
            case Fx::Nebbia: {
                if (!vis) break;
                const float dens[] = { 0.45f, 0.85f, 0.7f };
                Color c = ColoreO(e.p, e.p.variante == 2 ? C(160, 178, 150) : C(205, 212, 220));
                DisVolume(S, e.zona, 0, c, dens[std::min(2, e.p.variante)] * e.p.intensita, e.p.dimensione, { (S.ventoScena * 0.05f + e.p.vento * 4 + 1.5f) * e.p.velocita, 0 }, 40, e.p.variante);
                break;
            }
            case Fx::Gas: if (vis) DisGas(S, e); break;
            case Fx::Elettricita:
                if (!vis) break;
                if (e.p.variante == 1) DisVolume(S, e.zona, 5, ColoreO(e.p, C(140, 200, 255)), e.p.intensita, 1, { 0, 0 }, 0, 0, 1, true);
                else DisSegmenti(e.segs, 1, ColoreO(e.p, C(140, 200, 255)), 0.6f * e.p.dimensione);
                break;
            case Fx::Fulmine: DisSegmenti(e.segs, LuceScarica(e.tScarica), ColoreO(e.p, C(170, 195, 255)), e.p.dimensione); break;
            case Fx::Pioggia: if (e.tScarica > 0) DisSegmenti(e.segs, LuceScarica(e.tScarica) * 0.7f, C(170, 195, 255), 0.7f); break;
            case Fx::Portale: if (vis) DisPortale(S, e); break;
            case Fx::Natura: if (vis && e.p.variante == 0) DisLucciole(S, e); break;
            case Fx::Raggi: if (vis) DisRaggi(S, e); break;
            case Fx::Subacqueo:
                if (vis) DisVolume(S, e.zona, 7, C(180, 230, 255), 0.22f * e.p.intensita, 1, { 0, 0 }, 10, 1, 1, true);
                if (vis && !postOk) DrawRectangleRec(e.zona, C(30, 110, 160, 70));
                break;
            case Fx::Acqua: if (vis && !postOk) { DrawRectangleRec({ e.zona.x, e.zona.y + 3, e.zona.width, e.zona.height - 3 }, C(40, 120, 180, 120)); DrawRectangle((int)e.zona.x, (int)e.zona.y + 2, (int)e.zona.width, 1, C(220, 240, 255, 200)); } break;
            default: break;
        }
    }
}

void MotoreEffetti::DisegnaSchermo() const {
    if (!RisorseFx::Pronte()) return;
    const Stato& S = *s;
    for (const Ist& e : S.ist) {
        if (!e.acceso || e.finito) continue;
        switch ((Fx)e.tipo) {
            case Fx::Nuvole:
                DisVolume(S, { 0, 0, (float)VW, (float)VH }, 1, ColoreO(e.p, C(10, 14, 26)), (e.p.variante == 1 ? 0.5f : 0.32f) * e.p.intensita, e.p.dimensione,
                          { 6 * e.p.velocita + S.ventoScena * 0.02f, 1 }, 0, 0, 1, false, { S.camX * 0.9f, S.camY * 0.9f });
                break;
            case Fx::Sabbia:
                DisVolume(S, { 0, 0, (float)VW, (float)VH }, 2, ColoreO(e.p, C(214, 184, 125)), (e.p.variante == 1 ? 0.55f : 0.2f) * e.p.intensita, 1,
                          { (e.p.vento < 0 ? -1.0f : 1.0f) * (e.p.variante == 1 ? 6.0f : 2.5f), 0 }, 0, 0, 1, false, { S.camX, S.camY });
                break;
            case Fx::Cielo: {
                float k = Liscio(0, 2.0f, e.t) * Limita(e.p.intensita, 0, 1.5f);
                if (e.p.variante == 0 || e.p.variante == 2) {
                    Color c = e.p.variante == 0 ? C(255, 150, 175) : C(255, 120, 40);
                    BeginBlendMode(BLEND_ADDITIVE);
                    DrawRectangleGradientV(0, 0, VW, VH * 2 / 3, Alfa(c, (int)(60 * k)), Alfa(c, 0));
                    const Texture2D& g = RisorseFx::Tex(T_GLOW);
                    DrawTexturePro(g, { 0, 0, 64, 64 }, { VW * 0.62f, VH * 0.1f, VW * 0.7f, VH * 0.9f }, { 0, 0 }, 0, Alfa(c, (int)(50 * k)));
                    EndBlendMode();
                }
                break;
            }
            default: break;
        }
    }
    if (S.nebbiaSchermo > 0.01f) {
        DrawRectangleGradientV(0, VH / 3, VW, VH * 2 / 3, C(170, 185, 200, 0), C(170, 185, 200, (int)(60 * S.nebbiaSchermo)));
        DrawRectangle(0, 0, VW, VH, C(150, 160, 175, (int)(22 * S.nebbiaSchermo)));
    }
    if (S.lampo > 0.01f) {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawRectangleGradientV(0, 0, VW, VH, Alfa(S.coloreLampo, (int)(110 * S.lampo)), Alfa(S.coloreLampo, (int)(35 * S.lampo)));
        EndBlendMode();
    }
}

bool MotoreEffetti::ServePost() const {
    const Stato& S = *s;
    if (!RisorseFx::Pronte() || !ShaderOk(RisorseFx::Post())) return false;
    if (!S.onde.empty()) return true;
    if (std::fabs(S.sat - 1) > 0.01f || std::fabs(S.luce - 1) > 0.01f || std::fabs(S.contr - 1) > 0.01f || S.vign > 0.01f ||
        std::fabs(S.tinta.x - 1) > 0.01f || std::fabs(S.tinta.y - 1) > 0.01f || std::fabs(S.tinta.z - 1) > 0.01f) return true;
    for (const Ist& e : S.ist) {
        if (!e.acceso || e.finito) continue;
        switch ((Fx)e.tipo) {
            case Fx::Acqua: case Fx::Calore: case Fx::Subacqueo: case Fx::Portale: case Fx::Gas: case Fx::Fuoco: case Fx::Lava:
                if (Visibile(S, e.zona, 80)) return true;
                break;
            default: break;
        }
    }
    return false;
}

void MotoreEffetti::Post(RenderTexture2D& rt) const {
    const Stato& S = *s;
    Shader sh = RisorseFx::Post();
    if (!ShaderOk(sh)) return;
    int W = rt.texture.width, H = rt.texture.height;
    float scala = (float)W / VW;
    auto Px = [&](float wx, float wy) { return Vector2{ (((wx - S.camX) - VW / 2.0f) * S.zoom + VW / 2.0f) * scala, (((wy - S.camY) - VH / 2.0f) * S.zoom + VH / 2.0f) * scala }; };
    auto Rett = [&](Rectangle z) { Vector2 a = Px(z.x, z.y), b = Px(z.x + z.width, z.y + z.height); return Vector4{ a.x, a.y, b.x - a.x, b.y - a.y }; };
    Vector4 rett[12], par[12], col[12];
    int n = 0;
    auto Agg = [&](Vector4 r, Vector4 p, Vector4 c) { if (n < 12) { rett[n] = r; par[n] = p; col[n] = c; n++; } };
    for (const Ist& e : S.ist) {
        if (!e.acceso || e.finito || !Visibile(S, e.zona, 80)) continue;
        const ParamFx& p = e.p;
        Color cc = p.colore;
        switch ((Fx)e.tipo) {
            case Fx::Acqua: {
                const float amp[] = { 0.6f, 0.8f, 2.0f }, vel[] = { 0.6f, 1.4f, 1.2f };
                Color c = cc.a ? cc : C(40, 120, 180);
                Agg(Rett(e.zona), { 1, amp[std::min(2, p.variante)] * p.dimensione, vel[std::min(2, p.variante)] * p.velocita, p.variante == 2 ? 1.0f : 0.0f }, { c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 1 });
                break;
            }
            case Fx::Calore: Agg(Rett(e.zona), { 2, (p.variante == 1 ? 1.6f : 1.0f) * p.intensita, 0, 0 }, { 1, 1, 1, 1 }); break;
            case Fx::Fuoco: {
                float k = p.dimensione * (p.variante == 1 ? 0.55f : 1), w = std::max(6.0f, e.zona.width);
                Vector2 b = e.Base();
                Agg(Rett({ b.x - w * 0.9f - 6, b.y - 75 * k, w * 1.8f + 12, 62 * k }), { 2, 0.7f * p.intensita, 0, 0 }, { 1, 1, 1, 1 });
                break;
            }
            case Fx::Lava: Agg(Rett({ e.zona.x, e.zona.y - 46, e.zona.width, 50 }), { 2, 0.6f * p.intensita, 0, 0 }, { 1, 1, 1, 1 }); break;
            case Fx::Subacqueo: {
                Color c = cc.a ? cc : (p.variante == 1 ? C(20, 70, 120) : C(50, 150, 190));
                Agg(Rett(e.zona), { 3, p.intensita, p.variante == 1 ? 1.1f : 0.5f, 0 }, { c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 1 });
                break;
            }
            case Fx::Portale: {
                if (p.variante == 1) break;
                float R = 24 * p.dimensione;
                Vector2 c = e.Centro();
                Agg(Rett({ c.x - R, c.y - R, 2 * R, 2 * R }), { 4, 0.9f * p.intensita, 0, 0 }, { 1, 1, 1, 1 });
                break;
            }
            case Fx::Gas: {
                Color c = cc.a ? cc : C(115, 230, 70);
                Agg(Rett(e.zona), { 5, p.intensita, 0, 0 }, { c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 1 });
                break;
            }
            default: break;
        }
    }
    Vector4 onde[6];
    int no = 0;
    for (const auto& o : S.onde) {
        if (no >= 6) break;
        Vector2 c = Px(o.c.x, o.c.y);
        float k = 1 - o.t / o.durata;
        onde[no++] = { c.x, c.y, o.r * S.zoom * scala, o.forza * k };
    }
    RenderTexture2D& tmp = TexturaPost(W, H);
    BeginTextureMode(tmp);
    ClearBackground(BLACK);
    BeginShaderMode(sh);
    Vector2 ris = { (float)W, (float)H };
    float tempo = S.tempo;
    SetShaderValue(sh, RisorseFx::Loc(sh, "uRis"), &ris, SHADER_UNIFORM_VEC2);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uTempo"), &tempo, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uScala"), &scala, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uN"), &n, SHADER_UNIFORM_INT);
    if (n) {
        SetShaderValueV(sh, RisorseFx::Loc(sh, "uRett"), rett, SHADER_UNIFORM_VEC4, n);
        SetShaderValueV(sh, RisorseFx::Loc(sh, "uPar"), par, SHADER_UNIFORM_VEC4, n);
        SetShaderValueV(sh, RisorseFx::Loc(sh, "uCol"), col, SHADER_UNIFORM_VEC4, n);
    }
    SetShaderValue(sh, RisorseFx::Loc(sh, "uNO"), &no, SHADER_UNIFORM_INT);
    if (no) SetShaderValueV(sh, RisorseFx::Loc(sh, "uOnde"), onde, SHADER_UNIFORM_VEC4, no);
    Vector3 tinta = S.tinta;
    float sat = S.sat, contr = S.contr, luce = S.luce, vign = S.vign;
    Vector4 flash = { S.coloreLampo.r / 255.0f, S.coloreLampo.g / 255.0f, S.coloreLampo.b / 255.0f, S.lampo * 0.25f };
    SetShaderValue(sh, RisorseFx::Loc(sh, "uTinta"), &tinta, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uSat"), &sat, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uContrasto"), &contr, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uLuce"), &luce, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uVignetta"), &vign, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, RisorseFx::Loc(sh, "uFlash"), &flash, SHADER_UNIFORM_VEC4);
    DrawTextureRec(rt.texture, { 0, 0, (float)W, -(float)H }, { 0, 0 }, WHITE);
    EndShaderMode();
    EndTextureMode();
    BeginTextureMode(rt);
    rlDrawRenderBatchActive();
    rlSetBlendFactors(1 /*GL_ONE*/, 0 /*GL_ZERO*/, 0x8006);
    BeginBlendMode(BLEND_CUSTOM);
    DrawTextureRec(tmp.texture, { 0, 0, (float)W, -(float)H }, { 0, 0 }, WHITE);
    EndBlendMode();
    EndTextureMode();
}

void MotoreEffetti::Luci(std::vector<LuceFx>& out) const {
    out.insert(out.end(), s->luci.begin(), s->luci.end());
}

bool MotoreEffetti::Ferisce(Rectangle box) const {
    for (const Ist& e : s->ist) {
        if (!e.acceso || e.finito || !e.p.ferisce) continue;
        switch ((Fx)e.tipo) {
            case Fx::Lava: {
                Rectangle z = { e.zona.x, e.zona.y + 4, e.zona.width, e.zona.height };
                bool gelata = false;
                for (const Ist& g : s->ist)
                    if (g.tipo == (int)Fx::Ghiaccio && g.acceso && !g.finito && g.progresso > 0.6f && CheckCollisionRecs(g.zona, z)) gelata = true;
                if (!gelata && CheckCollisionRecs(box, z)) return true;
                break;
            }
            case Fx::Fuoco: {
                float k = e.p.dimensione * (e.p.variante == 1 ? 0.55f : 1), w = std::max(6.0f, e.zona.width);
                Vector2 b = e.Base();
                if (CheckCollisionRecs(box, { b.x - w / 2, b.y - 24 * k, w, 24 * k })) return true;
                break;
            }
            case Fx::Esplosione: {   // la palla di fuoco: solo nel primo mezzo secondo
                float r = 30 * e.p.dimensione * (e.p.variante == 0 ? 0.6f : (e.p.variante == 1 ? 1.3f : 1.0f));
                Vector2 c = e.Centro();
                if (e.t < 0.5f && CheckCollisionCircleRec(c, r, box)) return true;
                break;
            }
            case Fx::Elettricita: if ((!e.segs.empty() || e.p.variante == 1) && CheckCollisionRecs(box, e.zona)) return true; break;
            case Fx::Gas: case Fx::Tornado: case Fx::Portale: if (CheckCollisionRecs(box, e.zona)) return true; break;
            case Fx::Frana:
                for (const Pt& p : s->pt) if (p.tipo == P_ROCCIA && p.dim0 > 4 && CheckCollisionPointRec(p.pos, box)) return true;
                break;
            default: break;
        }
    }
    return false;
}

// Il ghiaccio rende calpestabile la lava (e l'acqua) che copre.
bool MotoreEffetti::Calpestabile(float x, float y) const {
    for (const Ist& g : s->ist)
        if (g.tipo == (int)Fx::Ghiaccio && g.acceso && !g.finito && g.p.variante == 2 && g.progresso > 0.6f &&
            x >= g.zona.x && x <= g.zona.x + g.zona.width * std::min(1.0f, g.progresso) && y >= g.zona.y && y <= g.zona.y + 6) return true;
    return false;
}

void MotoreEffetti::ZoneConNome(std::vector<std::pair<std::string, Rectangle>>& out, float larghezza, float altezza) const {
    for (const Ist& e : s->ist) {
        if (e.nome.empty() || !e.acceso || e.finito) continue;
        if (InfoEffetto(e.tipo).forma != FormaFx::Scena) out.push_back({ e.nome, e.zona });
        else if (larghezza > 0) out.push_back({ e.nome, { -64, -400, larghezza + 128, altezza + 464 } });   // la scena copre tutta la mappa
    }
}

void MotoreEffetti::Chiudi() { MixerFx::Chiudi(); RisorseFx::Libera(); }
void MotoreEffetti::MixOffline(std::vector<float>& out, int campioni) { out.resize(campioni); MixerFx::Mescola(out.data(), campioni); }
void MotoreEffetti::ModoOffline(bool si) { MixerFx::Offline(si); }
