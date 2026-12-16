#include "editor_testo.h"
#include "ui.h"
#include <algorithm>
#include <cmath>

namespace {
bool Continuazione(unsigned char c) { return (c & 0xC0) == 0x80; }
bool Lettera(unsigned char c) { return std::isalnum(c) || c == '_' || c == '\'' || c >= 0x80; }
std::string Min(std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); return s; }
}

bool EditorTesto::HaFuoco() const { return Ui::Fuoco() == id; }
void EditorTesto::Fuoco() { Ui::DaiFuoco(id); }

std::string EditorTesto::Testo() const {
    std::string t;
    for (size_t i = 0; i < righe.size(); i++) { if (i) t += '\n'; t += righe[i]; }
    return t;
}

void EditorTesto::Imposta(const std::string& testo) {
    righe.clear();
    size_t a = 0;
    while (true) {
        size_t b = testo.find('\n', a);
        std::string r = testo.substr(a, b == std::string::npos ? std::string::npos : b - a);
        if (!r.empty() && r.back() == '\r') r.pop_back();
        for (auto& c : r) if (c == '\t') c = ' ';
        righe.push_back(r);
        if (b == std::string::npos) break;
        a = b + 1;
    }
    if (righe.empty()) righe.push_back("");
    cr = std::min(cr, (int)righe.size() - 1);
    cc = std::min(cc, (int)righe[cr].size());
    while (cc > 0 && Continuazione((unsigned char)righe[cr][cc])) cc--;
    sel = false;
}

void EditorTesto::Ricorda(bool forza) {
    // le lettere scritte di fila si annullano insieme
    double ora = GetTime();
    if (!forza && ora - ultimoRicordo < 0.8 && !indietro.empty()) { ultimoRicordo = ora; return; }
    ultimoRicordo = ora;
    indietro.push_back({ righe, cr, cc });
    if (indietro.size() > 200) indietro.erase(indietro.begin());
    avanti.clear();
}

void EditorTesto::Ordina(int& r0, int& c0, int& r1, int& c1) const {
    r0 = ar; c0 = ac; r1 = cr; c1 = cc;
    if (r1 < r0 || (r1 == r0 && c1 < c0)) { std::swap(r0, r1); std::swap(c0, c1); }
}

std::string EditorTesto::Selezione() const {
    if (!sel) return "";
    int r0, c0, r1, c1;
    Ordina(r0, c0, r1, c1);
    if (r0 == r1) return righe[r0].substr(c0, c1 - c0);
    std::string t = righe[r0].substr(c0) + "\n";
    for (int r = r0 + 1; r < r1; r++) t += righe[r] + "\n";
    return t + righe[r1].substr(0, c1);
}

void EditorTesto::TogliSelezione() {
    if (!sel) return;
    int r0, c0, r1, c1;
    Ordina(r0, c0, r1, c1);
    sel = false;
    if (r0 == r1 && c0 == c1) return;
    std::string resto = righe[r1].substr(c1);
    righe[r0] = righe[r0].substr(0, c0) + resto;
    righe.erase(righe.begin() + r0 + 1, righe.begin() + r1 + 1);
    cr = r0; cc = c0;
}

void EditorTesto::Inserisci(const std::string& t) {
    Ricorda(true);
    TogliSelezione();
    std::string dopo = righe[cr].substr(cc);
    righe[cr].erase(cc);
    size_t a = 0;
    while (true) {
        size_t b = t.find('\n', a);
        std::string pezzo = t.substr(a, b == std::string::npos ? std::string::npos : b - a);
        if (!pezzo.empty() && pezzo.back() == '\r') pezzo.pop_back();
        for (auto& c : pezzo) if (c == '\t') c = ' ';
        righe[cr] += pezzo;
        if (b == std::string::npos) break;
        righe.insert(righe.begin() + cr + 1, "");
        cr++;
        a = b + 1;
    }
    cc = (int)righe[cr].size();
    righe[cr] += dopo;
    seguiCursore = true;
    tFermo = 0;
}

void EditorTesto::SostituisciRiga(int riga, const std::string& t) {
    if (riga < 0 || riga >= (int)righe.size()) return;
    Ricorda(true);
    sel = false;
    righe[riga] = t;
    cr = riga; cc = (int)t.size();
    seguiCursore = true;
    tFermo = 0;
}

