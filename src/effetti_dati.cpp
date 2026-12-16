// Catalogo degli effetti speciali e loro salvataggio in JSON.
#include "effetti_dati.h"
#include "json.hpp"
#include <cctype>

using nlohmann::json;

namespace {
const std::vector<InfoFx>& Catalogo() {
    static const std::vector<InfoFx> v = {
        // --- Fuoco e calore ---
        { "fuoco", "Fuoco", 0, FormaFx::Punto, "Fiamme vive con braci, fumo e calore che fa tremare l'aria; illumina intorno.",
          { "falo'", "torcia", "incendio", "fiamma magica" }, Hex(0xff8a2a), 0, "crepitio del fuoco" },
        { "esplosione", "Esplosione", 0, FormaFx::Colpo, "Lampo, palla di fuoco, onda d'urto che deforma l'aria, detriti e fumo.",
          { "piccola", "grande", "con fumo nero" }, Hex(0xffa040), 2.5f, "boato" },
        { "lava", "Lava", 0, FormaFx::Zona, "Lava che scorre con crosta scura e crepe incandescenti, bolle che scoppiano, bagliore.",
          { "lago di lava", "colata", "eruzione" }, Hex(0xff5a10), 0, "gorgoglio della lava" },
        { "calore", "Calore", 0, FormaFx::Zona, "L'aria calda tremola e deforma quello che c'e' dietro.",
          { "aria che tremola", "miraggio" }, Hex(0xffc080), 0, "" },
        { "scintille", "Scintille", 0, FormaFx::Punto, "Scintille e braci che schizzano, rimbalzano e si spengono.",
          { "fontana di scintille", "saldatura", "braci" }, Hex(0xffc040), 0, "sfrigolio" },
        // --- Acqua ---
        { "pioggia", "Pioggia", 1, FormaFx::Scena, "Gocce su piu' piani di profondita', schizzi a terra, foschia; piegata dal vento.",
          { "pioggerella", "pioggia", "temporale" }, Hex(0xa8c4e0), 0, "scroscio della pioggia" },
        { "acqua", "Acqua", 1, FormaFx::Zona, "Acqua con onde, riflessi, increspature e rifrazione di quello che c'e' sotto.",
          { "lago calmo", "fiume", "mare mosso" }, Hex(0x2a7ab8), 0, "sciabordio" },
        { "cascata", "Cascata", 1, FormaFx::Zona, "Acqua che precipita con schiuma, spruzzi e nebbiolina alla base.",
          { "cascata", "cascatella" }, Hex(0xd8f0ff), 0, "rombo della cascata" },
        { "subacqueo", "Sott'acqua", 1, FormaFx::Zona, "Bolle che salgono, caustiche di luce che danzano, tutto ondeggia.",
          { "acque chiare", "abissi" }, Hex(0x3aa0c8), 0, "bolle" },
        { "neve", "Neve e grandine", 1, FormaFx::Scena, "Fiocchi che volteggiano o chicchi di grandine che rimbalzano.",
          { "nevicata", "bufera di neve", "grandine" }, Hex(0xf4f8ff), 0, "vento freddo" },
        // --- Aria e cielo ---
        { "vento", "Vento", 2, FormaFx::Scena, "Folate d'aria visibili, foglie e polvere trascinate; piega pioggia, neve, fuoco e fumo.",
          { "brezza", "vento forte", "bufera" }, Hex(0xe8f0f0), 0, "ululato del vento" },
        { "fulmine", "Fulmine", 2, FormaFx::Colpo, "Saetta ramificata che si accende a scatti e illumina tutta la scena.",
          { "dal cielo a terra", "tra le nuvole" }, Hex(0xd8e4ff), 0.6f, "schiocco del fulmine" },
        { "lampo", "Lampo", 2, FormaFx::Colpo, "Il cielo si accende di colpo e rischiara anche il buio piu' pesto.",
          { "bianco", "viola" }, Hex(0xe0e8ff), 0.5f, "" },
        { "tuono", "Tuono", 2, FormaFx::Colpo, "Rombo che rotola nel cielo e fa tremare lo schermo; da lontano arriva in ritardo.",
          { "vicino", "lontano" }, Hex(0xffffff), 3.5f, "tuono" },
        { "nebbia", "Nebbia", 2, FormaFx::Zona, "Banchi di nebbia che scorrono lenti su piu' strati.",
          { "foschia", "nebbia fitta", "nebbia di palude" }, Hex(0xc8d0d8), 0, "" },
        { "nuvole", "Nuvole e ombre", 2, FormaFx::Scena, "Ombre di nuvole che scorrono sul paesaggio.",
          { "nuvole sparse", "cielo coperto" }, Hex(0x202838), 0, "" },
        { "tornado", "Tornado", 2, FormaFx::Punto, "Imbuto d'aria che gira e trascina polvere e detriti.",
          { "tornado", "mulinello di polvere" }, Hex(0x8a8478), 0, "risucchio del vortice" },
        // --- Terra ---
        { "terremoto", "Terremoto", 3, FormaFx::Colpo, "Lo schermo trema, il terreno si crepa, polvere e sassi.",
          { "scossa", "terremoto forte" }, Hex(0x6a5a48), 3, "boato sotterraneo" },
        { "sabbia", "Sabbia e polvere", 3, FormaFx::Scena, "Granelli e veli di polvere trascinati dal vento; tutto diventa giallastro.",
          { "polvere", "tempesta di sabbia" }, Hex(0xd8b878), 0, "sabbia nel vento" },
        { "frana", "Frana", 3, FormaFx::Colpo, "Rocce che cadono dall'alto, rimbalzano e si sbriciolano.",
          { "sassi", "frana" }, Hex(0x7a6a58), 3, "rotolare di rocce" },
        { "fango", "Fango", 3, FormaFx::Zona, "Pozza di fango lucido che fa schizzi e conserva le impronte.",
          { "pozza di fango", "palude" }, Hex(0x5a4028), 0, "ciac del fango" },
        // --- Magia ed energia ---
        { "incantesimo", "Incantesimo", 4, FormaFx::Punto, "Aura luminosa, cerchio di rune che gira, scintille magiche.",
          { "aura", "cerchio magico", "scoppio magico" }, Hex(0xb070ff), 0, "incanto" },
        { "ghiaccio", "Ghiaccio", 4, FormaFx::Zona, "Brina che si allarga, cristalli che crescono, vapore gelido.",
          { "brina", "cristalli", "congela" }, Hex(0xa8e0ff), 0, "scricchiolio del ghiaccio" },
        { "elettricita", "Elettricita'", 4, FormaFx::Zona, "Archi elettrici che saltano a scatti, oppure un campo di forza a nido d'ape.",
          { "archi elettrici", "campo di forza" }, Hex(0x80c8ff), 0, "ronzio elettrico" },
        { "gas", "Veleno e gas", 4, FormaFx::Zona, "Nube velenosa che ribolle, bolle di acido, vapori.",
          { "veleno", "gas tossico", "acido" }, Hex(0x78e040), 0, "sibilo del gas" },
        { "portale", "Portale", 4, FormaFx::Punto, "Vortice che risucchia la luce e deforma lo spazio intorno.",
          { "portale", "teletrasporto" }, Hex(0x60a0ff), 0, "ronzio del portale" },
        // --- Atmosfera ---
        { "cielo", "Giorno, notte e tramonto", 5, FormaFx::Scena, "Cambia la luce di tutta la scena: alba, giorno, tramonto, notte.",
          { "alba", "giorno", "tramonto", "notte" }, Hex(0xffa060), 0, "" },
        { "natura", "Lucciole, foglie e petali", 5, FormaFx::Zona, "Lucciole che si accendono, foglie e petali che cadono volteggiando.",
          { "lucciole", "foglie che cadono", "petali" }, Hex(0xd8ff70), 0, "grilli" },
        { "fumo", "Fumo e vapore", 5, FormaFx::Punto, "Colonna di fumo o vapore che sale, si allarga e si piega col vento.",
          { "fumo", "vapore", "fumo nero" }, Hex(0x9a948c), 0, "sbuffo" },
        { "raggi", "Raggi di luce", 5, FormaFx::Zona, "Fasci di luce che filtrano tra gli alberi o dalle nuvole, con pulviscolo.",
          { "tra gli alberi", "raggi dal cielo" }, Hex(0xfff0b0), 0, "" },
    };
    return v;
}
}

