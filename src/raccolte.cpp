// Le librerie esterne: file .libreria nella cartella Librerie accanto allo Studio (vedi raccolte.h).
#include "raccolte.h"
#include "progetto_json.h"
#include "sistema.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>

using nlohmann::json;

// --- Musica -----------------------------------------------------------------------------------

const std::vector<std::string>& StiliBrano() {
    static const std::vector<std::string> v = { "Allegro", "Epico", "Calmo", "Misterioso", "Spaziale", "Battaglia" };
    return v;
}

Brano ComponiBrano(const std::string& nome, int seme, int stile, int battute) {
    Brano b;
    b.Nuovo();
    b.nome = nome;
    b.battute = battute;
    unsigned int rs = (unsigned int)seme * 2654435761u + 12345u;
    auto Caso = [&](int n) { rs = rs * 1664525u + 1013904223u; return (int)((rs >> 8) % (unsigned)std::max(1, n)); };
    static const int maggiore[] = { 0, 2, 4, 5, 7, 9, 11 }, minore[] = { 0, 2, 3, 5, 7, 8, 10 };
    bool minor = stile == 1 || stile == 3 || stile == 5 || (stile == 4 && seme % 2);
    const int* scala = minor ? minore : maggiore;
    static const float bpm[] = { 140, 126, 92, 100, 110, 156 };
    b.bpm = bpm[stile % 6] + Caso(8) - 4;
    int radice = 57 + Caso(5);   // La3..Do#4
    static const int progMagg[][4] = { { 0, 4, 5, 3 }, { 0, 3, 4, 3 }, { 0, 5, 3, 4 } };
    static const int progMin[][4] = { { 0, 5, 2, 6 }, { 0, 3, 4, 0 }, { 0, 6, 5, 4 } };
    const int* prog = minor ? progMin[Caso(3)] : progMagg[Caso(3)];
    auto Grado = [&](int g, int ottava) { int o = g / 7 + (g < 0 ? -1 : 0); int gg = ((g % 7) + 7) % 7; return radice + scala[gg] + 12 * (o + ottava); };
    static const int ritmi[][8] = { { 2, 2, 2, 2, 4, 4, 0 }, { 4, 2, 2, 4, 4, 0 }, { 3, 3, 2, 4, 4, 0 }, { 2, 2, 4, 2, 2, 4, 0 }, { 6, 2, 4, 4, 0 }, { 4, 4, 8, 0 } };
    int motivo[2] = { Caso(6), Caso(6) };
    if (stile == 2) { motivo[0] = 5; motivo[1] = 4; }
    TracciaBrano& mel = b.tracce[0];
    TracciaBrano& bas = b.tracce[1];
    TracciaBrano& acc = b.tracce[2];
    TracciaBrano& bat = b.tracce[3];
    mel.strumento = stile == 2 ? 1 : (stile == 4 ? 3 : 0);
    acc.strumento = stile == 1 || stile == 5 ? 2 : 3;
    int nota = 7 + Caso(3) * 2;
    for (int bt = 0; bt < battute; bt++) {
        int accordo = prog[bt % 4];
        float t0 = bt * 16.0f;
        // melodia: forma A A' B A
        int parte = (bt / 2) % 4;
        const int* r = ritmi[motivo[parte == 2 ? 1 : 0]];
        float t = 0;
        for (int i = 0; r[i] && t < 16; i++) {
            int passo = Caso(5) - 2;
            if (i == 0 || r[i] >= 4) {   // sui tempi forti, note dell'accordo
                int target = accordo + 7 + (Caso(3)) * 2;
                passo = target > nota ? std::min(2, target - nota) : std::max(-2, target - nota);
            }
            nota = (int)Limita((float)(nota + passo), 3, 15);
            if (bt == battute - 1 && !r[i + 1]) nota = 7;   // finale sulla tonica
            bool pausa = Caso(10) == 0 && i > 0;
            if (!pausa) mel.note.push_back({ t0 + t, (float)r[i] * 0.9f, Grado(nota, 0) });
            t += r[i];
        }
        // basso
        int passoB = stile == 2 ? 8 : (stile == 5 ? 2 : 4);
        for (int k = 0; k < 16; k += passoB) {
            int g = accordo + ((k / passoB) % 4 == 3 && stile != 2 ? 4 : 0);
            bas.note.push_back({ t0 + k, (float)passoB * 0.85f, Grado(g, -2) });
        }
        // accordi: arpeggio o tenuti
        if (stile == 2 || stile == 3) {
            for (int v = 0; v < 3; v++) acc.note.push_back({ t0, 15.5f, Grado(accordo + v * 2, -1) });
        } else {
            for (int k = 0; k < 16; k += 2) acc.note.push_back({ t0 + k, 1.6f, Grado(accordo + ((k / 2) % 3) * 2, 0) });
        }
        // batteria: 36 cassa, 38 rullante, 42 charleston
        if (stile != 2) {
            for (int k = 0; k < 16; k += 2) bat.note.push_back({ t0 + k, 1, 42 });
            bat.note.push_back({ t0, 1, 36 });
            bat.note.push_back({ t0 + (stile == 5 ? 6.0f : 8.0f), 1, 36 });
            if (stile == 5 || stile == 0) bat.note.push_back({ t0 + 10, 1, 36 });
            bat.note.push_back({ t0 + 4, 1, 38 });
            bat.note.push_back({ t0 + 12, 1, 38 });
            if (bt % 4 == 3) { bat.note.push_back({ t0 + 14, 1, 38 }); bat.note.push_back({ t0 + 15, 1, 38 }); }
        } else {
            for (int k = 0; k < 16; k += 4) bat.note.push_back({ t0 + k, 1, 42 });
        }
    }
    if (stile == 3) { mel.volume = 0.35f; bat.volume = 0.3f; }
    return b;
}

