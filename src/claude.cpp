#include "claude.h"
#include "sistema.h"
#include "json.hpp"
#include <fstream>
#include <iterator>
#include <algorithm>
#include <cctype>

using nlohmann::json;

static std::string LeggiRiga(const std::string& percorso) {
    std::ifstream f(percorso);
    std::string s;
    if (f) std::getline(f, s);
    while (!s.empty() && (s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}

// --- Fornitori -----------------------------------------------------------------------------------

const std::vector<FornitoreIA>& FornitoriIA() {
    static const std::vector<FornitoreIA> f = {
        { "claude", "Claude (Anthropic)", "Claude", "pagamento", ApiIA::Anthropic, "https://api.anthropic.com/v1/messages",
          "claude-opus-5-5", true, false, "console.anthropic.com",
          "La piu' brava a creare giochi interi. Serve una chiave API (inizia con sk-ant-) dalla console di Anthropic; si paga a consumo." },
        { "ollama", "Ollama (sul tuo computer)", "Ollama", "locale", ApiIA::Ollama, "http://localhost:11434",
          "", false, true, "ollama.com",
          "Gratis e senza internet. Installa Ollama da ollama.com, poi nel Prompt dei comandi scarica un modello, per esempio: "
          "ollama pull qwen3  (oppure gemma3, llama3.2, mistral). Premi Trova modelli e scegli quello scaricato." },
        { "lmstudio", "LM Studio (sul tuo computer)", "LM Studio", "locale", ApiIA::OpenAI, "http://localhost:1234/v1",
          "", false, false, "lmstudio.ai",
          "Gratis e senza internet, con finestre facili. Installa LM Studio da lmstudio.ai, scarica un modello (es. Qwen o Gemma), "
          "poi nella scheda Developer premi Start Server. Qui premi Trova modelli." },
        { "jan", "Jan (sul tuo computer)", "Jan", "locale", ApiIA::OpenAI, "http://localhost:1337/v1",
          "", false, false, "jan.ai",
          "Gratis e senza internet. Installa Jan da jan.ai, scarica un modello e accendi il Local API Server nelle impostazioni "
          "(se chiede una chiave, scrivila anche qui). Poi premi Trova modelli." },
        { "locale", "Altro server locale (llama.cpp, KoboldCpp, GPT4All...)", "Locale", "locale", ApiIA::OpenAI, "http://localhost:8080/v1",
          "", false, false, "github.com/ggml-org/llama.cpp",
          "Qualsiasi programma che sul tuo computer offre un server \"compatibile OpenAI\". Scrivi il suo indirizzo (finisce con /v1) "
          "e premi Trova modelli. llama.cpp: llama-server -m modello.gguf --port 8080" },
        { "gemini", "Google Gemini (gratis con chiave)", "Gemini", "gratis", ApiIA::OpenAI, "https://generativelanguage.googleapis.com/v1beta/openai",
          "gemini-flash-latest", true, false, "aistudio.google.com/apikey",
          "Piano gratuito con limiti giornalieri. Entra con un account Google su aistudio.google.com/apikey, crea la chiave e incollala qui." },
        { "groq", "Groq (gratis con chiave)", "Groq", "gratis", ApiIA::OpenAI, "https://api.groq.com/openai/v1",
          "llama-3.3-70b-versatile", true, true, "console.groq.com/keys",
          "Velocissima, piano gratuito senza carta di credito. Registrati su console.groq.com, crea una API key e incollala qui." },
        { "openrouter", "OpenRouter (modelli gratuiti)", "OpenRouter", "gratis", ApiIA::OpenAI, "https://openrouter.ai/api/v1",
          "openrouter/free", true, false, "openrouter.ai/keys",
          "Tanti modelli, alcuni gratuiti (finiscono con :free; openrouter/free ne sceglie uno da solo). Crea la chiave su openrouter.ai/keys." },
        { "mistral", "Mistral (gratis con chiave)", "Mistral", "gratis", ApiIA::OpenAI, "https://api.mistral.ai/v1",
          "mistral-small-latest", true, true, "console.mistral.ai",
          "IA europea con piano gratuito \"Experiment\". Registrati su console.mistral.ai, crea una API key e incollala qui." },
        { "personalizzato", "Personalizzato (compatibile OpenAI)", "IA", "gratis", ApiIA::OpenAI, "https://",
          "", false, false, "",
          "Qualsiasi altro servizio compatibile OpenAI: scrivi l'indirizzo (di solito finisce con /v1), la chiave se serve e il modello." },
    };
    return f;
}

int IndiceFornitore(const std::string& id) {
    const auto& f = FornitoriIA();
    for (size_t i = 0; i < f.size(); i++) if (id == f[i].id) return (int)i;
    return -1;
}

static std::string FileImpostazioni() { return CartellaEseguibile() + "/ia_impostazioni.json"; }

static json LeggiImpostazioni() {
    std::ifstream f(FileImpostazioni(), std::ios::binary);
    if (!f) return json::object();
    std::string t((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    json j = json::parse(t, nullptr, false);
    return j.is_object() ? j : json::object();
}

ConfigClaude ConfigClaude::Per(int fornitore) {
    const auto& tutti = FornitoriIA();
    ConfigClaude c;
    c.fornitore = fornitore >= 0 && fornitore < (int)tutti.size() ? fornitore : 0;
    const FornitoreIA& f = tutti[c.fornitore];
    c.url = f.url;
    c.modello = f.modello;
    c.chiave.clear();
    json j = LeggiImpostazioni();
    if (j.contains("fornitori") && j["fornitori"].is_object() && j["fornitori"].contains(f.id)) {
        const json& d = j["fornitori"][f.id];
        if (d.is_object()) {
            if (d.contains("url") && d["url"].is_string() && !d["url"].get<std::string>().empty()) c.url = d["url"];
            if (d.contains("modello") && d["modello"].is_string()) c.modello = d["modello"];
            if (d.contains("chiave") && d["chiave"].is_string()) c.chiave = d["chiave"];
        }
    }
    if (f.api == ApiIA::Anthropic) {
        // Come prima: chiave da ANTHROPIC_API_KEY o claude_chiave.txt, modello da claude_modello.txt.
        std::string dir = CartellaEseguibile();
        std::string k = LeggiVariabileAmbiente("ANTHROPIC_API_KEY");
        if (k.empty()) k = LeggiRiga(dir + "/claude_chiave.txt");
        if (!k.empty()) c.chiave = k;
        std::string m = LeggiRiga(dir + "/claude_modello.txt");
        if (!m.empty()) c.modello = m;
        if (c.modello.empty()) c.modello = f.modello;
    }
    return c;
}

ConfigClaude ConfigClaude::Carica() {
    json j = LeggiImpostazioni();
    int i = IndiceFornitore(j.value("fornitore", std::string("claude")));
    return Per(i < 0 ? 0 : i);
}

bool ConfigClaude::Salva(std::string& errore) const {
    json j = LeggiImpostazioni();
    j["formato"] = "studio-videogiochi/ia-1";
    j["fornitore"] = F().id;
    if (!j.contains("fornitori") || !j["fornitori"].is_object()) j["fornitori"] = json::object();
    json d = { { "url", url }, { "modello", modello } };
    if (F().api != ApiIA::Anthropic) d["chiave"] = chiave;
    j["fornitori"][F().id] = d;
    std::string t = j.dump(2);
    {
        std::ofstream f(FileImpostazioni(), std::ios::binary);
        if (!f) { errore = "non riesco a scrivere ia_impostazioni.json accanto allo studio"; return false; }
        f << t;
    }
    if (F().api == ApiIA::Anthropic && !chiave.empty()) {
        std::ofstream f(CartellaEseguibile() + "/claude_chiave.txt", std::ios::binary);
        if (!f) { errore = "non riesco a scrivere claude_chiave.txt"; return false; }
        f << chiave;
    }
    return true;
}

const FornitoreIA& ConfigClaude::F() const {
    const auto& t = FornitoriIA();
    return t[fornitore >= 0 && fornitore < (int)t.size() ? fornitore : 0];
}
bool ConfigClaude::Locale() const { return std::string(F().gruppo) == "locale"; }
bool ConfigClaude::Pronta() const { return CosaManca().empty(); }
std::string ConfigClaude::CosaManca() const {
    bool s; std::string h, p; int porta;
    if (!DividiUrl(url, s, h, porta, p)) return "manca l'indirizzo";
    if (F().serveChiave && chiave.empty()) return "manca la chiave";
    if (modello.empty()) return "manca il modello";
    return "";
}
std::string ConfigClaude::Sigla() const { return F().sigla; }
std::string ConfigClaude::Nome() const {
    if (F().api == ApiIA::Anthropic) return "Claude";
    std::string m = modello;
    size_t b = m.find_last_of('/');
    if (b != std::string::npos && b + 1 < m.size()) m = m.substr(b + 1);
    if (m.size() > 22) m = m.substr(0, 20) + "..";
    return m.empty() ? std::string(F().sigla) : std::string(F().sigla) + " (" + m + ")";
}

// Indirizzo completo dell'API a partire da quello scritto dall'utente.
static std::string Unisci(std::string base, const std::string& coda) {
    while (!base.empty() && (base.back() == '/' || base.back() == ' ')) base.pop_back();
    // Se l'utente ha incollato l'indirizzo intero (.../chat/completions) lo si usa com'e'.
    for (const char* fine : { "/chat/completions", "/api/chat", "/v1/messages", "/models", "/api/tags" }) {
        std::string f = fine;
        if (base.size() >= f.size() && base.compare(base.size() - f.size(), f.size(), f) == 0) base.erase(base.size() - f.size());
    }
    return base + coda;
}

static std::string Intestazioni(const ConfigClaude& cfg) {
    std::string h = "content-type: application/json\r\n";
    if (cfg.F().api == ApiIA::Anthropic) h += "anthropic-version: 2023-06-01\r\nx-api-key: " + cfg.chiave + "\r\n";
    else if (!cfg.chiave.empty()) h += "Authorization: Bearer " + cfg.chiave + "\r\n";
    if (std::string(cfg.F().id) == "openrouter") h += "X-Title: Studio Videogiochi\r\n";
    return h;
}

void InviaConversazione(const ConfigClaude& cfg, const std::string& sistema,
                        const std::vector<std::pair<bool, std::string>>& messaggi, const char* sforzo) {
    const FornitoreIA& f = cfg.F();
    if (f.api == ApiIA::Anthropic) {
        json m = json::array();
        for (auto& x : messaggi) m.push_back({ { "role", x.first ? "user" : "assistant" }, { "content", x.second } });
        json corpo = {
            { "model", cfg.modello },
            { "max_tokens", 16000 },
            { "output_config", { { "effort", sforzo } } },
            { "system", sistema },
            { "messages", m },
        };
        std::string url = cfg.url.empty() ? std::string(f.url) : cfg.url;
        if (url.find("/v1/messages") == std::string::npos) url = Unisci(url, "/v1/messages");
        HttpAvvia("POST", url, Intestazioni(cfg), corpo.dump());
        return;
    }
    // Le altre IA non si chiamano Claude: il prompt resta lo stesso, cambia solo il nome.
    std::string sis = sistema;
    for (size_t p; (p = sis.find("Sei Claude, ")) != std::string::npos;) sis.replace(p, 12, "Sei ");
    sis += "\nIMPORTANTE: rispondi solo con il JSON richiesto, senza spiegazioni fuori dal JSON e senza ```.";
    json m = json::array();
    m.push_back({ { "role", "system" }, { "content", sis } });
    size_t lettere = sis.size();
    for (auto& x : messaggi) { m.push_back({ { "role", x.first ? "user" : "assistant" }, { "content", x.second } }); lettere += x.second.size(); }
    if (f.api == ApiIA::Ollama) {
        // API propria di Ollama: permette di allargare la memoria (num_ctx), altrimenti il prompt lungo verrebbe tagliato.
        // 16384 basta per lo stato del gioco e resta leggero anche per i computer con 8 GB di memoria.
        int ctx = 8192;
        while (ctx < 16384 && ctx < (int)(lettere / 3.2) + 3000) ctx *= 2;
        json corpo = {
            { "model", cfg.modello }, { "messages", m }, { "stream", false }, { "format", "json" },
            { "options", { { "num_ctx", ctx }, { "temperature", 0.6 } } },
        };
        HttpAvvia("POST", Unisci(cfg.url, "/api/chat"), Intestazioni(cfg), corpo.dump());
        return;
    }
    json corpo = { { "model", cfg.modello }, { "messages", m }, { "max_tokens", 8192 }, { "temperature", 0.6 } };
    if (f.modoJson) corpo["response_format"] = { { "type", "json_object" } };
    HttpAvvia("POST", Unisci(cfg.url, "/chat/completions"), Intestazioni(cfg), corpo.dump());
}

void AvviaElencoModelli(const ConfigClaude& cfg) {
    const FornitoreIA& f = cfg.F();
    if (f.api == ApiIA::Ollama) HttpAvvia("GET", Unisci(cfg.url, "/api/tags"), "", "");
    else if (f.api == ApiIA::Anthropic) HttpAvvia("GET", Unisci(cfg.url, "/v1/models"), Intestazioni(cfg), "");
    else HttpAvvia("GET", Unisci(cfg.url, "/models"), Intestazioni(cfg), "");
}

bool LeggiElencoModelli(const ConfigClaude& cfg, const std::string& corpo, std::vector<std::string>& modelli, std::string& errore) {
    (void)cfg;
    modelli.clear();
    json j = json::parse(corpo, nullptr, false);
    if (j.is_discarded()) { errore = "risposta non leggibile"; return false; }
    const json* lista = nullptr;
    if (j.is_object() && j.contains("models") && j["models"].is_array()) lista = &j["models"];   // Ollama
    else if (j.is_object() && j.contains("data") && j["data"].is_array()) lista = &j["data"];     // OpenAI, Anthropic
    else if (j.is_array()) lista = &j;
    if (!lista) { errore = "il server non ha mandato un elenco di modelli"; return false; }
    for (auto& m : *lista) {
        std::string n;
        if (m.is_string()) n = m.get<std::string>();
        else if (m.is_object()) {
            if (m.contains("id") && m["id"].is_string()) n = m["id"];
            else if (m.contains("name") && m["name"].is_string()) n = m["name"];
            else if (m.contains("model") && m["model"].is_string()) n = m["model"];
            // Si lasciano fuori i modelli che non scrivono testo (immagini, voce, embedding).
            std::string tipo = m.value("type", std::string(""));
            if (tipo == "embeddings" || tipo == "embedding") n.clear();
        }
        if (n.rfind("models/", 0) == 0) n = n.substr(7);   // Gemini
        std::string b = n;
        for (auto& ch : b) ch = (char)std::tolower((unsigned char)ch);
        if (b.find("embed") != std::string::npos || b.find("whisper") != std::string::npos || b.find("tts") != std::string::npos ||
            b.find("image") != std::string::npos || b.find("rerank") != std::string::npos || b.find("guard") != std::string::npos) continue;
        if (!n.empty() && std::find(modelli.begin(), modelli.end(), n) == modelli.end()) modelli.push_back(n);
    }
    if (modelli.empty()) { errore = "nessun modello trovato: scaricane uno (es. ollama pull qwen3)"; return false; }
    return true;
}

std::string Claude::PromptSistema(TipoRichiesta tipo) {
    std::string base =
        "Sei l'assistente creativo di uno studio per creare videogiochi 2D in pixel art. "
        "Rispondi SOLO con un oggetto JSON valido: niente testo prima o dopo, niente blocchi di codice. ";
    if (tipo == TipoRichiesta::Sprite) {
        return base +
            "Crea uno sprite animato in pixel art con questo formato: "
            "{\"nome\": string, \"fps\": numero tra 2 e 10, "
            "\"palette\": {un carattere: \"#rrggbb\"}, \"fotogrammi\": [[righe di testo]]}. "
            "Regole: 16x16 pixel, da 2 a 4 fotogrammi tutti della stessa misura, al massimo 10 colori, "
            "il carattere '.' e' trasparente e non va nella palette, contorno scuro di 1 pixel, "
            "luci e ombre per dare volume, animazione fluida e piena di personalita'.";
    }
    return base +
        "Crea un livello per un gioco a piattaforme con questo formato: {\"nome\": string, \"righe\": [stringhe]}. "
        "Legenda: '#' terra, '=' pietra, '-' piattaforma attraversabile dal basso, '^' spine, ' ' vuoto, "
        "'P' partenza (una sola), 'F' bandiera d'arrivo (una sola), 'o' moneta, 'g' gemma, 'm' molla, "
        "'c' forziere, 'k' lanterna di controllo, 'e' slime, 'b' pipistrello. "
        "Regole: esattamente 15 righe tutte lunghe uguali, tra 60 e 160 colonne; le ultime 3 righe sono il terreno; "
        "gli oggetti stanno su una cella vuota appena sopra un appoggio; il personaggio salta al massimo 4 tile "
        "in alto e 5 in lungo (con la molla 8 in alto): ogni tratto deve essere raggiungibile; "
        "buche larghe al massimo 4; difficolta' crescente e qualche segreto.";
}

void Claude::Invia(const ConfigClaude& cfg, TipoRichiesta tipo, const std::string& descrizione) {
    InviaConversazione(cfg, PromptSistema(tipo), { { true, descrizione } }, "low");
}

int Claude::Stato() const { return HttpStato(); }

std::string Claude::Risultato() const {
    std::string r = HttpRisposta();
    if (HttpStato() != 2) return r;
    std::string j, errore;
    if (!EstraiRisposta(r, j, errore)) { const_cast<Claude*>(this)->ultimoErrore = errore; return errore; }
    const_cast<Claude*>(this)->ultimoErrore.clear();
    return j;
}

std::string Claude::EstraiJson(const std::string& testo) {
    // Primo oggetto JSON completo: si contano le graffe, ignorando quelle dentro le stringhe.
    size_t a = testo.find('{');
    while (a != std::string::npos) {
        int livello = 0;
        bool stringa = false, escape = false;
        for (size_t i = a; i < testo.size(); i++) {
            char ch = testo[i];
            if (stringa) {
                if (escape) escape = false;
                else if (ch == '\\') escape = true;
                else if (ch == '"') stringa = false;
                continue;
            }
            if (ch == '"') stringa = true;
            else if (ch == '{') livello++;
            else if (ch == '}' && --livello == 0) {
                std::string candidato = testo.substr(a, i - a + 1);
                if (!json::parse(candidato, nullptr, false).is_discarded()) return candidato;
                break;
            }
        }
        a = testo.find('{', a + 1);
    }
    return testo;
}

bool Claude::EstraiRisposta(const std::string& corpoHttp, std::string& risultato, std::string& errore) {
    {
        std::ofstream log(CartellaEseguibile() + "/claude_ultima_risposta.txt", std::ios::binary);
        if (log) log << corpoHttp;
    }
    json j = json::parse(corpoHttp, nullptr, false);
    if (j.is_discarded() || !j.is_object()) { errore = "risposta del server non leggibile (vedi claude_ultima_risposta.txt)"; return false; }
    if (j.value("type", "") == "error" && j.contains("error")) {
        errore = "errore del server: " + j["error"].value("message", std::string("sconosciuto"));
        return false;
    }
    std::string motivo = j.value("stop_reason", "");
    std::string testo;
    if (j.contains("content") && j["content"].is_array())
        for (auto& blocco : j["content"])
            if (blocco.value("type", "") == "text") testo += blocco.value("text", "");
    // IA compatibili OpenAI (LM Studio, Jan, Gemini, Groq, OpenRouter, Mistral...)
    if (j.contains("choices") && j["choices"].is_array() && !j["choices"].empty()) {
        const json& c = j["choices"][0];
        std::string fine = c.value("finish_reason", std::string(""));
        if (fine == "length") motivo = "max_tokens";
        else if (fine == "content_filter") motivo = "refusal";
        if (c.contains("message") && c["message"].is_object() && c["message"].contains("content") && c["message"]["content"].is_string())
            testo = c["message"]["content"].get<std::string>();
    }
    // Ollama
    if (j.contains("message") && j["message"].is_object() && j["message"].contains("content") && j["message"]["content"].is_string()) {
        testo = j["message"]["content"].get<std::string>();
        if (j.value("done_reason", std::string("")) == "length") motivo = "max_tokens";
    }
    if (j.contains("error") && testo.empty()) {
        const json& e = j["error"];
        errore = "errore del server: " + (e.is_string() ? e.get<std::string>() : e.is_object() ? e.value("message", std::string("sconosciuto")) : std::string("sconosciuto"));
        return false;
    }
    // Modelli che "ragionano" ad alta voce (DeepSeek, Qwen...): il ragionamento non fa parte della risposta.
    for (size_t a; (a = testo.find("<think>")) != std::string::npos;) {
        size_t b = testo.find("</think>", a);
        testo.erase(a, b == std::string::npos ? std::string::npos : b + 8 - a);
    }
    if (motivo == "refusal") { errore = "l'IA non puo' rispondere a questa richiesta: prova a riformularla"; return false; }
    if (motivo == "max_tokens") { errore = "la risposta e' troppo lunga ed e' stata interrotta: chiedi qualcosa di piu' semplice"; return false; }
    if (testo.empty()) { errore = "l'IA non ha scritto nessun testo (vedi claude_ultima_risposta.txt)"; return false; }
    risultato = EstraiJson(testo);
    if (json::parse(risultato, nullptr, false).is_discarded()) {
        errore = "l'IA non ha risposto in JSON: \"" + testo.substr(0, 80) + (testo.size() > 80 ? "...\"" : "\"");
        return false;
    }
    return true;
}

bool Claude::LivelloDaJson(const std::string& testoJson, std::string& testo, std::string& nome, std::string& errore) {
    json j = json::parse(testoJson, nullptr, false);
    if (j.is_discarded() || !j.contains("righe") || !j["righe"].is_array()) { errore = "manca l'elenco delle righe"; return false; }
    nome = j.value("nome", std::string("Livello di Claude"));
    testo.clear();
    for (auto& r : j["righe"]) {
        if (!r.is_string()) { errore = "riga non valida"; return false; }
        testo += r.get<std::string>() + "\n";
    }
    return true;
}

// Risposte d'esempio, per provare lo studio anche senza internet o chiave API.
const char* Claude::EsempioSprite() {
    return R"({
  "nome": "Fantasmino",
  "fps": 4,
  "palette": { "k": "#1a1426", "w": "#f0f4ff", "b": "#a9b8ff", "p": "#ff7aa8", "s": "#ffffff" },
  "fotogrammi": [
    ["................",
     ".....kkkkkk.....",
     "....kwwwwwwk....",
     "...kwswwwwwwk...",
     "..kwswwwwwwwwk..",
     "..kwwkwwwwkwwk..",
     "..kwwkwwwwkwwk..",
     "..kwpwwwwwwpwk..",
     "..kwwwwkkwwwwk..",
     "..kwwwwwwwwwwk..",
     "..kbwwwwwwwwbk..",
     "..kbbwwwwwwbbk..",
     "..kbbbbbbbbbbk..",
     "..kbkbbkkbbkbk..",
     "..kk.kk..kk.kk..",
     "................"],
    ["................",
     "................",
     ".....kkkkkk.....",
     "....kwwwwwwk....",
     "...kwswwwwwwk...",
     "..kwswwwwwwwwk..",
     "..kwwkwwwwkwwk..",
     "..kwwkwwwwkwwk..",
     "..kwpwwwwwwpwk..",
     "..kwwwwkkwwwwk..",
     "..kbwwwwwwwwbk..",
     "..kbbwwwwwwbbk..",
     "..kbbbbbbbbbbk..",
     "..kkbbkbbkbbkk..",
     "...kk.kkkk.kk...",
     "................"]
  ]
})";
}

const char* Claude::EsempioLivello() {
    return R"({
  "nome": "Il ponte delle lanterne",
  "righe": [
    "                                                                      ",
    "                                                                      ",
    "                                                                      ",
    "                                     g                                ",
    "                                    ---                               ",
    "                   ooo                           b                    ",
    "                  -----                                               ",
    "                              b             ooooo                     ",
    "          o o                              -------                    ",
    "         -----          k                                 ===    F    ",
    "                       ---       ===               e    =====  ====   ",
    "  P          m   e           e   ===  ^^^  c          =======  ====   ",
    "##################   ##############################################   ",
    "##################   ##############################################   ",
    "##################   ##############################################   "
  ]
})";
}