const InfoFx& InfoEffetto(int tipo) {
    const auto& c = Catalogo();
    if (tipo < 0 || tipo >= (int)c.size()) tipo = 0;
    return c[tipo];
}

const std::vector<std::string>& FamiglieEffetti() {
    static const std::vector<std::string> v = { "Fuoco e calore", "Acqua", "Aria e cielo", "Terra", "Magia ed energia", "Atmosfera" };
    return v;
}

int EffettoDaChiave(const std::string& chiave) {
    for (int i = 0; i < NumeroEffetti(); i++)
        if (chiave == InfoEffetto(i).chiave || chiave == InfoEffetto(i).nome) return i;
    return -1;
}

std::vector<std::string> NomiEffetti() {
    std::vector<std::string> v;
    for (int i = 0; i < NumeroEffetti(); i++) v.push_back(InfoEffetto(i).nome);
    return v;
}

// Grandezza di un effetto appena posato (pixel della mappa): la base sta nel punto scelto.
Vector2 GrandezzaEffetto(int tipo) {
    switch ((Fx)tipo) {
        case Fx::Fuoco: return { 28, 16 };
        case Fx::Esplosione: return { 48, 48 };
        case Fx::Lava: return { 192, 30 };
        case Fx::Calore: return { 96, 64 };
        case Fx::Scintille: return { 20, 20 };
        case Fx::Acqua: return { 208, 40 };
        case Fx::Cascata: return { 40, 110 };
        case Fx::Subacqueo: return { 240, 140 };
        case Fx::Nebbia: return { 400, 90 };
        case Fx::Tornado: return { 100, 150 };
        case Fx::Frana: return { 120, 70 };
        case Fx::Fango: return { 128, 16 };
        case Fx::Incantesimo: return { 40, 48 };
        case Fx::Ghiaccio: return { 160, 32 };
        case Fx::Elettricita: return { 90, 60 };
        case Fx::Gas: return { 112, 80 };
        case Fx::Portale: return { 40, 40 };
        case Fx::Natura: return { 400, 160 };
        case Fx::Fumo: return { 16, 12 };
        case Fx::Raggi: return { 360, 190 };
        default: return { 32, 32 };
    }
}