namespace {
EffettoSuono Eff(const char* nome, int onda, float f0, float f1, float durata, float volume, float duty = 0.5f, float vib = 0, float vibHz = 0, float rumore = 0) {
    EffettoSuono e;
    e.nome = nome; e.onda = onda; e.f0 = f0; e.f1 = f1; e.durata = durata; e.volume = volume; e.duty = duty; e.vibrato = vib; e.vibratoHz = vibHz; e.rumore = rumore;
    return e;
}
}

std::vector<EffettoSuono> EffettiArcade() {
    return {
        Eff("Salto", 0, 260, 680, 0.17f, 0.45f, 0.25f),
        Eff("Moneta", 0, 988, 1319, 0.22f, 0.4f, 0.5f),
        Eff("Gemma", 1, 1047, 2093, 0.4f, 0.5f, 0.5f, 0.01f, 9),
        Eff("Colpo", 4, 900, 120, 0.28f, 0.5f),
        Eff("Esplosione", 4, 1500, 40, 0.7f, 0.7f),
        Eff("Sparo", 0, 880, 220, 0.12f, 0.35f, 0.25f, 0, 0, 0.2f),
        Eff("Laser", 2, 1800, 300, 0.18f, 0.35f),
        Eff("Molla", 1, 140, 900, 0.38f, 0.6f, 0.5f, 0.12f, 28),
        Eff("Porta", 2, 120, 80, 0.45f, 0.45f, 0.5f, 0.05f, 12, 0.3f),
        Eff("Chiave", 1, 1568, 2637, 0.25f, 0.45f),
        Eff("Cura", 3, 523, 1046, 0.45f, 0.5f, 0.5f, 0.02f, 7),
        Eff("Ruggito", 2, 180, 60, 0.9f, 0.6f, 0.5f, 0.12f, 18, 0.45f),
        Eff("Potenziamento", 0, 300, 1600, 0.6f, 0.4f, 0.5f, 0.06f, 14),
        Eff("Danno", 0, 400, 90, 0.3f, 0.45f, 0.5f, 0.1f, 30, 0.1f),
        Eff("Passo", 4, 300, 200, 0.04f, 0.2f),
        Eff("Vittoria", 0, 523, 1046, 0.8f, 0.4f, 0.25f, 0.01f, 6),
        Eff("Leva", 0, 600, 300, 0.08f, 0.35f, 0.5f, 0, 0, 0.3f),
        Eff("Forziere", 1, 784, 1568, 0.5f, 0.45f, 0.5f, 0.01f, 7),
        Eff("Menu", 0, 660, 660, 0.05f, 0.25f),
        Eff("Magia", 3, 800, 2400, 0.7f, 0.4f, 0.5f, 0.08f, 10),
    };
}

