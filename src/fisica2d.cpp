// Fisica avanzata: motore a corpi rigidi in 2D (vedi fisica2d.h). Scritto da zero per lo Studio.
#include "fisica2d.h"
#include <algorithm>
#include <cfloat>

namespace fis {

namespace {
inline Vector2 Piu(Vector2 a, Vector2 b) { return { a.x + b.x, a.y + b.y }; }
inline Vector2 Meno(Vector2 a, Vector2 b) { return { a.x - b.x, a.y - b.y }; }
inline Vector2 Per(Vector2 a, float k) { return { a.x * k, a.y * k }; }
inline float Punto(Vector2 a, Vector2 b) { return a.x * b.x + a.y * b.y; }
inline float Croce(Vector2 a, Vector2 b) { return a.x * b.y - a.y * b.x; }
inline Vector2 Croce(float w, Vector2 r) { return { -w * r.y, w * r.x }; }   // w x r
inline float Lungo(Vector2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline Vector2 Norm(Vector2 a) { float l = Lungo(a); return l > 1e-6f ? Per(a, 1 / l) : Vector2{ 0, -1 }; }
inline bool Dinamico(const Corpo& c) { return c.attivo && c.tipo == TipoCorpo::Dinamico; }
const float MARGINE = 1.0f;          // i contatti si cercano un pixel prima di toccarsi
const float TOLLERANZA = 0.25f;      // compenetrazione lasciata (evita il tremolio)
const float CORREZIONE = 0.3f;       // quanto della compenetrazione si corregge a ogni passo
const float SOGLIA_RIMBALZO = 50;    // sotto questa velocita' d'urto non si rimbalza (pile ferme)
const float VEL_MAX = 1400;
}  // namespace

// --- Corpi ---------------------------------------------------------------------------------------------

void Corpo::ImpostaPeso(float peso) {
    m = std::max(0.05f, peso);
    if (tipo == TipoCorpo::Cinematico) { invM = 0; invI = 0; return; }
    invM = 1 / m;
    float I = forma == Forma::Palla ? 0.5f * m * r * r : m * ((2 * hw) * (2 * hw) + (2 * hh) * (2 * hh)) / 12;
    invI = (ruota && I > 0) ? 1 / I : 0;
}

Rectangle Corpo::Box() const {
    if (forma == Forma::Palla) return { p.x - r, p.y - r, 2 * r, 2 * r };
    float c = std::fabs(std::cos(a)), s = std::fabs(std::sin(a));
    float ex = c * hw + s * hh, ey = s * hw + c * hh;
    return { p.x - ex, p.y - ey, 2 * ex, 2 * ey };
}

int Corpo::Vertici(Vector2* out, Vector2* normali) const {
    float c = std::cos(a), s = std::sin(a);
    const Vector2 loc[4] = { { -hw, -hh }, { hw, -hh }, { hw, hh }, { -hw, hh } };
    const Vector2 nl[4] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
    for (int i = 0; i < 4; i++) {
        out[i] = { p.x + c * loc[i].x - s * loc[i].y, p.y + s * loc[i].x + c * loc[i].y };
        if (normali) normali[i] = { c * nl[i].x - s * nl[i].y, s * nl[i].x + c * nl[i].y };
    }
    return 4;
}

bool PuntoDentro(const Corpo& b, Vector2 q) {
    Vector2 d = Meno(q, b.p);
    if (b.forma == Forma::Palla) return Punto(d, d) <= b.r * b.r;
    float c = std::cos(b.a), s = std::sin(b.a);
    float lx = c * d.x + s * d.y, ly = -s * d.x + c * d.y;
    return std::fabs(lx) <= b.hw && std::fabs(ly) <= b.hh;
}

// --- Collisioni ------------------------------------------------------------------------------------------

namespace {

bool PallaPalla(const Corpo& A, const Corpo& B, Collisione& c) {
    Vector2 d = Meno(B.p, A.p);
    float dist = Lungo(d), somma = A.r + B.r;
    if (dist > somma + MARGINE) return false;
    c.n = dist > 1e-4f ? Per(d, 1 / dist) : Vector2{ 0, 1 };
    c.punti = 1;
    c.sep[0] = dist - somma;
    c.p[0] = Piu(A.p, Per(c.n, A.r + c.sep[0] * 0.5f));
    c.chiave[0] = 0;
    return true;
}

// A scatola, B palla: normale da A verso B.
bool ScatolaPalla(const Corpo& A, const Corpo& B, Collisione& c) {
    Vector2 v[4], n[4];
    A.Vertici(v, n);
    float sepMax = -FLT_MAX;
    int e = 0;
    for (int i = 0; i < 4; i++) {
        float s = Punto(n[i], Meno(B.p, v[i]));
        if (s > B.r + MARGINE) return false;
        if (s > sepMax) { sepMax = s; e = i; }
    }
    Vector2 v1 = v[e], v2 = v[(e + 1) % 4];
    c.punti = 1;
    c.chiave[0] = e;
    if (sepMax < 1e-4f) {   // il centro della palla e' dentro la scatola
        c.n = n[e];
        c.sep[0] = sepMax - B.r;
        c.p[0] = Meno(B.p, Per(c.n, B.r));
        return true;
    }
    float u1 = Punto(Meno(B.p, v1), Meno(v2, v1));
    float u2 = Punto(Meno(B.p, v2), Meno(v1, v2));
    if (u1 <= 0 || u2 <= 0) {   // vicino a uno spigolo
        Vector2 spigolo = u1 <= 0 ? v1 : v2;
        Vector2 d = Meno(B.p, spigolo);
        float dist = Lungo(d);
        if (dist > B.r + MARGINE) return false;
        c.n = Norm(d);
        c.sep[0] = dist - B.r;
        c.p[0] = spigolo;
        c.chiave[0] = 8 + (u1 <= 0 ? e : (e + 1) % 4);
        return true;
    }
    c.n = n[e];
    c.sep[0] = sepMax - B.r;
    c.p[0] = Meno(B.p, Per(c.n, B.r + c.sep[0] * 0.5f));
    return true;
}

float SeparazioneMassima(const Vector2* v1, const Vector2* n1, const Vector2* v2, int& lato) {
    float migliore = -FLT_MAX;
    lato = 0;
    for (int i = 0; i < 4; i++) {
        float minimo = FLT_MAX;
        for (int j = 0; j < 4; j++) minimo = std::min(minimo, Punto(n1[i], Meno(v2[j], v1[i])));
        if (minimo > migliore) { migliore = minimo; lato = i; }
    }
    return migliore;
}

struct Vclip { Vector2 v; int id; };

int Ritaglia(Vclip out[2], const Vclip in[2], Vector2 n, float offset, int bordo) {
    int num = 0;
    float d0 = Punto(n, in[0].v) - offset, d1 = Punto(n, in[1].v) - offset;
    if (d0 <= 0) out[num++] = in[0];
    if (d1 <= 0) out[num++] = in[1];
    if (d0 * d1 < 0 && num < 2) {
        float t = d0 / (d0 - d1);
        out[num].v = Piu(in[0].v, Per(Meno(in[1].v, in[0].v), t));
        out[num].id = (d0 > 0 ? in[0].id : in[1].id) | (bordo << 6);
        num++;
    }
    return num;
}

// Due scatole: asse di separazione minimo, lato di riferimento e lato incidente ritagliato.
bool ScatolaScatola(const Corpo& A, const Corpo& B, Collisione& c) {
    Vector2 vA[4], nA[4], vB[4], nB[4];
    A.Vertici(vA, nA);
    B.Vertici(vB, nB);
    int eA, eB;
    float sA = SeparazioneMassima(vA, nA, vB, eA);
    if (sA > MARGINE) return false;
    float sB = SeparazioneMassima(vB, nB, vA, eB);
    if (sB > MARGINE) return false;
    const Vector2 *v1, *n1, *v2, *n2;
    int e1;
    bool gira;
    if (sB > sA + 0.1f) { v1 = vB; n1 = nB; v2 = vA; n2 = nA; e1 = eB; gira = true; }
    else { v1 = vA; n1 = nA; v2 = vB; n2 = nB; e1 = eA; gira = false; }
    Vector2 normale = n1[e1];
    // lato incidente: quello dell'altra scatola piu' opposto alla normale
    int i2 = 0;
    float minD = FLT_MAX;
    for (int i = 0; i < 4; i++) { float d = Punto(normale, n2[i]); if (d < minD) { minD = d; i2 = i; } }
    Vclip inc[2] = { { v2[i2], i2 }, { v2[(i2 + 1) % 4], (i2 + 1) % 4 } };
    Vector2 r1 = v1[e1], r2 = v1[(e1 + 1) % 4];
    Vector2 t = Norm(Meno(r2, r1));
    float fronte = Punto(normale, r1);
    Vclip c1[2], c2[2];
    if (Ritaglia(c1, inc, Per(t, -1), -Punto(t, r1), 1) < 2) return false;
    if (Ritaglia(c2, c1, t, Punto(t, r2), 2) < 2) return false;
    c.n = gira ? Per(normale, -1) : normale;
    c.punti = 0;
    for (int i = 0; i < 2; i++) {
        float sep = Punto(normale, c2[i].v) - fronte;
        if (sep > MARGINE) continue;
        c.sep[c.punti] = sep;
        c.p[c.punti] = Meno(c2[i].v, Per(normale, sep * 0.5f));
        c.chiave[c.punti] = (gira ? 1 << 12 : 0) | (e1 << 9) | c2[i].id;
        c.punti++;
    }
    return c.punti > 0;
}

}  // namespace

bool Collidi(const Corpo& A, const Corpo& B, Collisione& c) {
    c = Collisione();
    if (A.forma == Forma::Palla && B.forma == Forma::Palla) return PallaPalla(A, B, c);
    if (A.forma == Forma::Scatola && B.forma == Forma::Palla) return ScatolaPalla(A, B, c);
    if (A.forma == Forma::Palla && B.forma == Forma::Scatola) {
        if (!ScatolaPalla(B, A, c)) return false;
        c.n = Per(c.n, -1);
        return true;
    }
    return ScatolaScatola(A, B, c);
}

bool RettangoloCorpo(Rectangle r, const Corpo& b, Vector2& n, float& prof, Vector2& punto) {
    Corpo R;
    R.forma = Forma::Scatola;
    R.hw = r.width / 2; R.hh = r.height / 2;
    R.p = { r.x + R.hw, r.y + R.hh };
    Collisione c;
    if (!Collidi(b, R, c)) return false;
    float minSep = FLT_MAX;
    Vector2 somma{ 0, 0 };
    for (int i = 0; i < c.punti; i++) { minSep = std::min(minSep, c.sep[i]); somma = Piu(somma, c.p[i]); }
    if (c.punti == 0 || minSep >= 0) return false;
    n = c.n;
    prof = -minSep;
    punto = Per(somma, 1.0f / c.punti);
    return true;
}

// --- Mondo ------------------------------------------------------------------------------------------------

void Mondo::Svuota() {
    corpi.clear();
    contatti.clear();
}

void Mondo::ImpostaTerreno(const std::vector<Rectangle>& r, const std::vector<char>& unaVia) {
    terreno = r;
    terrenoUnaVia = unaVia;
    terrenoUnaVia.resize(terreno.size(), 0);
    fissi.clear();
    griglia.clear();
    for (size_t i = 0; i < terreno.size(); i++) {
        const Rectangle& q = terreno[i];
        Corpo c;
        c.tipo = TipoCorpo::Cinematico;
        c.hw = q.width / 2; c.hh = q.height / 2;
        c.p = { q.x + c.hw, q.y + c.hh };
        c.attrito = 0.7f; c.elasticita = 0.1f;
        c.ImpostaPeso(1);
        fissi.push_back(c);
        int x0 = (int)std::floor(q.x / cella), x1 = (int)std::floor((q.x + q.width) / cella);
        int y0 = (int)std::floor(q.y / cella), y1 = (int)std::floor((q.y + q.height) / cella);
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) griglia[{ x, y }].push_back((int)i);
    }
    // i contatti con il terreno vecchio non valgono piu'
    for (auto it = contatti.begin(); it != contatti.end();) it = it->second.b >= BASE_TERRENO ? contatti.erase(it) : std::next(it);
    for (auto& c : corpi) if (c.attivo) { c.sveglio = true; c.tSonno = 0; }
}

int Mondo::Aggiungi(const Corpo& c) {
    if (c.detrito)   // i detriti riusano i posti dei detriti spariti
        for (size_t i = 0; i < corpi.size(); i++)
            if (corpi[i].detrito && !corpi[i].attivo) { corpi[i] = c; return (int)i; }
    corpi.push_back(c);
    return (int)corpi.size() - 1;
}

void Mondo::Sveglia(int i) {
    if (i < 0 || i >= (int)corpi.size()) return;
    corpi[i].sveglio = true;
    corpi[i].tSonno = 0;
}

void Mondo::SvegliaZona(Rectangle r) {
    for (size_t i = 0; i < corpi.size(); i++)
        if (corpi[i].attivo && CheckCollisionRecs(r, corpi[i].Box())) Sveglia((int)i);
}

void Mondo::Togli(int i) {
    if (i < 0 || i >= (int)corpi.size() || !corpi[i].attivo) return;
    Rectangle b = corpi[i].Box();
    corpi[i].attivo = false;
    SvegliaZona({ b.x - 4, b.y - 64, b.width + 8, b.height + 68 });
}

void Mondo::Impulso(int i, Vector2 imp, Vector2 punto) {
    if (i < 0 || i >= (int)corpi.size()) return;
    Corpo& c = corpi[i];
    if (!Dinamico(c)) return;
    c.v = Piu(c.v, Per(imp, c.invM));
    c.w += c.invI * Croce(Meno(punto, c.p), imp);
    Sveglia(i);
}

void Mondo::Esplosione(Vector2 centro, float raggio, float forza) {
    for (size_t i = 0; i < corpi.size(); i++) {
        Corpo& c = corpi[i];
        if (!Dinamico(c)) continue;
        Vector2 d = Meno(c.p, centro);
        float dist = Lungo(d);
        if (dist > raggio) continue;
        float k = 1 - dist / raggio;
        Vector2 dir = dist > 1 ? Per(d, 1 / dist) : Vector2{ 0, -1 };
        dir.y -= 0.35f;   // l'onda solleva un po'
        dir = Norm(dir);
        float dv = forza * k * std::sqrt(10.0f / std::max(10.0f, c.m));
        c.v = Piu(c.v, Per(dir, dv));
        if (c.ruota) c.w += (d.x >= 0 ? 1 : -1) * dv * 0.04f;
        Sveglia((int)i);
    }
}

int Mondo::Detriti() const {
    int n = 0;
    for (auto& c : corpi) if (c.detrito && c.attivo) n++;
    return n;
}

void Mondo::Frammenti(const Corpo& c, const std::vector<Color>& colori, int quanti) {
    Rectangle b = c.Box();
    int liberi = 160 - Detriti();
    quanti = std::min(quanti, liberi);
    for (int k = 0; k < quanti; k++) {
        Corpo d;
        d.detrito = true;
        d.forma = Forma::Scatola;
        float lato = Casuale(1.5f, std::max(2.0f, std::min(b.width, b.height) * 0.22f));
        d.hw = lato * Casuale(0.6f, 1.0f); d.hh = lato * Casuale(0.5f, 0.9f);
        d.p = { Casuale(b.x + 1, b.x + b.width - 1), Casuale(b.y + 1, b.y + b.height - 1) };
        Vector2 via = Norm(Meno(d.p, c.p));
        float spinta = Casuale(40, 170);
        d.v = { c.v.x * 0.5f + via.x * spinta, c.v.y * 0.5f + via.y * spinta - Casuale(30, 110) };
        d.a = Casuale(0, 6.28f);
        d.w = Casuale(-14, 14);
        d.attrito = 0.6f; d.elasticita = 0.3f;
        d.vita = Casuale(2.2f, 3.8f);
        d.colore = colori.empty() ? Hex(0x9a7a5a) : colori[GetRandomValue(0, (int)colori.size() - 1)];
        d.ImpostaPeso(0.5f);
        Aggiungi(d);
    }
}

void Mondo::Contatta(int a, int b) {
    Corpo& A = Prendi(a);
    Corpo& B = Prendi(b);
    Collisione c;
    if (!Collidi(A, B, c)) return;
    if (b >= BASE_TERRENO && terrenoUnaVia[b - BASE_TERRENO]) {
        // piattaforma attraversabile: tiene solo chi arriva da sopra
        Rectangle box = A.Box();
        if (c.n.y < 0.7f || box.y + box.height > B.p.y - B.hh + 4 || A.v.y < -1) return;
    }
    uint64_t chiave = ((uint64_t)(uint32_t)a << 32) | (uint32_t)b;
    Contatto nuovo;
    nuovo.a = a; nuovo.b = b; nuovo.n = c.n; nuovo.punti = c.punti; nuovo.visto = true;
    nuovo.attrito = std::sqrt(std::max(0.0f, A.attrito * B.attrito));
    nuovo.elasticita = std::max(A.elasticita, B.elasticita);
    auto it = contatti.find(chiave);
    for (int i = 0; i < c.punti; i++) {
        PuntoC& p = nuovo.pt[i];
        p.rA = Meno(c.p[i], A.p);
        p.rB = Meno(c.p[i], B.p);
        p.sep = c.sep[i];
        p.chiave = c.chiave[i];
        if (it != contatti.end())   // partenza a caldo: lo stesso punto riparte con gli impulsi di prima
            for (int j = 0; j < it->second.punti; j++)
                if (it->second.pt[j].chiave == p.chiave) { p.Pn = it->second.pt[j].Pn; p.Pt = it->second.pt[j].Pt; }
    }
    contatti[chiave] = nuovo;
}

void Mondo::TrovaContatti() {
    for (auto& kv : contatti) kv.second.visto = false;
    int n = (int)corpi.size();
    std::vector<Rectangle> box(n);
    for (int i = 0; i < n; i++) if (corpi[i].attivo) box[i] = corpi[i].Box();
    std::vector<int> vicini;
    for (int i = 0; i < n; i++) {
        Corpo& A = corpi[i];
        if (!A.attivo) continue;
        bool aSveglio = Dinamico(A) && A.sveglio;
        Rectangle ra = { box[i].x - MARGINE, box[i].y - MARGINE, box[i].width + 2 * MARGINE, box[i].height + 2 * MARGINE };
        for (int j = i + 1; j < n; j++) {
            Corpo& B = corpi[j];
            if (!B.attivo) continue;
            bool bSveglio = Dinamico(B) && B.sveglio;
            if (A.detrito && B.detrito) continue;
            if (!CheckCollisionRecs(ra, box[j])) continue;
            if (!aSveglio && !bSveglio) {
                // un corpo cinematico che si muove sveglia chi tocca
                bool aMuove = A.tipo == TipoCorpo::Cinematico && Lungo(A.v) > 1, bMuove = B.tipo == TipoCorpo::Cinematico && Lungo(B.v) > 1;
                if (aMuove && Dinamico(B)) { Sveglia(j); bSveglio = true; }
                else if (bMuove && Dinamico(A)) { Sveglia(i); aSveglio = true; }
                else continue;
            }
            // un corpo sveglio che urta uno addormentato lo sveglia (se si muove davvero)
            if (aSveglio && !bSveglio && Dinamico(B) && Lungo(Meno(A.v, B.v)) + std::fabs(A.w) * 6 > 25) Sveglia(j);
            if (bSveglio && !aSveglio && Dinamico(A) && Lungo(Meno(A.v, B.v)) + std::fabs(B.w) * 6 > 25) Sveglia(i);
            Contatta(i, j);
        }
        if (!aSveglio || griglia.empty()) continue;
        // terreno vicino
        vicini.clear();
        int x0 = (int)std::floor(ra.x / cella), x1 = (int)std::floor((ra.x + ra.width) / cella);
        int y0 = (int)std::floor(ra.y / cella), y1 = (int)std::floor((ra.y + ra.height) / cella);
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) {
                auto g = griglia.find({ x, y });
                if (g != griglia.end()) vicini.insert(vicini.end(), g->second.begin(), g->second.end());
            }
        std::sort(vicini.begin(), vicini.end());
        vicini.erase(std::unique(vicini.begin(), vicini.end()), vicini.end());
        for (int k : vicini)
            if (CheckCollisionRecs(ra, terreno[k])) Contatta(i, BASE_TERRENO + k);
    }
    for (auto it = contatti.begin(); it != contatti.end();) it = it->second.visto ? std::next(it) : contatti.erase(it);
}