// --- Chat --------------------------------------------------------------------

std::string ChatClaude::PromptSistema() {
    return
        "Sei Claude, l'assistente creativo dello Studio Videogiochi (sviluppato da Mario Petramale). "
        "L'utente sta creando un gioco a piattaforme 2D in pixel art e ti scrive in italiano. "
        "A ogni richiesta ricevi lo stato del progetto in JSON. Rispondi SOLO con un oggetto JSON valido, "
        "senza testo prima o dopo e senza blocchi di codice, con questo formato:\n"
        "{\"risposta\": \"messaggio breve e amichevole in italiano su cosa hai fatto o una domanda\", "
        "\"azioni\": [ ... ]}\n"
        "Azioni possibili (usa solo quelle che servono, anche nessuna):\n"
        "- {\"tipo\": \"livello\", \"righe\": [15 stringhe lunghe uguali]}: sostituisce la mappa. Legenda: '#' terra, "
        "'=' pietra, '-' piattaforma attraversabile dal basso, '^' spine, ' ' vuoto, 'P' partenza (una), 'F' bandiera (una), "
        "'o' moneta, 'g' gemma, 'm' molla, 'c' forziere, 'k' lanterna checkpoint, 'e' slime, 'b' pipistrello. "
        "Le ultime 3 righe sono il terreno. Il personaggio salta circa 3 tile in alto e 5 in lungo con la fisica standard: "
        "ogni tratto deve essere raggiungibile. Per piccole modifiche parti dalla mappa attuale e cambia solo il necessario.\n"
        "- {\"tipo\": \"titolo\", \"valore\": \"...\"}\n"
        "- {\"tipo\": \"scenario\", \"tema\": 0-3, \"ora\": 0.0-1.0}: temi 0 valle verde, 1 deserto rosso, 2 ghiacci eterni, "
        "3 terre vulcaniche; ora 0 mezzanotte, 0.25 alba, 0.5 mezzogiorno, 0.75 tramonto.\n"
        "- {\"tipo\": \"eroe\", \"pelle\": \"#rrggbb\", \"capelli\": ..., \"maglia\": ..., \"mantello\": ..., \"pantaloni\": ..., \"scarpe\": ...} "
        "(anche solo alcuni colori)\n"
        "- {\"tipo\": \"fisica\", \"gravita\": 300-2000, \"salto\": 150-600, \"velocita\": 40-300, \"molla\": 250-900} "
        "(standard: 900, 305, 115, 470; anche solo alcuni valori)\n"
        "Se la richiesta riguarda qualcosa che ancora non puoi cambiare (per esempio nuovi tipi di nemici, musica o sprite), "
        "dillo con gentilezza nella risposta e proponi l'alternativa piu' vicina.";
}