// Effetti speciali: magie, esplosioni grandi, tuoni, vento, teletrasporti... (raccolta "Suoni speciali").
std::vector<EffettoSuono> EffettiSpeciali() {
    return {
        Eff("Grande esplosione", 4, 900, 25, 1.4f, 0.8f, 0.5f, 0.04f, 6, 1),
        Eff("Tuono", 4, 260, 30, 2.0f, 0.75f, 0.5f, 0.2f, 3, 1),
        Eff("Vento", 4, 500, 700, 1.8f, 0.3f, 0.5f, 0.3f, 1.5f, 1),
        Eff("Fulmine", 4, 4000, 200, 0.35f, 0.6f, 0.5f, 0.3f, 40, 0.8f),
        Eff("Teletrasporto", 3, 200, 2400, 0.8f, 0.4f, 0.5f, 0.15f, 22),
        Eff("Incantesimo", 1, 1200, 3200, 0.9f, 0.35f, 0.5f, 0.1f, 16),
        Eff("Campanella", 3, 1760, 1760, 0.9f, 0.4f, 0.5f, 0.004f, 5),
        Eff("Gong", 3, 110, 100, 2.2f, 0.6f, 0.5f, 0.02f, 3, 0.1f),
        Eff("Fiamma accesa", 4, 300, 900, 0.6f, 0.4f, 0.5f, 0.05f, 9, 0.8f),
        Eff("Lanterna", 1, 660, 990, 0.35f, 0.35f, 0.5f, 0.02f, 8, 0.1f),
        Eff("Luce che si spegne", 3, 990, 200, 0.6f, 0.35f, 0.5f, 0.03f, 6),
        Eff("Raggio laser", 2, 2400, 1800, 0.5f, 0.3f, 0.5f, 0.02f, 30),
        Eff("Scudo", 3, 300, 600, 0.7f, 0.4f, 0.5f, 0.2f, 12),
        Eff("Power-up", 0, 400, 2000, 0.9f, 0.4f, 0.3f, 0.08f, 18),
        Eff("Livello superato", 1, 523, 2093, 1.2f, 0.45f, 0.5f, 0.02f, 8),
        Eff("Allarme", 0, 880, 660, 0.9f, 0.35f, 0.5f, 0.3f, 4),
        Eff("Cigolio", 2, 700, 500, 0.5f, 0.3f, 0.5f, 0.15f, 25, 0.15f),
        Eff("Splash", 4, 1200, 300, 0.5f, 0.5f, 0.5f, 0.1f, 20, 0.9f),
        Eff("Bolle", 3, 400, 1200, 0.25f, 0.3f, 0.5f, 0.3f, 30),
        Eff("Cuore battito", 3, 70, 45, 0.25f, 0.7f),
    };
}

EffettoSuono EffettoCasuale(int seme) {
    unsigned int r = (unsigned int)seme * 2654435761u + 7u;
    auto C = [&](float lo, float hi) { r = r * 1664525u + 1013904223u; return lo + (hi - lo) * ((r >> 8) % 10000) / 10000.0f; };
    EffettoSuono e = Eff("Effetto", (int)C(0, 4.99f), C(80, 1800), C(80, 2400), C(0.08f, 0.7f), 0.45f, C(0.1f, 0.6f));
    if (C(0, 1) < 0.3f) { e.vibrato = C(0.01f, 0.15f); e.vibratoHz = C(4, 30); }
    if (C(0, 1) < 0.25f) e.rumore = C(0.1f, 0.6f);
    return e;
}