ParamFx ParamPredefiniti(int tipo) {
    ParamFx p;
    switch ((Fx)tipo) {
        // quelli pericolosi feriscono di serie (si puo' spegnere con "Ferisce chi lo tocca")
        case Fx::Lava: case Fx::Fuoco: case Fx::Esplosione: case Fx::Elettricita: case Fx::Gas: p.ferisce = true; break;
        case Fx::Pioggia: p.variante = 1; break;
        case Fx::Fulmine: case Fx::Tuono: p.ogni = 0; break;
        case Fx::Nebbia: p.intensita = 0.8f; break;
        case Fx::Cielo: p.variante = 2; break;
        case Fx::Vento: p.vento = 0.6f; p.variante = 1; break;
        case Fx::Sabbia: p.vento = 0.7f; p.variante = 1; break;
        default: break;
    }
    return p;
}

bool EffettoDaTesto(const std::string& testo, int& tipo, int& variante) {
    auto Min = [](std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); while (!s.empty() && s.back() == ' ') s.pop_back(); while (!s.empty() && s[0] == ' ') s.erase(0, 1); return s; };
    std::string t = Min(testo), v;
    size_t due = t.find(':');
    if (due != std::string::npos) { v = Min(t.substr(due + 1)); t = Min(t.substr(0, due)); }
    tipo = -1; variante = -1;
    for (int i = 0; i < NumeroEffetti(); i++)
        if (t == InfoEffetto(i).chiave || t == Min(InfoEffetto(i).nome)) tipo = i;
    if (tipo < 0)   // anche le varianti da sole: "temporale", "tramonto", "lucciole"...
        for (int i = 0; i < NumeroEffetti() && tipo < 0; i++)
            for (size_t k = 0; k < InfoEffetto(i).varianti.size(); k++)
                if (t == Min(InfoEffetto(i).varianti[k])) { tipo = i; variante = (int)k; break; }
    if (tipo < 0) return false;
    if (!v.empty()) {
        const auto& vv = InfoEffetto(tipo).varianti;
        for (size_t k = 0; k < vv.size(); k++) if (v == Min(vv[k])) variante = (int)k;
        if (variante < 0 && std::isdigit((unsigned char)v[0])) variante = std::min((int)vv.size() - 1, std::atoi(v.c_str()));
    }
    return true;
}

