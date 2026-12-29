// Editor dei mondi: "Mostra i salti" (J) e "Controlla il livello" (K). Vedi controllo_livello.h.
//   Mostra i salti: passando col mouse sopra un punto dove l'eroe sta in piedi, si vedono tutti i salti che
//   puo' fare da li' (verdi se atterra, rossi se cade nel vuoto o sulle spine). Gli appoggi dove si arriva
//   sono segnati in verde, quelli dove non si arriva in rosso, le trappole in viola.
//   Controlla il livello: l'elenco dei problemi della mappa con i segni sulla mappa; un clic porta sul punto,
//   "Chiedi all'IA" li manda alla chat perche' li spieghi e proponga come correggerli.
#include "editor_mondo.h"
#include "progetto_gioco.h"
#include "interfaccia.h"
#include "ui.h"
#include "audio.h"
#include <algorithm>
#include <cmath>

namespace {
Color ColoreGravita(int g) { return g >= 3 ? Hex(0xff4d6a) : g == 2 ? Hex(0xffa53a) : Hex(0xffd23f); }

Rectangle RettPulsanti(Rectangle v, float s) {
    float w = std::min(360 * s, v.width * 0.45f), h = 30 * s;
    return { v.x + v.width - w - 10 * s, v.y + 8 * s, w, h };
}
Rectangle RettPannello(Rectangle v, float s) {
    float w = std::min(560 * s, v.width - 220 * s), h = std::min(310 * s, v.height * 0.55f);
    return { v.x + 8 * s, v.y + v.height - h - 8 * s, std::max(260 * s, w), h };
}
}

bool EditorMondo::SopraControllo(Rectangle v) const {
    float s = Ui::S();
    Vector2 m = GetMousePosition();
    if (CheckCollisionPointRec(m, RettPulsanti(v, s))) return true;
    return controlloAperto && CheckCollisionPointRec(m, RettPannello(v, s));
}

std::string EditorMondo::FirmaMappa() const {
    // la mappa, la fisica e l'eroe: se cambia qualcosa il controllo si rifa'
    std::string f = MappaInJson(mondo.mappe[mappa]);
    f += TextFormat("|%d|%.1f|%.1f|%.1f|%.1f|%d|%d", mappa, mondo.fisica.gravita, mondo.fisica.salto, mondo.fisica.velocita, mondo.fisica.molla,
                    mondo.fisica.saltiInAria, (int)mondo.genere);
    if (progetto) f += "|" + progetto->eroe + "|" + SensazioniInJson(progetto->sensazioni);
    return f;
}

void EditorMondo::ControllaLivello() {
    controllo = ControllaMappa(progetto, mondo, mappa);
    firmaControllo = FirmaMappa();
    controlloAperto = true;
    problemaScelto = -1;
    scorriControllo = 0;
    int gravi = controllo.Gravi();
    if (controllo.problemi.empty()) Avvisa("Controllo del livello: nessun problema trovato");
    else Avvisa(TextFormat("Controllo del livello: %d problemi, %d gravi", (int)controllo.problemi.size(), gravi));
}

void EditorMondo::AggiornaControllo(float dt) {
    if (!mostraSalti && !controlloAperto) return;
    tControllo -= dt;
    if (tControllo > 0) return;
    tControllo = 0.35f;   // la mappa si confronta tre volte al secondo: dopo una modifica il controllo si rifa' da solo
    std::string f = FirmaMappa();
    if (f != firmaControllo || controllo.mappa != mappa) {
        controllo = ControllaMappa(progetto, mondo, mappa);
        firmaControllo = f;
        if (problemaScelto >= (int)controllo.problemi.size()) problemaScelto = -1;
    }
    if (f != firmaArchi) { firmaArchi = f; archiX = archiY = -1; archi.clear(); }
}