// --- Le raccolte ---------------------------------------------------------------------------

// --- I file .libreria ---------------------------------------------------------------------------

namespace {

const char* FORMATO = "studio-videogiochi/libreria-1";

std::string InTesto(const json& j) { return j.dump(-1, ' ', false, json::error_handler_t::replace); }

std::string TestoDi(const json& j, const char* k) {
    return j.is_object() && j.contains(k) && j[k].is_string() ? j[k].get<std::string>() : std::string();
}

bool LeggiTutto(const std::string& file, std::string& testo) {
    std::ifstream f(file, std::ios::binary);
    if (!f) return false;
    testo.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}

// Prima un file provvisorio, poi il cambio di nome: se manca lo spazio la libreria di prima resta intera.
bool ScriviTutto(const std::string& file, const std::string& testo, std::string& errore) {
    std::string tmp = file + ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary);
        f.write(testo.data(), (std::streamsize)testo.size());
        f.close();
        if (!f) { std::remove(tmp.c_str()); errore = "non riesco a scrivere " + file; return false; }
    }
    std::string vecchia = file + ".bak";
    bool cera = FileExists(file.c_str());
    if (cera) { std::remove(vecchia.c_str()); std::rename(file.c_str(), vecchia.c_str()); }
    if (std::rename(tmp.c_str(), file.c_str()) != 0) {
        if (cera) std::rename(vecchia.c_str(), file.c_str());
        std::remove(tmp.c_str());
        errore = "non riesco a scrivere " + file;
        return false;
    }
    return true;
}

// Solo nome, descrizione e autore: la lettura si ferma appena li ha trovati, senza aprire i disegni.
struct LettoreTestata : nlohmann::json_sax<json> {
    int livello = 0;
    std::string chiave, formato, nome, descrizione, autore;
    bool Continua() const { return formato.empty() || nome.empty() || descrizione.empty() || autore.empty(); }
    bool null() override { return true; }
    bool boolean(bool) override { return true; }
    bool number_integer(number_integer_t) override { return true; }
    bool number_unsigned(number_unsigned_t) override { return true; }
    bool number_float(number_float_t, const string_t&) override { return true; }
    bool string(string_t& v) override {
        if (livello != 1) return true;
        if (chiave == "formato") formato = v;
        else if (chiave == "nome") nome = v;
        else if (chiave == "descrizione") descrizione = v;
        else if (chiave == "autore") autore = v;
        return Continua();
    }
    bool binary(binary_t&) override { return true; }
    bool start_object(std::size_t) override { livello++; return true; }
    bool key(string_t& k) override { if (livello == 1) chiave = k; return true; }
    bool end_object() override { livello--; return true; }
    // La testata sta prima degli elenchi: al primo elenco si puo' smettere, se il nome c'e' gia'.
    bool start_array(std::size_t) override { livello++; return formato.empty() || nome.empty(); }
    bool end_array() override { livello--; return true; }
    bool parse_error(std::size_t, const std::string&, const nlohmann::detail::exception&) override { return false; }
};

// Gli elementi che non si leggono si saltano (e si contano): il resto della libreria si usa lo stesso.
template <typename T, typename F>
void LeggiElenco(const json& j, const char* chiave, std::vector<T>& v, int& saltati, std::string& errore, F leggi) {
    if (!j.contains(chiave) || !j[chiave].is_array()) return;
    v.clear();
    for (auto& x : j[chiave]) {
        T d;
        std::string e;
        bool ok = false;
        try { ok = leggi(x, d, e); } catch (const std::exception& ex) { e = ex.what(); }
        if (ok) v.push_back(d);
        else { saltati++; if (errore.empty()) errore = e; }
    }
}

