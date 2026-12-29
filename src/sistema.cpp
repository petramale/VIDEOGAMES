#include "sistema.h"
#include <cstdlib>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>

// Gli header di MinGW inclusi in Dev-C++ (TDM-GCC 9.2) sono piu' vecchi di Windows 8.1
// e non conoscono questa costante: la definiamo noi con il valore ufficiale.
#ifndef WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY
#define WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY 4
#endif

std::string PercorsoEseguibile() {
    char buf[MAX_PATH * 2];
    DWORD n = GetModuleFileNameA(nullptr, buf, sizeof(buf));
    return std::string(buf, n);
}

namespace {
struct StatoHttp {
    volatile LONG stato = 0;
    std::wstring host, percorso, intestazioni, metodo;
    int porta = 443;
    bool sicuro = true;
    std::string corpo, risposta;
} http;

std::wstring Largo(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

DWORD WINAPI ThreadHttp(LPVOID) {
    std::string risposta, errore;
    HINTERNET sessione = WinHttpOpen(L"StudioVideogiochi/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                     WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!sessione) // Windows piu' vecchi non conoscono AUTOMATIC_PROXY
        sessione = WinHttpOpen(L"StudioVideogiochi/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                               WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    HINTERNET conn = sessione ? WinHttpConnect(sessione, http.host.c_str(), (INTERNET_PORT)http.porta, 0) : nullptr;
    HINTERNET req = conn ? WinHttpOpenRequest(conn, http.metodo.c_str(), http.percorso.c_str(), nullptr, WINHTTP_NO_REFERER,
                                              WINHTTP_DEFAULT_ACCEPT_TYPES, http.sicuro ? WINHTTP_FLAG_SECURE : 0) : nullptr;
    bool ok = req != nullptr;
    if (ok) {
        // Claude puo' pensare a lungo, e un'IA locale su un computer senza scheda video ancora di piu'.
        WinHttpSetTimeouts(req, 15000, 15000, 60000, http.sicuro ? 300000 : 900000);
        ok = WinHttpSendRequest(req, http.intestazioni.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : http.intestazioni.c_str(),
                                http.intestazioni.empty() ? 0 : (DWORD)-1L,
                                http.corpo.empty() ? WINHTTP_NO_REQUEST_DATA : (LPVOID)http.corpo.data(),
                                (DWORD)http.corpo.size(), (DWORD)http.corpo.size(), 0)
             && WinHttpReceiveResponse(req, nullptr);
    }
    DWORD codice = 0, dim = sizeof(codice);
    if (ok) WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &codice, &dim, nullptr);
    while (ok) {
        DWORD disponibili = 0;
        if (!WinHttpQueryDataAvailable(req, &disponibili) || disponibili == 0) break;
        std::string pezzo(disponibili, '\0');
        DWORD letti = 0;
        if (!WinHttpReadData(req, &pezzo[0], disponibili, &letti)) { ok = false; break; }
        risposta.append(pezzo.data(), letti);
    }
    if (!ok) {
        DWORD e = GetLastError();
        if (e == 12029 || e == 12007) errore = "connessione non riuscita (codice " + std::to_string(e) + "): il server non risponde";
        else if (e == 12002) errore = "connessione non riuscita (codice 12002): il server ci mette troppo a rispondere";
        else errore = "connessione non riuscita (codice " + std::to_string(e) + "): controlla internet";
    }
    else if (codice != 200) { errore = "il server ha risposto " + std::to_string(codice) + ": " + risposta; ok = false; }
    if (req) WinHttpCloseHandle(req);
    if (conn) WinHttpCloseHandle(conn);
    if (sessione) WinHttpCloseHandle(sessione);
    http.risposta = ok ? risposta : errore;
    InterlockedExchange(&http.stato, ok ? 2 : 3);
    return 0;
}
} // namespace

void HttpAvvia(const std::string& metodo, const std::string& url,
               const std::string& intestazioni, const std::string& corpo) {
    if (http.stato == 1) return;
    bool sicuro; std::string host, percorso; int porta;
    if (!DividiUrl(url, sicuro, host, porta, percorso)) {
        http.risposta = "indirizzo non valido: " + url;
        InterlockedExchange(&http.stato, 3);
        return;
    }
    http.host = Largo(host);
    http.percorso = Largo(percorso);
    http.porta = porta;
    http.sicuro = sicuro;
    http.metodo = Largo(metodo);
    http.intestazioni = Largo(intestazioni);
    http.corpo = corpo;
    http.risposta.clear();
    InterlockedExchange(&http.stato, 1);
    HANDLE t = CreateThread(nullptr, 0, ThreadHttp, nullptr, 0, nullptr);
    if (t) CloseHandle(t);
    else { http.risposta = "impossibile avviare la richiesta"; InterlockedExchange(&http.stato, 3); }
}

int HttpStato() { return (int)http.stato; }
void Dormi(int ms) { Sleep((DWORD)ms); }
std::string HttpRisposta() { return http.stato >= 2 ? http.risposta : std::string(); }

#else // Linux e altri sistemi: utile per sviluppare, l'obiettivo resta Windows.
#include <unistd.h>
#include <climits>

std::string PercorsoEseguibile() {
    char buf[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf));
    return n > 0 ? std::string(buf, (size_t)n) : std::string();
}

// Su Linux (solo per sviluppare e provare lo studio) si parla in http semplice, senza https:
// basta per le IA locali come Ollama o LM Studio.
#include <sys/socket.h>
#include <netdb.h>
#include <atomic>
#include <thread>
#include <cstring>

namespace {
std::atomic<int> statoHttp{ 0 };
std::string rispostaHttp;
}

void HttpAvvia(const std::string& metodo, const std::string& url,
               const std::string& intestazioni, const std::string& corpo) {
    if (statoHttp == 1) return;
    bool sicuro; std::string host, percorso; int porta;
    if (!DividiUrl(url, sicuro, host, porta, percorso)) { rispostaHttp = "indirizzo non valido: " + url; statoHttp = 3; return; }
    if (sicuro) { rispostaHttp = "su Linux lo studio parla solo con IA locali (http://): https e' nella versione Windows"; statoHttp = 3; return; }
    statoHttp = 1;
    std::thread([=]() {
        std::string risposta, errore;
        addrinfo indizi{}, *ris = nullptr;
        indizi.ai_family = AF_UNSPEC; indizi.ai_socktype = SOCK_STREAM;
        int sock = -1;
        if (getaddrinfo(host.c_str(), std::to_string(porta).c_str(), &indizi, &ris) == 0) {
            for (addrinfo* a = ris; a && sock < 0; a = a->ai_next) {
                sock = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
                if (sock >= 0 && connect(sock, a->ai_addr, a->ai_addrlen) != 0) { close(sock); sock = -1; }
            }
            freeaddrinfo(ris);
        }
        if (sock < 0) errore = "connessione non riuscita (codice 12029): il server non risponde";
        else {
            std::string inte = intestazioni;
            size_t p;
            while ((p = inte.find("\r\n\r\n")) != std::string::npos) inte.erase(p, 2);
            std::string req = metodo + " " + percorso + " HTTP/1.0\r\nHost: " + host + (porta != 80 ? ":" + std::to_string(porta) : std::string()) + "\r\n" + inte +
                              "Content-Length: " + std::to_string(corpo.size()) + "\r\nConnection: close\r\n\r\n" + corpo;
            size_t inviati = 0;
            while (inviati < req.size()) { ssize_t n = send(sock, req.data() + inviati, req.size() - inviati, 0); if (n <= 0) break; inviati += (size_t)n; }
            char buf[16384];
            ssize_t n;
            while ((n = recv(sock, buf, sizeof(buf), 0)) > 0) risposta.append(buf, (size_t)n);
            close(sock);
            size_t fine = risposta.find("\r\n\r\n");
            int codice = 0;
            if (risposta.size() > 12) codice = std::atoi(risposta.c_str() + 9);
            std::string corpoR = fine == std::string::npos ? std::string() : risposta.substr(fine + 4);
            if (codice != 200) errore = "il server ha risposto " + std::to_string(codice) + ": " + corpoR;
            risposta = corpoR;
        }
        rispostaHttp = errore.empty() ? risposta : errore;
        statoHttp = errore.empty() ? 2 : 3;
    }).detach();
}
int HttpStato() { return statoHttp; }
void Dormi(int ms) { usleep((useconds_t)ms * 1000); }
std::string HttpRisposta() { return statoHttp >= 2 ? rispostaHttp : std::string(); }
#endif

void HttpAvviaPost(const std::string& host, const std::string& percorso,
                   const std::string& intestazioni, const std::string& corpo) {
    HttpAvvia("POST", "https://" + host + percorso, intestazioni, corpo);
}

bool DividiUrl(const std::string& url, bool& sicuro, std::string& host, int& porta, std::string& percorso) {
    std::string u = url;
    while (!u.empty() && (u.back() == ' ' || u.back() == '\r' || u.back() == '\n')) u.pop_back();
    while (!u.empty() && u[0] == ' ') u.erase(0, 1);
    sicuro = true;
    if (u.compare(0, 8, "https://") == 0) u = u.substr(8);
    else if (u.compare(0, 7, "http://") == 0) { u = u.substr(7); sicuro = false; }
    size_t barra = u.find('/');
    std::string hp = barra == std::string::npos ? u : u.substr(0, barra);
    percorso = barra == std::string::npos ? "/" : u.substr(barra);
    size_t dp = hp.rfind(':');
    porta = sicuro ? 443 : 80;
    if (dp != std::string::npos) { porta = std::atoi(hp.c_str() + dp + 1); hp = hp.substr(0, dp); }
    host = hp;
    return !host.empty() && porta > 0 && porta < 65536 && host.find(' ') == std::string::npos;
}

std::string CartellaEseguibile() {
    std::string p = PercorsoEseguibile();
    size_t i = p.find_last_of("/\\");
    return i == std::string::npos ? std::string(".") : p.substr(0, i);
}

std::string LeggiVariabileAmbiente(const char* nome) {
    const char* v = std::getenv(nome);
    return v ? std::string(v) : std::string();
}

#ifdef _WIN32
void RendiEseguibile(const std::string&) {}
#else
#include <sys/stat.h>
void RendiEseguibile(const std::string& percorso) { chmod(percorso.c_str(), 0755); }
#endif

// --- Finestra "Apri file" del sistema --------------------------------------------------------
#ifdef _WIN32
#include <commdlg.h>
std::vector<std::string> ScegliFile(const std::string& titolo, const std::string& descrizione,
                                    const std::vector<std::string>& estensioni, bool multipli) {
    std::vector<std::string> scelti;
    // Filtro: "Immagini\0*.png;*.bmp\0Tutti i file\0*.*\0\0"
    std::string filtro = descrizione;
    filtro.push_back('\0');
    for (size_t i = 0; i < estensioni.size(); i++) { if (i) filtro += ";"; filtro += "*" + estensioni[i]; }
    filtro.push_back('\0');
    filtro += "Tutti i file";
    filtro.push_back('\0');
    filtro += "*.*";
    filtro.push_back('\0');
    filtro.push_back('\0');
    std::vector<char> buf(65536, 0);
    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetActiveWindow();
    ofn.lpstrFilter = filtro.c_str();
    ofn.lpstrFile = buf.data();
    ofn.nMaxFile = (DWORD)buf.size();
    ofn.lpstrTitle = titolo.c_str();
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_NOCHANGEDIR | (multipli ? OFN_ALLOWMULTISELECT : 0);
    if (!GetOpenFileNameA(&ofn)) return scelti;
    // Con piu' file: prima la cartella, poi i nomi, separati da \0 e chiusi da \0\0.
    std::string primo = buf.data();
    const char* p = buf.data() + primo.size() + 1;
    if (!multipli || *p == 0) { scelti.push_back(primo); return scelti; }
    while (*p) { std::string n = p; scelti.push_back(primo + "\\" + n); p += n.size() + 1; }
    return scelti;
}
#else
#include <cstdio>
std::vector<std::string> ScegliFile(const std::string& titolo, const std::string& descrizione,
                                    const std::vector<std::string>& estensioni, bool multipli) {
    // Su Linux si prova zenity (se c'e'); altrimenti si trascinano i file nella finestra.
    std::vector<std::string> scelti;
    std::string filtro;
    for (auto& e : estensioni) filtro += " *" + e;
    std::string cmd = "zenity --file-selection --title=\"" + titolo + "\" --separator='\n'" + (multipli ? " --multiple" : "") +
                      " --file-filter=\"" + descrizione + " |" + filtro + "\" 2>/dev/null";
    FILE* f = popen(cmd.c_str(), "r");
    if (!f) return scelti;
    char riga[4096];
    while (std::fgets(riga, sizeof(riga), f)) {
        std::string s = riga;
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
        if (!s.empty()) scelti.push_back(s);
    }
    pclose(f);
    return scelti;
}
#endif