void EditorMondo::DisegnaControlloSullaMappa(int cx, int cy, bool dentro) {
    if (!mostraSalti && !controlloAperto) return;
    const Mappa& m = M();
    float linea = 1 / zoom;
    float ts = (float)TILE;
    // Le caselle: verde dove si arriva, rosso dove no, viola dove si resta intrappolati
    if (controllo.mappa == mappa && controllo.w == m.larghezza && controllo.h == m.altezza) {
        int x0 = std::max(0, (int)(camX / TILE) - 1), x1 = std::min(m.larghezza, (int)((camX + rVista.width / zoom) / TILE) + 2);
        int y0 = std::max(0, (int)(camY / TILE) - 1), y1 = std::min(m.altezza, (int)((camY + rVista.height / zoom) / TILE) + 2);
        for (int y = y0; y < y1; y++)
            for (int x = x0; x < x1; x++) {
                unsigned char c = controllo.Cella(x, y);
                if (!c) continue;
                if (c == 1 && controllo.salti) DrawRectangleRec({ x * ts, y * ts + ts - 3, ts, 3 }, Hex(0x5ef07e, 150));
                else if (c == 1) DrawRectangleRec({ x * ts, y * ts, ts, ts }, Hex(0x5ef07e, 26));
                else if (c == 2) { DrawRectangleRec({ x * ts, y * ts + ts - 3, ts, 3 }, Hex(0xff4d6a, 170)); DrawRectangleRec({ x * ts, y * ts, ts, ts }, Hex(0xff4d6a, 22)); }
                else if (c == 3) DrawRectangleRec({ x * ts, y * ts, ts, ts }, Hex(0xb04dff, 90));
                else if (c == 4 && mostraSalti) DrawRectangleRec({ x * ts, y * ts, ts, ts }, Hex(0x5ef0ff, 12));
            }
    }
    // I salti dal punto sotto il mouse (o l'appoggio piu' vicino sotto)
    if (mostraSalti && dentro && controllo.salti) {
        int ay = -1;
        for (int y = cy; y < std::min(m.altezza, cy + 4); y++) if (AppoggioLivello(mondo, mappa, cx, y)) { ay = y; break; }
        if (ay >= 0 && (cx != archiX || ay != archiY)) { archi = ArchiDiSalto(progetto, mondo, mappa, cx, ay); archiX = cx; archiY = ay; }
        if (ay >= 0) {
            DrawRectangleLinesEx({ cx * ts, ay * ts, ts, ts }, linea * 2, Hex(0x5ef07e));
            for (auto& a : archi) {
                Color c = a.esito == 0 ? (a.doppio ? Hex(0x7ee0ff) : Hex(0x5ef07e)) : a.esito == 2 ? Hex(0xff8a3a) : Hex(0xff4d6a);
                for (size_t i = 1; i < a.punti.size(); i++)
                    DrawLineEx({ a.punti[i - 1].x, a.punti[i - 1].y - 9 }, { a.punti[i].x, a.punti[i].y - 9 }, linea * 2, ConAlfa(c, 0.85f));
                if (a.esito == 0) DrawRectangleRec({ a.arrivoX * ts + 3, a.arrivoY * ts + ts - 4, ts - 6, 4 }, c);
            }
        }
    }
    // I problemi: un cerchio con il numero
    if (controlloAperto && controllo.mappa == mappa) {
        for (int i = 0; i < (int)controllo.problemi.size(); i++) {
            const ProblemaLivello& p = controllo.problemi[i];
            if (p.cx <= 0 && p.cy <= 0 && p.titolo.rfind("Altre", 0) == 0) continue;
            Vector2 c = { p.cx * ts + ts / 2, p.cy * ts + ts / 2 };
            float rr = (i == problemaScelto ? 11 : 8) + std::sin(tempo * 6) * (i == problemaScelto ? 2.0f : 0.6f);
            DrawCircleV(c, rr, ConAlfa(ColoreGravita(p.gravita), 0.85f));
            DrawCircleLinesV(c, rr + 1, WHITE);
            const char* n = TextFormat("%d", i + 1);
            float fs = 10;
            Vector2 tw = MeasureTextEx(GetFontDefault(), n, fs, 1);
            DrawTextEx(GetFontDefault(), n, { c.x - tw.x / 2, c.y - tw.y / 2 }, fs, 1, Hex(0x10121f));
        }
    }
}