void EditorTesto::Aggiungi(const std::string& t) {
    Ricorda(true);
    sel = false;
    while (righe.size() > 1 && righe.back().empty()) righe.pop_back();
    if (!(righe.size() == 1 && righe[0].empty())) righe.push_back("");
    else righe.clear();
    int prima = (int)righe.size();
    size_t a = 0;
    while (true) {
        size_t b = t.find('\n', a);
        righe.push_back(t.substr(a, b == std::string::npos ? std::string::npos : b - a));
        if (b == std::string::npos) break;
        a = b + 1;
    }
    if (righe.back().empty() && righe.size() > 1) righe.pop_back();
    cr = std::min(prima, (int)righe.size() - 1); cc = 0;
    seguiCursore = true;
    tFermo = 0;
}

void EditorTesto::VaiA(int riga, int colonna) {
    cr = std::max(0, std::min(riga, (int)righe.size() - 1));
    cc = std::max(0, std::min(colonna, (int)righe[cr].size()));
    sel = false;
    seguiCursore = true;
}

int EditorTesto::Prima(int r, int c) const {
    if (c <= 0) return 0;
    c--;
    while (c > 0 && Continuazione((unsigned char)righe[r][c])) c--;
    return c;
}
int EditorTesto::Dopo(int r, int c) const {
    if (c >= (int)righe[r].size()) return c;
    c++;
    while (c < (int)righe[r].size() && Continuazione((unsigned char)righe[r][c])) c++;
    return c;
}

void EditorTesto::Muovi(int dr, int dc, bool shift, bool parola) {
    if (shift && !sel) { sel = true; ar = cr; ac = cc; }
    if (!shift && sel && (dr || dc)) {
        // senza Maiuscolo le frecce chiudono la selezione dal lato giusto
        int r0, c0, r1, c1;
        Ordina(r0, c0, r1, c1);
        sel = false;
        if (dc < 0) { cr = r0; cc = c0; return; }
        if (dc > 0) { cr = r1; cc = c1; return; }
    }
    if (dc < 0) {
        if (cc == 0 && cr > 0) { cr--; cc = (int)righe[cr].size(); }
        else if (parola) {
            while (cc > 0 && righe[cr][cc - 1] == ' ') cc--;
            while (cc > 0 && Lettera((unsigned char)righe[cr][cc - 1])) cc--;
            if (cc > 0 && !Lettera((unsigned char)righe[cr][cc - 1]) && righe[cr][cc - 1] != ' ') cc = Prima(cr, cc);
        } else cc = Prima(cr, cc);
    } else if (dc > 0) {
        if (cc >= (int)righe[cr].size() && cr + 1 < (int)righe.size()) { cr++; cc = 0; }
        else if (parola) {
            while (cc < (int)righe[cr].size() && Lettera((unsigned char)righe[cr][cc])) cc++;
            while (cc < (int)righe[cr].size() && righe[cr][cc] == ' ') cc++;
            if (cc < (int)righe[cr].size() && !Lettera((unsigned char)righe[cr][cc]) && righe[cr][cc] != ' ' && cc == 0) cc = Dopo(cr, cc);
        } else cc = Dopo(cr, cc);
    }
    if (dr) {
        float x = (float)Ui::Larghezza(righe[cr].substr(0, cc), Ui::T());
        cr = std::max(0, std::min((int)righe.size() - 1, cr + dr));
        cc = ColonnaDaX(cr, x, Ui::T());
    }
    seguiCursore = true;
}

int EditorTesto::ColonnaDaX(int riga, float x, int dim) const {
    const std::string& s = righe[riga];
    int meglio = 0;
    float dist = std::fabs(x);
    for (int c = 0; c < (int)s.size();) {
        c = Dopo(riga, c);
        float d = std::fabs(Ui::Larghezza(s.substr(0, c), dim) - x);
        if (d < dist) { dist = d; meglio = c; }
    }
    return meglio;
}

std::string EditorTesto::ParolaPrima() const {
    const std::string& s = righe[cr];
    int c = cc;
    while (c > 0 && Lettera((unsigned char)s[c - 1])) c--;
    if (cc < (int)s.size() && Lettera((unsigned char)s[cc])) return "";   // in mezzo a una parola: niente
    return s.substr(c, cc - c);
}

