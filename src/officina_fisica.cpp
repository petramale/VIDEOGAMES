// Sezione Oggetti > Fisica avanzata > Banco di prova: un piccolo laboratorio dove l'oggetto scelto
// si impila, rotola giu' da uno scivolo, crolla, si lancia con il mouse e salta in aria. Ogni manopola
// cambiata (peso, attrito, elasticita'...) rifa' la scena, cosi' si vede subito l'effetto.
#include "officina.h"
#include "audio.h"
#include "ui.h"
#include "progetto_json.h"
#include <algorithm>

namespace {
const float BW = 480, BH = 270, SUOLO = 236;   // il banco: misure in pixel del mondo, come lo schermo del gioco
const char* SCENE[] = { "Pila", "Piramide", "Scivolo", "Crollo" };
}

void Officina::PreparaBanco(const OggettoDef& o) {
    bancoMondo.Svuota();
    bancoForma = FormaFisicaDi(o);
    bancoPresa = -1;
    bancoMondo.gravita = { 0, 900 };
    std::vector<Rectangle> terreno = { { -40, SUOLO, BW + 80, 60 }, { -40, -400, 44, 700 }, { BW - 4, -400, 44, 700 } };
    bancoMondo.ImpostaTerreno(terreno, { 0, 0, 0 });
    bancoMondo.corpi.reserve(400);
    const FisicaOggetto& f = o.fisica;
    float w = f.forma == 1 ? bancoForma.r * 2 : bancoForma.hw * 2, h = f.forma == 1 ? bancoForma.r * 2 : bancoForma.hh * 2;
    w = std::max(3.0f, w); h = std::max(3.0f, h);
    auto Copia = [&](float x, float y, float ang = 0) {   // x, y = centro
        fis::Corpo c;
        c.id = 0;
        c.forma = f.forma == 1 ? fis::Forma::Palla : fis::Forma::Scatola;
        c.hw = bancoForma.hw; c.hh = bancoForma.hh; c.r = bancoForma.r;
        c.p = { x, y }; c.a = ang;
        c.attrito = f.attrito; c.elasticita = f.elasticita; c.rotolamento = f.rotolamento; c.ruota = f.ruota;
        c.ImpostaPeso(f.peso);
        return bancoMondo.Aggiungi(c);
    };
    int quanti;
    switch (bancoScena) {
        case 0:   // pila
            quanti = (int)Limita(std::floor(150 / h), 2, 10);
            for (int i = 0; i < quanti; i++) Copia(150 + (i % 2) * 0.3f, SUOLO - h / 2 - i * h);
            Copia(330, 40);   // uno che cade dall'alto (rimbalzo)
            break;
        case 1: {  // piramide
            int base = (int)Limita(std::floor(220 / (w + 1)), 2, 7);
            for (int r = 0; r < base; r++)
                for (int k = 0; k < base - r; k++) Copia(BW / 2 - (base - 1 - r) * (w + 1) / 2 + k * (w + 1), SUOLO - h / 2 - r * h);
            break;
        }
        case 2: {  // scivolo: un'asse inclinata fissa, le copie partono dall'alto
            fis::Corpo s;
            s.tipo = fis::TipoCorpo::Cinematico;
            s.hw = 150; s.hh = 5; s.p = { 170, 150 }; s.a = 0.42f;
            s.attrito = 0.7f; s.elasticita = 0.1f; s.ImpostaPeso(1);
            bancoMondo.Aggiungi(s);
            for (int i = 0; i < 3; i++) Copia(60 + i * (w + 4), 60 - h, 0.42f);
            break;
        }
        default: { // crollo: una torre a due colonne e una palla di pietra che arriva da sinistra
            quanti = (int)Limita(std::floor(160 / h), 2, 9);
            for (int i = 0; i < quanti; i++) { Copia(300 - w / 2 - 0.5f, SUOLO - h / 2 - i * h); Copia(300 + w / 2 + 0.5f, SUOLO - h / 2 - i * h); }
            fis::Corpo p;
            p.forma = fis::Forma::Palla; p.r = 13; p.p = { 40, SUOLO - 13 }; p.v = { 420, -60 };
            p.attrito = 0.8f; p.elasticita = 0.1f; p.id = -1; p.ImpostaPeso(150);
            bancoMondo.Aggiungi(p);
            break;
        }
    }
    bancoFirma = FisicaJson(o.fisica).dump() + "|" + o.nome + "|" + std::to_string(bancoScena) + "|" + std::to_string(o.disegno.w) + "x" + std::to_string(o.disegno.h);
}