void EditorMondo::PulsantiControllo(Rectangle v) {
    float s = Ui::S();
    Rectangle q = RettPulsanti(v, s);
    float w2 = (q.width - 8 * s) / 2;
    if (Ui::Pulsante({ q.x, q.y, w2, q.height }, "Mostra i salti (J)", mostraSalti)) Esegui(4, 6);
    if (Ui::Pulsante({ q.x + w2 + 8 * s, q.y, w2, q.height }, "Controlla il livello (K)", controlloAperto)) {
        if (controlloAperto) controlloAperto = false; else ControllaLivello();
    }
    if (mostraSalti && !controllo.salti && controllo.mappa == mappa) {
        std::string t = "Mappa senza salti (vista dall'alto, sparatutto o sott'acqua): si vede dove si arriva";
        float tw = std::min(q.width + 200 * s, (float)Ui::Larghezza(t, Ui::TP()) + 20 * s);
        Rectangle r = { q.x + q.width - tw, q.y + q.height + 6 * s, tw, Ui::TP() + 10 * s };
        DrawRectangleRounded(r, 0.4f, 6, Hex(0x0a0c1e, 210));
        Ui::TestoAdattato(t, r.x + 10 * s, r.y + 5 * s, r.width - 20 * s, Ui::TestoChiaro(), Ui::TP());
    }
}

void EditorMondo::MostraProblema(int m, int cx, int cy) {
    if (mondo.mappe.empty()) return;
    if (m >= 0 && m < (int)mondo.mappe.size() && m != mappa) CambiaMappa(m);
    ControllaLivello();
    for (int i = 0; i < (int)controllo.problemi.size(); i++)
        if (controllo.problemi[(size_t)i].cx == cx && controllo.problemi[(size_t)i].cy == cy) { problemaScelto = i; break; }
    centraCx = cx; centraCy = cy;
}