void LeggiContenuto(const json& j, Raccolta& r, int& saltati, std::string& errore) {
    LeggiElenco(j, "personaggi", r.personaggi, saltati, errore, PersonaggioDaJson);
    LeggiElenco(j, "oggetti", r.oggetti, saltati, errore, OggettoDaJson);
    LeggiElenco(j, "scenari", r.scenari, saltati, errore, ScenarioDaJson);
    LeggiElenco(j, "caselle", r.caselle, saltati, errore, CasellaDaJson);
    LeggiElenco(j, "brani", r.brani, saltati, errore, BranoDaJson);
    LeggiElenco(j, "effetti", r.effetti, saltati, errore, EffettoDaJson);
}

struct Libreria {
    InfoLibreria info;
    bool letta = false, conPixel = false;
    Raccolta hd, pixel;
};

bool LeggiLibreria(const std::string& file, Libreria& l, std::string& errore) {
    std::string testo;
    if (!LeggiTutto(file, testo)) { errore = "non riesco ad aprire il file"; return false; }
    json j = json::parse(testo, nullptr, false);
    if (j.is_discarded() || !j.is_object()) { errore = "il file e' rovinato o incompleto"; return false; }
    if (TestoDi(j, "formato") != FORMATO) { errore = "non e' una libreria dello Studio"; return false; }
    l.info.nome = TestoDi(j, "nome"); l.info.descrizione = TestoDi(j, "descrizione"); l.info.autore = TestoDi(j, "autore");
    if (l.info.nome.empty()) { errore = "la libreria non ha un nome"; return false; }
    int saltati = 0;
    std::string e;
    l.hd = Raccolta();
    l.hd.nome = l.info.nome; l.hd.descrizione = l.info.descrizione; l.hd.autore = l.info.autore;
    LeggiContenuto(j, l.hd, saltati, e);
    // La versione in pixel art contiene solo gli elenchi diversi; per gli altri vale quella principale.
    l.pixel = l.hd;
    l.conPixel = j.contains("pixel") && j["pixel"].is_object();
    if (l.conPixel) LeggiContenuto(j["pixel"], l.pixel, saltati, e);
    for (Raccolta* r : { &l.hd, &l.pixel }) {
        for (auto& x : r->personaggi) if (x.autore.empty()) x.autore = r->nome;
        for (auto& x : r->oggetti) if (x.autore.empty()) x.autore = r->nome;
        for (auto& x : r->scenari) if (x.autore.empty()) x.autore = r->nome;
        for (auto& x : r->brani) if (x.autore.empty()) x.autore = r->nome;
        for (auto& x : r->effetti) if (x.autore.empty()) x.autore = r->nome;
    }
    l.info.errore = saltati ? TextFormat("%d elementi non si leggono (%s)", saltati, e.c_str()) : "";
    l.letta = true;
    return true;
}

template <typename T, typename F>
json Elenco(const std::vector<T>& v, F f) { json a = json::array(); for (auto& x : v) a.push_back(f(x)); return a; }

const char* CHIAVI[] = { "personaggi", "oggetti", "caselle", "scenari", "brani", "effetti" };

json Contenuto(const Raccolta& r) {
    return { { "personaggi", Elenco(r.personaggi, PersonaggioJson) }, { "oggetti", Elenco(r.oggetti, OggettoJson) },
             { "caselle", Elenco(r.caselle, CasellaJson) }, { "scenari", Elenco(r.scenari, ScenarioJson) },
             { "brani", Elenco(r.brani, BranoJson) }, { "effetti", Elenco(r.effetti, EffettoJson) } };
}

// Un elemento per riga: i file si confrontano e si uniscono bene anche con git.
void ScriviElenchi(std::string& t, const json& c, const json* diversoDa) {
    for (const char* k : CHIAVI) {
        if (diversoDa ? c[k] == (*diversoDa)[k] : c[k].empty()) continue;
        t += std::string(",\n\"") + k + "\": [";
        for (size_t i = 0; i < c[k].size(); i++) t += (i ? ",\n" : "\n") + InTesto(c[k][i]);
        t += "\n]";
    }
}