void ChatClaude::Invia(const ConfigClaude& cfg, const std::string& richiesta, const std::string& statoProgettoJson, const std::string& prompt) {
    usata = cfg;
    MessaggioChat m{ true, richiesta, "Stato attuale del progetto:\n" + statoProgettoJson + "\n\nRichiesta: " + richiesta };
    storia.push_back(m);
    std::vector<std::pair<bool, std::string>> messaggi;
    // Le richieste precedenti senza lo stato (pesante): basta l'ultimo stato completo.
    for (size_t i = 0; i < storia.size(); i++) {
        const auto& s = storia[i];
        bool ultimo = i + 1 == storia.size();
        std::string contenuto = s.utente ? (ultimo ? s.grezzo : s.testo) : s.grezzo;
        if (contenuto.empty()) contenuto = "(vuoto)";
        messaggi.push_back({ s.utente, contenuto });
    }
    InviaConversazione(cfg, prompt.empty() ? PromptSistema() : prompt, messaggi, "medium");
}

int ChatClaude::Stato() const { return HttpStato(); }

std::string ChatClaude::RispostaGrezza() const {
    std::string r = HttpRisposta();
    if (HttpStato() != 2) return r;
    std::string j, errore;
    if (!Claude::EstraiRisposta(r, j, errore)) return "{\"risposta\": " + json(errore).dump() + ", \"azioni\": []}";
    return j;
}