void Officina::BancoFisica(Rectangle r, float dt, OggettoDef& o) {
    float s = Ui::S();
    std::string firma = FisicaJson(o.fisica).dump() + "|" + o.nome + "|" + std::to_string(bancoScena) + "|" + std::to_string(o.disegno.w) + "x" + std::to_string(o.disegno.h);
    if (firma != bancoFirma) PreparaBanco(o);
    // barra in alto: scene e comandi
    Rectangle barra = { r.x, r.y, r.width, 44 * s };
    DrawRectangleRec(barra, Hex(0x0f1230));
    float x = r.x + 10 * s, bw = std::min(118 * s, (r.width - 20 * s) / 7.4f);
    for (int i = 0; i < 4; i++) {
        if (Ui::Pulsante({ x, r.y + 7 * s, bw, 30 * s }, SCENE[i], bancoScena == i)) { bancoScena = i; PreparaBanco(o); }
        x += bw + 6 * s;
    }
    x += 6 * s;
    if (Ui::Pulsante({ x, r.y + 7 * s, bw, 30 * s }, "Ricomincia")) PreparaBanco(o);
    x += bw + 6 * s;
    Ui::Aiuto("Un'onda d'urto al centro del banco (anche con il tasto destro del mouse, dove vuoi).");
    if (Ui::Pulsante({ x, r.y + 7 * s, bw, 30 * s }, "Esplosione")) bancoMondo.Esplosione({ BW / 2, SUOLO - 10 }, 180, 520);
    x += bw + 6 * s;
    Ui::Aiuto("Torna al disegno dell'oggetto.");
    if (Ui::Pulsante({ x, r.y + 7 * s, bw, 30 * s }, "Chiudi")) { bancoFisica = false; return; }
    // il laboratorio
    Rectangle area = { r.x, r.y + barra.height, r.width, r.height - barra.height - 30 * s };
    float k = std::min(area.width / BW, area.height / BH);
    Camera2D cam{};
    cam.zoom = k;
    cam.offset = { area.x + (area.width - BW * k) / 2, area.y + (area.height - BH * k) / 2 };
    Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), cam);
    bool sopra = Ui::MouseSu(area);
    // mouse: trascina e lancia, clic su un posto vuoto = un'altra copia, tasto destro = esplosione
    if (sopra && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        bancoPresa = -1;
        for (int i = (int)bancoMondo.corpi.size() - 1; i >= 0; i--) {
            const fis::Corpo& c = bancoMondo.corpi[i];
            if (c.attivo && !c.detrito && c.tipo == fis::TipoCorpo::Dinamico && fis::PuntoDentro(c, mouse)) { bancoPresa = i; break; }
        }
        if (bancoPresa < 0 && mouse.x > 8 && mouse.x < BW - 8 && mouse.y < SUOLO - 4) {
            fis::Corpo c;
            c.id = 0;
            c.forma = o.fisica.forma == 1 ? fis::Forma::Palla : fis::Forma::Scatola;
            c.hw = bancoForma.hw; c.hh = bancoForma.hh; c.r = bancoForma.r; c.p = mouse;
            c.attrito = o.fisica.attrito; c.elasticita = o.fisica.elasticita; c.rotolamento = o.fisica.rotolamento; c.ruota = o.fisica.ruota;
            c.ImpostaPeso(o.fisica.peso);
            if (bancoMondo.corpi.size() < 300) bancoMondo.Aggiungi(c);
        }
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) bancoPresa = -1;
    if (bancoPresa >= 0 && bancoPresa < (int)bancoMondo.corpi.size()) {
        fis::Corpo& c = bancoMondo.corpi[bancoPresa];
        c.v = { (mouse.x - c.p.x) * 12, (mouse.y - c.p.y) * 12 };   // una molla che segue il mouse: lasciando, vola via
        c.w *= 0.9f;
        bancoMondo.Sveglia(bancoPresa);
    }
    if (sopra && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) bancoMondo.Esplosione(mouse, 150, 480);
    bancoMondo.Passo(dt);
    // rotture: gli oggetti fragili si rompono negli urti forti
    for (size_t i = 0; i < bancoMondo.corpi.size(); i++) {
        fis::Corpo& c = bancoMondo.corpi[i];
        if (!c.attivo || c.detrito || c.id != 0) continue;
        if (o.fisica.resistenza > 0 && c.urto > o.fisica.resistenza) {
            fis::Corpo copia = c;
            bancoMondo.Togli((int)i);
            bancoMondo.Frammenti(copia, bancoForma.colori, o.fisica.frammenti);
            gAudio.Suona(Effetto::Esplosione, 0.35f);
            if (bancoPresa == (int)i) bancoPresa = -1;
        } else if (c.urto > 140 && GetRandomValue(0, 2) == 0) gAudio.Suona(c.m >= 40 ? Effetto::Colpo : Effetto::Passo, Limita(c.urto / 600.0f, 0.1f, 0.7f));
    }
    // disegno
    Ui::Ritaglia((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    DrawRectangleGradientV((int)area.x, (int)area.y, (int)area.width, (int)area.height, Hex(0x7ab8f0), Hex(0xe8f2ff));
    BeginMode2D(cam);
    DrawRectangleRec({ 0, SUOLO, BW, BH - SUOLO }, Hex(0x8a6a44));
    DrawRectangleRec({ 0, SUOLO, BW, 3 }, Hex(0x6ac84a));
    for (int i = 0; i < 12; i++) DrawLineEx({ i * 40.0f, SUOLO + 8 }, { i * 40.0f + 20, SUOLO + 8 }, 1, Hex(0x6a4a2c));
    int anim = std::max(0, o.disegno.TrovaAnimazione("fermo"));
    for (size_t i = 0; i < bancoMondo.corpi.size(); i++) {
        const fis::Corpo& c = bancoMondo.corpi[i];
        if (!c.attivo) continue;
        if (c.detrito) {
            DrawRectanglePro({ c.p.x, c.p.y, c.hw * 2, c.hh * 2 }, { c.hw, c.hh }, c.a * RAD2DEG, ConAlfa(c.colore, std::min(1.0f, c.vita / 0.6f)));
        } else if (c.tipo == fis::TipoCorpo::Cinematico) {
            DrawRectanglePro({ c.p.x, c.p.y, c.hw * 2, c.hh * 2 }, { c.hw, c.hh }, c.a * RAD2DEG, Hex(0x8a5a30));
            DrawRectanglePro({ c.p.x, c.p.y, c.hw * 2 - 4, 2 }, { c.hw - 2, c.hh - 1 }, c.a * RAD2DEG, Hex(0xb07a44));
        } else if (c.id < 0) {
            DrawCircleV(c.p, c.r, Hex(0x6a6672));
            DrawCircleV({ c.p.x - c.r * 0.3f, c.p.y - c.r * 0.3f }, c.r * 0.35f, Hex(0x8a8692));
            DrawLineEx(c.p, { c.p.x + std::cos(c.a) * c.r * 0.8f, c.p.y + std::sin(c.a) * c.r * 0.8f }, 1.5f, Hex(0x4a4652));
        } else {
            Vector2 piedi = { c.p.x - bancoForma.cx, c.p.y - bancoForma.cy };
            o.disegno.DisegnaRuotato(anim, tempo, piedi, c.p, c.a * RAD2DEG, (int)i == bancoPresa ? Hex(0xfff0c0) : WHITE);
        }
    }
    // l'eroe come metro: alto 24 pixel, pesa 60 chili
    DrawRectangleRounded({ 440, SUOLO - 24, 12, 24 }, 0.4f, 4, Hex(0x2a3a8a, 150));
    DrawCircleV({ 446, SUOLO - 28 }, 5, Hex(0xf0c8a0, 170));
    EndMode2D();
    Ui::Testo("eroe (60 kg)", cam.offset.x + 410 * k, cam.offset.y + (SUOLO + 6) * k, Hex(0xf4ead8), Ui::TP());
    Ui::FineRitaglio();
    // in basso: i numeri e i comandi
    Rectangle piede = { r.x, area.y + area.height, r.width, 30 * s };
    DrawRectangleRec(piede, Hex(0x0f1230));
    const FisicaOggetto& f = o.fisica;
    std::string info = TextFormat("%s: %s, %.1f kg, attrito %.2f, elasticita' %.2f%s.   Clic: un'altra copia - trascina: lancia - tasto destro: esplosione",
                                  o.nome.c_str(), f.forma == 1 ? "palla" : "scatola", f.peso, f.attrito, f.elasticita,
                                  f.resistenza > 0 ? TextFormat(", si rompe oltre %.0f", f.resistenza) : "");
    Ui::TestoAdattato(info, piede.x + 10 * s, piede.y + 7 * s, piede.width - 20 * s, Ui::TestoChiaro(), Ui::TP());
}