std::vector<Libreria>& Librerie() {
    static std::vector<Libreria> v;
    static bool primo = true;
    if (primo) { primo = false; RicaricaLibrerie(); }
    return v;
}

Libreria* Trova(const std::string& nome) {
    for (auto& l : Librerie()) if (l.info.nome == nome) return &l;
    std::string n = TextToLower(nome.c_str());
    for (auto& l : Librerie()) if (n == TextToLower(l.info.nome.c_str())) return &l;
    return nullptr;
}

} // namespace

static std::string gCartellaLibrerie;
void UsaCartellaLibrerie(const std::string& cartella) { gCartellaLibrerie = cartella; RicaricaLibrerie(); }

std::string CartellaLibrerie() {
    if (!gCartellaLibrerie.empty()) return gCartellaLibrerie;
    std::string accanto = CartellaEseguibile() + "/Librerie";
    if (DirectoryExists(accanto.c_str())) return accanto;
    // Studio appena compilato dai sorgenti (bin/): si usano le librerie del progetto.
    std::string sorgenti = CartellaEseguibile() + "/../risorse/librerie";
    return DirectoryExists(sorgenti.c_str()) ? sorgenti : accanto;
}

void RicaricaLibrerie() {
    std::vector<Libreria>& v = Librerie();
    v.clear();
    std::string cartella = CartellaLibrerie();
    if (!DirectoryExists(cartella.c_str())) return;
    std::vector<std::string> file;
    FilePathList l = LoadDirectoryFilesEx(cartella.c_str(), ESTENSIONE_LIBRERIA, true);
    for (unsigned int i = 0; i < l.count; i++) file.push_back(l.paths[i]);
    UnloadDirectoryFiles(l);
    std::sort(file.begin(), file.end());
    for (auto& f : file) {
        Libreria x;
        x.info.file = f;
        LettoreTestata t;
        std::ifstream in(f, std::ios::binary);
        if (in) json::sax_parse(in, &t, json::input_format_t::json, false);
        x.info.nome = t.nome; x.info.descrizione = t.descrizione; x.info.autore = t.autore;
        if (t.formato != FORMATO || t.nome.empty()) {
            x.info.nome = GetFileNameWithoutExt(f.c_str());
            x.info.errore = "il file e' rovinato o non e' una libreria dello Studio";
            x.letta = true;
        }
        v.push_back(x);
    }
}

int NumeroRaccolte() { return (int)Librerie().size(); }
const InfoLibreria& InfoRaccolta(int i) {
    static const InfoLibreria niente;
    auto& v = Librerie();
    return i >= 0 && i < (int)v.size() ? v[i].info : niente;
}
const char* NomeRaccolta(int i) { return InfoRaccolta(i).nome.c_str(); }
const char* DescrizioneRaccolta(int i) { return InfoRaccolta(i).descrizione.c_str(); }
int IndiceRaccolta(const std::string& nome) {
    Libreria* l = Trova(nome);
    return l ? (int)(l - Librerie().data()) : -1;
}

const Raccolta& CreaRaccolta(int i, StileGrafico s) {
    auto& v = Librerie();
    if (i < 0 || i >= (int)v.size()) { static const Raccolta vuota; return vuota; }
    Libreria& l = v[i];
    if (!l.letta) {
        std::string errore;
        if (!LeggiLibreria(l.info.file, l, errore)) { l.info.errore = errore; l.letta = true; }
    }
    return s == StileGrafico::Disegnato ? l.hd : l.pixel;
}