void Mondo::SottoPasso(float dt) {
    float invDt = 1 / dt;
    // 1. forze
    for (auto& c : corpi) {
        if (!Dinamico(c) || !c.sveglio) continue;
        c.v = Piu(c.v, Per(gravita, dt));
        float smorza = 1 / (1 + dt * (0.05f + attritoPavimento));
        c.v = Per(c.v, smorza);
        c.w *= 1 / (1 + dt * (0.1f + attritoPavimento));
        float l = Lungo(c.v);
        if (l > VEL_MAX) c.v = Per(c.v, VEL_MAX / l);
        c.w = Limita(c.w, -40, 40);
    }
    // 2. contatti
    for (auto& c : corpi) { c.p0 = c.p; c.a0 = c.a; }
    TrovaContatti();
    auto MassaInv = [&](int k, float& iM, float& iI) {
        if (k >= BASE_TERRENO) { iM = 0; iI = 0; return; }
        const Corpo& c = corpi[k];
        if (!Dinamico(c) || !c.sveglio) { iM = 0; iI = 0; return; }
        iM = c.invM; iI = c.invI;
    };
    // velocita' d'urto prima di ogni impulso: decide il rimbalzo
    for (auto& kv : contatti) {
        Contatto& ct = kv.second;
        Corpo& A = Prendi(ct.a);
        Corpo& B = Prendi(ct.b);
        for (int i = 0; i < ct.punti; i++) {
            PuntoC& p = ct.pt[i];
            Vector2 dv = Meno(Piu(B.v, Croce(B.w, p.rB)), Piu(A.v, Croce(A.w, p.rA)));
            float vn = Punto(dv, ct.n);
            // velocita' d'urto (per rotture, suoni, eventi): conta solo chi si avvicina davvero, non il peso che regge
            if (vn < 0 && p.sep + vn * dt < 0.5f) {
                Vector2 dove = Piu(A.p, p.rA);
                if (-vn > A.urto) { A.urto = -vn; A.urtoCon = ct.b >= BASE_TERRENO ? -2 : ct.b; A.urtoPunto = dove; }
                if (ct.b < BASE_TERRENO && -vn > B.urto) { B.urto = -vn; B.urtoCon = ct.a; B.urtoPunto = dove; }
            }
            // rimbalza chi tocca adesso o toccherebbe entro questo sottopasso (contatti in anticipo)
            p.rimbalzo = (vn < -SOGLIA_RIMBALZO && p.sep + vn * dt < 0.5f) ? -ct.elasticita * vn : 0;
        }
    }
    for (auto& kv : contatti) {
        Contatto& ct = kv.second;
        Corpo& A = Prendi(ct.a);
        Corpo& B = Prendi(ct.b);
        float iMA, iIA, iMB, iIB;
        MassaInv(ct.a, iMA, iIA);
        MassaInv(ct.b, iMB, iIB);
        Vector2 t = { ct.n.y, -ct.n.x };
        for (int i = 0; i < ct.punti; i++) {
            PuntoC& p = ct.pt[i];
            float rnA = Croce(p.rA, ct.n), rnB = Croce(p.rB, ct.n);
            float kN = iMA + iMB + iIA * rnA * rnA + iIB * rnB * rnB;
            p.massaN = kN > 0 ? 1 / kN : 0;
            float rtA = Croce(p.rA, t), rtB = Croce(p.rB, t);
            float kT = iMA + iMB + iIA * rtA * rtA + iIB * rtB * rtB;
            p.massaT = kT > 0 ? 1 / kT : 0;
            // contatti "in anticipo": ci si puo' avvicinare solo fino a toccarsi. Le compenetrazioni si correggono
            // dopo, spostando le posizioni (cosi' non si regala velocita' e le pile non saltano).
            p.bias = p.sep > 0 ? -p.sep * invDt : 0;
            // partenza a caldo (il rimbalzo si e' gia' calcolato prima, sulle velocita' vere)
            Vector2 P = Piu(Per(ct.n, p.Pn), Per(t, p.Pt));
            A.v = Meno(A.v, Per(P, iMA)); A.w -= iIA * Croce(p.rA, P);
            B.v = Piu(B.v, Per(P, iMB)); B.w += iIB * Croce(p.rB, P);
        }
    }
    // 3. impulsi
    for (int it = 0; it < iterazioni; it++) {
        for (auto& kv : contatti) {
            Contatto& ct = kv.second;
            Corpo& A = Prendi(ct.a);
            Corpo& B = Prendi(ct.b);
            float iMA, iIA, iMB, iIB;
            MassaInv(ct.a, iMA, iIA);
            MassaInv(ct.b, iMB, iIB);
            if (iMA + iMB + iIA + iIB <= 0) continue;
            Vector2 t = { ct.n.y, -ct.n.x };
            for (int i = 0; i < ct.punti; i++) {
                PuntoC& p = ct.pt[i];
                Vector2 dv = Meno(Piu(B.v, Croce(B.w, p.rB)), Piu(A.v, Croce(A.w, p.rA)));
                float vn = Punto(dv, ct.n);
                float obiettivo = p.rimbalzo > 0 ? p.rimbalzo : p.bias;
                float dPn = p.massaN * (-vn + obiettivo);
                float vecchio = p.Pn;
                p.Pn = std::max(vecchio + dPn, 0.0f);
                dPn = p.Pn - vecchio;
                Vector2 Pn = Per(ct.n, dPn);
                A.v = Meno(A.v, Per(Pn, iMA)); A.w -= iIA * Croce(p.rA, Pn);
                B.v = Piu(B.v, Per(Pn, iMB)); B.w += iIB * Croce(p.rB, Pn);
                // attrito
                dv = Meno(Piu(B.v, Croce(B.w, p.rB)), Piu(A.v, Croce(A.w, p.rA)));
                float vt = Punto(dv, t);
                float dPt = p.massaT * -vt;
                float massimo = ct.attrito * p.Pn;
                vecchio = p.Pt;
                p.Pt = Limita(vecchio + dPt, -massimo, massimo);
                dPt = p.Pt - vecchio;
                Vector2 Pt = Per(t, dPt);
                A.v = Meno(A.v, Per(Pt, iMA)); A.w -= iIA * Croce(p.rA, Pt);
                B.v = Piu(B.v, Per(Pt, iMB)); B.w += iIB * Croce(p.rB, Pt);
            }
        }
    }
    // urti e appoggi (per rotture, suoni, eventi)
    for (auto& kv : contatti) {
        Contatto& ct = kv.second;
        Corpo& A = corpi[ct.a];
        if (ct.n.y > 0.5f) A.appoggiato = true;
        if (ct.b < BASE_TERRENO && ct.n.y < -0.5f) corpi[ct.b].appoggiato = true;
    }
    // 4. movimento, rotolamento, sonno
    for (auto& c : corpi) {
        if (!Dinamico(c) || !c.sveglio) continue;
        c.p = Piu(c.p, Per(c.v, dt));
        c.a += c.w * dt;
        if (c.forma == Forma::Palla && c.appoggiato && c.rotolamento > 0) {
            float k = std::max(0.0f, 1 - c.rotolamento * dt);
            c.w *= k; c.v.x *= 1 - (1 - k) * 0.5f;
        }
        bool fermo = Punto(c.v, c.v) < 6 * 6 && std::fabs(c.w) < 0.25f;
        if (fermo && (c.appoggiato || (gravita.x == 0 && gravita.y == 0))) {
            c.tSonno += dt;
            if (c.tSonno > 0.7f && !c.detrito) { c.sveglio = false; c.v = { 0, 0 }; c.w = 0; }
        } else c.tSonno = 0;
        if (c.detrito) { c.vita -= dt; if (c.vita <= 0) c.attivo = false; }
    }
    // 5. correzione delle compenetrazioni sulle posizioni
    for (int it = 0; it < 4; it++) {
        for (auto& kv : contatti) {
            Contatto& ct = kv.second;
            Corpo& A = Prendi(ct.a);
            Corpo& B = Prendi(ct.b);
            float iMA, iIA, iMB, iIB;
            MassaInv(ct.a, iMA, iIA);
            MassaInv(ct.b, iMB, iIB);
            if (iMA + iMB + iIA + iIB <= 0) continue;
            for (int i = 0; i < ct.punti; i++) {
                PuntoC& p = ct.pt[i];
                Vector2 spA = Piu(Meno(A.p, A.p0), Croce(A.a - A.a0, p.rA));
                Vector2 spB = Piu(Meno(B.p, B.p0), Croce(B.a - B.a0, p.rB));
                float sep = p.sep + Punto(Meno(spB, spA), ct.n);
                float C = Limita(CORREZIONE * (sep + TOLLERANZA), -3.0f, 0.0f);
                if (C >= 0) continue;
                float rnA = Croce(p.rA, ct.n), rnB = Croce(p.rB, ct.n);
                float k = iMA + iMB + iIA * rnA * rnA + iIB * rnB * rnB;
                if (k <= 0) continue;
                Vector2 P = Per(ct.n, -C / k);
                A.p = Meno(A.p, Per(P, iMA)); A.a -= iIA * Croce(p.rA, P);
                B.p = Piu(B.p, Per(P, iMB)); B.a += iIB * Croce(p.rB, P);
            }
        }
    }
}

void Mondo::Passo(float dt) {
    if (dt <= 0) return;
    dt = std::min(dt, 1 / 30.0f);
    for (auto& c : corpi) { c.urto = 0; c.urtoCon = -1; c.appoggiato = false; }
    int n = std::max(1, sottoPassi);
    for (int i = 0; i < n; i++) SottoPasso(dt / n);
}

}  // namespace fis