std::string ChatClaude::ErroreLeggibile() const {
    std::string e = HttpRisposta();
    std::string nome = usata.Nome();
    std::string corpo;
    size_t dp = e.find(": ");
    if (e.rfind("il server ha risposto ", 0) == 0 && dp != std::string::npos) {
        int codice = std::atoi(e.c_str() + 22);
        corpo = e.substr(dp + 2);
        json j = json::parse(corpo, nullptr, false);
        std::string msg;
        if (j.is_object() && j.contains("error")) {
            const json& x = j["error"];
            msg = x.is_string() ? x.get<std::string>() : x.is_object() ? x.value("message", std::string("")) : std::string("");
        }
        if (msg.size() > 220) msg = msg.substr(0, 220) + "...";
        if (codice == 401 || codice == 403) return nome + " non accetta la chiave (" + std::to_string(codice) + "): controllala nel menu Gioco > Intelligenza artificiale." + (msg.empty() ? "" : " " + msg);
        if (codice == 404) return nome + ": modello o indirizzo non trovato (404). Premi Trova modelli nel menu Gioco > Intelligenza artificiale." + (msg.empty() ? "" : " " + msg);
        if (codice == 429) return nome + ": troppe richieste o limite gratuito finito per oggi (429). Aspetta un po' o scegli un'altra IA." + (msg.empty() ? "" : " " + msg);
        if (codice >= 500) return nome + ": il server ha un problema (" + std::to_string(codice) + "), riprova fra poco." + (msg.empty() ? "" : " " + msg);
        return nome + " ha risposto " + std::to_string(codice) + (msg.empty() ? (corpo.size() > 200 ? ": " + corpo.substr(0, 200) : ": " + corpo) : ": " + msg);
    }
    if (e.find("il server non risponde") != std::string::npos && usata.Locale())
        return nome + " non risponde: il programma e' acceso? (" + usata.url + ")" +
               (std::string(usata.F().id) == "ollama" ? " Apri Ollama oppure scrivi  ollama serve  nel Prompt dei comandi." :
                std::string(usata.F().id) == "lmstudio" ? " In LM Studio apri la scheda Developer e premi Start Server." : "");
    if (e.find("troppo a rispondere") != std::string::npos && usata.Locale())
        return nome + " ci mette troppo: prova un modello piu' piccolo (per esempio da 3 o 4 miliardi di parametri).";
    return "Non riesco a parlare con " + nome + ": " + e;
}
