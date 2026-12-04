// Effetti speciali: texture morbide generate dal codice (fumo, fiamme, gocce, rocce, foglie, cristalli,
// cerchio di rune...) e gli shader GLSL (lava, volumi di nebbia/gas/sabbia, cascate, raggi, ghiaccio,
// ripasso finale dello schermo con acqua, calore, onde d'urto, portali e colore della scena).
#include "effetti_interni.h"
#include "rlgl.h"
#include <map>

namespace {

// --- Rumore per le texture -------------------------------------------------------------------------
float H2(int x, int y, int s) {
    unsigned int h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xFFFFFF) / 16777215.0f;
}
float Valore(float x, float y, int s) {
    int ix = (int)std::floor(x), iy = (int)std::floor(y);
    float fx = x - ix, fy = y - iy;
    float ux = fx * fx * (3 - 2 * fx), uy = fy * fy * (3 - 2 * fy);
    float a = H2(ix, iy, s), b = H2(ix + 1, iy, s), c = H2(ix, iy + 1, s), d = H2(ix + 1, iy + 1, s);
    return Lerp1(Lerp1(a, b, ux), Lerp1(c, d, ux), uy);
}
float Fbm(float x, float y, int s, int ottave = 5) {
    float v = 0, a = 0.5f, tot = 0;
    for (int i = 0; i < ottave; i++) { v += a * Valore(x, y, s + i * 17); tot += a; x *= 2.03f; y *= 2.03f; a *= 0.5f; }
    return v / tot;
}
float Liscio(float a, float b, float x) { float t = Limita((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }

template <class F> Texture2D Crea(int w, int h, F f) {
    std::vector<Color> px((size_t)w * h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) px[(size_t)y * w + x] = f((x + 0.5f) / w, (y + 0.5f) / h);
    Image img{ px.data(), w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
    Texture2D t = LoadTextureFromImage(img);
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(t, TEXTURE_WRAP_CLAMP);
    return t;
}
Color Bianco(float a, float luce = 1) {
    unsigned char l = (unsigned char)(Limita(luce, 0, 1) * 255);
    return { l, l, l, (unsigned char)(Limita(a, 0, 1) * 255) };
}

// Distanza di un punto da un segmento (per disegnare rune e crepe nelle texture).
float DistSeg(float px, float py, float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay;
    float t = Limita(((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy + 1e-6f), 0, 1);
    float qx = ax + dx * t - px, qy = ay + dy * t - py;
    return std::sqrt(qx * qx + qy * qy);
}

// --- Shader -------------------------------------------------------------------------------------------
const char* RUMORE_GLSL = R"(
float hash(vec2 p){ p = fract(p*vec2(123.34,456.21)); p += dot(p,p+45.32); return fract(p.x*p.y); }
float noise(vec2 p){ vec2 i=floor(p), f=fract(p); vec2 u=f*f*(3.0-2.0*f);
  return mix(mix(hash(i),hash(i+vec2(1.0,0.0)),u.x), mix(hash(i+vec2(0.0,1.0)),hash(i+vec2(1.0,1.0)),u.x),u.y); }
float fbm(vec2 p){ float v=0.0,a=0.5; mat2 m=mat2(1.6,1.2,-1.2,1.6); for(int i=0;i<5;i++){ v+=a*noise(p); p=m*p; a*=0.5; } return v; }
float fbm3(vec2 p){ float v=0.0,a=0.5; mat2 m=mat2(1.6,1.2,-1.2,1.6); for(int i=0;i<3;i++){ v+=a*noise(p); p=m*p; a*=0.5; } return v/0.875; }
)";

const char* LAVA_FS = R"(
in vec2 fragTexCoord; in vec4 fragColor; out vec4 finalColor;
uniform float uTempo; uniform vec2 uOrigine; uniform vec2 uDim; uniform vec4 uColore; uniform float uVel; uniform int uVariante; uniform float uDensita;
vec3 rampa(float t){
  vec3 c0=vec3(0.06,0.03,0.025), c1=vec3(0.42,0.05,0.02), c2=vec3(0.95,0.32,0.04), c3=vec3(1.0,0.78,0.30), c4=vec3(1.0,0.97,0.80);
  if (t<0.3) return mix(c0,c1,t/0.3); if (t<0.6) return mix(c1,c2,(t-0.3)/0.3); if (t<0.85) return mix(c2,c3,(t-0.6)/0.25); return mix(c3,c4,(t-0.85)/0.15);
}
void main(){
  vec2 uv = fragTexCoord; vec2 w = uOrigine + uv*uDim; float t = uTempo*uVel;
  float y = uv.y*uDim.y;
  float sup = 2.5 + 1.6*sin(w.x*0.09 + t*1.1) + 1.0*sin(w.x*0.23 - t*1.9) + 0.6*sin(w.x*0.5 + t*3.0);
  if (y < sup - 1.5) { finalColor = vec4(0.0); return; }
  float flusso = (uVariante==1) ? 0.9 : 0.18;
  vec2 p = w*0.03; p.x -= t*flusso;
  vec2 q = vec2(fbm(p + vec2(0.0, t*0.07)), fbm(p + vec2(5.2,1.3) - t*0.05));
  float n = fbm(p + 1.8*q + vec2(t*0.03, 0.0));
  float crosta = smoothstep(0.40, 0.56, n);
  float crepe = pow(1.0 - abs(fbm(p*2.6 + q*1.7 - t*0.06)*2.0 - 1.0), 14.0);
  float vena = smoothstep(0.30, 0.18, n);
  float caldo = clamp((1.0 - crosta) * (0.50 + 0.25*(0.5-n)) + vena*0.35 + crepe*0.75*crosta + crosta*0.08*fbm(p*5.0), 0.0, 1.0);
  float prof = clamp((y - sup)/max(uDim.y,1.0), 0.0, 1.0);
  caldo *= 1.0 - 0.25*prof;
  caldo = clamp(caldo + 0.06*sin(t*2.0 + w.x*0.05), 0.0, 1.0);
  vec3 col = rampa(caldo);
  if (uColore.a > 0.0) { float l = dot(col, vec3(0.3,0.5,0.2)); col = mix(vec3(0.03), uColore.rgb*1.3, smoothstep(0.0,0.6,l)) + vec3(1.0)*smoothstep(0.65,1.0,l)*0.7; }
  float bordo = exp(-(y - sup)*0.45);
  col += vec3(1.0,0.55,0.18)*bordo*0.9;
  float a = smoothstep(sup-1.5, sup+0.5, y);
  finalColor = vec4(col, a);
}
)";

const char* VOLUME_FS = R"(
in vec2 fragTexCoord; in vec4 fragColor; out vec4 finalColor;
uniform float uTempo; uniform vec2 uOrigine; uniform vec2 uDim; uniform vec4 uColore; uniform float uDensita;
uniform float uScala; uniform vec2 uVel; uniform float uBordo; uniform int uModo; uniform int uVariante; uniform float uProgresso;
float bordi(vec2 uv){
  if (uBordo <= 0.0) return 1.0;
  vec2 d = min(uv, 1.0-uv) * uDim;
  return smoothstep(0.0, uBordo, d.x) * smoothstep(0.0, uBordo, d.y);
}
void main(){
  vec2 uv = fragTexCoord; vec2 w = uOrigine + uv*uDim; float t = uTempo;
  vec4 c = vec4(0.0);
  if (uModo == 0) {            // nebbia a strati
    vec2 p = w*0.012/uScala;
    float n1 = fbm(p + uVel*t*0.010 + vec2(0.0, sin(t*0.05)));
    float n2 = fbm(p*1.9 - uVel*t*0.016 + vec2(3.1, 7.7));
    float n = n1*0.65 + n2*0.45;
    float a = smoothstep(0.38, 0.85, n) * uDensita;
    if (uVariante == 2) a *= 0.6 + 0.6*smoothstep(0.0, 1.0, uv.y);   // palude: piu' densa in basso
    c = vec4(uColore.rgb * (0.85 + 0.25*n2), a * bordi(uv));
  } else if (uModo == 1) {     // ombre delle nuvole (coordinate dello schermo)
    vec2 p = w*0.006/uScala + uVel*t*0.004;
    float n = fbm(p);
    float a = smoothstep(0.42, 0.72, n) * uDensita;
    c = vec4(uColore.rgb, a);
  } else if (uModo == 2) {     // velo di sabbia e polvere
    vec2 p = vec2(w.x*0.008, w.y*0.03)/uScala - vec2(uVel.x*t*0.05, 0.0);
    float n = fbm(p) * 0.7 + fbm(p*3.1 + vec2(t*0.3, 0.0))*0.4;
    float a = (0.25 + 0.75*smoothstep(0.3, 0.9, n)) * uDensita;
    c = vec4(uColore.rgb*(0.85+0.3*n), a);
  } else if (uModo == 3) {     // gas che ribolle
    vec2 p = w*0.035/uScala;
    vec2 q = vec2(fbm3(p + vec2(0.0, -t*0.3)), fbm3(p + vec2(4.0, -t*0.25)));
    float n = fbm(p + q*2.0 + vec2(0.0, -t*0.15));
    float alto = smoothstep(0.0, 0.35, uv.y);
    float a = smoothstep(0.35, 0.75, n) * uDensita * alto;
    c = vec4(mix(uColore.rgb*0.55, uColore.rgb*1.35, n), a * bordi(uv));
  } else if (uModo == 4) {     // fango lucido
    vec2 p = w*0.05;
    float n = fbm(p + vec2(t*0.02, 0.0));
    float e = 0.02;
    float nx = fbm(p + vec2(e*20.0, 0.0) + vec2(t*0.02, 0.0)) - n;
    float riflesso = pow(clamp(0.5 + nx*6.0, 0.0, 1.0), 6.0);
    vec3 base = uColore.rgb * (0.55 + 0.6*n);
    float y = uv.y*uDim.y;
    float sup = 1.5 + 0.8*sin(w.x*0.2 + t*0.7);
    float a = smoothstep(sup-1.0, sup+0.5, y);
    base += vec3(0.9,0.85,0.75) * riflesso * 0.35 * (1.0 - uv.y*0.5);
    base += vec3(1.0) * exp(-(y-sup)*0.8) * 0.18;
    c = vec4(base, a);
  } else if (uModo == 5) {     // campo di forza a nido d'ape
    vec2 d = uv*2.0 - 1.0;
    float r = length(d);
    if (r > 1.0) { finalColor = vec4(0.0); return; }
    vec2 p = w*0.12/uScala;
    vec2 h = vec2(1.0, 1.7320508);
    vec2 a1 = mod(p, h) - h*0.5, a2 = mod(p - h*0.5, h) - h*0.5;
    vec2 g = dot(a1,a1) < dot(a2,a2) ? a1 : a2;
    float esa = max(abs(g.x)*0.5 + abs(g.y)*0.866, abs(g.x));
    float linee = smoothstep(0.40, 0.48, esa);
    float onda = 0.5 + 0.5*sin(r*14.0 - t*4.0);
    float bordo = pow(r, 6.0);
    float a = (linee*0.35*(0.5+onda) + bordo*0.9 + 0.06) * uDensita;
    c = vec4(uColore.rgb*(1.0 + bordo), a);
  } else if (uModo == 6) {     // cascata
    vec2 p = vec2(w.x*0.13, w.y*0.018 - t*2.6*uScala);
    float n = fbm(p);
    float n2 = fbm(vec2(w.x*0.3, w.y*0.05 - t*4.2));
    float schiuma = smoothstep(0.58, 0.82, n*0.6 + n2*0.5);
    float filo = smoothstep(0.45, 0.75, noise(vec2(w.x*0.6, w.y*0.01 - t*3.0)));
    vec3 acqua = mix(uColore.rgb*0.45, uColore.rgb*1.1, n) + vec3(0.25)*filo;
    vec3 col = mix(acqua, vec3(0.96,0.99,1.0), schiuma*0.85);
    col = mix(col, vec3(0.95,0.98,1.0), smoothstep(0.75, 1.0, uv.y)*0.6);
    float lati = smoothstep(0.0, 0.12, uv.x) * smoothstep(0.0, 0.12, 1.0-uv.x);
    float a = (0.82 + 0.18*schiuma) * lati * smoothstep(0.0, 0.03, uv.y);
    c = vec4(col, a * uDensita);
  } else if (uModo == 7) {     // raggi di luce (additivi)
    float incl = (uVariante == 1) ? 0.15 : 0.38;
    float s = w.x - (w.y - uOrigine.y) * incl;
    float n = noise(vec2(s*0.045, t*0.06)) * 0.6 + noise(vec2(s*0.11, t*0.11 + 3.0)) * 0.4;
    float raggio = smoothstep(0.52, 0.85, n);
    float giu = pow(1.0 - uv.y, 1.3);
    float a = raggio * giu * uDensita * bordi(uv);
    c = vec4(uColore.rgb, a);
  } else if (uModo == 8) {     // ghiaccio e brina
    vec2 p = w*0.05;
    float fronte = uProgresso*1.15 - 0.08 + (fbm(vec2(w.y*0.05, 0.0)) - 0.5)*0.15;
    if (uv.x > fronte) { finalColor = vec4(0.0); return; }
    float crep = pow(1.0 - abs(fbm(p*1.3)*2.0 - 1.0), 14.0);
    float n = fbm(p*0.6);
    vec3 col = mix(vec3(0.70,0.88,1.0), vec3(0.93,0.98,1.0), n);
    col = mix(col, vec3(1.0), crep*0.8);
    if (uColore.a > 0.0) col *= uColore.rgb*1.2;
    float riflesso = pow(max(0.0, sin((w.x + w.y)*0.06 - t*0.6)), 30.0);
    col += riflesso*0.5;
    float a = (0.55 + 0.35*n + crep*0.3) * uDensita * smoothstep(fronte, fronte - 0.03, uv.x);
    c = vec4(col, a * bordi(uv));
  } else {                     // caustiche (additive)
    vec2 p = w*0.045;
    float n1 = abs(sin(fbm(p + vec2(t*0.25, t*0.1))*10.0));
    float n2 = abs(sin(fbm(p*1.3 - vec2(t*0.2, -t*0.15))*10.0));
    float k = pow(1.0 - min(n1, n2), 6.0);
    c = vec4(uColore.rgb, k * uDensita * bordi(uv) * (1.0 - uv.y*0.6));
  }
  finalColor = c;
}
)";

const char* POST_FS = R"(
in vec2 fragTexCoord; in vec4 fragColor; out vec4 finalColor;
uniform sampler2D texture0;
uniform vec2 uRis; uniform float uTempo; uniform float uScala;
uniform int uN; uniform vec4 uRett[12]; uniform vec4 uPar[12]; uniform vec4 uCol[12];
uniform int uNO; uniform vec4 uOnde[6];
uniform vec3 uTinta; uniform float uSat; uniform float uContrasto; uniform float uLuce; uniform float uVignetta; uniform vec4 uFlash;
vec3 leggi(vec2 px){ px = clamp(px, vec2(0.5), uRis - vec2(0.5)); return texture(texture0, vec2(px.x/uRis.x, 1.0 - px.y/uRis.y)).rgb; }
float dentro(vec2 px, vec4 r, float m){ return step(r.x - m, px.x) * step(px.x, r.x + r.z + m) * step(r.y - m, px.y) * step(px.y, r.y + r.w + m); }
void main(){
  vec2 px = vec2(fragTexCoord.x, 1.0 - fragTexCoord.y) * uRis;
  float s = uScala, t = uTempo;
  vec2 off = vec2(0.0);
  vec3 aggiunta = vec3(0.0);
  // Onde d'urto
  for (int i = 0; i < 6; i++) {
    if (i >= uNO) break;
    vec2 d = px - uOnde[i].xy; float r = length(d) + 0.001;
    float spessore = 14.0*s;
    float b = r - uOnde[i].z;
    if (abs(b) < spessore) { float k = cos(b/spessore*1.5708); off -= d/r * k * uOnde[i].w * s; aggiunta += vec3(1.0,0.9,0.7) * k*k * 0.08 * uOnde[i].w/6.0; }
  }
  // Distorsioni delle zone (calore, sott'acqua, portali, gas)
  for (int i = 0; i < 12; i++) {
    if (i >= uN) break;
    int tipo = int(uPar[i].x + 0.5); vec4 r = uRett[i];
    if (tipo == 2) {           // calore: tremolio che sale
      if (dentro(px, r, 0.0) > 0.5) {
        vec2 q = (px - r.xy) / r.zw;
        float forza = uPar[i].y * smoothstep(0.0, 0.25, q.x) * smoothstep(0.0, 0.25, 1.0-q.x) * smoothstep(0.0, 0.5, q.y) * s;
        float n = noise(vec2(px.x/(9.0*s), px.y/(6.0*s) + t*3.0)) - 0.5;
        off += vec2(sin(px.y/(5.0*s) + t*7.0 + n*4.0), n*2.0) * forza * 1.2;
      }
    } else if (tipo == 3) {    // sott'acqua: tutto ondeggia
      if (dentro(px, r, 0.0) > 0.5) off += vec2(sin(px.y/(14.0*s) + t*1.7), cos(px.x/(18.0*s) + t*1.3)) * 1.3*s * uPar[i].y;
    } else if (tipo == 4) {    // portale: vortice
      vec2 c = r.xy + r.zw*0.5; float R = r.z*0.5;
      vec2 d = px - c; float l = length(d);
      if (l < R*2.2) {
        float k = pow(1.0 - l/(R*2.2), 2.0) * uPar[i].y;
        float a = k * 2.2 * sin(t*0.7 + 1.0);
        a = k * 3.0;
        float cs = cos(a), sn = sin(a);
        vec2 ruotato = vec2(d.x*cs - d.y*sn, d.x*sn + d.y*cs) * (1.0 - k*0.35);
        off += ruotato - d;
      }
    } else if (tipo == 5) {    // gas: tremolio verdastro
      if (dentro(px, r, 0.0) > 0.5) off += vec2(sin(px.y/(7.0*s) + t*3.0), cos(px.x/(9.0*s) + t*2.0)) * 0.8*s * uPar[i].y;
    }
  }
  vec3 col = leggi(px + off);
  // Acqua, sott'acqua, colori delle zone
  for (int i = 0; i < 12; i++) {
    if (i >= uN) break;
    int tipo = int(uPar[i].x + 0.5); vec4 r = uRett[i];
    if (tipo == 1 && dentro(px, r, 0.0) > 0.5) {      // acqua
      float amp = uPar[i].y * s, vel = uPar[i].z;
      float x = px.x / s;
      float onda = sin(x*0.07 + t*1.6*vel)*1.6 + sin(x*0.19 - t*2.3*vel)*0.8 + sin(x*0.031 + t*0.7*vel)*2.2;
      float sup = r.y + (2.5 + onda*0.6) * amp;
      if (px.y > sup) {
        float pro = (px.y - sup);
        float profN = clamp(pro / max(r.w, 1.0), 0.0, 1.0);
        vec2 rifr = vec2(sin(px.y/(6.0*s) + t*2.0*vel) + noise(px/(8.0*s) + t), cos(px.x/(9.0*s) + t*1.4*vel)) * 1.6 * s;
        vec3 sotto = leggi(px + off + rifr);
        vec3 tinta = uCol[i].rgb;
        vec3 acqua = mix(sotto * mix(vec3(1.0), tinta*1.6, 0.55), tinta*0.35, clamp(profN*1.1, 0.0, 0.85));
        float fres = exp(-pro/(10.0*s)) * 0.6;
        vec3 rifl = leggi(vec2(px.x + rifr.x*2.0, sup - pro*1.2 - 2.0*s));
        acqua = mix(acqua, rifl*0.9 + tinta*0.1, fres);
        float caus = pow(1.0 - abs(sin(fbm(vec2(px.x/(30.0*s) + t*0.2, px.y/(22.0*s) - t*0.1))*9.0)), 8.0);
        acqua += vec3(0.6,0.85,1.0) * caus * 0.18 * (1.0 - profN);
        float bordo = exp(-pro/(1.2*s));
        acqua += vec3(0.85,0.95,1.0) * bordo * 0.55;
        if (uPar[i].w > 0.5) { float sch = smoothstep(0.6, 0.85, noise(vec2(px.x/(7.0*s) - t*2.0, pro/(3.0*s)))) * exp(-pro/(6.0*s)); acqua = mix(acqua, vec3(0.95), sch*0.8); }
        col = acqua;
      }
    } else if (tipo == 3 && dentro(px, r, 0.0) > 0.5) {   // sott'acqua
      vec2 q = (px - r.xy) / r.zw;
      vec3 tinta = uCol[i].rgb;
      float caus = pow(1.0 - abs(sin(fbm(vec2(px.x/(34.0*s) + t*0.25, px.y/(26.0*s) - t*0.15))*9.0)), 7.0);
      col = mix(col * mix(vec3(1.0), tinta*1.5, 0.6), tinta*0.25, q.y*uPar[i].z);
      col += vec3(0.7,0.95,1.0) * caus * 0.22 * (1.0 - q.y);
    } else if (tipo == 5 && dentro(px, r, 0.0) > 0.5) {   // gas
      col = mix(col, col*uCol[i].rgb*1.4, 0.25*uPar[i].y);
    }
  }
  col += aggiunta;
  // Colore della scena (giorno, tramonto, notte, temporale, sabbia...): le luci forti (fuoco, lava,
  // fulmini) restano vive come nella realta'.
  vec3 orig = col;
  float l = dot(col, vec3(0.299, 0.587, 0.114));
  col = mix(vec3(l), col, uSat);
  col = (col - 0.5) * uContrasto + 0.5;
  col *= uTinta * uLuce;
  float forte = smoothstep(0.5, 0.85, max(orig.r, max(orig.g, orig.b))) * smoothstep(0.05, 0.35, max(orig.r, max(orig.g, orig.b)) - min(orig.r, min(orig.g, orig.b)));
  col = mix(col, orig, forte * 0.85);
  vec2 v = px/uRis - 0.5;
  float vig = smoothstep(0.85, 0.25, length(v*vec2(1.0, 0.8))*1.15);
  col *= mix(1.0, vig, uVignetta);
  col += uFlash.rgb * uFlash.a;
  finalColor = vec4(clamp(col, 0.0, 1.0), 1.0);
}
)";