bool SalvaLibreria(const std::string& file, const Raccolta& r, const Raccolta* pixel, std::string& errore) {
    if (r.nome.empty()) { errore = "la libreria non ha un nome"; return false; }
    std::string t = "{\n\"formato\": " + InTesto(FORMATO) + ",\n\"nome\": " + InTesto(r.nome) + ",\n\"descrizione\": " + InTesto(r.descrizione) +
                    ",\n\"autore\": " + InTesto(r.autore);
    json c = Contenuto(r);
    ScriviElenchi(t, c, nullptr);
    if (pixel) {
        std::string p;
        ScriviElenchi(p, Contenuto(*pixel), &c);
        t += ",\n\"pixel\": {" + (p.empty() ? p : p.substr(1)) + "\n}";   // senza la prima virgola
    }
    t += "\n}\n";
    return ScriviTutto(file, t, errore);
}

namespace {
template <typename T>
int Unisci(std::vector<T>& dentro, const std::vector<T>& nuovi, bool sostituisci) {
    int n = 0;
    for (auto& x : nuovi) {
        auto it = std::find_if(dentro.begin(), dentro.end(), [&](const T& d) { return d.nome == x.nome; });
        if (it == dentro.end()) { dentro.push_back(x); n++; }
        else if (sostituisci) { *it = x; n++; }
    }
    return n;
}
void UnisciTutto(Raccolta& r, const Raccolta& n, bool sostituisci) {
    Unisci(r.personaggi, n.personaggi, sostituisci); Unisci(r.oggetti, n.oggetti, sostituisci); Unisci(r.scenari, n.scenari, sostituisci);
    Unisci(r.caselle, n.caselle, sostituisci); Unisci(r.brani, n.brani, sostituisci); Unisci(r.effetti, n.effetti, sostituisci);
}
std::string FilePerNome(const std::string& nome) {
    std::string base = CartellaLibrerie() + "/" + NomeFileDaTitolo(nome), f = base + ESTENSIONE_LIBRERIA;
    for (int i = 2; FileExists(f.c_str()); i++) f = base + "-" + std::to_string(i) + ESTENSIONE_LIBRERIA;
    return f;
}
} // namespace

bool AggiungiAllaLibreria(const std::string& nome, const Raccolta& elementi, StileGrafico stile, std::string& errore) {
    if (nome.empty()) { errore = "scrivi il nome della libreria"; return false; }
    if (!elementi.Totale()) { errore = "non c'e' niente da salvare"; return false; }
    Libreria l;
    std::string file;
    if (Libreria* c = Trova(nome)) {
        file = c->info.file;
        if (!LeggiLibreria(file, l, errore)) return false;
        if (!l.info.errore.empty()) { errore = l.info.errore + ": non la cambio per non perderli"; return false; }
    } else {
        MakeDirectory(CartellaLibrerie().c_str());
        file = FilePerNome(nome);
        l.hd.nome = nome; l.hd.descrizione = elementi.descrizione; l.hd.autore = elementi.autore;
    }
    bool px = l.conPixel && stile == StileGrafico::PixelFine;
    UnisciTutto(l.hd, elementi, !px);
    if (l.conPixel) UnisciTutto(l.pixel, elementi, px);
    if (!SalvaLibreria(file, l.hd, l.conPixel ? &l.pixel : nullptr, errore)) return false;
    RicaricaLibrerie();
    return true;
}

bool AggiungiAllaLibreria(const std::string& nome, const PersonaggioDef& p, std::string& errore) {
    Raccolta r;
    r.personaggi.push_back(p);
    return AggiungiAllaLibreria(nome, r, StileGrafico::Disegnato, errore);
}

bool InstallaLibreria(const std::string& file, std::string& nome, std::string& errore) {
    Libreria l;
    if (!LeggiLibreria(file, l, errore)) return false;
    nome = l.info.nome;
    std::string testo;
    if (!LeggiTutto(file, testo)) { errore = "non riesco ad aprire il file"; return false; }
    MakeDirectory(CartellaLibrerie().c_str());
    Libreria* c = Trova(nome);
    if (!ScriviTutto(c ? c->info.file : FilePerNome(nome), testo, errore)) return false;
    RicaricaLibrerie();
    return true;
}
