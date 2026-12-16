// Sensazioni di gioco: dati, modelli pronti e JSON (vedi sensazioni.h).
#include "sensazioni.h"
#include "json.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

using json = nlohmann::json;

namespace {
float Fra(float v, float a, float b) { return std::isfinite(v) ? std::max(a, std::min(b, v)) : a; }
double Tondo(float v) { return std::round((double)v * 1000.0) / 1000.0; }
bool Vicini(float a, float b) { return std::fabs(a - b) < 0.0005f; }

Sensazioni Modello(float grazia, float memoria, float caduta, float corto, float fermo, float contra, float tremo, bool lampo,
                   float schiaccia, float polvere, bool scia, bool nemici) {
    Sensazioni s;
    s.tempoGrazia = grazia; s.memoriaTasto = memoria; s.cadutaPesante = caduta; s.saltoCorto = corto;
    s.fermoColpo = fermo; s.contraccolpo = contra; s.tremolio = tremo; s.lampoColpo = lampo;
    s.schiaccia = schiaccia; s.polvere = polvere; s.scia = scia; s.nemiciElastici = nemici;
    return s;
}
}

bool Sensazioni::operator==(const Sensazioni& o) const {
    return Vicini(tempoGrazia, o.tempoGrazia) && Vicini(memoriaTasto, o.memoriaTasto) && Vicini(cadutaPesante, o.cadutaPesante) &&
           Vicini(saltoCorto, o.saltoCorto) && Vicini(fermoColpo, o.fermoColpo) && Vicini(contraccolpo, o.contraccolpo) &&
           Vicini(tremolio, o.tremolio) && lampoColpo == o.lampoColpo && Vicini(schiaccia, o.schiaccia) && Vicini(polvere, o.polvere) &&
           scia == o.scia && nemiciElastici == o.nemiciElastici;
}

void Sensazioni::Limita() {
    tempoGrazia = Fra(tempoGrazia, 0, 0.3f);
    memoriaTasto = Fra(memoriaTasto, 0, 0.3f);
    cadutaPesante = Fra(cadutaPesante, 0.6f, 2.5f);
    saltoCorto = Fra(saltoCorto, 0.2f, 1.0f);
    fermoColpo = Fra(fermoColpo, 0, 0.2f);
    contraccolpo = Fra(contraccolpo, 0, 2.5f);
    tremolio = Fra(tremolio, 0, 2.5f);
    schiaccia = Fra(schiaccia, 0, 1);
    polvere = Fra(polvere, 0, 2);
}

const std::vector<ModelloSensazioni>& ModelliSensazioni() {
    static const std::vector<ModelloSensazioni> v = {
        { "Classico", "I valori di serie: come i giochi di prima, con un piccolo fermo-immagine sui colpi.", Sensazioni{} },
        { "Morbido", "Salti lunghi e perdonati, niente scossoni: adatto ai piu' piccoli.",
          Modello(0.18f, 0.18f, 0.9f, 0.6f, 0.03f, 0.6f, 0.4f, true, 0.7f, 1.2f, false, true) },
        { "Scattante", "Caduta veloce e salto preciso: l'eroe risponde subito, come nei platform piu' tecnici.",
          Modello(0.08f, 0.10f, 1.6f, 0.4f, 0.06f, 1.2f, 1.0f, true, 0.5f, 1.0f, true, true) },
        { "Pesante", "Eroe robusto: cade come un sasso, i colpi fanno tremare tutto.",
          Modello(0.10f, 0.12f, 1.9f, 0.55f, 0.09f, 1.6f, 1.6f, true, 0.35f, 1.8f, false, true) },
        { "Arcade esagerato", "Tutto al massimo: grandi schiacciate, fermo-immagine lungo, scia, polvere e scossoni.",
          Modello(0.15f, 0.15f, 1.4f, 0.45f, 0.12f, 2.0f, 2.0f, true, 1.0f, 2.0f, true, true) },
        { "Sobrio", "Nessun effetto: niente fermo-immagine, tremolio, schiaccia-allunga ne' polvere.",
          Modello(0.10f, 0.12f, 1.0f, 0.5f, 0.0f, 1.0f, 0.0f, false, 0.0f, 0.0f, false, false) },
    };
    return v;
}