namespace {
json ColoreJ(Color c) { char t[16]; std::snprintf(t, sizeof t, "#%02x%02x%02x", c.r, c.g, c.b); return c.a ? json(t) : json(""); }
Color ColoreDa(const json& j) {
    if (!j.is_string()) return { 0, 0, 0, 0 };
    std::string s = j.get<std::string>();
    if (s.size() != 7 || s[0] != '#') return { 0, 0, 0, 0 };
    return Hex((unsigned)std::strtoul(s.c_str() + 1, nullptr, 16));
}
template <class T> void Leggi(const json& j, const char* k, T& v) { if (j.contains(k) && !j[k].is_null()) { try { v = j[k].get<T>(); } catch (...) {} } }
float R2(float v) { return std::round(v * 100) / 100; }
}

std::string EffettoMappaInJson(const EffettoMappa& e) {
    const ParamFx& p = e.p;
    json j = { { "nome", e.nome }, { "effetto", InfoEffetto(e.tipo).chiave },
               { "x", R2(e.zona.x) }, { "y", R2(e.zona.y) }, { "w", R2(e.zona.width) }, { "h", R2(e.zona.height) },
               { "attivo", e.attivo }, { "intensita", R2(p.intensita) }, { "dimensione", R2(p.dimensione) },
               { "velocita", R2(p.velocita) }, { "vento", R2(p.vento) }, { "colore", ColoreJ(p.colore) },
               { "variante", p.variante }, { "durata", R2(p.durata) }, { "ogni", R2(p.ogni) },
               { "suono", p.suono }, { "ferisce", p.ferisce }, { "luce", p.luce }, { "versione", 2 } };
    return j.dump();
}

bool EffettoMappaDaJson(const std::string& testo, EffettoMappa& e, std::string& errore) {
    json j = json::parse(testo, nullptr, false);
    if (j.is_discarded() || !j.is_object()) { errore = "effetto: JSON non valido"; return false; }
    std::string chiave;
    Leggi(j, "effetto", chiave);
    int t = EffettoDaChiave(chiave);
    if (t < 0) { errore = "effetto sconosciuto \"" + chiave + "\""; return false; }
    e = EffettoMappa();
    e.tipo = t;
    e.p = ParamPredefiniti(t);
    Leggi(j, "nome", e.nome);
    Leggi(j, "x", e.zona.x); Leggi(j, "y", e.zona.y); Leggi(j, "w", e.zona.width); Leggi(j, "h", e.zona.height);
    Leggi(j, "attivo", e.attivo);
    ParamFx& p = e.p;
    Leggi(j, "intensita", p.intensita); Leggi(j, "dimensione", p.dimensione); Leggi(j, "velocita", p.velocita);
    Leggi(j, "vento", p.vento); Leggi(j, "variante", p.variante); Leggi(j, "durata", p.durata); Leggi(j, "ogni", p.ogni);
    Leggi(j, "suono", p.suono); Leggi(j, "ferisce", p.ferisce); Leggi(j, "luce", p.luce);
    // effetti salvati con la prima versione (fuoco & co. non ferivano): prendono il nuovo valore di serie
    int versione = 1;
    Leggi(j, "versione", versione);
    if (versione < 2 && ParamPredefiniti(t).ferisce) p.ferisce = true;
    if (j.contains("colore")) p.colore = ColoreDa(j["colore"]);
    p.intensita = Limita(p.intensita, 0, 3); p.dimensione = Limita(p.dimensione, 0.2f, 4);
    p.velocita = Limita(p.velocita, 0.1f, 4); p.vento = Limita(p.vento, -1.5f, 1.5f);
    int nv = (int)InfoEffetto(t).varianti.size();
    if (p.variante < 0 || p.variante >= nv) p.variante = 0;
    e.zona.width = std::max(4.0f, e.zona.width); e.zona.height = std::max(4.0f, e.zona.height);
    return true;
}