bool EditorTesto::Disegna(Rectangle r, const std::function<std::vector<PezzoColorato>(const std::string&)>& colora,
                          const std::vector<int>& segni, const std::vector<std::string>& completa) {
    float s = Ui::S();
    int dim = Ui::T();
    float hRiga = std::round(dim * 1.55f);
    float margine = std::round(Ui::Larghezza("000", Ui::TP()) + 26 * s);
    Rectangle testo = { r.x + margine, r.y + 6 * s, r.width - margine - 14 * s, r.height - 12 * s };
    bool cambiato = false;
    bool mio = HaFuoco();
    if (mio) Ui::TieniFuoco(id);
    lampeggio += GetFrameTime();
    tFermo += GetFrameTime();
    Vector2 m = GetMousePosition();
    bool sopra = Ui::MouseSu(r);

    // --- mouse ---
    rigaMouse = -1;
    if (sopra) {
        int rm = (int)std::floor((m.y - testo.y + scorriY) / hRiga);
        if (rm >= 0 && rm < (int)righe.size()) rigaMouse = rm;
        float rot = GetMouseWheelMove();
        if (rot != 0) scorriY -= rot * hRiga * 3;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (!mio) { Ui::DaiFuoco(id); mio = true; }
            int rr = std::max(0, std::min((int)righe.size() - 1, rm));
            int c = ColonnaDaX(rr, m.x - testo.x + scorriX, dim);
            bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            if (shift) { if (!sel) { sel = true; ar = cr; ac = cc; } }
            else { sel = false; ar = rr; ac = c; }
            cr = rr; cc = c;
            trascina = true;
            lampeggio = 0;
            proposte.clear();
        }
    } else if (mio && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        // clic fuori dal foglio (ma non sulla tendina delle proposte): il foglio lascia la tastiera
        Ui::TogliFuoco();
        mio = false;
    }
    if (trascina) {
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) trascina = false;
        else {
            int rr = (int)std::floor((m.y - testo.y + scorriY) / hRiga);
            rr = std::max(0, std::min((int)righe.size() - 1, rr));
            int c = ColonnaDaX(rr, m.x - testo.x + scorriX, dim);
            if (rr != ar || c != ac) { sel = true; cr = rr; cc = c; }
            if (m.y < testo.y) scorriY -= hRiga * 0.5f;
            if (m.y > testo.y + testo.height) scorriY += hRiga * 0.5f;
        }
    }

    // --- tastiera ---
    if (mio) {
        bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        auto Premuto = [](int k) { return IsKeyPressed(k) || IsKeyPressedRepeat(k); };
        bool tendina = !proposte.empty();
        int c;
        while ((c = GetCharPressed()) > 0) {
            if (c < 32 || ctrl) continue;
            int n = 0;
            const char* u = CodepointToUTF8(c, &n);
            Ricorda();
            TogliSelezione();
            righe[cr].insert(cc, u, n);
            cc += n;
            cambiato = true;
            propostePosso = true;
            seguiCursore = true;
        }
        if (tendina && (Premuto(KEY_DOWN) || Premuto(KEY_UP))) {
            int k = (int)proposte.size();
            propostaScelta = (propostaScelta + (Premuto(KEY_DOWN) ? 1 : k - 1)) % k;
        } else if (tendina && IsKeyPressed(KEY_TAB)) {
            std::string p = ParolaPrima();
            Ricorda(true);
            righe[cr].erase(cc - p.size(), p.size());
            cc -= (int)p.size();
            std::string scelta = proposte[propostaScelta];
            righe[cr].insert(cc, scelta);
            cc += (int)scelta.size();
            proposte.clear();
            propostePosso = false;
            cambiato = true;
        } else if (tendina && IsKeyPressed(KEY_ESCAPE)) {
            proposte.clear();
            propostePosso = false;
        } else {
            if (Premuto(KEY_LEFT)) { Muovi(0, -1, shift, ctrl); propostePosso = false; }
            if (Premuto(KEY_RIGHT)) { Muovi(0, 1, shift, ctrl); propostePosso = false; }
            if (Premuto(KEY_UP)) { Muovi(-1, 0, shift, false); propostePosso = false; }
            if (Premuto(KEY_DOWN)) { Muovi(1, 0, shift, false); propostePosso = false; }
            if (Premuto(KEY_PAGE_UP)) Muovi(-(int)(testo.height / hRiga), 0, shift, false);
            if (Premuto(KEY_PAGE_DOWN)) Muovi((int)(testo.height / hRiga), 0, shift, false);
            if (IsKeyPressed(KEY_HOME)) {
                if (shift && !sel) { sel = true; ar = cr; ac = cc; } else if (!shift) sel = false;
                if (ctrl) cr = 0;
                int rientro = 0;
                while (rientro < (int)righe[cr].size() && righe[cr][rientro] == ' ') rientro++;
                cc = (cc == rientro || ctrl) ? 0 : rientro;
                seguiCursore = true;
            }
            if (IsKeyPressed(KEY_END)) {
                if (shift && !sel) { sel = true; ar = cr; ac = cc; } else if (!shift) sel = false;
                if (ctrl) cr = (int)righe.size() - 1;
                cc = (int)righe[cr].size();
                seguiCursore = true;
            }
            if (IsKeyPressed(KEY_ESCAPE)) { if (sel) sel = false; else { Ui::TogliFuoco(); mio = false; } }
            if (IsKeyPressed(KEY_TAB)) {
                Ricorda(true);
                if (shift) {   // toglie il rientro
                    int n = 0;
                    while (n < 4 && n < (int)righe[cr].size() && righe[cr][n] == ' ') n++;
                    righe[cr].erase(0, n);
                    cc = std::max(0, cc - n);
                } else {
                    TogliSelezione();
                    int n = 4 - (cc % 4);
                    righe[cr].insert(cc, std::string(n, ' '));
                    cc += n;
                }
                cambiato = true;
            }
            if (Premuto(KEY_ENTER) || Premuto(KEY_KP_ENTER)) {
                Ricorda(true);
                TogliSelezione();
                std::string resto = righe[cr].substr(cc);
                righe[cr].erase(cc);
                // rientro: come la riga sopra, piu' 4 spazi dopo i due punti
                int rientro = 0;
                while (rientro < (int)righe[cr].size() && righe[cr][rientro] == ' ') rientro++;
                std::string pulita = righe[cr];
                size_t q = pulita.find(" #");
                if (q != std::string::npos) pulita.erase(q);
                while (!pulita.empty() && pulita.back() == ' ') pulita.pop_back();
                if (!pulita.empty() && pulita.back() == ':') rientro = 4;
                size_t inizio = 0;
                while (inizio < resto.size() && resto[inizio] == ' ') inizio++;
                righe.insert(righe.begin() + cr + 1, std::string(rientro, ' ') + resto.substr(inizio));
                cr++; cc = rientro;
                cambiato = true;
                seguiCursore = true;
            }
            if (Premuto(KEY_BACKSPACE)) {
                Ricorda();
                if (sel) TogliSelezione();
                else if (cc > 0) {
                    // nel rientro torna indietro di 4 spazi alla volta
                    bool soloSpazi = righe[cr].find_first_not_of(' ') >= (size_t)cc;
                    int a = soloSpazi ? std::max(0, ((cc - 1) / 4) * 4) : Prima(cr, cc);
                    righe[cr].erase(a, cc - a);
                    cc = a;
                } else if (cr > 0) {
                    cc = (int)righe[cr - 1].size();
                    righe[cr - 1] += righe[cr];
                    righe.erase(righe.begin() + cr);
                    cr--;
                }
                cambiato = true;
                seguiCursore = true;
            }
            if (Premuto(KEY_DELETE)) {
                Ricorda();
                if (sel) TogliSelezione();
                else if (cc < (int)righe[cr].size()) righe[cr].erase(cc, Dopo(cr, cc) - cc);
                else if (cr + 1 < (int)righe.size()) { righe[cr] += righe[cr + 1]; righe.erase(righe.begin() + cr + 1); }
                cambiato = true;
                seguiCursore = true;
            }
        }
        if (ctrl && IsKeyPressed(KEY_A)) { sel = true; ar = 0; ac = 0; cr = (int)righe.size() - 1; cc = (int)righe[cr].size(); }
        if (ctrl && (IsKeyPressed(KEY_C) || IsKeyPressed(KEY_X)) && sel) {
            SetClipboardText(Selezione().c_str());
            if (IsKeyPressed(KEY_X)) { Ricorda(true); TogliSelezione(); cambiato = true; }
        }
        if (ctrl && IsKeyPressed(KEY_V)) {
            const char* t = GetClipboardText();
            if (t && *t) { Inserisci(t); cambiato = true; }
        }
        if (ctrl && IsKeyPressed(KEY_Z) && !indietro.empty()) {
            avanti.push_back({ righe, cr, cc });
            righe = indietro.back().righe; cr = indietro.back().cr; cc = indietro.back().cc;
            indietro.pop_back();
            sel = false; cambiato = true; seguiCursore = true; ultimoRicordo = -10;
        }
        if (ctrl && IsKeyPressed(KEY_Y) && !avanti.empty()) {
            indietro.push_back({ righe, cr, cc });
            righe = avanti.back().righe; cr = avanti.back().cr; cc = avanti.back().cc;
            avanti.pop_back();
            sel = false; cambiato = true; seguiCursore = true;
        }
        if (cambiato) { lampeggio = 0; tFermo = 0; }
    }
    cr = std::max(0, std::min(cr, (int)righe.size() - 1));
    cc = std::max(0, std::min(cc, (int)righe[cr].size()));

    // completamento: la parola che si sta scrivendo (almeno 2 lettere)
    if (mio && cambiato && propostePosso) {
        std::string p = Min(ParolaPrima());
        proposte.clear();
        propostaScelta = 0;
        if (p.size() >= 2)
            for (auto& w : completa) {
                std::string lw = Min(w);
                if (lw.size() > p.size() && lw.compare(0, p.size(), p) == 0) proposte.push_back(w);
                if (proposte.size() >= 6) break;
            }
    } else if (!mio || (cambiato && !propostePosso)) proposte.clear();

    // il cursore sempre in vista
    float hTot = righe.size() * hRiga;
    if (seguiCursore) {
        if (cr * hRiga < scorriY) scorriY = cr * hRiga;
        if ((cr + 1) * hRiga > scorriY + testo.height) scorriY = (cr + 1) * hRiga - testo.height;
        float xc = (float)Ui::Larghezza(righe[cr].substr(0, cc), dim);
        if (xc < scorriX) scorriX = std::max(0.0f, xc - 40 * s);
        if (xc > scorriX + testo.width - 10 * s) scorriX = xc - testo.width + 60 * s;
        seguiCursore = false;
    }
    scorriY = std::max(0.0f, std::min(scorriY, std::max(0.0f, hTot - testo.height + hRiga)));

    // --- disegno ---
    DrawRectangleRec(r, Hex(0x0b0d22));
    DrawRectangleRec({ r.x, r.y, margine - 8 * s, r.height }, Hex(0x0f1230));
    DrawRectangleLinesEx(r, std::max(1.0f, s), mio ? Ui::Accento() : Ui::Bordo());
    Ui::Ritaglia((int)r.x + 1, (int)testo.y, (int)r.width - 2, (int)testo.height);
    Ui::TestiDiCampo(true);
    int primaRiga = std::max(0, (int)(scorriY / hRiga));
    int r0, c0, r1, c1;
    Ordina(r0, c0, r1, c1);
    for (int i = primaRiga; i < (int)righe.size(); i++) {
        float y = testo.y + i * hRiga - scorriY;
        if (y > testo.y + testo.height) break;
        int segno = i < (int)segni.size() ? segni[i] : 0;
        if (segno == 2) DrawRectangleRec({ testo.x - 4 * s, y, testo.width + 8 * s, hRiga }, Hex(0xff5a5a, 28));
        else if (segno == 1) DrawRectangleRec({ testo.x - 4 * s, y, testo.width + 8 * s, hRiga }, Hex(0xffd23f, 18));
        if (i == cr && mio && !sel) DrawRectangleRec({ testo.x - 4 * s, y, testo.width + 8 * s, hRiga }, Hex(0xffffff, 10));
        // numero di riga e segno
        std::string n = std::to_string(i + 1);
        Ui::Testo(n, r.x + margine - 14 * s - Ui::Larghezza(n, Ui::TP()), y + (hRiga - Ui::TP()) / 2, i == cr ? Ui::TestoChiaro() : Ui::TestoSpento(), Ui::TP());
        if (segno) DrawCircleV({ r.x + 9 * s, y + hRiga / 2 }, 4.5f * s, segno == 2 ? Hex(0xff5a5a) : Hex(0xffd23f));
        // selezione
        float x0 = testo.x - scorriX;
        if (sel && i >= r0 && i <= r1) {
            int a = i == r0 ? c0 : 0, b = i == r1 ? c1 : (int)righe[i].size();
            float xa = (float)Ui::Larghezza(righe[i].substr(0, a), dim), xb = (float)Ui::Larghezza(righe[i].substr(0, b), dim);
            if (i != r1) xb += 8 * s;
            DrawRectangleRec({ x0 + xa, y + 2 * s, xb - xa, hRiga - 4 * s }, Hex(0x5a74ff, 110));
        }
        // testo a colori
        const std::string& riga = righe[i];
        std::vector<PezzoColorato> pezzi = colora ? colora(riga) : std::vector<PezzoColorato>{};
        int fatto = 0;
        float ty = y + (hRiga - dim) / 2;
        auto Pezzo = [&](int a, int b, Color c) {
            if (b <= a) return;
            float x = x0 + Ui::Larghezza(riga.substr(0, a), dim);
            std::string t = riga.substr(a, b - a);
            if (x > testo.x + testo.width) return;
            Ui::Testo(t, x, ty, c, dim);
        };
        for (auto& p : pezzi) {
            if (p.inizio < fatto) continue;
            Pezzo(fatto, p.inizio, Hex(0xd8dcf0));
            Pezzo(p.inizio, std::min(p.fine, (int)riga.size()), p.colore);
            fatto = std::min(p.fine, (int)riga.size());
        }
        Pezzo(fatto, (int)riga.size(), Hex(0xd8dcf0));
        // cursore
        if (mio && i == cr && std::fmod(lampeggio, 1.0f) < 0.6f) {
            float xc = x0 + Ui::Larghezza(riga.substr(0, cc), dim);
            DrawRectangle((int)xc, (int)(y + 3 * s), (int)std::max(1.0f, 2 * s), (int)(hRiga - 6 * s), Ui::Accento());
        }
    }
    Ui::TestiDiCampo(false);
    Ui::FineRitaglio();
    // barra di scorrimento
    if (hTot > testo.height) {
        float h = std::max(20 * s, testo.height * testo.height / hTot);
        float y = testo.y + (testo.height - h) * (scorriY / std::max(1.0f, hTot - testo.height + hRiga));
        DrawRectangleRounded({ r.x + r.width - 8 * s, y, 5 * s, h }, 1, 4, Hex(0x5a64b0, 160));
    }
    // tendina delle proposte, sotto il cursore
    if (mio && !proposte.empty()) {
        float xc = testo.x - scorriX + Ui::Larghezza(righe[cr].substr(0, cc), dim);
        float y = testo.y + (cr + 1) * hRiga - scorriY;
        float w = 0;
        for (auto& p : proposte) w = std::max(w, (float)Ui::Larghezza(p, Ui::TP()));
        w += 24 * s;
        float hp = Ui::TP() * 1.7f;
        Rectangle t = { std::min(xc, r.x + r.width - w - 4 * s), y, w, hp * proposte.size() + 22 * s };
        if (t.y + t.height > r.y + r.height) t.y = y - hRiga - t.height;
        DrawRectangleRec(t, Hex(0x1a1e48));
        DrawRectangleLinesEx(t, 1, Ui::Accento());
        for (size_t k = 0; k < proposte.size(); k++) {
            Rectangle q = { t.x + 2, t.y + 2 + k * hp, t.width - 4, hp };
            if ((int)k == propostaScelta) DrawRectangleRec(q, Hex(0x3a46a0));
            Ui::Testo(proposte[k], q.x + 10 * s, q.y + (hp - Ui::TP()) / 2, Ui::TestoChiaro(), Ui::TP());
        }
        Ui::Testo("Tab = scrivi, frecce = scegli", t.x + 10 * s, t.y + t.height - 18 * s, Ui::TestoSpento(), (int)(11 * s));
    }
    return cambiato;
}