void EditorMondo::PannelloControllo(Rectangle v) {
    if (centraCx >= 0) {
        camX = centraCx * (float)TILE + TILE / 2 - rVista.width / zoom / 2;
        camY = centraCy * (float)TILE + TILE / 2 - rVista.height / zoom / 2;
        centraCx = centraCy = -1;
    }
    if (!controlloAperto) return;
    float s = Ui::S();
    Rectangle r = RettPannello(v, s);
    DrawRectangleRounded(r, 0.06f, 8, Hex(0x0b0e24, 238));
    DrawRectangleRoundedLinesEx(r, 0.06f, 8, std::max(1.0f, s), Ui::Bordo());
    float x = r.x + 12 * s, y = r.y + 10 * s, w = r.width - 24 * s;
    int gravi = controllo.Gravi();
    std::string tit = controllo.problemi.empty() ? "Nessun problema in questa mappa" :
                      TextFormat("%d problemi (%d gravi)", (int)controllo.problemi.size(), gravi);
    Ui::TestoForte(tit, x, y, controllo.problemi.empty() ? Hex(0x5ef07e) : gravi ? Hex(0xff4d6a) : Hex(0xffd23f), Ui::T());
    if (Ui::Pulsante({ r.x + r.width - 40 * s, r.y + 8 * s, 30 * s, 26 * s }, "X")) { controlloAperto = false; return; }
    y += Ui::T() + 8 * s;
    float alto, lungo;
    MisureSalto(progetto, mondo, alto, lungo);
    std::string misure = controllo.salti ? TextFormat("L'eroe salta %.1f caselle in alto e %.1f in lungo. Appoggi raggiunti: %d su %d.", alto, lungo,
                                                      controllo.appoggiRaggiunti, controllo.appoggiTotali)
                                         : std::string("Mappa senza salti: si controlla il percorso fra muri e porte.");
    Ui::TestoAdattato(misure, x, y, w, Ui::TestoSpento(), Ui::TP());
    y += Ui::TP() + 8 * s;
    float basso = r.y + r.height - 44 * s;
    Rectangle elenco = { r.x + 4 * s, y, r.width - 8 * s, basso - y };
    Ui::Ritaglia((int)elenco.x, (int)elenco.y, (int)elenco.width, (int)elenco.height);
    if (Ui::MouseSu(elenco)) scorriControllo -= GetMouseWheelMove() * 40 * s;
    float riga = 46 * s;
    float totale = controllo.problemi.size() * riga;
    scorriControllo = Limita(scorriControllo, 0, std::max(0.0f, totale - elenco.height));
    float yy = elenco.y - scorriControllo;
    if (controllo.problemi.empty())
        Ui::TestoACapo("Si arriva all'uscita, a tutte le chiavi e agli oggetti da prendere, e non ci sono punti in cui si resta intrappolati.",
                       x, yy + 4 * s, w, Ui::TestoChiaro(), Ui::TP());
    for (int i = 0; i < (int)controllo.problemi.size(); i++, yy += riga) {
        if (yy + riga < elenco.y || yy > elenco.y + elenco.height) continue;
        const ProblemaLivello& p = controllo.problemi[i];
        Rectangle q = { elenco.x + 4 * s, yy + 2 * s, elenco.width - 8 * s, riga - 4 * s };
        bool sopra = Ui::MouseSu(q) && Ui::MouseSu(elenco);
        DrawRectangleRounded(q, 0.2f, 6, i == problemaScelto ? Hex(0x26306a) : sopra ? Hex(0x1a2050) : Hex(0x12163a));
        DrawCircleV({ q.x + 16 * s, q.y + q.height / 2 }, 10 * s, ColoreGravita(p.gravita));
        Ui::TestoCentrato(std::to_string(i + 1), { q.x + 6 * s, q.y + q.height / 2 - 10 * s, 20 * s, 20 * s }, Hex(0x10121f), Ui::TP());
        Ui::TestoAdattato(p.titolo, q.x + 34 * s, q.y + 4 * s, q.width - 40 * s, WHITE, Ui::TP(), true);
        Ui::TestoAdattato(p.consiglio, q.x + 34 * s, q.y + 6 * s + Ui::TP(), q.width - 40 * s, Ui::TestoSpento(), Ui::TP());
        Ui::Suggerimento(q, p.spiegazione + " " + p.consiglio);
        if (sopra && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            problemaScelto = i;
            // porta la vista sul problema
            camX = p.cx * (float)TILE + TILE / 2 - rVista.width / zoom / 2;
            camY = p.cy * (float)TILE + TILE / 2 - rVista.height / zoom / 2;
        }
    }
    Ui::FineRitaglio();
    float bw = (r.width - 36 * s) / 2;
    if (Ui::Pulsante({ r.x + 12 * s, basso + 6 * s, bw, 30 * s }, "Ricontrolla")) ControllaLivello();
    bool puoChiedere = !controllo.problemi.empty() && !chatInAttesa;
    if (Ui::Pulsante({ r.x + 24 * s + bw, basso + 6 * s, bw, 30 * s }, "Chiedi all'IA come correggere", true, puoChiedere)) {
        std::vector<EsitoControllo> v = { controllo };
        std::string t = "Il controllo del livello ha trovato questi problemi nella mappa aperta:\n" + ProblemiInTesto(v, mondo) +
                        "Spiegami in parole semplici cosa non va e correggili con le azioni sulle caselle e sugli oggetti, senza stravolgere la mappa. "
                        "Le caselle indicate sono (x, y) partendo da 0 in alto a sinistra.";
        float al, lu; MisureSalto(progetto, mondo, al, lu);
        t += TextFormat(" L'eroe salta al massimo %.1f caselle in alto e %.1f in lungo.", al, lu);
        if (incorporato) richiestaChat = t;
        else { pannello = SchedaDestra::Claude; InviaChat(t); }
    }
}
