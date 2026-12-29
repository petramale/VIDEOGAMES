// Le creature di Sciame di Orione scolpite in 3D: quattro insetti spaziali visti da sopra (il muso verso l'alto) e i pezzi
// dei cinque boss. Assi: +X a destra, +Y in alto sullo schermo, +Z verso chi guarda. 's' e 'c' sono seno e coseno del battito.
// Gioco originale di Mario Petramale - Elvantis.
#pragma once
#include "sala_guerra.h"

namespace arcade {
namespace sciame {
using scu::Modello; using scu::Pelle;

const Color OSSO = { 240, 226, 196, 255 }, NERO = { 26, 22, 34, 255 };

inline void Occhio(Modello& M, Vector3 q, Vector3 semi, Color col, Vector3 rot = { 0, 0, 0 }) {      // occhio composto: lucido, a cellette
    Pelle& o = M.Nuova(scu::UMIDO, 0.014f, 0.03f, 0.05f); o.Uovo(0, q, semi, col, 0.004f, rot);
    o.dipingi = [](Vector3 p, Vector3 n, Color k) { float m = std::sin(p.x * 90) * std::sin(p.y * 90); return n.y > 0.35f && n.x < 0.2f ? Mescola(k, WHITE, 0.35f) : Mescola(k, BLACK, m > 0.2f ? 0.45f : 0.12f); };
}
inline void Zampa(Pelle& p, Vector3 a, float kx, float lunga, float su, Color col, float grosso = 0.045f) {      // tre pezzi: femore, tibia, artiglio
    Vector3 g{ a.x + kx * lunga * 0.55f, a.y + su * 0.45f, a.z - 0.02f }, e{ a.x + kx * lunga, a.y + su, a.z - 0.14f }, u{ e.x + kx * 0.06f, e.y + (su > 0 ? 0.10f : -0.10f), e.z - 0.02f };
    p.Arto(0, a, g, grosso, grosso * 0.8f, col, 0.02f); p.Arto(0, g, e, grosso * 0.7f, grosso * 0.4f, col, 0.012f); p.Arto(0, e, u, grosso * 0.4f, 0.008f, col, 0.01f);
}
// Un'ala membranosa con le nervature: dalla radice 'r' verso l'angolo 'gradi' (0 = destra), lunga e larga.
inline void Ala(Modello& M, Vector3 r, float gradi, float lunga, float larga, Color col, Color vena, float alza) {
    float u = gradi * DEG2RAD, cx = std::cos(u), cy = std::sin(u); Pelle& a = M.Nuova(scu::MEMBRANA, 0.018f, 0.12f, 0.6f);
    a.Uovo(0, { r.x + cx * lunga * 0.5f, r.y + cy * lunga * 0.5f, r.z + alza * 0.5f }, { lunga * 0.52f, larga, 0.018f }, col, 0.01f, { 0, 0, gradi });
    a.dipingi = [=](Vector3 p, Vector3, Color k) { float dx = p.x - r.x, dy = p.y - r.y, l = dx * cx + dy * cy, w = -dx * cy + dy * cx, f = w / larga; float v = std::fabs(std::sin(f * 5.5f + l * 1.5f)), t = std::fabs(std::sin(l * 17 + f * 1.2f)); if (std::fabs(f) > 0.80f || v < 0.16f || (t < 0.12f && l > lunga * 0.25f)) return vena; Color q = Mescola(k, WHITE, 0.25f * l / lunga); q.a = k.a; return q; };
}

inline void Insetto(Modello& M, int specie, float s, float c, Color a, Color b) {
    using namespace scu; const Color ch = Mescola(a, WHITE, 0.35f), sc = Mescola(b, BLACK, 0.35f);
    if (specie == 0) {      // SCARABEO: corazza lucida, corno, elitre socchiuse sulle ali
        float ap = 0.5f + 0.5f * s; for (float k : { 1.0f, -1.0f }) Ala(M, { k * 0.12f, 0.05f, -0.02f }, k > 0 ? -28 + 26 * s : 208 - 26 * s, 0.98f, 0.20f, { 210, 232, 255, 150 }, { 90, 100, 130, 220 }, 0);
        Pelle& z = M.Nuova(CORNO, 0.016f, 0.3f, 0.3f); for (float k : { 1.0f, -1.0f }) { Zampa(z, { k * 0.26f, 0.30f, 0 }, k, 0.36f, 0.26f + 0.05f * s * k, sc, 0.055f); Zampa(z, { k * 0.32f, 0.02f, 0 }, k, 0.40f, -0.06f - 0.05f * s * k, sc, 0.055f); Zampa(z, { k * 0.28f, -0.26f, 0 }, k, 0.36f, -0.34f + 0.05f * s * k, sc, 0.055f); }
        z.Arto(0, { 0, 0.56f, 0.12f }, { 0, 0.84f, 0.26f }, 0.075f, 0.05f, sc, 0.03f); for (float k : { 1.0f, -1.0f }) { z.Arto(0, { 0, 0.82f, 0.26f }, { k * 0.13f, 0.99f, 0.28f }, 0.045f, 0.012f, OSSO, 0.02f); z.Arto(0, { k * 0.12f, 0.60f, 0.02f }, { k * 0.24f, 0.78f, 0.04f }, 0.04f, 0.03f, sc, 0.02f); z.Arto(0, { k * 0.24f, 0.78f, 0.04f }, { k * 0.10f, 0.88f, 0.05f }, 0.03f, 0.008f, OSSO, 0.02f); }
        Pelle& p = M.Nuova(GUSCIO, 0.018f, 0.14f, 0.5f); p.Uovo(0, { 0, -0.16f, -0.06f }, { 0.34f, 0.44f, 0.16f }, sc, 0.03f); p.Uovo(0, { 0, 0.30f, 0.06f }, { 0.35f, 0.20f, 0.22f }, b, 0.03f); p.Uovo(0, { 0, 0.52f, 0.05f }, { 0.20f, 0.14f, 0.14f }, sc, 0.03f);
        Pelle& e = M.Nuova(GUSCIO, 0.016f, 0.08f, 0.35f); for (float k : { 1.0f, -1.0f }) e.Uovo(0, { k * (0.185f + 0.07f * ap), -0.20f, 0.07f }, { 0.205f, 0.44f, 0.20f }, a, 0.004f, { 0, 0, k * (3 + 12 * ap) });
        e.dipingi = [=](Vector3 q, Vector3, Color k) { float r = std::fabs(std::sin(std::fabs(q.x) * 34)); return q.y < -0.50f ? Mescola(k, b, 0.6f) : r < 0.22f ? Mescola(k, b, 0.65f) : k; };
        for (float k : { 1.0f, -1.0f }) Occhio(M, { k * 0.17f, 0.56f, 0.09f }, { 0.075f, 0.085f, 0.075f }, { 255, 60, 40, 255 });
    } else if (specie == 1) {      // FALENA: quattro ali con gli occhi disegnati, corpo peloso, antenne a pettine
        float w = 0.86f + 0.16f * s; Pelle& v = M.Nuova(MEMBRANA, 0.018f, 0.45f, 0.8f);
        for (float k : { 1.0f, -1.0f }) { v.Uovo(0, { k * 0.46f * w, 0.24f, 0.02f + 0.10f * c }, { 0.46f * w, 0.29f, 0.022f }, a, 0.02f, { 0, 0, k * 26 }); v.Uovo(0, { k * 0.34f * w, -0.24f, -0.02f + 0.08f * c }, { 0.34f * w, 0.26f, 0.022f }, ch, 0.02f, { 0, 0, k * -34 }); }
        v.dipingi = [=](Vector3 q, Vector3, Color k) { float x = std::fabs(q.x) / w, d1 = std::hypot(x - 0.58f, q.y - 0.34f), d2 = std::hypot(x - 0.38f, q.y + 0.27f); for (float d : { d1, d2 * 1.15f }) { if (d < 0.045f) return Color{ 14, 10, 20, 255 }; if (d < 0.085f) return Color{ 255, 236, 150, 255 }; if (d < 0.125f) return sc; } float r = std::fabs(std::sin(std::atan2(q.y, x + 0.05f) * 11)); float bordo = q.y > 0 ? x / 0.90f : std::hypot(x, q.y) / 0.62f; if (bordo > 0.86f) return sc; return r < 0.16f ? Mescola(k, b, 0.7f) : Mescola(k, b, 0.35f * (1 - std::min(1.0f, x * 1.6f))); };
        Pelle& p = M.Nuova(PELO, 0.018f, 0.7f, 0.8f); p.Uovo(0, { 0, 0.16f, 0.06f }, { 0.13f, 0.20f, 0.13f }, Mescola(b, { 120, 96, 80, 255 }, 0.4f), 0.04f); p.Arto(0, { 0, 0.02f, 0.05f }, { 0, -0.46f, 0.02f }, 0.105f, 0.04f, Mescola(b, { 150, 120, 96, 255 }, 0.5f), 0.04f); p.Palla(0, { 0, 0.38f, 0.07f }, 0.10f, sc, 0.03f);
        p.dipingi = [=](Vector3 q, Vector3, Color k) { return q.y < 0.0f && std::sin(q.y * 48) > 0.2f ? Mescola(k, NERO, 0.65f) : k; }; p.aculei.push_back({ 420, 0.07f, 0.010f, { 0, -1, 0 }, 0.5f, { 0, 0, 0, 0 }, Mescola(b, WHITE, 0.5f), [](Vector3 q, Vector3) { return q.y > 0.0f ? 1.0f : 0.3f; } });
        Pelle& z = M.Nuova(CORNO, 0.012f, 0.4f, 0.3f); for (float k : { 1.0f, -1.0f }) { Vector3 r{ k * 0.05f, 0.46f, 0.08f }, e{ k * 0.24f, 0.80f + 0.02f * s, 0.10f }; z.Arto(0, r, e, 0.018f, 0.008f, OSSO, 0.006f); for (int i = 1; i < 8; i++) { float t = i / 8.0f, l = 0.10f * std::sin(t * 3.1f); Vector3 q{ r.x + (e.x - r.x) * t, r.y + (e.y - r.y) * t, 0.09f }; z.Arto(0, q, { q.x + k * l, q.y + l * 0.1f, q.z }, 0.010f, 0.005f, OSSO, 0.003f); z.Arto(0, q, { q.x - k * l * 0.4f, q.y + l * 0.8f, q.z }, 0.010f, 0.005f, OSSO, 0.003f); } }
        for (float k : { 1.0f, -1.0f }) Occhio(M, { k * 0.085f, 0.42f, 0.10f }, { 0.055f, 0.06f, 0.055f }, { 60, 220, 190, 255 });
    } else if (specie == 2) {      // VESPA: vita sottile, addome a strisce, pungiglione
        for (float k : { 1.0f, -1.0f }) { Ala(M, { k * 0.10f, 0.20f, 0.12f }, k > 0 ? 8 + 26 * s : 172 - 26 * s, 0.84f, 0.150f, { 224, 240, 255, 150 }, { 120, 96, 60, 225 }, 0.04f); Ala(M, { k * 0.09f, 0.08f, 0.10f }, k > 0 ? -34 + 20 * s : 214 - 20 * s, 0.58f, 0.115f, { 224, 240, 255, 150 }, { 120, 96, 60, 225 }, 0); }
        Pelle& z = M.Nuova(CORNO, 0.014f, 0.3f, 0.3f); for (float k : { 1.0f, -1.0f }) { Zampa(z, { k * 0.12f, 0.30f, 0 }, k, 0.30f, 0.22f + 0.04f * s * k, b); Zampa(z, { k * 0.14f, 0.16f, 0 }, k, 0.34f, -0.14f - 0.04f * s * k, b); Zampa(z, { k * 0.12f, 0.06f, 0 }, k, 0.32f, -0.40f + 0.04f * s * k, b); z.Arto(0, { k * 0.06f, 0.58f, 0.10f }, { k * 0.16f, 0.76f, 0.14f }, 0.022f, 0.02f, NERO, 0.01f); z.Arto(0, { k * 0.16f, 0.76f, 0.14f }, { k * 0.30f, 0.86f + 0.03f * c, 0.12f }, 0.02f, 0.012f, NERO, 0.01f); z.Arto(0, { k * 0.08f, 0.58f, 0.02f }, { k * 0.03f, 0.70f, 0.03f }, 0.035f, 0.010f, OSSO, 0.01f); }
        z.Arto(0, { 0, -0.78f, 0.02f }, { 0, -1.02f, 0.06f }, 0.035f, 0.004f, NERO, 0.01f);
        Pelle& p = M.Nuova(GUSCIO, 0.016f, 0.16f, 0.45f); p.Uovo(0, { 0, 0.20f, 0.05f }, { 0.175f, 0.21f, 0.17f }, b, 0.03f); p.Uovo(0, { 0, 0.50f, 0.05f }, { 0.165f, 0.12f, 0.13f }, a, 0.02f); p.Arto(0, { 0, 0.02f, 0.03f }, { 0, -0.10f, 0.03f }, 0.05f, 0.05f, NERO, 0.02f); p.Uovo(0, { 0, -0.44f, 0.05f }, { 0.215f, 0.37f, 0.19f }, a, 0.03f);
        p.dipingi = [=](Vector3 q, Vector3, Color k) { if (q.y < -0.08f) { float m = std::sin((q.y + 0.22f * q.x * q.x * 6) * 30); return m > 0.05f ? NERO : m > -0.12f ? Mescola(k, NERO, 0.5f) : k; } if (q.y < 0.36f) return std::fabs(std::fabs(q.x) - 0.09f) < 0.022f ? Mescola(a, WHITE, 0.1f) : Mescola(k, NERO, 0.45f); return k; };
        for (float k : { 1.0f, -1.0f }) Occhio(M, { k * 0.135f, 0.51f, 0.08f }, { 0.062f, 0.10f, 0.075f }, { 60, 24, 30, 255 }, { 0, 0, k * 16 });
    } else {      // LIBELLULA: occhi enormi, addome lungo ad anelli, quattro ali di vetro
        for (float k : { 1.0f, -1.0f }) { Ala(M, { k * 0.08f, 0.30f, 0.12f }, k > 0 ? 10 + 16 * s : 170 - 16 * s, 0.98f, 0.105f, { 214, 240, 255, 145 }, Mescola(b, { 70, 80, 90, 255 }, 0.4f), 0.03f); Ala(M, { k * 0.08f, 0.16f, 0.10f }, k > 0 ? -16 - 16 * s : 196 + 16 * s, 0.92f, 0.120f, { 214, 240, 255, 145 }, Mescola(b, { 70, 80, 90, 255 }, 0.4f), 0); }
        Pelle& z = M.Nuova(CORNO, 0.014f, 0.3f, 0.3f); for (float k : { 1.0f, -1.0f }) for (int i = 0; i < 3; i++) Zampa(z, { k * 0.08f, 0.38f - 0.07f * i, 0.02f }, k, 0.17f + 0.03f * i, 0.34f - 0.12f * i, NERO, 0.028f);
        Pelle& p = M.Nuova(GUSCIO, 0.014f, 0.12f, 0.4f); p.Uovo(0, { 0, 0.26f, 0.06f }, { 0.135f, 0.19f, 0.15f }, a, 0.03f); for (int i = 0; i < 8; i++) { float y = 0.04f - i * 0.125f; p.Uovo(0, { 0.03f * std::sin(i * 0.5f + s * 1.2f) * i * 0.2f, y, 0.05f }, { 0.068f - 0.003f * i + (i == 7 ? 0.02f : 0), 0.078f, 0.065f }, i % 2 ? b : a, 0.010f); } p.Palla(0, { 0, 0.50f, 0.05f }, 0.10f, b, 0.03f);
        p.dipingi = [=](Vector3 q, Vector3, Color k) { return q.y > 0.1f && std::fabs(std::sin(q.x * 26)) < 0.3f ? Mescola(k, NERO, 0.6f) : k; };
        for (float k : { 1.0f, -1.0f }) Occhio(M, { k * 0.105f, 0.56f, 0.09f }, { 0.125f, 0.13f, 0.12f }, k > 0 ? Color{ 230, 60, 50, 255 } : Color{ 230, 60, 50, 255 });
    }
}

// ----------------------------------------------------- i boss -----------------------------------------------------
inline void Cristallo(Modello& M, Vector3 a, Vector3 b, float r, Color col) {      // una punta di cristallo sfaccettata
    Pelle& p = M.Nuova(scu::UMIDO, 0.016f, 0.02f, 0.05f); Vector3 m{ a.x + (b.x - a.x) * 0.55f, a.y + (b.y - a.y) * 0.55f, a.z + (b.z - a.z) * 0.55f }; p.Arto(0, a, m, r * 0.7f, r, col, 0.004f); p.Arto(0, m, b, r, 0.006f, Mescola(col, WHITE, 0.4f), 0.004f);
    p.dipingi = [](Vector3 q, Vector3 n, Color k) { float u = std::floor((std::atan2(n.x, n.z) + 0.3f) * 1.6f); return Mescola(k, u > -0.5f && u < 0.5f ? WHITE : Color{ 40, 60, 140, 255 }, 0.12f + 0.16f * std::fabs(std::sin(u * 2.3f + q.y))); };
}
inline void Regina(Modello& M, float s, float c) {      // Regina Vespa di Cristallo, di fronte: il pungiglione punta in basso
    using namespace scu; const Color oro{ 246, 176, 44, 255 }, vino{ 120, 22, 62, 255 }, scuro{ 44, 10, 34, 255 };
    for (float k : { 1.0f, -1.0f }) { Ala(M, { k * 0.20f, 0.36f, -0.20f }, k > 0 ? 22 + 14 * s : 158 - 14 * s, 1.36f, 0.27f, { 255, 206, 244, 170 }, { 150, 60, 150, 235 }, -0.05f); Ala(M, { k * 0.18f, 0.18f, -0.24f }, k > 0 ? -14 + 12 * s : 194 - 12 * s, 1.02f, 0.22f, { 210, 190, 255, 165 }, { 120, 50, 150, 235 }, -0.05f); }
    Pelle& p = M.Nuova(GUSCIO, 0.022f, 0.12f, 0.5f); p.Uovo(0, { 0, 0.28f, 0.02f }, { 0.34f, 0.32f, 0.28f }, vino, 0.05f); p.Arto(0, { 0, 0.02f, 0 }, { 0, -0.12f, 0.02f }, 0.10f, 0.10f, scuro, 0.03f);
    for (int i = 0; i < 6; i++) { float t = i / 5.0f, r = 0.30f * std::sin(0.75f + t * 1.95f) + 0.015f; p.Uovo(0, { 0, -0.22f - 0.17f * i, 0.06f + 0.10f * t + 0.02f * s * t }, { r, 0.125f, r * 0.9f }, i % 2 ? vino : oro, 0.018f); }
    for (float k : { 1.0f, -1.0f }) p.Palla(0, { k * 0.32f, 0.42f, 0.06f }, 0.15f, oro, 0.05f); p.Uovo(0, { 0, 0.78f, 0.12f }, { 0.27f, 0.25f, 0.21f }, oro, 0.04f); p.Uovo(0, { 0, 0.62f, 0.24f }, { 0.15f, 0.12f, 0.10f }, vino, 0.03f);
    p.dipingi = [=](Vector3 q, Vector3, Color k) { float m = std::sin(q.x * 14 + std::sin(q.y * 9) * 1.5f) * std::sin(q.y * 11); return m > 0.55f ? Mescola(k, scuro, 0.45f) : k; };
    Pelle& z = M.Nuova(CORNO, 0.018f, 0.2f, 0.3f); z.Arto(0, { 0, -1.14f, 0.16f }, { 0, -1.50f, 0.22f }, 0.07f, 0.006f, OSSO, 0.02f);
    for (float k : { 1.0f, -1.0f }) { for (int i = 0; i < 3; i++) { float y = 0.36f - 0.14f * i, m = 0.03f * std::sin(i * 2.0f + k) * s; Vector3 a{ k * 0.28f, y, 0.10f }, g{ k * (0.60f + 0.06f * i), y + 0.10f - 0.20f * i + m, 0.32f }, e{ k * (0.54f + 0.05f * i), y - 0.34f - 0.14f * i + m, 0.44f }; z.Arto(0, a, g, 0.065f, 0.05f, scuro, 0.02f); z.Arto(0, g, e, 0.05f, 0.03f, vino, 0.015f); z.Arto(0, e, { e.x - k * 0.08f, e.y - 0.12f, e.z + 0.04f }, 0.03f, 0.006f, OSSO, 0.01f); }
        z.Arto(0, { k * 0.09f, 0.56f, 0.28f }, { k * 0.20f, 0.46f, 0.34f }, 0.055f, 0.04f, scuro, 0.02f); z.Arto(0, { k * 0.20f, 0.46f, 0.34f }, { k * (0.07f + 0.03f * s), 0.34f, 0.37f }, 0.04f, 0.008f, OSSO, 0.015f); z.Arto(0, { k * 0.12f, 0.98f, 0.14f }, { k * 0.36f, 1.20f, 0.16f }, 0.032f, 0.026f, scuro, 0.02f); z.Arto(0, { k * 0.36f, 1.20f, 0.16f }, { k * 0.66f, 1.14f + 0.04f * c, 0.20f }, 0.026f, 0.014f, scuro, 0.02f); }
    for (float k : { 1.0f, -1.0f }) Occhio(M, { k * 0.18f, 0.80f, 0.22f }, { 0.115f, 0.17f, 0.11f }, { 230, 20, 70, 255 }, { 0, 0, k * -20 });
    for (int i = -3; i <= 3; i++) Cristallo(M, { i * 0.075f, 0.98f - 0.012f * i * i, 0.12f }, { i * 0.13f, 1.44f - 0.035f * i * i, 0.10f }, 0.052f, { 130, 220, 255, 255 });
    for (float k : { 1.0f, -1.0f }) for (int i = 0; i < 2; i++) Cristallo(M, { k * 0.34f, 0.46f - 0.06f * i, 0.04f }, { k * (0.52f + 0.05f * i), 0.76f - 0.22f * i, 0.04f }, 0.055f, { 170, 160, 255, 255 });
}
inline void TestaIdra(Modello& M, float bocca) {      // testa di drago meccanico, di fronte e piegata verso il basso
    using namespace scu; const Color ac{ 176, 190, 212, 255 }, sc{ 66, 76, 104, 255 }, ot{ 214, 150, 62, 255 };
    Pelle& p = M.Nuova(METALLO, 0.018f, 0.22f, 0.4f); p.Uovo(0, { 0, 0.18f, 0 }, { 0.40f, 0.36f, 0.34f }, ac, 0.05f); p.Cassa(0, { 0, -0.14f, 0.28f }, { 0.20f, 0.22f, 0.15f }, 0.08f, ac, 0.06f); for (float k : { 1.0f, -1.0f }) { p.Arto(0, { k * 0.12f, 0.22f, 0.32f }, { k * 0.38f, 0.32f, 0.20f }, 0.07f, 0.05f, sc, 0.03f); p.Palla(0, { k * 0.09f, -0.26f, 0.42f }, 0.045f, sc, 0.02f); p.Togli({ k * 0.20f, 0.12f, 0.34f }, { 0.13f, 0.06f, 0.10f }, 0.015f, { 0, 0, k * 20 }); }
    p.dipingi = [=](Vector3 q, Vector3, Color k) { return std::fabs(q.x) < 0.035f && q.y > -0.3f ? ot : std::fabs(std::sin(q.y * 13)) < 0.10f ? Mescola(k, BLACK, 0.55f) : k; };
    Pelle& g = M.Nuova(METALLO, 0.018f, 0.28f, 0.4f); g.Cassa(0, { 0, -0.42f - 0.16f * bocca, 0.16f + 0.02f * bocca }, { 0.17f, 0.075f, 0.18f }, 0.05f, sc, 0.03f); for (float k : { 1.0f, -1.0f }) g.Arto(0, { k * 0.26f, -0.04f, 0.10f }, { k * 0.17f, -0.42f - 0.16f * bocca, 0.12f }, 0.06f, 0.05f, sc, 0.03f);
    Pelle& z = M.Nuova(CORNO, 0.012f, 0.15f, 0.2f); for (int i = -2; i <= 2; i++) { z.Arto(0, { i * 0.075f, -0.33f, 0.38f }, { i * 0.075f, -0.45f, 0.40f }, 0.028f, 0.005f, OSSO, 0.004f); z.Arto(0, { i * 0.065f, -0.37f - 0.16f * bocca, 0.31f }, { i * 0.065f, -0.28f - 0.16f * bocca, 0.33f }, 0.024f, 0.005f, OSSO, 0.004f); }
    for (float k : { 1.0f, -1.0f }) { z.Arto(0, { k * 0.26f, 0.42f, 0 }, { k * 0.50f, 0.72f, -0.04f }, 0.085f, 0.05f, ot, 0.02f); z.Arto(0, { k * 0.50f, 0.72f, -0.04f }, { k * 0.46f, 0.96f, 0.02f }, 0.05f, 0.008f, OSSO, 0.02f); z.Arto(0, { k * 0.38f, 0.10f, 0 }, { k * 0.64f, 0.06f, 0.04f }, 0.06f, 0.008f, ot, 0.02f); }
    Pelle& l = M.Nuova(LUCE, 0.014f, 0.1f, 0.1f); for (float k : { 1.0f, -1.0f }) l.Uovo(0, { k * 0.20f, 0.12f, 0.30f }, { 0.095f, 0.036f, 0.05f }, { 255, 96, 34, 255 }, 0.004f, { 0, 0, k * 20 }); if (bocca > 0.5f) l.Uovo(0, { 0, -0.42f, 0.20f }, { 0.11f, 0.06f, 0.10f }, { 255, 170, 60, 255 }, 0.004f);
}
inline void CorpoIdra(Modello& M) {      // la fortezza: scafo corazzato, torrette, sfiati e il nucleo dietro i petali di metallo
    using namespace scu; const Color ac{ 140, 154, 180, 255 }, sc{ 62, 72, 98, 255 }, ot{ 206, 146, 66, 255 };
    Pelle& p = M.Nuova(METALLO, 0.030f, 0.26f, 0.6f); p.Uovo(0, { 0, 0, -0.10f }, { 1.02f, 0.58f, 0.42f }, ac, 0.05f); p.Cassa(0, { 0, 0.42f, -0.06f }, { 0.58f, 0.16f, 0.26f }, 0.08f, sc, 0.05f); for (float k : { 1.0f, -1.0f }) { p.Cassa(0, { k * 0.92f, -0.02f, 0 }, { 0.22f, 0.34f, 0.24f }, 0.09f, sc, 0.05f, { 0, 0, k * 12 }); p.Uovo(0, { k * 0.62f, -0.38f, 0.10f }, { 0.20f, 0.20f, 0.20f }, sc, 0.04f); p.Cassa(0, { k * 0.60f, 0.62f, -0.10f }, { 0.09f, 0.22f, 0.10f }, 0.03f, sc, 0.02f); } p.Uovo(0, { 0, -0.42f, 0.14f }, { 0.22f, 0.20f, 0.18f }, sc, 0.04f); p.Togli({ 0, 0.02f, 0.40f }, { 0.36f, 0.36f, 0.30f }, 0.03f);
    p.dipingi = [=](Vector3 q, Vector3, Color k) { float gx = std::fabs(std::sin(q.x * 9.5f)), gy = std::fabs(std::sin(q.y * 9.5f + 0.7f)); if (gx < 0.07f || gy < 0.07f) return Mescola(k, BLACK, 0.6f); return gx > 0.985f && gy > 0.985f ? ot : k; };
    Pelle& a = M.Nuova(METALLO, 0.018f, 0.18f, 0.4f); for (int i = 0; i < 24; i++) { float u = i * PI / 12, w = u + PI / 12; a.Arto(0, { 0.39f * std::cos(u), 0.02f + 0.39f * std::sin(u), 0.30f }, { 0.39f * std::cos(w), 0.02f + 0.39f * std::sin(w), 0.30f }, 0.055f, 0.055f, ot, 0.01f); if (i % 3 == 0) a.Palla(0, { 0.39f * std::cos(u), 0.02f + 0.39f * std::sin(u), 0.36f }, 0.035f, ac, 0.004f); }
    for (int i = 0; i < 6; i++) { float u = i * PI / 3 + 0.3f; a.Arto(0, { 0.36f * std::cos(u), 0.02f + 0.36f * std::sin(u), 0.30f }, { 0.16f * std::cos(u + 0.35f), 0.02f + 0.16f * std::sin(u + 0.35f), 0.34f }, 0.06f, 0.014f, ac, 0.01f); }
    Pelle& l = M.Nuova(LUCE, 0.02f, 0.1f, 0.1f); l.Palla(0, { 0, 0.02f, 0.14f }, 0.21f, { 96, 226, 255, 255 }, 0.004f); for (int i = -3; i <= 3; i++) l.Uovo(0, { i * 0.15f, 0.46f, 0.20f }, { 0.045f, 0.022f, 0.02f }, { 120, 220, 255, 255 }, 0.002f); for (float k : { 1.0f, -1.0f }) l.Uovo(0, { k * 0.94f, 0.02f, 0.24f }, { 0.035f, 0.14f, 0.03f }, { 255, 120, 50, 255 }, 0.002f);
}
inline void VertebraIdra(Modello& M) {      // un anello del collo
    using namespace scu; Pelle& p = M.Nuova(METALLO, 0.022f, 0.24f, 0.4f); p.Uovo(0, { 0, 0, 0 }, { 0.44f, 0.36f, 0.40f }, { 150, 164, 192, 255 }, 0.03f); for (float k : { 1.0f, -1.0f }) p.Arto(0, { k * 0.34f, 0, 0.1f }, { k * 0.62f, 0.10f, 0.05f }, 0.10f, 0.012f, { 206, 146, 66, 255 }, 0.02f); p.Arto(0, { 0, 0.05f, 0.34f }, { 0, 0.18f, 0.60f }, 0.11f, 0.012f, { 206, 146, 66, 255 }, 0.02f);
    p.dipingi = [](Vector3 q, Vector3, Color k) { return std::fabs(q.y) < 0.05f ? Mescola(k, BLACK, 0.6f) : k; };
}
inline void OcchioNebulosa(Modello& M, float aperto, float s) {      // carne aliena, palpebre dentate che si chiudono, tentacoli
    using namespace scu; const Color ca{ 110, 46, 128, 255 }, ch{ 214, 96, 176, 255 }, sc{ 46, 16, 66, 255 };
    Pelle& p = M.Nuova(PELLE, 0.024f, 0.22f, 0.7f); for (int i = 0; i < 26; i++) { float u = i * (2 * PI) / 26, r = 0.03f * std::sin(i * 2.4f); p.Palla(0, { (0.64f + r) * std::cos(u), (0.50f + r) * std::sin(u), 0.02f * std::sin(i * 1.7f) }, 0.17f, i % 3 ? ca : ch, 0.09f); } p.Uovo(0, { 0, 0, -0.22f }, { 0.66f, 0.52f, 0.22f }, ca, 0.05f);
    for (int i = 0; i < 9; i++) { float u = PI * 1.5f + (i - 4) * 0.36f, o = std::sin(i * 1.7f + s * 1.5f) * 0.14f; Vector3 a{ 0.66f * std::cos(u), 0.52f * std::sin(u), 0 }, m{ 0.92f * std::cos(u) + o, 0.80f * std::sin(u), 0.08f }, e{ 1.10f * std::cos(u) - o, 1.12f * std::sin(u) - 0.04f, 0.02f }; p.Arto(0, a, m, 0.105f, 0.07f, ca, 0.05f); p.Arto(0, m, e, 0.07f, 0.014f, ch, 0.03f); for (int j = 0; j < 3; j++) { float t = 0.25f + j * 0.28f; p.Palla(0, { a.x + (m.x - a.x) * t, a.y + (m.y - a.y) * t, 0.10f }, 0.03f, ch, 0.01f); } }
    for (float k : { 1.0f, -1.0f }) for (int i = 0; i < 3; i++) p.Arto(0, { k * (0.20f + 0.20f * i), 0.58f - 0.07f * i, 0 }, { k * (0.30f + 0.26f * i), 0.88f - 0.10f * i + 0.03f * s, 0.05f }, 0.075f, 0.012f, sc, 0.04f);
    p.dipingi = [=](Vector3 q, Vector3, Color k) { float m = std::sin(q.x * 21 + std::sin(q.y * 13) * 2) * std::sin(q.y * 19); return m > 0.5f ? Mescola(k, sc, 0.6f) : m < -0.7f ? Mescola(k, ch, 0.5f) : k; };
    Pelle& o = M.Nuova(UMIDO, 0.022f, 0.02f, 0.1f); o.Uovo(0, { 0, 0, 0.02f }, { 0.54f, 0.41f, 0.26f }, { 240, 228, 236, 255 }, 0.004f); o.dipingi = [](Vector3 q, Vector3, Color k) { float r = std::hypot(q.x / 0.54f, q.y / 0.41f), u = std::atan2(q.y, q.x), v = std::fabs(std::sin(u * 9 + std::sin(r * 9 + u * 3) * 0.8f)); return r > 0.5f && v < 0.13f * r ? Color{ 206, 44, 76, 255 } : Mescola(k, { 170, 110, 170, 255 }, std::max(0.0f, r - 0.7f) * 1.3f); };
    if (aperto < 0.98f) { Pelle& l = M.Nuova(PELLE, 0.020f, 0.2f, 0.7f); float h = 0.44f * (1 - aperto); for (float k : { 1.0f, -1.0f }) { for (int i = -5; i <= 5; i++) { float x = i * 0.105f, b = 0.45f * std::sqrt(std::max(0.05f, 1 - x * x / 0.36f)), y1 = k * (b - h * b / 0.44f + 0.02f), z = 0.10f + 0.20f * std::sqrt(std::max(0.0f, 1 - x * x / 0.36f)); l.Arto(0, { x, k * b, 0.06f }, { x, y1, z }, 0.085f, 0.075f, i % 2 ? ca : Mescola(ca, ch, 0.4f), 0.05f); } }
        Pelle& d = M.Nuova(CORNO, 0.012f, 0.2f, 0.2f); for (float k : { 1.0f, -1.0f }) for (int i = -4; i <= 4; i++) { float x = i * 0.115f + k * 0.03f, b = 0.45f * std::sqrt(std::max(0.05f, 1 - x * x / 0.36f)), y1 = k * (b - h * b / 0.44f), z = 0.14f + 0.20f * std::sqrt(std::max(0.0f, 1 - x * x / 0.36f)); d.Arto(0, { x, y1, z }, { x, y1 - k * 0.10f, z + 0.05f }, 0.028f, 0.005f, OSSO, 0.004f); } }
}
inline void IrideNebulosa(Modello& M) {
    Pelle& o = M.Nuova(scu::UMIDO, 0.014f, 0.01f, 0.05f); o.Uovo(0, { 0, 0, 0 }, { 0.5f, 0.5f, 0.20f }, { 255, 120, 60, 255 }, 0.002f);
    o.dipingi = [](Vector3 q, Vector3, Color k) { float r = std::hypot(q.x, q.y) * 2, u = std::atan2(q.y, q.x), p = std::hypot(q.x * 4.2f, q.y * 1.35f); if (p < 0.42f) return Color{ 8, 0, 12, 255 }; if (r > 0.90f) return Color{ 40, 4, 50, 255 }; float v = 0.5f + 0.5f * std::sin(u * 26 + std::sin(r * 14) * 0.6f); Color b = r < 0.55f ? Mescola({ 255, 232, 90, 255 }, { 255, 96, 90, 255 }, std::max(0.0f, r - 0.2f) / 0.35f) : Mescola({ 255, 96, 90, 255 }, { 150, 20, 140, 255 }, (r - 0.55f) / 0.35f); return Mescola(b, BLACK, 0.35f * v * (r > 0.3f)); };
}
inline void Corazzata(Modello& M, float ap, float s) {      // scarabeo gigante dall'alto, il muso verso chi gioca; le elitre si aprono sul nucleo
    using namespace scu; const Color ve{ 72, 150, 52, 255 }, ch{ 176, 226, 96, 255 }, sc{ 28, 46, 20, 255 };
    Pelle& z = M.Nuova(CORNO, 0.026f, 0.25f, 0.4f); for (float k : { 1.0f, -1.0f }) { for (int i = 0; i < 3; i++) { float y = 0.30f - 0.32f * i, m = 0.04f * s * (i % 2 ? k : -k); Vector3 a{ k * 0.60f, y, -0.06f }, g{ k * 1.02f, y + 0.14f - 0.14f * i + m, 0.02f }, e{ k * 1.22f, y - 0.16f - 0.10f * i + m, -0.06f }; z.Arto(0, a, g, 0.095f, 0.075f, sc, 0.03f); z.Arto(0, g, e, 0.07f, 0.045f, Mescola(sc, ve, 0.4f), 0.02f); for (float d : { -0.07f, 0.07f }) z.Arto(0, e, { e.x + k * 0.05f + d * 0.6f, e.y - 0.15f, e.z }, 0.035f, 0.006f, OSSO, 0.01f); }
        z.Arto(0, { k * 0.16f, -0.82f, 0.10f }, { k * 0.38f, -1.02f, 0.14f }, 0.085f, 0.07f, sc, 0.03f); z.Arto(0, { k * 0.38f, -1.02f, 0.14f }, { k * (0.12f + 0.05f * s), -1.24f, 0.16f }, 0.07f, 0.012f, OSSO, 0.02f); }
    z.Arto(0, { 0, -0.76f, 0.22f }, { 0, -1.06f, 0.44f }, 0.10f, 0.012f, OSSO, 0.03f);
    Pelle& p = M.Nuova(GUSCIO, 0.026f, 0.14f, 0.5f); p.Uovo(0, { 0, 0.10f, -0.12f }, { 0.80f, 0.62f, 0.22f }, sc, 0.04f); p.Uovo(0, { 0, -0.48f, 0.04f }, { 0.58f, 0.24f, 0.24f }, ve, 0.04f); p.Uovo(0, { 0, -0.72f, 0.06f }, { 0.30f, 0.18f, 0.18f }, sc, 0.04f); p.Togli({ 0, 0.08f, 0.18f }, { 0.34f, 0.32f, 0.20f }, 0.03f);
    p.dipingi = [=](Vector3 q, Vector3, Color k) { float m = std::sin(std::fabs(q.x) * 12) * std::sin(q.y * 14); return q.y < -0.3f && m > 0.4f ? Mescola(k, ch, 0.7f) : k; };
    Pelle& n = M.Nuova(LUCE, 0.02f, 0.1f, 0.1f); n.Palla(0, { 0, 0.08f, 0.02f }, 0.22f, { 190, 255, 96, 255 }, 0.004f); Pelle& r = M.Nuova(METALLO, 0.018f, 0.2f, 0.3f); for (int i = 0; i < 6; i++) { float u = i * PI / 3; r.Arto(0, { 0.32f * std::cos(u), 0.08f + 0.32f * std::sin(u), 0.10f }, { 0.13f * std::cos(u), 0.08f + 0.13f * std::sin(u), 0.24f }, 0.04f, 0.016f, { 190, 200, 170, 255 }, 0.01f); }
    Pelle& e = M.Nuova(GUSCIO, 0.022f, 0.07f, 0.4f); for (float k : { 1.0f, -1.0f }) e.Uovo(0, { k * (0.41f + 0.36f * ap), 0.14f + 0.16f * ap, 0.14f + 0.05f * ap }, { 0.43f, 0.66f, 0.26f }, ve, 0.003f, { 0, k * 24 * ap, k * (-4 + 34 * ap) });
    e.dipingi = [=](Vector3 q, Vector3, Color k) { float x = std::fabs(q.x) - 0.36f * ap, d = std::fabs(std::sin(x * 22 + 0.4f)), m = std::hypot(std::fmod(x + 2, 0.27f) - 0.13f, std::fmod(q.y + 2.05f, 0.34f) - 0.17f); return m < 0.055f ? ch : d < 0.12f ? Mescola(k, sc, 0.75f) : k; };
    for (float k : { 1.0f, -1.0f }) Occhio(M, { k * 0.24f, -0.78f, 0.14f }, { 0.095f, 0.09f, 0.09f }, { 255, 50, 40, 255 });
}
inline void Cannone(Modello& M) {      // canna verso il basso
    using namespace scu; Pelle& p = M.Nuova(METALLO, 0.02f, 0.2f, 0.4f); p.Palla(0, { 0, 0.1f, 0 }, 0.40f, { 132, 150, 100, 255 }, 0.03f); p.Arto(0, { 0, -0.10f, 0.12f }, { 0, -0.78f, 0.12f }, 0.17f, 0.13f, { 90, 104, 70, 255 }, 0.02f); p.Arto(0, { 0, -0.74f, 0.12f }, { 0, -0.86f, 0.12f }, 0.18f, 0.18f, { 170, 184, 130, 255 }, 0.02f); p.Togli({ 0, -0.98f, 0.14f }, { 0.10f, 0.16f, 0.10f }, 0.01f); for (float k : { 1.0f, -1.0f }) p.Cassa(0, { k * 0.36f, 0.10f, 0 }, { 0.10f, 0.22f, 0.16f }, 0.04f, { 74, 86, 56, 255 }, 0.02f);
    p.dipingi = [](Vector3 q, Vector3, Color k) { return q.y < -0.15f && std::sin(q.y * 38) > 0.75f ? Mescola(k, BLACK, 0.5f) : k; }; Pelle& l = M.Nuova(LUCE, 0.016f, 0.1f, 0.1f); l.Palla(0, { 0, 0.12f, 0.33f }, 0.13f, { 255, 200, 70, 255 }, 0.003f);
}
inline void Imperatrice(Modello& M, float s, float c) {      // il corpo dell'Imperatrice: falena regale, corona e antenne piumate
    using namespace scu; const Color av{ 250, 226, 176, 255 }, dor{ 232, 164, 54, 255 }, pr{ 122, 30, 84, 255 }, sc{ 46, 12, 42, 255 };
    Pelle& p = M.Nuova(PELO, 0.022f, 0.6f, 0.8f); p.Uovo(0, { 0, 0.22f, 0.02f }, { 0.30f, 0.28f, 0.26f }, av, 0.05f); for (int i = 0; i < 7; i++) { float r = 0.25f - 0.027f * i; p.Uovo(0, { 0, -0.06f - 0.15f * i, 0.04f + 0.012f * i * (1 + s * 0.4f) }, { r, 0.11f, r * 0.9f }, i % 2 ? pr : dor, 0.03f); }
    p.aculei.push_back({ 1500, 0.13f, 0.012f, { 0, -1, 0.3f }, 0.5f, { 0, 0, 0, 0 }, { 255, 246, 220, 255 }, [](Vector3 q, Vector3) { return q.y > 0.05f ? 1.0f : 0.12f; } });
    Pelle& t = M.Nuova(GUSCIO, 0.018f, 0.2f, 0.5f); t.Uovo(0, { 0, 0.62f, 0.12f }, { 0.21f, 0.21f, 0.18f }, av, 0.03f); t.Uovo(0, { 0, 0.48f, 0.22f }, { 0.11f, 0.10f, 0.08f }, dor, 0.03f); t.dipingi = [=](Vector3 q, Vector3, Color k) { return std::fabs(q.x) < 0.03f && q.y > 0.56f ? pr : k; };
    Pelle& z = M.Nuova(CORNO, 0.016f, 0.2f, 0.3f); for (float k : { 1.0f, -1.0f }) { for (int i = 0; i < 3; i++) { float y = 0.26f - 0.13f * i, m = 0.03f * s * (i % 2 ? k : -k); Vector3 a{ k * 0.22f, y, 0.14f }, g{ k * (0.44f + 0.04f * i), y + 0.04f - 0.14f * i + m, 0.34f }, e{ k * (0.36f + 0.03f * i), y - 0.30f - 0.12f * i + m, 0.42f }; z.Arto(0, a, g, 0.05f, 0.04f, sc, 0.02f); z.Arto(0, g, e, 0.04f, 0.012f, dor, 0.015f); } z.Arto(0, { k * 0.06f, 0.44f, 0.27f }, { k * (0.05f + 0.02f * s), 0.32f, 0.31f }, 0.032f, 0.006f, sc, 0.01f);
        Vector3 r{ k * 0.09f, 0.78f, 0.12f }, e{ k * 0.62f, 1.10f + 0.03f * c, 0.16f }; for (int i = 0; i < 12; i++) { float u = i / 12.0f, w = (i + 1) / 12.0f; auto Q = [&](float v) { return Vector3{ r.x + (e.x - r.x) * v, r.y + (e.y - r.y) * v + 0.16f * std::sin(v * PI), r.z + 0.04f * v }; }; Vector3 q = Q(u), n = Q(w); z.Arto(0, q, n, 0.024f - 0.015f * u, 0.024f - 0.015f * w, dor, 0.004f); float l = 0.15f * std::sin(w * 3.0f); z.Arto(0, n, { n.x + k * l * 0.35f, n.y - l, n.z }, 0.012f, 0.004f, av, 0.003f); z.Arto(0, n, { n.x - k * l * 0.2f, n.y + l, n.z }, 0.012f, 0.004f, av, 0.003f); } }
    Pelle& o = M.Nuova(METALLO, 0.014f, 0.12f, 0.3f); for (int i = -2; i <= 2; i++) o.Arto(0, { i * 0.075f, 0.78f - 0.012f * i * i, 0.18f }, { i * 0.10f, 1.02f - 0.03f * i * i, 0.18f }, 0.045f, 0.008f, { 255, 206, 80, 255 }, 0.015f); for (int i = -5; i < 5; i++) o.Arto(0, { i * 0.036f, 0.775f - 0.003f * i * i, 0.22f }, { (i + 1) * 0.036f, 0.775f - 0.003f * (i + 1) * (i + 1), 0.22f }, 0.03f, 0.03f, { 255, 206, 80, 255 }, 0.01f);
    Pelle& g = M.Nuova(UMIDO, 0.012f, 0.02f, 0.05f); g.Palla(0, { 0, 0.84f, 0.24f }, 0.045f, { 255, 40, 110, 255 }, 0.002f); for (float k : { 1.0f, -1.0f }) Occhio(M, { k * 0.145f, 0.63f, 0.20f }, { 0.085f, 0.115f, 0.085f }, { 40, 220, 210, 255 }, { 0, 0, k * -16 });
}
inline void AlaImperatrice(Modello& M) {      // l'ala sinistra: radice a destra (x = +1)
    using namespace scu; const Color dor{ 246, 186, 78, 255 }, ro{ 222, 88, 52, 255 }, pr{ 96, 20, 74, 255 };
    Pelle& a = M.Nuova(MEMBRANA, 0.024f, 0.4f, 0.8f); a.Uovo(0, { 0.16f, 0.34f, 0 }, { 0.92f, 0.44f, 0.03f }, dor, 0.03f, { 0, 0, -16 }); a.Uovo(0, { 0.40f, -0.40f, -0.02f }, { 0.68f, 0.40f, 0.03f }, ro, 0.03f, { 0, 0, 38 });
    a.dipingi = [=](Vector3 q, Vector3, Color k) { float x = 1 - q.x, d1 = std::hypot(q.x + 0.24f, q.y - 0.44f), d2 = std::hypot(q.x - 0.14f, (q.y + 0.58f)); int nn = 0; for (float d : { d1, d2 * 1.35f }) { nn++; if (d < 0.06f) return Color{ 14, 8, 24, 255 }; if (d < 0.12f) return nn == 1 ? Color{ 70, 236, 220, 255 } : Color{ 255, 110, 200, 255 }; if (d < 0.165f) return Color{ 255, 240, 190, 255 }; if (d < 0.21f) return pr; }
        float an = std::atan2(q.y, x), r = std::hypot(x, q.y), v = std::fabs(std::sin(an * 13)); float bo = q.y > -0.05f ? r / 1.72f : r / 1.22f; if (bo > 0.93f) return pr; if (bo > 0.86f) return Color{ 255, 236, 180, 255 }; if (v < 0.10f) return Mescola(k, pr, 0.75f); float fa = std::sin(r * 13 + std::sin(an * 26) * 0.35f); return fa > 0.72f ? Mescola(k, pr, 0.55f) : Mescola(k, { 255, 236, 180, 255 }, 0.25f * std::max(0.0f, fa)); };
}
inline void Capsula(Modello& M, Color col) {
    M.Nuova(scu::UMIDO, 0.022f, 0.05f, 0.1f).Palla(0, { 0, 0, 0 }, 0.50f, col, 0.02f); Pelle& m = M.Nuova(scu::METALLO, 0.018f, 0.2f, 0.3f);
    for (int q = 0; q < 24; q++) { float u = q * (2 * PI) / 24, w = u + (2 * PI) / 24; for (float y : { 0.34f, -0.34f }) m.Arto(0, { 0.40f * std::cos(u), y, 0.40f * std::sin(u) }, { 0.40f * std::cos(w), y, 0.40f * std::sin(w) }, 0.05f, 0.05f, { 226, 184, 80, 255 }, 0.01f); }
}

}  // namespace sciame
}  // namespace arcade