std::string SensazioniInJson(const Sensazioni& s) {
    json j = {
        { "tempoGrazia", Tondo(s.tempoGrazia) }, { "memoriaTasto", Tondo(s.memoriaTasto) }, { "cadutaPesante", Tondo(s.cadutaPesante) },
        { "saltoCorto", Tondo(s.saltoCorto) }, { "fermoColpo", Tondo(s.fermoColpo) }, { "contraccolpo", Tondo(s.contraccolpo) },
        { "tremolio", Tondo(s.tremolio) }, { "lampoColpo", s.lampoColpo }, { "schiaccia", Tondo(s.schiaccia) },
        { "polvere", Tondo(s.polvere) }, { "scia", s.scia }, { "nemiciElastici", s.nemiciElastici },
    };
    return j.dump();
}

bool SensazioniDaJson(const std::string& testo, Sensazioni& s, std::string& errore) {
    json j = json::parse(testo, nullptr, false);
    if (j.is_discarded() || !j.is_object()) { errore = "le sensazioni non sono un oggetto JSON"; return false; }
    // un modello per nome: {"modello":"Scattante"} (poi i campi mandati lo ritoccano)
    if (j.contains("modello") && j["modello"].is_string()) {
        std::string m = j["modello"].get<std::string>();
        for (auto& x : ModelliSensazioni()) if (m == x.nome) s = x.s;
    }
    auto F = [&](const char* k, float& v) { if (j.contains(k) && j[k].is_number()) v = j[k].get<float>(); };
    auto B = [&](const char* k, bool& v) { if (j.contains(k) && j[k].is_boolean()) v = j[k].get<bool>(); };
    F("tempoGrazia", s.tempoGrazia); F("memoriaTasto", s.memoriaTasto); F("cadutaPesante", s.cadutaPesante); F("saltoCorto", s.saltoCorto);
    F("fermoColpo", s.fermoColpo); F("contraccolpo", s.contraccolpo); F("tremolio", s.tremolio); B("lampoColpo", s.lampoColpo);
    F("schiaccia", s.schiaccia); F("polvere", s.polvere); B("scia", s.scia); B("nemiciElastici", s.nemiciElastici);
    s.Limita();
    return true;
}

std::string DifferenzeSensazioni(const Sensazioni& a, const Sensazioni& b) {
    std::string r;
    char buf[160];
    auto N = [&](const char* nome, float x, float y) {
        if (Vicini(x, y)) return;
        std::snprintf(buf, sizeof buf, "%s%s %.2f -> %.2f", r.empty() ? "" : ", ", nome, x, y);
        r += buf;
    };
    auto S = [&](const char* nome, bool x, bool y) {
        if (x == y) return;
        r += (r.empty() ? "" : ", ") + std::string(nome) + (y ? " acceso" : " spento");
    };
    N("tempo di grazia", a.tempoGrazia, b.tempoGrazia); N("memoria del tasto", a.memoriaTasto, b.memoriaTasto);
    N("caduta pesante", a.cadutaPesante, b.cadutaPesante); N("salto corto", a.saltoCorto, b.saltoCorto);
    N("fermo-immagine", a.fermoColpo, b.fermoColpo); N("contraccolpo", a.contraccolpo, b.contraccolpo);
    N("tremolio", a.tremolio, b.tremolio); S("lampo bianco", a.lampoColpo, b.lampoColpo);
    N("schiaccia e allunga", a.schiaccia, b.schiaccia); N("polvere", a.polvere, b.polvere);
    S("scia", a.scia, b.scia); S("nemici elastici", a.nemiciElastici, b.nemiciElastici);
    return r;
}