struct Risorse {
    bool pronte = false;
    Texture2D tex[T_TOT]{};
    Shader volume{}, lava{}, post{};
    std::map<std::pair<unsigned, std::string>, int> loc;
};
Risorse& R() { static Risorse r; return r; }

Shader Compila(const char* corpo) {
    std::string fs = std::string("#version 330\n") + RUMORE_GLSL + corpo;
    Shader s = LoadShaderFromMemory(nullptr, fs.c_str());
    return s;
}

void CreaTexture(Risorse& r) {
    r.tex[T_BIANCO] = Crea(4, 4, [](float, float) { return Bianco(1); });
    r.tex[T_GLOW] = Crea(64, 64, [](float x, float y) {
        float dx = x * 2 - 1, dy = y * 2 - 1, d = dx * dx + dy * dy;
        return Bianco(std::exp(-d * 4.2f) * Liscio(1.0f, 0.85f, std::sqrt(d)));
    });
    r.tex[T_PUNTO] = Crea(32, 32, [](float x, float y) {
        float dx = x * 2 - 1, dy = y * 2 - 1, d = dx * dx + dy * dy;
        return Bianco(std::min(1.0f, std::exp(-d * 16) * 1.2f + std::exp(-d * 4) * 0.25f) * Liscio(1.0f, 0.8f, std::sqrt(d)));
    });
    for (int k = 0; k < 4; k++)
        r.tex[T_FUMO0 + k] = Crea(128, 128, [k](float x, float y) {
            float dx = x * 2 - 1, dy = y * 2 - 1;
            float n = Fbm(x * 4 + k * 7.3f, y * 4 + k * 3.1f, 11 + k * 31);
            float n2 = Fbm(x * 9 + k * 2.1f, y * 9, 101 + k * 13);
            float d = std::sqrt(dx * dx + dy * dy) + (n - 0.5f) * 0.75f;
            float a = Liscio(0.95f, 0.15f, d) * (0.55f + 0.6f * n2);
            float luce = 0.72f + 0.28f * Liscio(0.8f, -0.8f, dy + dx * 0.3f) + (n2 - 0.5f) * 0.2f;
            return Bianco(a, luce);
        });
    r.tex[T_FIAMMA] = Crea(64, 128, [](float x, float y) {
        float v = y;                                   // 0 punta in alto .. 1 base
        float larg = 0.06f + 0.40f * std::pow(Liscio(0.0f, 0.75f, v), 0.8f) * (1 - Liscio(0.82f, 1.0f, v) * 0.6f);
        float dx = (x - 0.5f) / larg;
        float n = Fbm(x * 3, y * 5, 7);
        float a = Limita(1 - dx * dx, 0, 1);
        a = std::pow(a, 1.2f) * Liscio(0.0f, 0.35f, v) * Liscio(1.0f, 0.86f, v) * (0.65f + 0.5f * n);
        return Bianco(a, 0.85f + 0.15f * (1 - v));
    });
    r.tex[T_GOCCIA] = Crea(8, 64, [](float x, float y) {
        float dx = x * 2 - 1;
        return Bianco(Limita(1 - dx * dx, 0, 1) * std::pow(y, 1.6f));
    });
    for (int k = 0; k < 2; k++)
        r.tex[T_ROCCIA0 + k] = Crea(32, 32, [k](float x, float y) {
            float dx = x * 2 - 1, dy = y * 2 - 1;
            float ang = std::atan2(dy, dx);
            float raggio = 0.78f + 0.07f * std::sin(ang * (3 + k) + k) + 0.05f * std::sin(ang * 7 + 2) + 0.05f * std::cos(ang * 2 + k * 3);
            float d = std::sqrt(dx * dx + dy * dy);
            // facce piatte: il raggio cambia a scatti
            float facc = std::floor((ang + PI) / (2 * PI) * (6 + k));
            float luce = 0.45f + 0.35f * H2((int)facc, k, 5) + 0.25f * (-dx - dy) * 0.5f;
            float n = Fbm(x * 8, y * 8, 40 + k);
            return Bianco(Liscio(raggio, raggio - 0.06f, d), Limita(luce + (n - 0.5f) * 0.3f, 0.1f, 1));
        });
    r.tex[T_FOGLIA] = Crea(32, 32, [](float x, float y) {
        float dx = (x - 0.5f) * 2, dy = (y - 0.5f) * 2;
        float w = 0.55f * std::sqrt(std::max(0.0f, 1 - dy * dy));
        float a = Liscio(w, w - 0.08f, std::fabs(dx));
        float vena = Liscio(0.06f, 0.0f, std::fabs(dx)) * 0.35f;
        return Bianco(a, 0.8f + 0.2f * (dx * 0.5f + 0.5f) - vena);
    });
    r.tex[T_PETALO] = Crea(32, 32, [](float x, float y) {
        float dx = (x - 0.5f) * 2, dy = (y - 0.35f) * 2;
        float d = std::sqrt(dx * dx * 1.6f + dy * dy * 0.7f);
        return Bianco(Liscio(0.75f, 0.6f, d), 0.88f + 0.12f * (1 - d));
    });
    r.tex[T_FIOCCO] = Crea(32, 32, [](float x, float y) {
        float dx = x * 2 - 1, dy = y * 2 - 1, d = std::sqrt(dx * dx + dy * dy);
        float ang = std::atan2(dy, dx);
        float stella = std::pow(std::fabs(std::cos(ang * 3)), 8.0f) * Liscio(0.9f, 0.2f, d);
        return Bianco(std::min(1.0f, std::exp(-d * d * 5) * 1.15f + stella * 0.45f));
    });
    r.tex[T_ANELLO] = Crea(128, 128, [](float x, float y) {
        float dx = x * 2 - 1, dy = y * 2 - 1, d = std::sqrt(dx * dx + dy * dy);
        float b = (d - 0.82f) / 0.09f;
        return Bianco(std::exp(-b * b) + std::exp(-((d - 0.82f) / 0.3f) * ((d - 0.82f) / 0.3f)) * 0.2f * (d < 0.82f));
    });
    r.tex[T_CRISTALLO] = Crea(32, 64, [](float x, float y) {
        float dx = (x - 0.5f) * 2;
        float larg = y < 0.3f ? y / 0.3f * 0.8f : 0.8f;
        if (std::fabs(dx) > larg) return Bianco(0);
        float luce = dx < -0.15f ? 1.0f : (dx < 0.25f ? 0.78f : 0.55f);
        float bordo = Liscio(larg - 0.12f, larg, std::fabs(dx));
        return Bianco(0.82f, Limita(luce + bordo * 0.3f, 0, 1));
    });
    r.tex[T_BOLLA] = Crea(32, 32, [](float x, float y) {
        float dx = x * 2 - 1, dy = y * 2 - 1, d = std::sqrt(dx * dx + dy * dy);
        float bordo = std::exp(-((d - 0.82f) / 0.08f) * ((d - 0.82f) / 0.08f));
        float lucc = std::exp(-((dx + 0.35f) * (dx + 0.35f) + (dy + 0.35f) * (dy + 0.35f)) * 40);
        return Bianco(d > 0.95f ? 0 : std::min(1.0f, bordo * 0.85f + lucc + 0.08f));
    });
    r.tex[T_RUNE] = Crea(256, 256, [](float x, float y) {
        float dx = x * 2 - 1, dy = y * 2 - 1, d = std::sqrt(dx * dx + dy * dy);
        float ang = std::atan2(dy, dx);
        auto Linea = [](float dist, float sp) { return std::exp(-(dist / sp) * (dist / sp)); };
        float a = Linea(d - 0.92f, 0.012f) + Linea(d - 0.80f, 0.010f) + Linea(d - 0.42f, 0.010f);
        // segni fra i due anelli esterni
        float settore = std::floor((ang + PI) / (2 * PI) * 24);
        float fs = (ang + PI) / (2 * PI) * 24 - settore;
        if (d > 0.82f && d < 0.90f) {
            float h = H2((int)settore, 3, 9);
            if (h < 0.33f) a += Linea(fs - 0.5f, 0.06f) * 0.9f;
            else if (h < 0.66f) a += Linea(d - 0.86f, 0.008f) * Liscio(0.15f, 0.25f, fs) * Liscio(0.85f, 0.75f, fs);
            else a += Linea(std::fabs(fs - 0.5f) * 0.6f - (d - 0.82f) * 3.0f, 0.03f) * 0.8f;
        }
        // stella a sei punte
        for (int k = 0; k < 6; k++) {
            float a1 = k * PI / 3, a2 = a1 + 2 * PI / 3;
            a += Linea(DistSeg(dx, dy, std::cos(a1) * 0.8f, std::sin(a1) * 0.8f, std::cos(a2) * 0.8f, std::sin(a2) * 0.8f), 0.010f);
        }
        if (d > 0.97f) a = 0;
        return Bianco(std::min(1.0f, a));
    });
}
}

namespace RisorseFx {
void Prepara() {
    Risorse& r = R();
    if (r.pronte || !IsWindowReady()) return;
    CreaTexture(r);
    r.volume = Compila(VOLUME_FS);
    r.lava = Compila(LAVA_FS);
    r.post = Compila(POST_FS);
    r.pronte = true;
}
bool Pronte() { return R().pronte; }
const Texture2D& Tex(int t) { if (t < 0 || t >= T_TOT) t = 0; return R().tex[t]; }
Shader Volume() { return R().volume; }
Shader Lava() { return R().lava; }
Shader Post() { return R().post; }
int Loc(Shader s, const char* nome) {
    auto& m = R().loc;
    auto k = std::make_pair(s.id, std::string(nome));
    auto it = m.find(k);
    if (it != m.end()) return it->second;
    int l = GetShaderLocation(s, nome);
    m[k] = l;
    return l;
}
void Libera() {
    Risorse& r = R();
    if (!r.pronte) return;
    for (auto& t : r.tex) if (t.id) UnloadTexture(t);
    if (r.volume.id) UnloadShader(r.volume);
    if (r.lava.id) UnloadShader(r.lava);
    if (r.post.id) UnloadShader(r.post);
    r = Risorse();
}
}
