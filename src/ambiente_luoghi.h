// Gli shader dei paesaggi (vedi ambiente.h): un luogo per ogni valore di LUOGO.
#pragma once
static const char* FS_LUOGHI_BASE = R"GLSL(
in vec2 fragTexCoord; in vec4 fragColor; out vec4 uscita;
uniform vec2 uRis; uniform float uSeme;
#define PI 3.14159265
float h11(float p){p=fract(p*.1031);p*=p+33.33;p*=p+p;return fract(p);}
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec2 h22(vec2 p){vec3 q=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return fract((q.xx+q.yz)*q.zy);}
float h31(vec3 p){p=fract(p*.1031);p+=dot(p,p.zyx+31.32);return fract((p.x+p.y)*p.z);}
float n2(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y);}
float n3(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
 return mix(mix(mix(h31(i),h31(i+vec3(1,0,0)),f.x),mix(h31(i+vec3(0,1,0)),h31(i+vec3(1,1,0)),f.x),f.y),
            mix(mix(h31(i+vec3(0,0,1)),h31(i+vec3(1,0,1)),f.x),mix(h31(i+vec3(0,1,1)),h31(i+vec3(1,1,1)),f.x),f.y),f.z);}
const mat2 M2=mat2(1.6,1.2,-1.2,1.6);
// senza cicli: piu' veloce
float fb(vec2 p,int o){float s=.5*n2(p);if(o<2)return s;p=M2*p;s+=.25*n2(p);if(o<3)return s;p=M2*p;s+=.125*n2(p);if(o<4)return s;p=M2*p;s+=.0625*n2(p);if(o<5)return s;p=M2*p;s+=.03125*n2(p);if(o<6)return s;p=M2*p;return s+.015625*n2(p);}
float fb3(vec3 p,int o){float s=.5*n3(p);if(o<2)return s;p=p*2.03+7.1;s+=.25*n3(p);if(o<3)return s;p=p*2.03+7.1;s+=.125*n3(p);if(o<4)return s;p=p*2.03+7.1;return s+.0625*n3(p);}
float cr1(vec2 p){float n=1.-abs(2.*n2(p)-1.);return n*n;}
float cresta(vec2 p,int o){float s=.5*cr1(p);p=M2*p;s+=.25*cr1(p);p=M2*p;s+=.125*cr1(p);p=M2*p;s+=.0625*cr1(p);if(o<5)return s;p=M2*p;s+=.03125*cr1(p);p=M2*p;return s+.015625*cr1(p);}
float smin(float a,float b,float k){float h=clamp(.5+.5*(b-a)/k,0.,1.);return mix(b,a,h)-k*h*(1.-h);}
float cil(vec3 p,float r,float h){vec2 d=abs(vec2(length(p.xz),p.y))-vec2(r,h);return min(max(d.x,d.y),0.)+length(max(d,0.));}
float cassa(vec3 p,vec3 b){vec3 d=abs(p)-b;return min(max(d.x,max(d.y,d.z)),0.)+length(max(d,0.));}
float arto(vec3 p,vec3 a,vec3 b,float ra,float rb){vec3 pa=p-a,ba=b-a;float h=clamp(dot(pa,ba)/dot(ba,ba),0.,1.);return length(pa-ba*h)-mix(ra,rb,h);}
float uovo(vec3 p,vec3 r){float k=length(p/r);return k*(k-1.)/max(length(p/(r*r)),1e-4);}
float cono(vec3 p,float r,float h){vec2 q=vec2(length(p.xz),p.y);float k=r/h;return max((q.x-(h-q.y)*k)/sqrt(1.+k*k),-q.y);}
mat2 rot(float a){float c=cos(a),s=sin(a);return mat2(c,-s,s,c);}
vec2 un(vec2 a,vec2 b){return a.x<b.x?a:b;}
// materiali: 1 terreno, 2 foglie, 3 legno, 4 roccia, 5 luce, 6 metallo, 7 mattoni, 8 acqua ferma(pianta), 9 cristallo, 10 corallo, 11 cascata, 12 fungo, 13 stoffa, 14 neve
)GLSL";

// ---- ogni luogo definisce: SOLE, colSole, colAmb, acqua (quota, -99 = niente), cam, cielo(), mappa(), pelle(), nebbia ----
static const char* FS_LUOGO[18] = {
// 0 STAGNO DELLE NINFEE: mattino, lago, canne, ninfee, boschi sulle rive, colline azzurre
R"GLSL(
#define ACQUA 0.0
#define LONTANO 160.0
const vec3 SOLE=vec3(-.52,.46,.62); const vec3 CS=vec3(1.75,1.42,1.0)*1.25; const vec3 CA=vec3(.36,.50,.66);
const vec3 NEB=vec3(.72,.82,.86); const float ND=.0085;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,3.1,-9.);ta=vec3(0,2.7,10.);f=1.35;}
float ter(vec2 p){float r=smoothstep(7.,19.,abs(p.x+2.*sin(p.y*.09+uSeme))-p.y*.10);float l=smoothstep(34.,70.,p.y);
 float h=-1.2+max(r,l)*2.6+(fb(p*.12+uSeme,4)-.4)*1.8*max(r,l);h+=smoothstep(55.,130.,p.y)*(fb(p*.022+uSeme*3.,5)-.18)*42.;return h;}
vec2 alberi(vec3 p){float d=1e3,m=2.;for(int i=0;i<2;i++){float S=i==0?5.2:7.4;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme*7.+float(i)*31.);vec2 q=(c+.5+(h-.5)*.45)*S;float g=ter(q);
  if(g<.35||q.y>95.){d=min(d,S*.35);continue;}float al=(2.6+4.6*h.x)*(i==0?1.:1.25);vec3 l=p-vec3(q.x,g,q.y);
  float n=fb3(l*1.6+c.xyx,3)*1.25;float f=1e3;if(h.y<.6){f=uovo(l-vec3(0,al*.68,0),vec3(al*.36,al*.36,al*.36))-n+.35;f=smin(f,uovo(l-vec3(al*.16,al*.5,-.3),vec3(al*.24))-n+.35,.5);}
  else{float y=l.y/al;f=cono(l-vec3(0,al*.1,0),al*.23,al*1.15)+.25*sin(l.y*5.+fb3(l*2.,2)*4.)*(1.-y)-n*.32+.1;}
  float t=cil(l-vec3(0,al*.25,0),.13+.03*al*.5,al*.3);if(t<d){d=t;m=3.;}if(f<d){d=f;m=2.;}}return vec2(d,m);}
vec2 mappa(vec3 p){vec2 r=vec2((p.y-ter(p.xz))*.62,1.);if(p.y<14.){vec2 a=alberi(p);a.x*=.62;r=un(r,a);}
 if(p.z<22.&&p.y<4.){vec2 c=floor(p.xz/.42);vec2 h=h22(c+3.);float dove=smoothstep(.52,.62,n2(c*.13+uSeme*2.))*step(4.6+abs(c.y)*.02,abs(c.x*.42));if(dove>.5&&ter(p.xz)<.4){vec3 l=p-vec3((c.x+.5+(h.x-.5)*.5)*.42,0,(c.y+.5+(h.y-.5)*.5)*.42);
   float al=1.1+1.5*h.x;l.x+=.06*sin(l.y*1.5+h.y*6.)*l.y;r=un(r,vec2(arto(l,vec3(0,-.5,0),vec3(.1*h.y,al,0),.028,.012)*.7,8.));if(h.y>.6)r=un(r,vec2(arto(l,vec3(.08*h.y,al-.1,0),vec3(.09*h.y,al+.22,0),.055,.05)*.7,3.));}}
 if(p.z<30.&&p.y<1.){vec2 c=floor(p.xz/2.3);vec2 h=h22(c+uSeme+9.);if(h.x>.62){vec3 l=p-vec3((c.x+.5+(h.x-.8)*1.2)*2.3,.12,(c.y+.5+(h.y-.5)*.5)*2.3);float d=1e3;float a=atan(l.z,l.x);float s=PI/4.;float k=mod(a+s*.5,s)-s*.5;float rr=length(l.xz);vec3 q=vec3(rr*cos(k),l.y,rr*sin(k));
   q.xy=rot(.75)*(q.xy-vec2(.02,0));d=uovo(q-vec3(.17,0,0),vec3(.2,.035,.075));vec3 q2=vec3(rr*cos(k),l.y,rr*sin(k));q2.xy=rot(1.15)*(q2.xy);d=min(d,uovo(q2-vec3(.15,0,0),vec3(.17,.03,.06)));r=un(r,vec2(d*.7,13.));}}
 return r;}
vec3 cielo(vec3 d){float y=max(d.y,0.);vec3 c=mix(vec3(.93,.86,.74),vec3(.30,.52,.80),pow(clamp(y*1.9,0.,1.),.62));float s=max(dot(d,normalize(SOLE)),0.);c+=vec3(1.,.72,.38)*(pow(s,10.)*.35+pow(s,300.)*2.);
 vec2 q=d.xz/(y+.12);float n=fb(q*.55+uSeme*5.,6),n1=fb(q*.55+uSeme*5.+normalize(SOLE).xz*.18,5);float a=smoothstep(.48,.78,n);c=mix(c,mix(vec3(.62,.66,.76),vec3(1.15,1.05,.95),clamp(.55+(n-n1)*4.,0.,1.)),a*smoothstep(0.,.12,y)*.9);return c;}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.04;if(m<1.5){float e=fb(p.xz*1.7,4);vec3 c=mix(vec3(.10,.16,.035),vec3(.24,.27,.07),e);c=mix(vec3(.20,.15,.09),c,smoothstep(.55,.8,n.y)*smoothstep(-.1,.5,p.y+e*.4));return c;}
 if(m<2.5){float e=fb3(p*2.3,3);return mix(vec3(.05,.11,.025),vec3(.21,.29,.06),e)*(1.+.35*sin(floor(p.x*.19)*7.+floor(p.z*.19)*3.));}if(m<3.5)return vec3(.15,.10,.06)*(.7+.6*n3(p*vec3(9,2,9)));if(m<8.5)return vec3(.17,.26,.07);lu=.3;return mix(vec3(.95,.86,.55),vec3(.86,.38,.52),smoothstep(.02,.3,p.y));}
vec3 ninfe(vec3 p,out float a){vec2 g=p.xz*1.05;vec2 c=floor(g);vec3 o=vec3(0);a=0.;for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){vec2 k=c+vec2(i,j);vec2 h=h22(k+uSeme);float dens=n2(k*.16+uSeme*4.);if(dens<.47||p.z>45.)continue;vec2 d=g-(k+.25+h*.5);float r=.30+.25*h.x;float l=length(d);float an=atan(d.y,d.x)+h.y*6.28;float t=smoothstep(r,r-.03,l)*smoothstep(.10,.16,abs(an-6.28*floor(an/6.28+.5))+smoothstep(.06,.0,l));
  float v=.5+.5*cos(an*14.);vec3 cc=mix(vec3(.10,.24,.05),vec3(.25,.40,.10),h.y)*(.75+.25*v)*(1.+.5*smoothstep(r-.09,r,l));if(t>a){a=t;o=cc;}}return o;}
#define PIANTE_ACQUA
)GLSL",
// 1 BOSCO DELLA CASCATA: gola di roccia, tronchi giganti, felci, raggi di sole
R"GLSL(
#define ACQUA 0.0
#define LONTANO 80.0
const vec3 SOLE=vec3(.35,.80,-.12); const vec3 CS=vec3(1.7,1.5,1.05)*1.5; const vec3 CA=vec3(.34,.46,.40);
const vec3 NEB=vec3(.42,.58,.46); const float ND=.0125;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,3.4,-8.);ta=vec3(0,4.6,12.);f=1.25;}
float ter(vec2 p){float r=smoothstep(3.,9.,abs(p.x+1.6*sin(p.y*.22+uSeme)));float h=-1.0+r*2.3+(fb(p*.35+uSeme,4)-.4)*1.5*(.3+r);return h;}
float rupe(vec3 p){float n=fb3(p*vec3(.35,.18,.35)+uSeme,4)*4.2+fb3(p*vec3(1.2,.5,1.2),3)*1.1;float g=smoothstep(4.5,1.5,abs(p.x));float d=27.-p.z-n+3.2-g*1.5;d=max(-(p.z-24.-n*1.0-2.+g*2.2),(p.y-14.5-2.5*fb(p.xz*.2,3)));
 return d;}
vec2 mappa(vec3 p){vec2 r=vec2((p.y-ter(p.xz))*.65,1.);r=un(r,vec2(rupe(p)*.55,4.));
 {float d=length(vec2(p.x-sin(p.y*.5)*.12,max(0.,abs(p.z-24.6-.03*(14.-p.y))-.25)))-(1.35+.35*fb3(vec3(p.x*3.,p.y*.6,1.),3)+max(0.,3.-p.y)*.12);d=max(d,p.y-14.2);r=un(r,vec2(d*.6,11.));}
 for(int i=0;i<2;i++){float S=i==0?6.5:4.3;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme*3.+float(i)*17.);vec2 q=(c+.5+(h-.5)*.4)*S;float g=ter(q);if(g<.3||q.y>23.||q.y<(-3.5)||abs(q.x)<4.4){r.x=min(r.x,S*.32);continue;}
  vec3 l=p-vec3(q.x,g,q.y);l.x-=.25*sin(l.y*.35+h.x*6.);float R=(i==0?.62:.30)*(.7+.6*h.x);float an=atan(l.z,l.x);R+=.45*R*exp(-l.y*1.1)*(1.+.6*sin(an*5.+h.y*6.));float d=length(l.xz)-R-.09*fb3(vec3(an*3.,l.y*.9,h.x*9.),3);r=un(r,vec2(d*.55,3.));
  vec3 u=l-vec3((h.y-.5)*3.,9.6+3.*h.y,(h.x-.5)*2.);if(l.y>5.)r=un(r,vec2((uovo(u,vec3(3.6,2.2,3.4))-fb3(p*1.5,3)*1.9+.7)*.5,2.));}
 if(p.y<3.&&p.z<20.){float S=1.5;vec2 c=floor(p.xz/S);vec2 h=h22(c+5.+uSeme);float g=ter((c+.5)*S);if(g>.15&&h.x>.35){vec3 l=p-vec3((c.x+.5)*S,g,(c.y+.5)*S);float a=atan(l.z,l.x)+h.y*6.;float s=2.*PI/9.;float k=mod(a+s*.5,s)-s*.5;float rr=length(l.xz);vec3 q=vec3(rr*cos(k),l.y,rr*sin(k));float y=.75*sin(min(q.x,1.1)*2.6)*(.6+.5*h.y);float w=.17*(1.-smoothstep(.1,1.05,q.x))*(.65+.35*abs(sin(q.x*34.)));r=un(r,vec2(max(max(abs(q.y-y)-.02,abs(q.z)-w),q.x-1.1)*.45,8.));}}
 {float S=3.1;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme+71.);vec2 q=(c+.5+(h-.5)*.5)*S;if(h.x>.45&&q.y<24.){r=un(r,vec2((uovo(p-vec3(q.x,ter(q)+.05,q.y),vec3(.5+.6*h.y,.4+.3*h.x,.5))-.25*fb3(p*2.,3)+.08)*.7,4.));}}
 return r;}
vec3 cielo(vec3 d){return mix(vec3(.62,.80,.62),vec3(1.25,1.22,.95),smoothstep(.0,.7,d.y+.4*fb(d.xy*5.,4)))*(.55+.6*fb(d.xy*9.+uSeme,4));}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.05;float mu=smoothstep(.15,.75,n.y+fb3(p*1.5,3)-.35);if(m<1.5){float e=fb(p.xz*2.1,4);return mix(vec3(.13,.09,.05),vec3(.10,.19,.035),smoothstep(.3,.55,e));}
 if(m<2.5){float e=fb3(p*2.6,3);return mix(vec3(.05,.13,.02),vec3(.24,.36,.05),e);}if(m<3.5){float b=fb3(p*vec3(5.,1.1,5.),4);return mix(mix(vec3(.05,.035,.025),vec3(.22,.15,.095),b),vec3(.10,.19,.03),mu*.8+.35*smoothstep(3.,0.,p.y)*b);}
 if(m<4.5){float b=fb3(p*vec3(1.1,2.8,1.1),4);lu=.25;return mix(mix(vec3(.07,.07,.065),vec3(.27,.25,.21),b),vec3(.09,.19,.03),mu*.85);}if(m<8.5)return mix(vec3(.10,.24,.03),vec3(.26,.38,.07),h21(floor(p.xz/1.5)));
 lu=.6;float s=fb(vec2(p.x*7.,p.y*.7+3.),4);return mix(vec3(.45,.60,.66),vec3(1.15,1.2,1.2),smoothstep(.25,.6,s));}
)GLSL",
// 2 GROTTA DEI CRISTALLI
R"GLSL(
#define ACQUA -1.1
#define LONTANO 60.0
#define DENTRO
const vec3 SOLE=vec3(.1,.85,-.45); const vec3 CS=vec3(.28,.34,.50)*.9; const vec3 CA=vec3(.13,.16,.27);
const vec3 NEB=vec3(.06,.10,.20); const float ND=.030;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,2.2,-7.);ta=vec3(0,1.9,10.);f=1.2;}
float roc(vec3 p){vec3 q=p;q.x+=sin(p.z*.16+uSeme)*2.5;float d=7.6-length(q.xy*vec2(.72,1.)-vec2(0,2.2));d-=fb3(p*.33+uSeme,4)*4.6-1.6;d=min(d,30.-p.z+3.*fb(p.xy*.3,3));d=min(d,p.y+2.2-fb(p.xz*.45+uSeme,4)*3.2);return d;}
vec2 mappa(vec3 p){float d=roc(p);vec2 c=floor(p.xz/1.9);
 for(int j=0;j<2;j++){float S=j==0?1.9:3.4;vec2 k=floor(p.xz/S);vec2 h=h22(k+uSeme+float(j)*13.);vec2 q=(k+.5+(h-.5)*.5)*S;if(h.x>.4){vec3 l=vec3(p.x-q.x,8.6-p.y,p.z-q.y);float L=2.2+4.2*h.y*(j==1?1.5:1.);d=smin(d,(cono(l,.32+.35*h.y*(j==1?1.6:1.),L)-.10*fb3(p*3.,2)+.05*sin(p.y*9.))*.7,.45);}
  if(h.y>.55){vec3 l=vec3(p.x-q.x,p.y+2.,p.z-q.y);d=smin(d,(cono(l,.45+.3*h.x,2.+2.2*h.x*h.y)-.08*fb3(p*3.,2))*.7,.5);}}
 vec2 r=vec2(d*.62,4.);
 float S=5.2;vec2 k=floor(p.xz/S);vec2 h=h22(k+uSeme*2.+3.);if(h.x>.30){vec2 q=(k+.5+(h-.5)*.3)*S;vec3 l=p-vec3(q.x,-1.7,q.y);if(length(l)<4.5){for(int i=0;i<5;i++){float fi=float(i);vec2 g=h22(k+fi*7.3);vec3 u=l;u.xz-=(g-.5)*1.1;u.xy=rot((g.x-.5)*1.5)*u.xy;u.yz=rot((g.y-.5)*1.2)*u.yz;float H=1.+2.3*g.x*g.y+.6*h.y;float R=.15+.17*g.y;vec2 a=abs(u.xz);float e=max(a.x*.866+a.y*.5,a.y)-R*(1.-smoothstep(H*.72,H,u.y)*.96);r=un(r,vec2(max(e,abs(u.y-H*.5)-H*.5)*.7,9.));}}else r.x=min(r.x,length(l)-4.);}
 return r;}
vec3 cielo(vec3 d){return vec3(.03,.05,.10);}
vec3 tintaC(vec3 p){float k=h21(floor(p.xz/5.2)+uSeme);return k<.4?vec3(.15,.75,1.):k<.72?vec3(.62,.28,1.):vec3(.2,1.,.62);}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.35;if(m<8.5){float b=fb3(p*vec3(1.2,3.,1.2),4);return mix(vec3(.075,.07,.085),vec3(.27,.235,.225),b)*(.75+.5*n3(p*7.));}lu=1.;return tintaC(p)*.35;}
#define LAMPADE
vec3 lampade(vec3 p,vec3 n){vec3 s=vec3(0);vec2 b=floor(p.xz/5.2);for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){vec2 k=b+vec2(i,j);vec2 h=h22(k+uSeme*2.+3.);if(h.x<=.30)continue;vec3 q=vec3((k.x+.5+(h.x-.5)*.3)*5.2,-.4,(k.y+.5+(h.y-.5)*.3)*5.2);vec3 d=q-p;float l=length(d);s+=tintaC(q)*(.35+.65*max(dot(n,d/l),0.))*2.6/(.6+l*l*.55);}return s;}
)GLSL",
// 3 IN FONDO AL MARE: barriera corallina
R"GLSL(
#define ACQUA -99.0
#define LONTANO 60.0
const vec3 SOLE=vec3(.18,.92,.10); const vec3 CS=vec3(.62,1.15,1.15)*1.7; const vec3 CA=vec3(.10,.32,.44);
const vec3 NEB=vec3(.03,.27,.42); const float ND=.042;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,2.6,-7.);ta=vec3(0,2.5,10.);f=1.2;}
float ter(vec2 p){return -1.4+smoothstep(4.,13.,abs(p.x))*3.+(fb(p*.2+uSeme,4)-.4)*3.+.05*sin(p.y*5.+3.*n2(p*.8));}
vec2 mappa(vec3 p){float g=ter(p.xz);vec2 r=vec2((p.y-g)*.65,1.);
 {float S=6.;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme);vec2 q=(c+.5+(h-.5)*.4)*S;if(h.x>.25&&abs(q.x)>3.){vec3 l=p-vec3(q.x,ter(q),q.y);r=un(r,vec2((uovo(l,vec3(1.6+h.x,1.8+2.6*h.y,1.5+h.y))-fb3(p*.9+uSeme,4)*1.9+.6)*.55,4.));}}
 for(int i=0;i<2;i++){float S=i==0?2.3:1.35;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme*2.+float(i)*41.);vec2 q=(c+.5+(h-.5)*.35)*S;float gg=ter(q);vec3 l=p-vec3(q.x,gg,q.y);if(q.y<(-4.)||h.x<.22){r.x=min(r.x,S*.4);continue;}
  if(h.y<.3){float R=(.35+.45*h.x)*S*.5;r=un(r,vec2((length(l-vec3(0,R*.5,0))-R-.05*sin(atan(l.z,l.x)*13.+6.*n3(l*4.))*.6)*.6,10.));}
  else if(h.y<.62){float d=1e3;for(int k=0;k<5;k++){vec2 o=(h22(c+float(k)*3.1)-.5);float H=(.5+1.2*h22(c+float(k)).x)*S*.55;vec3 u=l;u.xz-=o*S*.42+o*l.y*.25;float t=max(length(u.xz)-(.10+.06*o.x)*S*(.8+.25*l.y/H),abs(u.y-H*.5)-H*.5);t=max(t,-(length(u.xz)-.07*S)+min(0.,H-.4-u.y)*2.);d=min(d,t);}r=un(r,vec2(d*.6,10.));}
  else {vec3 u=l;float H=S*(.7+.6*h.x);u.xz=rot(h.x*3.)*u.xz;float an=atan(u.x,u.y-.05);float rr=length(u.xy);float ram=abs(sin(an*9.+3.*n2(u.xy*3.)))*.08*rr+.02;float d=max(max(abs(u.z+.12*sin(u.x*3.))-.035,rr-H),max(-u.y,ram-.085+.03*sin(rr*22.)));r=un(r,vec2(d*.5,10.));}}
 {float S=3.6;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme+90.);vec2 q=(c+.5+(h-.5)*.4)*S;if(h.x>.45&&abs(q.x)>4.5){float gg=ter(q);for(int k=0;k<3;k++){float fk=float(k);vec3 l=p-vec3(q.x+(fk-1.)*.45,gg,q.y+.3*sin(fk*4.));l.x+=.35*sin(l.y*.8+h.y*6.+fk);l.z+=.2*cos(l.y*.9+fk);float w=.17*(.7+.3*sin(l.y*5.+fk));r=un(r,vec2(max(max(abs(l.z)-.025,abs(l.x+.06*sin(l.y*8.))-w),l.y-5.5-3.*h.y)*.55,8.));}}}
 return r;}
vec3 cielo(vec3 d){float y=clamp(d.y*1.5+.25,0.,1.);vec3 c=mix(vec3(.02,.20,.34),vec3(.18,.68,.80),y*y);c+=vec3(.5,.8,.8)*pow(max(d.y,0.),3.)*(.6+.8*fb(d.xz/(d.y+.2)*6.,3));return c;}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.12;float ca=0.;{vec2 q=p.xz*1.3+n2(p.xz)*.8;float a=1.;for(int i=0;i<3;i++){q+=vec2(sin(q.y*1.7+a),cos(q.x*1.5+a*2.));ca+=1./max(.12,abs(sin(q.x)+cos(q.y))*3.);a*=1.7;}ca=pow(min(ca/3.,2.),1.4)*.55*max(n.y,0.);}
 vec3 c;if(m<1.5)c=mix(vec3(.42,.36,.25),vec3(.62,.54,.38),fb(p.xz*3.,4));else if(m<4.5)c=mix(mix(vec3(.10,.10,.10),vec3(.30,.26,.24),fb3(p*2.,4)),vec3(.38,.16,.26),smoothstep(.55,.7,fb3(p*1.1+9.,3)));else if(m<8.5)c=vec3(.10,.24,.07);
 else{float k=h21(floor(p.xz/2.3)+uSeme*1.7);c=k<.2?vec3(.85,.24,.20):k<.4?vec3(.88,.50,.14):k<.58?vec3(.72,.20,.52):k<.76?vec3(.46,.28,.72):vec3(.85,.74,.30);c*=.55+.7*n3(p*16.);}return c*(1.+ca*1.6);}
)GLSL",
// 4 VALLE DEI MULINI: tramonto, campi, mulini a vento, cipressi
R"GLSL(
#define ACQUA -99.0
#define LONTANO 220.0
const vec3 SOLE=vec3(.42,.20,.88); const vec3 CS=vec3(1.9,1.18,.66)*1.15; const vec3 CA=vec3(.26,.32,.48);
const vec3 NEB=vec3(.93,.60,.42); const float ND=.0085;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,4.6,-9.);ta=vec3(0,4.1,10.);f=1.35;}
float ter(vec2 p){return (fb(p*.045+uSeme,4)-.42)*9.+smoothstep(5.,16.,abs(p.x))*1.4+smoothstep(80.,190.,p.y)*(fb(p*.017+uSeme,5)-.15)*36.;}
vec2 mulino(vec3 p,vec2 q,float s,float a){vec3 l=(p-vec3(q.x,ter(q)-.2,q.y))/s;float d=max(length(l.xz)-(1.25-l.y*.13),abs(l.y-2.4)-2.6);vec2 r=vec2(d,7.);r=un(r,vec2(cono(l-vec3(0,4.9,0),1.05,1.25),3.));r=un(r,vec2(arto(l,vec3(0,4.7,0),vec3(-.2,4.75,-1.5),.10,.10),3.));
 vec3 u=l-vec3(-.2,4.75,-1.45);u.xy=rot(a)*u.xy;for(int i=0;i<4;i++){u.xy=vec2(-u.y,u.x);r=un(r,vec2(cassa(u-vec3(0,1.7,0),vec3(.05,1.7,.04)),3.));vec3 w=u-vec3(.33,1.95,0);float t=cassa(w,vec3(.30,1.35,.015));r=un(r,vec2(t,13.));}
 r=un(r,vec2(cassa(l-vec3(0,.7,-1.2),vec3(.28,.6,.12)),3.));r=un(r,vec2(cassa(l-vec3(.05,2.6,-.93),vec3(.18,.24,.1)),5.));r.x*=s*.8;return r;}
vec2 mappa(vec3 p){vec2 r=vec2((p.y-ter(p.xz)-(p.z<40.?.10*abs(sin(p.x*3.1+n2(p.xz)*2.))*smoothstep(.4,.6,n2(p.xz*.07+uSeme)):0.))*.6,1.);
 r=un(r,mulino(p,vec2(-8.5,15.),1.15,.4+uSeme));r=un(r,mulino(p,vec2(10.5,28.),1.2,1.1+uSeme));r=un(r,mulino(p,vec2(-16.,48.),1.25,.1));r=un(r,mulino(p,vec2(4.,62.),1.3,.8));
 for(int i=0;i<2;i++){float S=i==0?7.5:11.;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme*5.+float(i)*23.);vec2 q=(c+.5+(h-.5)*.4)*S;if(h.x<.45||q.y>120.||q.y<2.||abs(q.x)<3.5){r.x=min(r.x,S*.32);continue;}float al=3.+3.5*h.y;vec3 l=p-vec3(q.x,ter(q),q.y);float n=fb3(p*1.7,3);
  if(i==0){r=un(r,vec2((uovo(l-vec3(0,al*.5,0),vec3(.62,al*.58,.62))-n*.55+.2-.14*fb3(p*vec3(5.,2.,5.),3))*.6,2.));}else{r=un(r,vec2(cil(l-vec3(0,al*.2,0),.2,al*.3)*.8,3.));r=un(r,vec2((uovo(l-vec3(0,al*.62,0),vec3(al*.44,al*.32,al*.42))-n*1.4+.5)*.6,2.));}}
 {float x=p.x;float S=2.4;vec3 l=vec3(mod(x,S)-S*.5,p.y-ter(vec2((floor(x/S)+.5)*S,3.2)),p.z-3.2);r=un(r,vec2(cassa(l-vec3(0,.35,0),vec3(.07,.6,.06))*.8,3.));float gy=p.y-ter(vec2(x,3.2));r=un(r,vec2(max(max(abs(gy-.55)-.05,abs(gy-.7+.15)-.06),abs(l.z)-.03)*.6,3.));}
 return r;}
vec3 cielo(vec3 d){float y=max(d.y,0.);vec3 c=mix(vec3(1.25,.62,.30),vec3(.30,.27,.52),pow(clamp(y*2.1,0.,1.),.55));float s=max(dot(d,normalize(SOLE)),0.);c+=vec3(1.3,.55,.18)*(pow(s,7.)*.45+pow(s,60.)*.7+smoothstep(.9988,.9994,s)*4.);
 vec2 q=d.xz/(y+.09);q.y*=2.2;float n=fb(q*.36+uSeme*3.,6),n1=fb(q*.36+uSeme*3.+vec2(.05,.22),5);float a=smoothstep(.44,.72,n);c=mix(c,mix(vec3(.42,.24,.36),vec3(1.75,.80,.40),clamp(.45+(n1-n)*4.5,0.,1.)),a*smoothstep(0.,.08,y)*.9);return c;}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.04;if(m<1.5){float k=n2(p.xz*.07+uSeme);vec3 c=mix(vec3(.075,.15,.035),vec3(.38,.29,.09),smoothstep(.45,.62,k));c*=.55+.9*fb(p.xz*vec2(5.,1.7),4);float la=smoothstep(.62,.68,n2(p.xz*.09+uSeme+40.));float ri=.5+.5*sin(p.x*5.2+p.z*.7);c=mix(c,mix(vec3(.05,.08,.03),vec3(.25,.12,.36),smoothstep(.25,.7,ri)*(.6+.6*n2(p.xz*6.))),la);return c;}if(m<2.5)return mix(vec3(.025,.06,.02),vec3(.11,.17,.045),fb3(p*2.,3));if(m<3.5)return vec3(.16,.09,.05)*(.6+.8*n3(p*vec3(6,2,6)));
 if(m<5.5){lu=-1.;return vec3(2.6,1.5,.5);}if(m<7.5){vec2 b=vec2(atan(p.x,p.z)*5.,p.y*3.);return mix(vec3(.42,.36,.30),vec3(.62,.55,.46),fb3(p*2.3,4))*(.85+.15*step(.1,fract(b.y)));}return vec3(.72,.62,.50);}
)GLSL",
// 5 LA VECCHIA FONDERIA
R"GLSL(
#define ACQUA -1.55
#define LONTANO 70.0
#define DENTRO
const vec3 SOLE=vec3(-.55,.75,-.25); const vec3 CS=vec3(.50,.58,.70)*1.1; const vec3 CA=vec3(.15,.15,.18);
const vec3 NEB=vec3(.17,.125,.10); const float ND=.017;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,2.9,-8.);ta=vec3(0,3.0,10.);f=1.2;}
vec2 mappa(vec3 p){float ax=abs(p.x);vec2 r=vec2(min(9.6-ax,min(34.-p.z,11.5-p.y)),7.);r=un(r,vec2(max(p.y+1.4,2.6-ax)*.9,6.));r=un(r,vec2(p.y+2.4,4.));
 float z=mod(p.z,6.)-3.;float id=floor(p.z/6.);
 r=un(r,vec2(cassa(vec3(ax-7.8,p.y-4.,z),vec3(.10,6.5,.42)),6.));r=un(r,vec2(cassa(vec3(ax-7.8,p.y-4.,z),vec3(.38,6.5,.07)),6.));
 {vec3 l=vec3(p.x,p.y-9.6,z);float u=mod(p.x,1.6)-.8;float d=min(cassa(l,vec3(8.,.13,.13)),cassa(l+vec3(0,-1.2,0),vec3(8.,.10,.10)));vec3 k=vec3(abs(u),l.y-.6,l.z);d=min(d,arto(k,vec3(0,-.6,0),vec3(.8,.6,0),.06,.06));r=un(r,vec2(d,6.));}
 for(int i=0;i<4;i++){float fi=float(i);float y=2.2+fi*1.55+.4*h11(fi+uSeme);float R=.20+.14*h11(fi*3.+uSeme);float x=9.1-R-.22*fi*.4;float d=length(vec2(ax-x,p.y-y))-R;float a=mod(p.z+fi*1.3,3.2)-1.6;d=min(d,max(length(vec2(ax-x,p.y-y))-R*1.28,abs(a)-.09));r=un(r,vec2(d*.9,fi==1.?15.:6.));}
 {float zz=mod(p.z+3.,12.)-6.;vec3 l=vec3(ax-7.1,p.y+.2,zz);float d=cil(l,1.35,2.1);d=min(d,length(l-vec3(0,2.1,0))-1.3);d=min(d,max(abs(length(l.xz)-1.38)-.06,abs(abs(l.y)-1.)-.1));d=min(d,cil(l-vec3(0,5.,0),.34,3.4));r=un(r,vec2(d*.9,16.));r=un(r,vec2(cassa(l-vec3(-1.28,-.2,0),vec3(.12,.42,.5)),5.));
  vec3 g=vec3(ax-5.55,p.y-1.15,zz);r=un(r,vec2(max(abs(length(g.yz)-.3)-.05,abs(g.x)-.05),15.));}
 {vec3 l=p-vec3(0,4.3,31.5);float a=atan(l.y,l.x),rr=length(l.xy);float d=max(rr-3.1-.22*smoothstep(-.3,.3,sin(a*22.)),abs(l.z)-.35);d=max(d,-(max(rr-2.4,-(rr-.8))+0.)*1.+-max(0.,.0));float raz=abs(mod(a,PI/3.)-PI/6.)*rr;d=max(max(rr-3.1-.22*smoothstep(-.3,.3,sin(a*22.)),abs(l.z)-.35),min(min(2.45-rr,rr-.75),raz-.22));r=un(r,vec2(d*.6,16.));vec3 l2=p-vec3(4.6,7.1,31.9);float a2=atan(l2.y,l2.x);float r2=length(l2.xy);r=un(r,vec2(max(max(r2-1.8-.2*smoothstep(-.3,.3,sin(a2*14.)),abs(l2.z)-.3),.5-r2)*.6,15.));}
 {float zz=mod(p.z,9.)-4.5;vec3 l=vec3(p.x-2.5*sin(floor(p.z/9.)*2.+uSeme),p.y,zz);float c=max(length(l.xz)-.05,6.2-p.y);r=un(r,vec2(c,6.));r=un(r,vec2(max(length(l-vec3(0,5.8,0))-.62,-(p.y-5.75)),16.));r=un(r,vec2(length(l-vec3(0,5.75,0))-.2,5.));}
 return r;}
vec3 cielo(vec3 d){return vec3(.05,.04,.04);}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.45;float ru=smoothstep(.42,.68,fb3(p*1.3+uSeme,4));float gr=fb3(p*5.,3);vec3 rug=mix(vec3(.15,.075,.045),vec3(.30,.15,.075),gr);if(m<5.5&&m>4.5){lu=-1.;return p.y>5.?vec3(3.2,2.3,1.3):vec3(4.2,1.35,.25)*(.6+.8*fb(p.yz*4.,3));}
 if(m<4.5)return vec3(.05,.05,.055);if(m<6.5)return mix(vec3(.15,.155,.165)*(.7+.6*gr),rug,ru*.8);if(m<7.5){vec2 u=abs(n.x)>.5?p.zy:abs(n.z)>.5?p.xy:p.xz;u*=vec2(1.3,2.8);u.x+=.5*mod(floor(u.y),2.);vec2 f=fract(u);float b=smoothstep(0.,.07,f.x)*smoothstep(0.,.11,f.y);lu=.1;float fi=smoothstep(.45,.75,fb3(p*.7,3));
  float fin=step(abs(mod(p.z,6.))-0.,99.)*step(5.6,p.y)*step(p.y,8.9)*step(1.2,mod(p.z,6.))*step(mod(p.z,6.),4.8)*step(.5,abs(n.x));if(fin>.5){float t=step(.08,mod(p.z-1.2,.9))*step(.08,mod(p.y-5.6,.82));lu=-1.;return mix(vec3(.04),vec3(.75,.95,1.15)*(.35+.6*h21(floor(vec2((p.z-1.2)/.9,(p.y-5.6)/.82))+uSeme)),t);}
  return mix(vec3(.12,.11,.10),mix(vec3(.19,.10,.08),vec3(.29,.185,.145),h21(floor(u))),b)*(1.-.55*fi);}
 if(m<15.5)return mix(vec3(.52,.27,.12),vec3(.16,.30,.24),ru*.7);return mix(vec3(.11,.115,.13),rug,ru*.55);}
#define LAMPADE
vec3 lampade(vec3 p,vec3 n){vec3 s=vec3(0);float k=floor((p.z+3.)/12.);for(int i=-1;i<2;i++){for(int j=0;j<2;j++){vec3 q=vec3(j==0?5.3:-5.3,.0,(k+float(i)+.5)*12.-3.);vec3 d=q-p;float l=length(d);s+=vec3(1.,.44,.15)*(.25+.75*max(dot(n,d/l),0.))*4.6/(1.+l*l*.42);}}
 float z=floor(p.z/9.);for(int i=-1;i<2;i++){float g=z+float(i);vec3 d=vec3(2.5*sin(g*2.+uSeme),5.3,(g+.5)*9.)-p;float l=length(d);s+=vec3(1.,.84,.64)*(.2+.8*max(dot(n,d/l),0.))*4.2/(1.+l*l*.34);}return s;}
)GLSL",
// 6 LE ISOLE NEL CIELO
R"GLSL(
#define ACQUA -99.0
#define LONTANO 170.0
const vec3 SOLE=vec3(-.45,.62,.30); const vec3 CS=vec3(1.75,1.6,1.35)*1.35; const vec3 CA=vec3(.24,.36,.60);
const vec3 NEB=vec3(.50,.68,.92); const float ND=.0055;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,5.,-10.);ta=vec3(0,4.6,10.);f=1.25;}
vec2 isola(vec3 p,vec3 c,float R,float s){vec3 l=p-c;float b=length(l)-R*2.6;if(b>1.)return vec2(b,4.);float rr=length(l.xz);float bordo=R*(.85+.45*fb(normalize(l.xz+1e-3)*1.6+s*7.,3)+.1*n2(l.xz*.9));float top=.35*fb(l.xz*.35+s,3)*R*.4;float pro=R*(1.75*pow(max(0.,1.-rr/bordo),.62))+.25;float n=fb3(p*.65+s,4);
 float d=max(l.y-top,max(-(l.y+pro*(.75+.5*n)),rr-bordo-n*.8+.3));vec2 r=vec2(d*.45,l.y>top-.45-.5*n?1.:4.);
 {vec3 u=l-vec3(R*.35,top+.02,-R*.1);float al=R*.62;r=un(r,vec2(arto(u,vec3(0,-.4,0),vec3(.2,al*.55,0),.10*al*.5,.06*al*.5)*.8,3.));r=un(r,vec2((uovo(u-vec3(.2,al*.85,0),vec3(al*.5,al*.38,al*.48))-fb3(p*1.5,3)*1.2+.45)*.55,2.));u=l-vec3(-R*.42,top,R*.12);al=R*.75;r=un(r,vec2((cono(u-vec3(0,.3,0),al*.24,al*1.2)+.16*sin(u.y*6.)-fb3(p*2.,3)*.35+.12)*.55,2.));}
 return r;}
vec2 mappa(vec3 p){vec2 r=vec2(1e3,1.);
 r=un(r,isola(p,vec3(-9.5,3.4,9.),3.9,uSeme));r=un(r,isola(p,vec3(9.8,5.6,13.),4.3,uSeme+3.));r=un(r,isola(p,vec3(-3.5,9.2,30.),5.,uSeme+5.));r=un(r,isola(p,vec3(16.,11.5,44.),6.,uSeme+8.));r=un(r,isola(p,vec3(-22.,8.,46.),7.,uSeme+11.));r=un(r,isola(p,vec3(5.,3.,56.),7.5,uSeme+13.));
 {float x=-9.5+2.9;vec3 l=p-vec3(-7.2,3.4,6.2);r=un(r,vec2(max(length(vec2(l.x,l.z+.05*l.y*l.y*.02))-(.30-.022*l.y)-.12*fb3(vec3(p.x*4.,p.y*.8,p.z*4.),3),l.y-.1)*.6,11.));}
 float cl=p.y+4.6-6.4*fb(p.xz*.085+uSeme,4)-1.9*fb3(p*.42,4);r=un(r,vec2(cl*.55,14.));return r;}
vec3 cielo(vec3 d){float y=max(d.y,0.);vec3 c=mix(vec3(.78,.88,.98),vec3(.14,.36,.76),pow(clamp(y*1.6,0.,1.),.6));float s=max(dot(d,normalize(SOLE)),0.);c+=vec3(1.,.8,.5)*(pow(s,12.)*.25+pow(s,400.)*3.);vec2 q=d.xz/(y+.15);float n=fb(q*.7+uSeme*5.,6),n1=fb(q*.7+uSeme*5.+vec2(-.1,.1),5);return mix(c,mix(vec3(.68,.76,.90),vec3(1.2),clamp(.6+(n-n1)*4.,0.,1.)),smoothstep(.5,.8,n)*.85);}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.05;if(m<1.5)return mix(vec3(.10,.20,.03),vec3(.32,.40,.09),fb(p.xz*2.,4))*(.6+.6*smoothstep(.2,.8,n.y));if(m<2.5)return mix(vec3(.05,.13,.03),vec3(.24,.36,.08),fb3(p*2.3,3));if(m<3.5)return vec3(.18,.12,.07);if(m<4.5){float b=fb3(p*vec3(1.,2.6,1.),4);return mix(vec3(.13,.10,.085),vec3(.42,.34,.27),b);}if(m<11.5){lu=.5;return vec3(.85,.95,1.05);}return mix(vec3(.50,.58,.74),vec3(.95,.96,1.),smoothstep(-3.4,-.6,p.y+1.2*fb3(p*.6,3)));}
)GLSL",
// 7 IL GIARDINO DI NOTTE: funghi luminosi, luna
R"GLSL(
#define ACQUA -0.25
#define LONTANO 90.0
const vec3 SOLE=vec3(-.35,.62,.50); const vec3 CS=vec3(.34,.46,.74)*1.25; const vec3 CA=vec3(.075,.11,.21);
const vec3 NEB=vec3(.05,.10,.20); const float ND=.021;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,2.7,-8.);ta=vec3(0,3.4,10.);f=1.25;}
float ter(vec2 p){return -.9+smoothstep(1.5,7.,abs(p.x+2.4*sin(p.y*.16+uSeme)))*1.8+(fb(p*.28+uSeme,4)-.4)*1.5+smoothstep(30.,75.,p.y)*fb(p*.05,4)*9.;}
vec2 mappa(vec3 p){vec2 r=vec2((p.y-ter(p.xz)-.05*n2(p.xz*9.))*.65,1.);
 for(int i=0;i<2;i++){float S=i==0?6.8:2.5;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme*2.+float(i)*37.);vec2 q=(c+.5+(h-.5)*.35)*S;float g=ter(q);if(h.x<(i==0?.30:.5)||q.y<(-1.5)||g<-.2||q.y>50.||(i==0&&abs(q.x)<3.5)){r.x=min(r.x,S*.34);continue;}float al=(i==0?2.6+3.6*h.y:.5+.7*h.y);vec3 l=p-vec3(q.x,g,q.y);l.x-=.18*al*sin(l.y/al*2.+h.x*6.);float R=al*(.36+.2*h.x);
  float st=length(l.xz)-al*(.075+.05*smoothstep(al*.4,0.,l.y));st=max(st,l.y-al);r=un(r,vec2(st*.7,12.));vec3 u=l-vec3(0,al*.86,0);float ca=max(uovo(u,vec3(R,R*.74,R)),-uovo(u+vec3(0,R*.16,0),vec3(R*.96,R*.42,R*.96)));ca=max(ca,-u.y-.03*al);r=un(r,vec2(ca*.65,i==0?17.:18.));}
 {float S=8.5;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme+61.);vec2 q=(c+.5+(h-.5)*.4)*S;if(h.x>.35&&q.y>10.&&q.y<55.){vec3 l=p-vec3(q.x,ter(q),q.y);l.x-=.5*sin(l.y*.4+h.y*6.);float d=length(l.xz)-.42-.35*exp(-l.y)-.12*fb3(p*vec3(3,.8,3),3);d=min(d,arto(l,vec3(0,4.,0),vec3(2.4*(h.x-.5)*3.,7.,.5),.2,.05));d=min(d,arto(l,vec3(0,5.,0),vec3(-2.*(h.y),8.,-.6),.18,.05));d=max(d,l.y-9.);r=un(r,vec2(d*.6,3.));r=un(r,vec2((uovo(l-vec3(0,8.3,0),vec3(3.,1.8,2.8))-fb3(p*1.4,3)*1.8+.5)*.5,2.));}}
 if(p.y<1.8&&p.z<16.){float S=.38;vec2 c=floor(p.xz/S);vec2 h=h22(c+1.);float g=ter(p.xz);if(g>-.2){vec3 l=vec3(p.x-(c.x+.5+(h.x-.5)*.6)*S,p.y-g,p.z-(c.y+.5+(h.y-.5)*.6)*S);l.x+=.35*l.y*l.y*(h.x-.5)*3.;r=un(r,vec2(arto(l,vec3(0,-.1,0),vec3(0,.25+.45*h.y,0),.035,.004)*.6,8.));}}
 return r;}
vec3 cielo(vec3 d){float y=max(d.y,0.);vec3 c=mix(vec3(.10,.19,.34),vec3(.010,.018,.055),pow(clamp(y*1.6,0.,1.),.6));vec3 lu=normalize(vec3(.30,.44,.80));float s=dot(d,lu);float disco=smoothstep(.9978,.9982,s);vec2 q=(d.xy-lu.xy)*22.;c+=vec3(.95,.95,.86)*disco*(.72+.4*fb(q+3.,4));c+=vec3(.30,.42,.62)*(pow(max(s,0.),30.)*.55+pow(max(s,0.),400.)*.5);
 vec2 g=d.xy/max(.2,d.z)*90.;vec2 k=floor(g);float st=h21(k);vec2 f=fract(g)-.5;c+=vec3(.8,.9,1.)*smoothstep(.985,1.,st)*smoothstep(.22,.0,length(f))*1.3*(1.-disco);float n=fb(d.xz/(y+.2)*.8+uSeme,5);return mix(c,vec3(.12,.17,.28),smoothstep(.5,.85,n)*.6);}
vec3 colF(vec2 q){float k=h21(q+uSeme*3.);return k<.34?vec3(.10,.75,1.):k<.62?vec3(1.,.36,.62):k<.82?vec3(.35,1.,.50):vec3(.68,.40,1.);}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.08;if(m<1.5)return mix(vec3(.05,.07,.03),vec3(.09,.14,.05),fb(p.xz*2.,4));if(m<2.5)return vec3(.05,.10,.06)*(.5+fb3(p*2.,3));if(m<3.5)return vec3(.10,.075,.06)*(.5+n3(p*vec3(6,1.5,6)));if(m<8.5)return vec3(.07,.15,.06);if(m<12.5){return vec3(.42,.40,.36)*(.8+.3*sin(atan(p.x,p.z)*20.));}
 float S=m<17.5?6.8:2.5;vec2 c=floor(p.xz/S);vec3 k=colF(c);lu=-1.;float mac=smoothstep(.55,.62,n3(p*(m<17.5?1.7:7.)+c.xyx));if(n.y<-.2)return k*1.15*(.7+.3*sin(atan(p.x-(c.x+.5)*S,p.z-(c.y+.5)*S)*40.));return mix(k*.17,k*1.1,mac)*(.5+.6*max(n.y,0.));}
#define LAMPADE
vec3 lampade(vec3 p,vec3 n){vec3 s=vec3(0);vec2 b=floor(p.xz/6.8);for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){vec2 k=b+vec2(i,j);vec2 h=h22(k+uSeme*2.);vec2 q=(k+.5+(h-.5)*.35)*6.8;if(h.x<.30||abs(q.x)<3.5||q.y<-1.5||q.y>50.)continue;float g=ter(q);if(g<-.2)continue;vec3 d=vec3(q.x,g+(2.6+3.6*h.y)*.7,q.y)-p;float l=length(d);s+=colF(k)*(.3+.7*max(dot(n,d/l),0.))*2.6/(.8+l*l*.35);}return s;}
)GLSL",
// 8 LA VALLE DI GHIACCIO: aurora, montagne, lago gelato
R"GLSL(
#define ACQUA 0.0
#define GELO
#define LONTANO 200.0
const vec3 SOLE=vec3(-.6,.36,.32); const vec3 CS=vec3(.80,.90,1.15)*1.15; const vec3 CA=vec3(.20,.32,.46);
const vec3 NEB=vec3(.26,.44,.58); const float ND=.0065;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,3.2,-9.);ta=vec3(0,4.4,10.);f=1.25;}
float ter(vec2 p){float r=max(smoothstep(6.,17.,abs(p.x+2.*sin(p.y*.08+uSeme))-p.y*.05),smoothstep(42.,70.,p.y));return -1.+r*2.4+(fb(p*.16+uSeme,4)-.4)*2.*r+smoothstep(40.,125.,p.y)*cresta(p*.022+uSeme,6)*46.+smoothstep(12.,30.,abs(p.x))*cresta(p*.05+uSeme,4)*7.;}
vec2 mappa(vec3 p){vec2 r=vec2((p.y-ter(p.xz))*.5,1.);
 for(int i=0;i<2;i++){float S=i==0?5.5:3.4;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme*2.+float(i)*19.);vec2 q=(c+.5+(h-.5)*.4)*S;float g=ter(q);if(g<.3||q.y>75.||h.x<.3||q.y<0.){r.x=min(r.x,S*.34);continue;}vec3 l=p-vec3(q.x,g,q.y);
  if(i==0){float al=3.+4.*h.y;float y=l.y/al;float f=cono(l-vec3(0,al*.08,0),al*.25,al*1.1)+.24*sin(l.y*4.6)*(1.-y)-fb3(l*2.+c.xyx,3)*.45+.12;r=un(r,vec2(f*.55,2.));r=un(r,vec2(cil(l,.16,al*.2)*.8,3.));}
  else if(h.y>.55&&q.y<30.){float d=1e3;for(int k=0;k<3;k++){vec2 o=h22(c+float(k)*5.);vec3 u=l;u.xz-=(o-.5)*1.1;u.xy=rot((o.x-.5)*.9)*u.xy;float H=1.2+2.6*o.y;vec2 a=abs(u.xz);d=min(d,max(max(a.x*.866+a.y*.5,a.y)-.34*(1.-u.y/H),-u.y-1.));}r=un(r,vec2(d*.7,9.));}}
 return r;}
vec3 cielo(vec3 d){float y=max(d.y,0.);vec3 c=mix(vec3(.22,.42,.55),vec3(.018,.045,.13),pow(clamp(y*1.7,0.,1.),.6));vec2 g=d.xy/max(.2,d.z)*85.;c+=vec3(.9)*smoothstep(.985,1.,h21(floor(g)))*smoothstep(.22,0.,length(fract(g)-.5));
 for(int i=0;i<3;i++){float fi=float(i);float x=d.x/(d.z+.4)*2.2+fi*1.7+uSeme;float b=.24+.11*fi+.10*sin(x*1.3+fi)+.06*n2(vec2(x*2.5,fi));float t=(d.y-b)/(.30+.08*fi);float r=n2(vec2(x*16.,fi))*.6+.5*n2(vec2(x*42.,fi));float a=smoothstep(0.,.05,t)*exp(-max(t,0.)*3.2)*(.35+r);c+=mix(vec3(.10,1.,.52),vec3(.55,.22,1.),clamp(t*1.3,0.,1.))*a*(.95-.22*fi);}return c;}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.25;float ne=smoothstep(.42,.72,n.y+.35*fb3(p*1.1,3)-.12);if(m<1.5){vec3 ro=mix(vec3(.10,.115,.15),vec3(.27,.29,.34),fb3(p*vec3(.7,1.7,.7),4));return mix(ro,vec3(.82,.88,.97),ne);}if(m<2.5)return mix(vec3(.035,.085,.075),vec3(.78,.86,.95),smoothstep(.25,.65,n.y+.3*n3(p*5.)));if(m<3.5)return vec3(.12,.085,.07);lu=1.;return vec3(.30,.62,.85);}
)GLSL",
// 9 IL CASTELLO: la grande sala
R"GLSL(
#define ACQUA -1.6
#define LONTANO 80.0
#define DENTRO
const vec3 SOLE=vec3(-.72,.62,-.12); const vec3 CS=vec3(.50,.56,.78)*1.2; const vec3 CA=vec3(.14,.13,.18);
const vec3 NEB=vec3(.17,.12,.13); const float ND=.017;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,3.2,-9.);ta=vec3(0,4.3,10.);f=1.15;}
float arco(vec2 p,float w,float h){p.x=abs(p.x);float a=length(p-vec2(-w*.6,h))-w*1.6;return p.y<h?p.x-w:a;}
vec2 mappa(vec3 p){float ax=abs(p.x);float z=mod(p.z,7.)-3.5;vec2 r=vec2(p.y+1.55,20.);
 float par=9.6-ax;{float f=max(arco(vec2(z,p.y-3.2),.95,2.6),-(p.y-2.4));par=max(par,0.)>.9?par:max(par,-max(f,par-.55));r=un(r,vec2(par,7.));r=un(r,vec2(max(10.05-ax,-99.),21.));}
 {float vo=arco(vec2(p.x,p.y-5.4),6.2,2.4);r=un(r,vec2(max(-vo,-(abs(z)-.0)*0.-vo)*.7,7.));float co=max(abs(arco(vec2(p.x,p.y-5.4),6.0,2.4))-.28,abs(z)-.34);r=un(r,vec2(max(co,4.9-p.y)*.7,22.));}
 {vec3 l=vec3(ax-5.7,p.y,z);float an=atan(l.z,l.x);float d=cil(l-vec3(0,2.,0),.52+.05*cos(an*8.),4.2);d=min(d,cassa(l-vec3(0,-1.2,0),vec3(.85,.35,.85))-.05);d=min(d,cil(l-vec3(0,-.72,0),.74,.13)-.05);d=min(d,cil(l-vec3(0,5.6,0),.72+.12*(l.y-5.6),.32)-.04);d=min(d,cassa(l-vec3(0,6.05,0),vec3(.88,.14,.88)));r=un(r,vec2(d*.85,22.));
  vec3 t=vec3(ax-5.0,p.y-2.7,z);r=un(r,vec2(arto(t,vec3(.2,-.35,0),vec3(-.08,.05,0),.05,.10),6.));r=un(r,vec2(uovo(t-vec3(-.12,.34,0),vec3(.10,.26,.10))-.05*n3(p*9.),5.));}
 {vec3 l=vec3(ax-8.95,p.y-4.7,mod(p.z+3.5,7.)-3.5);float d=cassa(l+vec3(0,.12*sin(l.z*4.),0),vec3(.03+.03*sin(l.z*9.),1.9,.72));d=max(d,-(l.y+1.9-.5*abs(l.z)/.72));r=un(r,vec2(d*.7,13.));}
 r=un(r,vec2(36.-p.z,7.));{vec3 l=p-vec3(0,0,35.6);r=un(r,vec2(max(length(vec2(p.x,p.y-6.2))-2.35,abs(l.z)-.2),23.));r=un(r,vec2(max(abs(length(vec2(p.x,p.y-6.2))-2.45)-.2,abs(l.z)-.35),22.));
  r=un(r,vec2(cassa(l-vec3(0,-1.3,-1.),vec3(3.4,.3,2.)),22.));r=un(r,vec2(cassa(l-vec3(0,-.8,-.7),vec3(2.4,.3,1.3)),22.));r=un(r,vec2(cassa(l-vec3(0,.2,-.6),vec3(.8,.8,.5))-.05,16.));r=un(r,vec2(max(arco(vec2(l.x,l.y-1.),.8,1.6),abs(l.z+.2)-.15),16.));}
 {float zz=mod(p.z+3.5,14.)-7.;vec3 l=vec3(p.x,p.y-6.4,zz);r=un(r,vec2(max(abs(length(l.xz)-1.5)-.07,abs(l.y)-.07),6.));r=un(r,vec2(max(length(l.xz)-.04,-l.y),6.));float a=atan(l.z,l.x);float s=PI/4.;float k=mod(a,s)-s*.5;float rr=length(l.xz);vec3 q=vec3(rr*cos(k)-1.5,l.y,rr*sin(k));r=un(r,vec2(cil(q-vec3(0,.2,0),.06,.16),13.));r=un(r,vec2(uovo(q-vec3(0,.48,0),vec3(.05,.13,.05)),5.));}
 return r;}
vec3 cielo(vec3 d){return vec3(.05,.05,.08);}
vec3 vetro(vec2 u){vec2 c=floor(u*5.);float k=h21(c+uSeme);vec3 v=k<.25?vec3(.9,.15,.12):k<.5?vec3(.12,.30,.95):k<.75?vec3(.98,.68,.15):vec3(.12,.72,.38);vec2 f=fract(u*5.);float b=step(.07,f.x)*step(.07,f.y);return v*b*(.6+.8*n2(u*9.));}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.16;float gr=fb3(p*3.,4);if(m<5.5&&m>4.5){lu=-1.;return vec3(4.4,2.1,.55);}if(m<6.5)return vec3(.09,.085,.08);if(m<7.5||m>21.5&&m<22.5){vec2 u=abs(n.x)>.55?p.zy:abs(n.z)>.55?p.xy:p.xz;if(m>20.)u=vec2(atan(n.x,n.z)*2.,p.y);u*=vec2(.85,1.5);u.x+=.5*mod(floor(u.y),2.);vec2 f=fract(u);float b=smoothstep(0.,.045,f.x)*smoothstep(0.,.07,f.y);vec3 c=mix(vec3(.21,.195,.19),vec3(.38,.35,.32),h21(floor(u))*.6+gr*.5);return c*mix(.45,1.,b)*(m>20.?1.12:.9);}
 if(m<13.5){return p.y>6.?vec3(.8,.75,.6):mix(vec3(.36,.035,.04),vec3(.75,.52,.14),smoothstep(.55,.6,abs(mod(p.z+3.5,7.)-3.5))+smoothstep(.34,.30,length(vec2(mod(p.z+3.5,7.)-3.5,p.y-5.1)))*step(.2,length(vec2(mod(p.z+3.5,7.)-3.5,p.y-5.1))));}
 if(m<16.5)return vec3(.50,.36,.12);if(m<20.5){lu=.6;vec2 g=floor(p.xz*.55);float s=mod(g.x+g.y,2.);vec3 c=mix(vec3(.10,.095,.10),vec3(.34,.31,.29),s)*(.75+.5*gr);if(abs(p.x)<1.9){lu=.05;c=mix(vec3(.34,.03,.035),vec3(.66,.44,.12),step(1.6,abs(p.x)));c*=.8+.4*n2(p.xz*30.);}return c;}
 if(m<21.5){lu=-1.;return vetro(vec2(p.z,p.y)*.9)*1.3;}lu=-1.;float a=atan(p.y-6.2,p.x),rr=length(vec2(p.x,p.y-6.2));return vetro(vec2(floor(a*12./6.2832)/5.+.1,floor(rr*2.2)/5.+.1))*2.*smoothstep(.02,.05,abs(fract(a*12./6.2832)-.5)*-1.+.5)*smoothstep(.0,.08,fract(rr*2.2));}
#define LAMPADE
vec3 lampade(vec3 p,vec3 n){vec3 s=vec3(0);float k=floor(p.z/7.);for(int i=-1;i<2;i++)for(int j=0;j<2;j++){vec3 q=vec3(j==0?4.7:-4.7,3.15,(k+float(i)+.5)*7.);vec3 d=q-p;float l=length(d);s+=vec3(1.,.50,.16)*(.2+.8*max(dot(n,d/l),0.))*5.5/(.8+l*l*.36);}
 float z=floor((p.z+3.5)/14.);vec3 d=vec3(0,6.6,(z+.5)*14.-3.5)-p;float l=length(d);s+=vec3(1.,.62,.28)*(.2+.8*max(dot(n,d/l),0.))*7./(1.+l*l*.22);
 if(p.y<-1.3){float x=mod(p.z,7.)-3.5;s+=vetro(vec2(x,p.x*.5+3.)*.6)*.35*smoothstep(1.5,.5,abs(x))*smoothstep(-6.,2.,p.x)*smoothstep(6.,3.,p.x);}return s;}
)GLSL",
// ---- CITTA': grattacieli al tramonto con le gru ----
R"GLSL(
#define ACQUA -99.0
#define LONTANO 260.0
const vec3 SOLE=vec3(-.55,.30,.62); const vec3 CS=vec3(1.9,1.30,.82)*1.15; const vec3 CA=vec3(.26,.34,.50);
const vec3 NEB=vec3(.80,.58,.48); const float ND=.0048;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,24.,-14.);ta=vec3(0,20.5,20.);f=1.25;}
vec3 cas_(vec2 c){vec2 h=h22(c+uSeme*3.);float lon=smoothstep(2.,9.,c.y);return vec3(6.+17.*h.x*h.x+lon*14.*h.y,.62+.30*h.y,h.x);}
vec2 gru(vec3 p,vec3 b,float al,float a){vec3 l=p-b;float s=.75;vec3 m=l;m.y=mod(l.y,1.5)-.75;float d=max(max(abs(l.x),abs(l.z))-s*.5,l.y-al);float k=max(-(max(abs(l.x),abs(l.z))-s*.5+.13),0.);
 float vu=min(abs(abs(m.x)-abs(m.y)*.5),abs(abs(m.z)-abs(m.y)*.5));d=max(d,-max(min(abs(l.x)-s*.5+.12,99.),-vu+.10)+-.0*k);vec3 q=l-vec3(0,al,0);q.xz=rot(a)*q.xz;float j=cassa(q-vec3(5.5,.6,0),vec3(10.,.42,.34));float w=abs(mod(q.x,1.4)-.7)-.62;j=max(j,-max(abs(q.y-.6)-.28,w));
 float o=min(cassa(q-vec3(-3.4,.1,0),vec3(1.,.8,.55)),cassa(q-vec3(.1,-.4,.7),vec3(.55,.65,.5)));o=min(o,arto(q,vec3(0,3.,0),vec3(14.,1.,0),.06,.06));o=min(o,arto(q,vec3(0,3.,0),vec3(-4.,1.,0),.06,.06));o=min(o,arto(q,vec3(0,.6,0),vec3(0,3.,0),.18,.1));o=min(o,arto(q,vec3(9.,.4,0),vec3(9.,-5.,0),.04,.04));o=min(o,cassa(q-vec3(9.,-5.4,0),vec3(1.3,.14,.2)));return vec2(min(min(d,j),o)*.8,6.);}
vec2 mappa(vec3 p){vec2 r=vec2(p.y,1.);float S=10.;vec2 b=floor(p.xz/S);for(int j=0;j<2;j++)for(int i=0;i<2;i++){vec2 c=b+vec2(i,j)-step(fract(p.xz/S),vec2(.5));vec3 h=cas_(c);if(c.y<0.)h.x=min(h.x,9.);vec3 l=p-vec3((c.x+.5)*S,0,(c.y+.5)*S);float w=S*.40*h.y;float d=cassa(l-vec3(0,h.x*.5,0),vec3(w,h.x*.5,w*.9));
  if(h.z>.45){d=min(d,cassa(l-vec3(0,h.x+1.6,0),vec3(w*.68,1.8,w*.6)));if(h.z>.7)d=min(d,arto(l,vec3(0,h.x+3.,0),vec3(0,h.x+8.,0),.16,.03));}else{d=min(d,cassa(l-vec3(w*.4,h.x+.4,0),vec3(.8,.5,.7)));d=min(d,cil(l-vec3(-w*.4,h.x+.9,.4),.7,.9));d=min(d,max(cassa(l-vec3(0,h.x+.2,0),vec3(w+.1,.3,w*.9+.1)),-cassa(l-vec3(0,h.x+.4,0),vec3(w-.15,.6,w*.9-.15))));}r=un(r,vec2(d,7.));}
 r=un(r,gru(p,vec3(-17.,8.,26.),19.,.35));r=un(r,gru(p,vec3(19.,6.,44.),27.,2.7));r.x=min(r.x,4.);return r;}
vec3 cielo(vec3 d){float y=max(d.y,0.);vec3 c=mix(vec3(1.15,.72,.46),vec3(.26,.38,.66),pow(clamp(y*1.9,0.,1.),.6));float s=max(dot(d,normalize(SOLE)),0.);c+=vec3(1.2,.62,.26)*(pow(s,8.)*.4+pow(s,90.)*.8);vec2 q=d.xz/(y+.12);q.y*=1.7;float n=fb(q*.42+uSeme*3.,6),n1=fb(q*.42+uSeme*3.+vec2(-.12,.16),5);float a=smoothstep(.42,.70,n);return mix(c,mix(vec3(.52,.40,.46),vec3(1.65,1.05,.70),clamp(.5+(n1-n)*4.,0.,1.)),a*smoothstep(0.,.1,y)*.85);}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.05;if(m<1.5)return vec3(.10,.10,.11);if(m<6.5){lu=.3;return vec3(.72,.42,.08)*(.6+.6*fb3(p*2.,3));}
 vec2 c=floor(p.xz/10.);vec3 h=cas_(c);vec3 b=h.z<.25?vec3(.42,.24,.17):h.z<.5?vec3(.50,.45,.38):h.z<.75?vec3(.30,.34,.40):vec3(.40,.38,.40);b*=.75+.4*fb3(p*vec3(1.2,.35,1.2),4);if(abs(n.y)>.5)return b*.6;float x=abs(n.x)>.5?p.z:p.x;vec2 g=vec2(x*1.05,p.y*.78);vec2 k=floor(g),f=fract(g);float fi=step(.20,f.x)*step(f.x,.80)*step(.24,f.y)*step(f.y,.84);if(h.z>=.5&&h.z<.75)fi=step(.10,f.y)*step(f.y,.86)*step(.06,f.x);if(fi>.5){float a=h21(k+c*7.);if(a>.80){lu=-1.;return vec3(1.9,1.15,.48)*(.55+.6*h21(k+3.));}lu=.9;return vec3(.05,.075,.11);}return b;}
)GLSL",
// ---- CIMITERO: lapidi, alberi spogli e cappella sotto la luna ----
R"GLSL(
#define ACQUA -99.0
#define LONTANO 120.0
const vec3 SOLE=vec3(.38,.52,.60); const vec3 CS=vec3(.46,.58,.86)*1.35; const vec3 CA=vec3(.085,.11,.19);
const vec3 NEB=vec3(.13,.18,.28); const float ND=.020;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,3.0,-8.);ta=vec3(0,3.7,10.);f=1.25;}
float ter(vec2 p){return (fb(p*.12+uSeme,4)-.45)*2.2+smoothstep(4.,14.,abs(p.x))*1.1+smoothstep(26.,80.,p.y)*(fb(p*.035+uSeme,4)-.05)*13.;}
float albero(vec3 l,float al,float h){l.x-=.18*sin(l.y*.6+h*7.);float d=arto(l,vec3(0,-.4,0),vec3(.05,al*.42,0),.34,.24);d=min(d,arto(l,vec3(.05,al*.42,0),vec3(.05,al*.92,0),.24,.05));for(int i=0;i<6;i++){float a=float(i)*2.4+h*9.,y=al*(.34+.10*float(i));vec3 a0=vec3(.05,y,0),b0=vec3(cos(a)*al*.26,y+al*.20,sin(a)*al*.22);d=min(d,arto(l,a0,b0,.12,.06));vec3 c0=b0+vec3(cos(a+.9)*al*.13,al*.13,sin(a+.9)*al*.1);d=min(d,arto(l,b0,c0,.06,.015));d=min(d,arto(l,b0,b0+vec3(cos(a-1.)*al*.15,al*.05,sin(a-1.)*al*.1),.05,.012));}return d-.03*n3(l*vec3(7,2,7));}
vec2 mappa(vec3 p){float g0=ter(p.xz);vec2 r=vec2((p.y-g0-.06*n2(p.xz*8.))*.6,1.);
 {float S=3.4;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme*2.);vec2 q=(c+.5+(h-.5)*.45)*S;if(q.y>1.5&&q.y<46.&&h.x>.22&&abs(q.x)>1.6){vec3 l=p-vec3(q.x,ter(q)-.1,q.y);l.xy=rot((h.y-.5)*.34)*l.xy;float al=.75+.55*h.y;float d;if(h.x<.62){d=max(length(vec2(l.x,max(l.y-al*.7,0.)))-.42,abs(l.z)-.11);d=max(d,-l.y);d+=.02*fb3(l*6.,3);}else if(h.x<.86){d=min(cassa(l-vec3(0,al*.8,0),vec3(.10,al*.8,.09)),cassa(l-vec3(0,al*1.15,0),vec3(.42,.10,.09)));d=min(d,cassa(l-vec3(0,.12,0),vec3(.36,.16,.28)));}else{d=cassa(l-vec3(0,.25,0),vec3(.5,.3,.4));d=min(d,cassa(l-vec3(0,1.0,0),vec3(.24,.55,.22)));d=min(d,uovo(l-vec3(0,1.75,0),vec3(.24,.26,.22)));}r=un(r,vec2(d*.7,4.));}else r.x=min(r.x,S*.32);}
 {float S=11.;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme+31.);vec2 q=(c+.5+(h-.5)*.35)*S;if(h.x>.32&&q.y>3.&&q.y<60.&&abs(q.x)>3.)r=un(r,vec2(albero(p-vec3(q.x,ter(q),q.y),6.+3.5*h.y,h.x)*.55,3.));else r.x=min(r.x,S*.33);}
 {vec2 q=vec2(9.,30.);vec3 l=p-vec3(q.x,ter(q)-.3,q.y);float d=cassa(l-vec3(0,2.4,0),vec3(2.4,2.6,3.));float te=max(abs(l.x)*.80+(l.y-7.6)*.6,abs(l.z)-3.3);te=max(te,-(l.y-4.8));d=min(d,te);d=min(d,cassa(l-vec3(0,5.,-3.2),vec3(1.0,5.2,1.0)));d=min(d,cono(l-vec3(0,10.1,-3.2),1.5,3.6));d=min(d,arto(l,vec3(0,13.6,-3.2),vec3(0,15.,-3.2),.07,.07));d=min(d,arto(l,vec3(-.45,14.4,-3.2),vec3(.45,14.4,-3.2),.07,.07));r=un(r,vec2(d*.8,7.));r=un(r,vec2(cassa(l-vec3(0,6.8,-4.2),vec3(.34,.7,.1)),5.));r=un(r,vec2(cassa(l-vec3(0,1.6,-4.22),vec3(.5,1.3,.08)),3.));}
 {float S=.55;vec3 l=vec3(mod(p.x,S)-S*.5,p.y-ter(vec2(p.x,1.8)),p.z-1.8);float d=arto(l,vec3(0,-.2,0),vec3(0,1.25,0),.026,.022);d=min(d,uovo(l-vec3(0,1.36,0),vec3(.045,.13,.045)));d=min(d,max(abs(l.y-1.02)-.025,abs(l.z)-.02));d=min(d,max(abs(l.y-.22)-.025,abs(l.z)-.02));r=un(r,vec2(d*.7,6.));}
 return r;}
vec3 cielo(vec3 d){float y=max(d.y,0.);vec3 c=mix(vec3(.17,.23,.36),vec3(.016,.024,.07),pow(clamp(y*1.5,0.,1.),.6));vec3 lu=normalize(vec3(-.34,.42,.80));float s=dot(d,lu);float di=smoothstep(.9962,.9967,s);vec2 q=(d.xy-lu.xy)*16.;c+=vec3(.98,.96,.84)*di*(.68+.45*fb(q+3.,4));c+=vec3(.34,.44,.62)*(pow(max(s,0.),24.)*.6+pow(max(s,0.),300.)*.5);vec2 g=d.xy/max(.2,d.z)*90.;vec2 k=floor(g);c+=vec3(.8,.9,1.)*smoothstep(.985,1.,h21(k))*smoothstep(.22,.0,length(fract(g)-.5))*1.1*(1.-di);vec2 u=d.xz/(y+.16);float n=fb(u*.8+uSeme*2.,6);return mix(c,mix(vec3(.07,.09,.15),vec3(.36,.42,.54),pow(max(s,0.),6.)),smoothstep(.46,.78,n)*.85);}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.06;if(m<1.5)return mix(vec3(.05,.065,.03),vec3(.13,.15,.06),fb(p.xz*2.4,4))*(.6+.7*n2(p.xz*17.));if(m<3.5)return vec3(.10,.08,.07)*(.5+n3(p*vec3(7,1.5,7)));if(m<4.5){vec3 c=mix(vec3(.24,.25,.26),vec3(.42,.42,.40),fb3(p*2.6,4));return mix(c,vec3(.09,.13,.05),smoothstep(.45,.65,fb3(p*1.7+4.,3)));}if(m<5.5){lu=-1.;return vec3(1.7,.95,.35);}if(m<6.5){lu=.5;return vec3(.05,.05,.06);}vec2 b=vec2(p.x+p.z,p.y)*vec2(1.3,2.6);b.x+=.5*mod(floor(b.y),2.);vec2 f=fract(b);return mix(vec3(.10),vec3(.27,.26,.28)*(.7+.5*h21(floor(b))),step(.07,min(f.x,f.y)));}
)GLSL",
// ---- SPIAGGIA: sabbia, palme, scogli e mare ----
R"GLSL(
#define ACQUA -0.2
#define LONTANO 170.0
const vec3 SOLE=vec3(-.45,.66,.48); const vec3 CS=vec3(1.75,1.52,1.15); const vec3 CA=vec3(.30,.44,.60);
const vec3 NEB=vec3(.66,.84,.94); const float ND=.0060;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,3.1,-8.);ta=vec3(0,3.0,10.);f=1.25;}
float ter(vec2 p){float ri=5.5+3.*sin(p.x*.10+uSeme)+1.5*fb(vec2(p.x*.15,uSeme),2);float d=(ri-p.y)*.13;float is=smoothstep(55.,80.,p.y)*smoothstep(12.,45.,abs(p.x-14.))*(fb(p*.035+uSeme*2.,5)+.05)*26.;return max(clamp(d,-3.,1.0)+.18*fb(p*.6,3)*step(-1.,d),-3.+is);}
vec2 palma(vec3 p,vec2 q,float al,float pi,float h){vec3 l=p-vec3(q.x,ter(q)-.2,q.y);if(length(l.xz)>al*.95)return vec2(length(l.xz)-al*.8,2.);float u=clamp(l.y/al,0.,1.);l.x-=pi*u*u*al*.4;float d=length(l.xz)-mix(.24,.13,u)-.02*sin(l.y*13.);d=max(d,abs(l.y-al*.5)-al*.5);vec2 r=vec2(d*.7,3.);vec3 k=l-vec3(0,al,0);for(int i=0;i<9;i++){float a=float(i)*.698+h*6.;vec3 v=k;v.xz=rot(a)*v.xz;float L=al*.42;float x=clamp(v.x/L,0.,1.);float y=.95*x-1.9*x*x;v.y-=y*L*.75;float w=.30*sin(x*3.05+.08)*(.55+.45*abs(sin(v.x*17.)));float f=max(max(abs(v.y+abs(v.z)*.55)-.018,abs(v.z)-w),max(-v.x,v.x-L));r=un(r,vec2(f*.45,2.));}r=un(r,vec2(length(k-vec3(.16,-.22,.12))-.15,4.));r=un(r,vec2(length(k-vec3(-.14,-.24,-.10))-.15,4.));return r;}
vec2 mappa(vec3 p){vec2 r=vec2((p.y-ter(p.xz)-.02*sin(p.x*7.+p.z*2.+2.*n2(p.xz*2.))*step(p.z,9.))*.6,1.);
 r=un(r,palma(p,vec2(-9.5,6.),7.2,.8,.2));r=un(r,palma(p,vec2(-6.4,2.6),5.6,-.5,.6));r=un(r,palma(p,vec2(10.2,5.),7.8,-.9,.4));r=un(r,palma(p,vec2(7.4,1.6),5.0,.6,.9));
 for(int i=0;i<4;i++){float k=float(i);vec2 q=vec2(-16.+k*11.+3.*sin(k*3.+uSeme),17.+7.*h11(k+uSeme));vec3 l=p-vec3(q.x,-.6,q.y);float s=1.3+1.6*h11(k*3.+uSeme);r=un(r,vec2((uovo(l,vec3(s*1.3,s,s))-.6*fb3(p*1.1,4)*s*.8+.25)*.55,4.));}
 {vec3 l=p-vec3(5.,-.15,30.);l.y+=.05;float b=uovo(l-vec3(0,.35,0),vec3(2.4,.75,.8));b=max(b,l.y-.55);r=un(r,vec2(b*.7,3.));r=un(r,vec2(arto(l,vec3(0,.3,0),vec3(0,5.4,0),.08,.05),3.));float v=max(max(abs(l.z)-.02,-(l.x-.15)),max(l.x-.15-(5.2-l.y)*.5,-(l.y-.9)));r=un(r,vec2(v*.7,13.));}
 return r;}
vec3 cielo(vec3 d){float y=max(d.y,0.);vec3 c=mix(vec3(.72,.88,.98),vec3(.12,.36,.78),pow(clamp(y*1.7,0.,1.),.6));float s=max(dot(d,normalize(SOLE)),0.);c+=vec3(1.,.85,.55)*(pow(s,10.)*.25+pow(s,200.)*.8);vec2 q=d.xz/(y+.14);float n=fb(q*.5+uSeme*3.,6),n1=fb(q*.5+uSeme*3.+vec2(-.10,.10),5);return mix(c,mix(vec3(.66,.74,.84),vec3(1.35,1.32,1.26),clamp(.5+(n1-n)*4.,0.,1.)),smoothstep(.46,.68,n)*smoothstep(0.,.08,y)*.95);}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.05;if(m<1.5){if(p.z>40.)return mix(vec3(.07,.16,.05),vec3(.30,.30,.17),smoothstep(.55,.8,fb(p.xz*.2,4)));vec3 c=vec3(.56,.41,.24)*(.72+.35*fb(p.xz*3.,4)+.12*n2(p.xz*40.));float ba=smoothstep(.32,.0,p.y+.2);lu=.05+.6*ba;return mix(c,c*vec3(.52,.50,.52),ba);}if(m<2.5)return mix(vec3(.05,.14,.03),vec3(.20,.32,.07),n3(p*3.));if(m<3.5)return vec3(.34,.24,.15)*(.6+.6*n3(p*vec3(5,9,5)));if(m<4.5)return mix(vec3(.20,.16,.13),vec3(.42,.36,.30),fb3(p*2.,4))*mix(.5,1.,smoothstep(-.2,.4,p.y));return vec3(.92,.88,.80);}
)GLSL",
// ---- PORTO: moli, gru, nave e faro di notte ----
R"GLSL(
#define ACQUA -0.6
#define LONTANO 150.0
const vec3 SOLE=vec3(-.40,.42,.62); const vec3 CS=vec3(.50,.58,.84)*1.25; const vec3 CA=vec3(.10,.13,.22);
const vec3 NEB=vec3(.15,.19,.29); const float ND=.013;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,4.2,-10.);ta=vec3(0,5.4,14.);f=1.25;}
vec2 gruP(vec3 p,vec3 b,float s){vec3 l=(p-b)/s;float d=1e3;for(int i=0;i<4;i++){vec2 k=vec2(i%2==0?-1.6:1.6,i<2?-1.2:1.2);d=min(d,arto(l,vec3(k.x,0,k.y),vec3(k.x*.55,7.,k.y*.6),.17,.14));}d=min(d,cassa(l-vec3(0,3.4,0),vec3(1.3,.12,1.)));d=min(d,cassa(l-vec3(0,7.6,0),vec3(1.2,.7,1.)));vec3 a=vec3(.4,8.,0),c=vec3(9.5,13.5,0);d=min(d,arto(l,a,c,.10,.07));d=min(d,arto(l,a+vec3(0,.9,0),c,.10,.07));for(int i=0;i<6;i++){float t=float(i)/6.;d=min(d,arto(l,mix(a,c,t),mix(a+vec3(0,.9,0),c,t+.08),.05,.05));}d=min(d,arto(l,c,c-vec3(0,6.,0),.03,.03));d=min(d,cassa(l-c+vec3(0,6.3,0),vec3(.25,.35,.2)));return vec2(d*s*.8,6.);}
vec2 mappa(vec3 p){vec2 r=vec2(cassa(p-vec3(0,-1.4,-4.),vec3(60.,1.6,6.5)),4.);r=un(r,vec2(cassa(p-vec3(-2.,-1.2,58.),vec3(80.,1.9,16.)),4.));
 {float S=11.;float c=floor(p.x/S);float h=h11(c+uSeme);vec3 l=p-vec3((c+.5)*S,.6,50.);float al=3.+3.2*h;float d=cassa(l-vec3(0,al*.5,0),vec3(S*.42,al*.5,3.5));float te=max(abs(l.x)*.42+(l.y-al-2.)*.9,abs(l.z)-3.7);te=max(te,-(l.y-al));d=min(d,te);r=un(r,vec2(d*.8,7.));}
 r=un(r,gruP(p,vec3(-14.,.6,45.),1.15));r=un(r,gruP(p,vec3(6.,.6,46.),1.3));
 {vec3 l=p-vec3(-3.,-.6,30.);float w=1.9*(1.-pow(clamp(abs(l.x)/8.4,0.,1.),4.))+.25;float d=max(max(abs(l.z)-w*(.7+.13*l.y),abs(l.x)-8.4-.25*l.y),abs(l.y-1.0)-1.5);r=un(r,vec2(d*.6,17.));float o=cassa(l-vec3(-4.6,3.8,0),vec3(1.8,1.4,1.2));o=min(o,cassa(l-vec3(-4.4,5.6,0),vec3(1.2,.55,1.)));o=min(o,cil(l-vec3(-5.6,6.4,0),.45,1.2));r=un(r,vec2(o,13.));for(int i=0;i<4;i++)r=un(r,vec2(cassa(l-vec3(-.6+float(i)*1.9,3.1+(i%2==1?.0:.0),0),vec3(.86,.62,1.1)),18.+float(i)));r=un(r,vec2(arto(l,vec3(6.4,2.4,0),vec3(6.4,6.8,0),.08,.05),6.));r=un(r,vec2(cassa(l-vec3(-3.35,5.6,0),vec3(.04,.25,.8)),5.));}
 {vec3 l=p-vec3(19.,-.6,38.);r=un(r,vec2((uovo(l,vec3(5.,1.8,4.))-fb3(p,3)*.9+.4)*.6,4.));float d=max(length(l.xz)-(1.35-.055*l.y),abs(l.y-6.)-6.);r=un(r,vec2(d,16.));r=un(r,vec2(cil(l-vec3(0,12.2,0),1.25,.18),6.));r=un(r,vec2(cil(l-vec3(0,13.1,0),.55,.75),5.));r=un(r,vec2(cono(l-vec3(0,13.9,0),.95,1.),6.));}
 {float S=5.5;vec3 l=vec3(mod(p.x+1.,S)-S*.5,p.y-.2,p.z-1.9);float d=cil(l-vec3(0,.3,0),.17,.32);d=min(d,uovo(l-vec3(0,.66,0),vec3(.27,.12,.27)));r=un(r,vec2(d,6.));}
 return r;}
vec3 cielo(vec3 d){float y=max(d.y,0.);vec3 c=mix(vec3(.26,.27,.38),vec3(.022,.034,.10),pow(clamp(y*1.6,0.,1.),.6));vec3 lu=normalize(vec3(.40,.44,.80));float s=dot(d,lu);float di=smoothstep(.9974,.9979,s);c+=vec3(.96,.94,.84)*di*(.7+.4*fb(d.xy*30.,3));c+=vec3(.30,.38,.58)*(pow(max(s,0.),26.)*.5+pow(max(s,0.),400.)*.4);vec2 g=d.xy/max(.2,d.z)*90.;c+=vec3(.8,.9,1.)*smoothstep(.985,1.,h21(floor(g)))*smoothstep(.22,.0,length(fract(g)-.5))*(1.-di);float n=fb(d.xz/(y+.16)*.7+uSeme,6);vec3 fa=normalize(vec3(19.,8.3,48.));float rg=max(0.,1.-abs(dot(normalize(cross(fa,vec3(-.9,.25,0.))),d))*26.)*smoothstep(.0,.3,fa.x-d.x);c=mix(c,vec3(.16,.19,.28),smoothstep(.48,.80,n)*.75);return c+vec3(.55,.50,.34)*rg*.22;}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.08;if(m<4.5){vec2 b=p.xz*vec2(.5,.6);vec2 f=fract(b);vec3 c=mix(vec3(.13,.13,.14),vec3(.26,.25,.25),fb3(p*1.4,4))*mix(.45,1.,smoothstep(.0,.05,min(f.x,f.y)));lu=.35;return c;}if(m<5.5){lu=-1.;return vec3(2.5,1.9,.9);}if(m<6.5){lu=.35;return mix(vec3(.09,.10,.12),vec3(.22,.12,.06),smoothstep(.4,.7,fb3(p*1.6,3)));}if(m<7.5){float c=floor(p.x/11.);vec2 g=vec2(p.x*.8,p.y*.75);vec2 f=fract(g);if(abs(n.z)>.5&&p.y<3.6&&p.y>1.3&&f.x>.25&&f.x<.75&&f.y>.2&&f.y<.75){if(h21(floor(g)+c)>.55){lu=-1.;return vec3(1.7,1.05,.42);}lu=.8;return vec3(.04,.05,.07);}return mix(vec3(.26,.12,.09),vec3(.22,.21,.22),step(.5,h11(c+uSeme*2.)))*(.6+.7*fb3(p*2.,3));}
 if(m<13.5){vec2 f=fract(vec2(p.x*1.6,p.y*1.3));if(p.y>3.&&f.x>.3&&f.x<.65&&f.y>.35&&f.y<.7){lu=-1.;return vec3(1.7,1.2,.5);}return vec3(.62,.60,.56);}if(m<16.5)return mix(vec3(.72,.70,.66),vec3(.50,.10,.08),step(.5,fract(p.y*.22)));if(m<17.5)return p.y<.25?vec3(.32,.07,.05):mix(vec3(.05,.08,.13),vec3(.17,.10,.06),smoothstep(.55,.75,fb3(p,4)));float k=m-18.;vec3 c=k<.5?vec3(.42,.12,.07):k<1.5?vec3(.08,.22,.34):k<2.5?vec3(.44,.32,.08):vec3(.12,.28,.16);return c*(.6+.4*step(.25,fract(p.x*4.)));}
#define LAMPADE
vec3 lampade(vec3 p,vec3 n){vec3 s=vec3(0);for(int i=0;i<4;i++){vec3 d=vec3(-24.+float(i)*13.,5.5,43.)-p;float l=length(d);s+=vec3(1.5,.95,.42)*(.3+.7*max(dot(n,d/l),0.))*6./(3.+l*l*.35);}vec3 e=vec3(19.,12.5,36.)-p;float l=length(e);return s+vec3(1.4,1.2,.7)*3./(2.+l*l*.3);}
)GLSL",
// ---- PAGODA: la sala di legno rosso con lanterne e pannelli di carta ----
R"GLSL(
#define ACQUA -99.0
#define DENTRO
#define LONTANO 90.0
const vec3 SOLE=vec3(-.35,.75,-.45); const vec3 CS=vec3(.62,.46,.32); const vec3 CA=vec3(.20,.13,.09);
const vec3 NEB=vec3(.26,.13,.07); const float ND=.010;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,3.4,-9.);ta=vec3(0,3.9,10.);f=1.15;}
vec2 mappa(vec3 p){vec2 r=vec2(p.y-.012*smoothstep(.04,.0,abs(fract(p.x*.8)-.5)-.46),1.);r=un(r,vec2(9.6-p.y,3.));
 float S=7.;vec3 l=vec3(abs(p.x)-9.5,p.y,mod(p.z,S)-S*.5);float d=cil(l-vec3(0,4.8,0),.48,4.9);r=un(r,vec2(d,15.));r=un(r,vec2(min(cil(l-vec3(0,.25,0),.68,.27),cil(l-vec3(0,8.7,0),.62,.16)),6.));r=un(r,vec2(cassa(l-vec3(0,9.05,0),vec3(1.7,.26,.36)),15.));r=un(r,vec2(cassa(vec3(p.x,p.y-8.6,l.z),vec3(11.,.34,.26)),15.));r=un(r,vec2(cassa(vec3(abs(p.x)-9.5,p.y-8.35,0),vec3(.24,.30,99.)),15.));
 {float x=abs(p.x)-13.;float z=mod(p.z,1.75)-.875;r=un(r,vec2(max(x*-1.+0.,-99.)+.0,13.));float g=min(abs(z)-.055,abs(mod(p.y,1.55)-.775)-.045);g=max(g,-x-.10);r=un(r,vec2(max(g,-(x+.10))*.8,3.));r=un(r,vec2(max(-(x+.16),p.y-1.1),15.));}
 {float z=46.-p.z;r=un(r,vec2(z,13.));float q=mod(p.x,2.3)-1.15;float g=min(abs(q)-.07,abs(mod(p.y,1.7)-.85)-.055);r=un(r,vec2(max(g,z-.12)*.8,3.));vec3 k=p-vec3(0,3.6,45.6);float t=length(k.xy)-2.6;r=un(r,vec2(max(t,abs(k.z)-.12),16.));r=un(r,vec2(length(vec2(t,k.z))-.16,6.));}
 {vec3 a=vec3(abs(p.x)-5.6,p.y-6.5,mod(p.z,S)-S*.5);float u=uovo(a,vec3(.62,.74,.62))+.02*sin(a.y*34.);r=un(r,vec2(u*.8,5.));r=un(r,vec2(min(cil(a-vec3(0,.74,0),.26,.06),cil(a+vec3(0,.74,0),.26,.06)),6.));r=un(r,vec2(arto(a,vec3(0,.7,0),vec3(0,2.9,0),.02,.02),6.));r=un(r,vec2(arto(a,vec3(0,-.75,0),vec3(0,-1.35,0),.05,.09),14.));}
 {vec3 a=vec3(abs(p.x)-3.6,p.y,p.z-38.);r=un(r,vec2(cassa(a-vec3(0,.5,0),vec3(.8,.5,.8)),15.));float g=uovo(a-vec3(0,1.75,0),vec3(.62,.8,.7));g=smin(g,uovo(a-vec3(-.1,2.75,-.35),vec3(.52,.5,.55)),.25);g=smin(g,arto(a,vec3(-.3,1.2,-.5),vec3(-.35,1.0,-.8),.22,.2),.15);g=smin(g,arto(a,vec3(.35,1.2,-.5),vec3(.4,1.0,-.8),.22,.2),.15);g-=.10*fb3(a*4.,3)-.04;r=un(r,vec2(g*.7,4.));}
 r=un(r,vec2(max(max(p.y-.03,abs(p.x)-1.9),-(p.z+20.)),14.));return r;}
vec3 cielo(vec3 d){return NEB;}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.10;if(m<1.5){float t=floor(p.x*.8);float w=fb(vec2(p.x*7.+t*5.,p.z*.6+t*3.),4);lu=.75;return mix(vec3(.15,.065,.028),vec3(.36,.18,.075),w)*(.8+.35*h11(t))*mix(.35,1.,smoothstep(.0,.03,.5-abs(fract(p.x*.8)-.5)));}if(m<3.5)return vec3(.13,.062,.034)*(.6+.7*n3(p*vec3(8,2,2)));if(m<4.5){lu=.4;return vec3(.30,.32,.30)*(.6+.7*fb3(p*3.,3));}if(m<5.5){lu=-1.;float s=.5+.5*sin((p.y)*34.);return vec3(2.6,.52,.16)*(.75+.35*s);}if(m<6.5){lu=.9;return vec3(.62,.42,.14);}
 if(m<13.5){lu=-1.;float h=smoothstep(9.,0.,p.y);vec3 c=vec3(1.05,.72,.40)*(.42+.40*h);bool fo=p.z>45.;vec2 q=fo?vec2(p.x,p.y):vec2(p.z,p.y);float mo=2.6+2.2*fb(vec2(q.x*.22+uSeme,3.),4);c=mix(c,c*vec3(.52,.50,.55),smoothstep(.12,-.12,q.y-mo-1.));float mo2=1.2+2.4*fb(vec2(q.x*.35+uSeme+9.,7.),4);c=mix(c,c*vec3(.42,.38,.40),smoothstep(.08,-.08,q.y-mo2-.6));return c*(.9+.15*fb(q*5.,3));}if(m<14.5){float b=smoothstep(1.55,1.6,abs(p.x));return mix(vec3(.20,.022,.024),vec3(.45,.30,.10),b*step(abs(p.x),1.78)*step(p.y,.2))*(.7+.4*n2(p.xz*9.));}if(m<15.5){lu=.65;return vec3(.27,.060,.040)*(.75+.35*fb3(p*vec3(5.,.8,5.),3));}
 lu=.9;vec2 k=p.xy-vec2(0,3.6);float a=atan(k.y,k.x),R=length(k);return mix(vec3(.50,.06,.04),vec3(.85,.60,.20),smoothstep(.05,.0,abs(R-1.5-.35*sin(a*5.+R*2.))-.10)+step(R,.5));}
#define LAMPADE
vec3 lampade(vec3 p,vec3 n){vec3 s=vec3(0);float c=floor(p.z/7.);for(int j=-1;j<2;j++)for(int i=0;i<2;i++){vec3 d=vec3(i==0?-5.6:5.6,6.5,(c+float(j)+.5)*7.)-p;float l=length(d);s+=vec3(1.45,.80,.42)*(.35+.65*max(dot(n,d/l),0.))*3.6/(1.2+l*l*.34);}return s;}
)GLSL",
// ---- CANYON: tavolati di roccia rossa a strati, pinnacoli, cactus ----
R"GLSL(
#define ACQUA -99.0
#define LONTANO 260.0
const vec3 SOLE=vec3(-.58,.46,-.30); const vec3 CS=vec3(1.95,1.48,1.02)*1.15; const vec3 CA=vec3(.30,.38,.54);
const vec3 NEB=vec3(.90,.72,.58); const float ND=.0042;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,5.2,-12.);ta=vec3(0,6.6,20.);f=1.30;}
float ter(vec2 p){float b=(fb(p*.07+uSeme,4)-.45)*3.;float lo=clamp(smoothstep(20.,46.,p.y)+smoothstep(13.,30.,abs(p.x+4.*sin(uSeme))),0.,1.);float n=fb(p*.030+uSeme*2.3,5);float c=(fb(p*.35+uSeme,3)-.4)*.05;
 float m=smoothstep(.430+c,.495+c,n)*10.+smoothstep(.515+c,.570+c,n)*9.+smoothstep(.585+c,.63+c,n)*7.;return b+(m+smoothstep(.36,.45,n)*3.)*lo;}
float cactus(vec3 l,float al,float h){float d=arto(l,vec3(0,-.3,0),vec3(0,al,0),.30,.24);for(int i=0;i<2;i++){float s=i==0?1.:-1.;float y=al*(.40+.22*h*s);vec3 a=vec3(0,y,0),b=vec3(s*.85,y+.18,.1*s),c=vec3(s*.92,y+al*.34,.1*s);d=min(d,min(arto(l,a,b,.17,.19),arto(l,b,c,.19,.15)));}float an=atan(l.z,l.x);return d-.022*cos(an*12.);}
vec2 mappa(vec3 p){vec2 r=vec2((p.y-ter(p.xz)-(p.z<30.?.05*n2(p.xz*2.5):0.))*.27,1.);
 {float S=26.;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme*2.);vec2 q=(c+.5+(h-.5)*.4)*S;if(h.x>.42&&q.y>18.&&q.y<150.&&abs(q.x)>6.){vec3 l=p-vec3(q.x,ter(q)-1.,q.y);float al=9.+11.*h.y;float R=(1.9-.9*l.y/al)*(1.+.22*sin(l.y*1.7+h.x*9.))+.7*fb3(p*.7,3);if(l.y>al-2.2)R+=1.1;float d=max(length(l.xz)-R,l.y-al);r=un(r,vec2(d*.5,4.));}else r.x=min(r.x,S*.3);}
 {float S=6.5;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme*5.+3.);vec2 q=(c+.5+(h-.5)*.5)*S;if(q.y>0.&&q.y<70.&&abs(q.x)>2.5){float g=ter(q);if(h.x>.70&&g<5.)r=un(r,vec2(cactus(p-vec3(q.x,g,q.y),1.8+2.6*h.y,h.y)*.7,8.));else if(h.x<.34)r=un(r,vec2((uovo(p-vec3(q.x,g,q.y),vec3(.6+h.y,.5+.5*h.y,.7))-.4*fb3(p*1.6,3)+.12)*.6,4.));else if(h.x<.48)r=un(r,vec2((uovo(p-vec3(q.x,g+.2,q.y),vec3(.6,.45,.6))-.35*fb3(p*5.,3)+.05)*.5,2.));else r.x=min(r.x,S*.3);}else r.x=min(r.x,S*.3);}
 return r;}
vec3 cielo(vec3 d){float y=max(d.y,0.);vec3 c=mix(vec3(1.02,.84,.66),vec3(.24,.46,.80),pow(clamp(y*1.9,0.,1.),.60));float s=max(dot(d,normalize(vec3(-.6,.30,.7))),0.);c+=vec3(1.,.66,.36)*pow(s,9.)*.35;
 vec2 q=d.xz/(y+.12);q.y*=1.8;float n=fb(q*.45+uSeme*5.,6),n1=fb(q*.45+uSeme*5.+vec2(-.14,.10),5);float a=smoothstep(.50,.78,n);return mix(c,mix(vec3(.66,.60,.66),vec3(1.30,1.12,.94),clamp(.55+(n-n1)*4.,0.,1.)),a*smoothstep(0.,.1,y)*.9);}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.05;float st=p.y*.62+1.3*fb(p.xz*.06,3)+.25*fb3(p*.8,3);float k=h11(floor(st*1.6)+3.),k2=.5+.5*sin(st*9.);vec3 ro=mix(vec3(.44,.17,.085),vec3(.64,.36,.20),k);ro=mix(ro,vec3(.74,.52,.34),step(.80,k)*.8);ro*=.74+.32*k2;ro*=.65+.65*fb3(p*vec3(1.6,.4,1.6),4);
 if(m<1.5){vec3 sa=mix(vec3(.50,.29,.16),vec3(.66,.44,.26),fb(p.xz*1.3,4))*(.85+.25*sin(p.z*3.+3.*n2(p.xz*.6)));float g=smoothstep(.70,.88,n.y);sa=mix(sa,vec3(.26,.25,.10),.55*smoothstep(.56,.70,n2(p.xz*.8+7.))*smoothstep(.45,.7,n2(p.xz*6.)));return mix(ro,sa,g);}
 if(m<2.5)return mix(vec3(.20,.19,.07),vec3(.42,.38,.18),fb3(p*4.,3));if(m<4.5)return ro;return mix(vec3(.09,.17,.06),vec3(.22,.33,.12),.5+.5*cos(atan(p.z*7.,p.x*7.)*4.+p.y))*(.75+.4*n3(p*4.));}
)GLSL",
// ---- FRONTIERA: la via di un villaggio del West, facciate di assi, verande, chiesa e torre dell'acqua ----
R"GLSL(
#define ACQUA -99.0
#define LONTANO 200.0
const vec3 SOLE=vec3(-.62,.40,-.42); const vec3 CS=vec3(1.90,1.34,.86)*1.12; const vec3 CA=vec3(.30,.36,.50);
const vec3 NEB=vec3(.88,.68,.52); const float ND=.0036;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,3.6,-13.);ta=vec3(0,5.1,20.);f=1.30;}
float ter(vec2 p){return (fb(p*.10+uSeme,4)-.45)*.5+smoothstep(48.,120.,p.y)*(fb(p*.022+uSeme,5)-.16)*44.;}
vec2 casa(vec3 p,float fz,float S,float k0){float c=floor(p.x/S);vec2 h=h22(vec2(c,k0)+uSeme*3.);vec3 l=vec3(p.x-(c+.5)*S,p.y,p.z-fz);float w=S*(.36+.09*h.x),al=3.6+3.2*h.y,pr=3.2;vec2 r=vec2(cassa(l-vec3(0,al*.5,pr),vec3(w,al*.5,pr)),3.);
 float te=max(abs(l.x)*.62+(l.y-al-w*.45)*.8,abs(l.z-pr)-pr-.2);te=max(te,al-.1-l.y);r=un(r,vec2(te*.85,14.));
 float ff=al+1.1+1.1*h.x;float d=cassa(l-vec3(0,ff*.5,-.08),vec3(w+.12,ff*.5,.10));if(h.x>.5)d=min(d,max(length(l.xy-vec2(0,ff-.2))-w*.55,abs(l.z+.08)-.10));r=un(r,vec2(d,h.y<.5?3.:15.));r=un(r,vec2(cassa(l-vec3(0,ff,-.14),vec3(w+.24,.10,.20)),16.));r=un(r,vec2(cassa(l-vec3(0,ff-1.0,-.24),vec3(w*.72,.34,.05)),13.));
 vec3 v=l-vec3(0,2.5,-1.1);v.y+=.12*v.z*-1.;r=un(r,vec2(cassa(v,vec3(w+.15,.05,1.0)),14.));float px=mod(l.x+w,w*.66)-w*.33;float dp=max(length(vec2(px,l.z+2.))-.075,l.y-2.5);dp=max(dp,abs(l.x)-w-.1);r=un(r,vec2(dp,16.));r=un(r,vec2(cassa(l-vec3(0,.14,-1.05),vec3(w+.15,.14,1.05)),3.));r=un(r,vec2(max(cassa(vec3(l.x,l.y-.95,l.z+2.),vec3(w,.045,.045)),.55-abs(l.x)),16.));
 r=un(r,vec2(cassa(l-vec3(0,1.25,-.16),vec3(.52,1.05,.08)),16.));vec3 f=vec3(abs(l.x)-w*.62,l.y-1.55,l.z+.17);r=un(r,vec2(cassa(f,vec3(.48,.62,.03)),5.));r=un(r,vec2(max(cassa(f,vec3(.58,.72,.06)),-cassa(f,vec3(.46,.60,.2))),16.));r=un(r,vec2(cassa(f,vec3(.03,.6,.06)),16.));if(al>5.){vec3 g=vec3(abs(l.x)-w*.45,l.y-3.9,l.z+.17);r=un(r,vec2(cassa(g,vec3(.38,.55,.03)),5.));r=un(r,vec2(max(cassa(g,vec3(.48,.65,.06)),-cassa(g,vec3(.36,.53,.2))),16.));}r.x=min(r.x*.72,S*.5-abs(l.x)+.30);return r;}
vec2 mappa(vec3 p){vec2 r=vec2((p.y-ter(p.xz)-.03*n2(p.xz*vec2(3.,9.)))*.55,1.);if(p.z<40.){r=un(r,casa(p,13.,8.6,1.));r=un(r,casa(p+vec3(4.,0,0),25.,10.5,7.));}
 {vec3 l=p-vec3(-19.+3.*sin(uSeme),0,36.);float d=cassa(l-vec3(0,4.,0),vec3(3.,4.,5.));d=min(d,cassa(l-vec3(0,7.,-5.),vec3(1.4,7.,1.4)));d=min(d,cono(l-vec3(0,14.,-5.),1.9,4.6));d=min(d,cassa(l-vec3(0,19.4,-5.),vec3(.07,.9,.07)));d=min(d,cassa(l-vec3(0,19.5,-5.),vec3(.42,.07,.07)));r=un(r,vec2(d*.8,17.));r=un(r,vec2(cassa(l-vec3(0,11.6,-6.42),vec3(.45,.8,.05)),16.));}
 {vec3 l=p-vec3(20.-3.*sin(uSeme),0,34.);float d=cil(l-vec3(0,11.2,0),2.6,2.2);r=un(r,vec2(d,3.));r=un(r,vec2(cono(l-vec3(0,13.4,0),3.,1.6)*.8,14.));vec3 a=vec3(abs(l.x),l.y,abs(l.z));float g=arto(a,vec3(2.6,0,2.6),vec3(1.7,9.,1.7),.18,.16);g=min(g,cassa(l-vec3(0,8.9,0),vec3(2.3,.14,2.3)));float y=mod(l.y,3.)-1.5;g=min(g,max(min(abs(abs(l.x)*.62-abs(y)),abs(abs(l.x)*.62-abs(1.5-abs(y))))-.07,max(abs(abs(l.z)-2.2)-.06,max(l.y-9.,abs(l.x)-2.4))));r=un(r,vec2(g*.7,16.));}
 {float S=5.;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme*5.+3.);vec2 q=(c+.5+(h-.5)*.5)*S;if(q.y<10.&&q.y>-1.&&abs(q.x)>3.){vec3 l=p-vec3(q.x,ter(q),q.y);if(h.x>.72){float R=.42+.07*sin(clamp(l.y,0.,1.1)*2.85);r=un(r,vec2(max(length(l.xz)-R,abs(l.y-.55)-.55),abs(abs(l.y-.55)-.30)<.05?6.:3.));}else if(h.x<.22)r=un(r,vec2((length(l-vec3(0,.5,0))-.45-.22*fb3(l*6.,3)+.1)*.5,2.));else r.x=min(r.x,S*.3);}else r.x=min(r.x,S*.3);}
 return r;}
vec3 cielo(vec3 d){float y=max(d.y,0.);vec3 c=mix(vec3(1.10,.78,.52),vec3(.28,.44,.70),pow(clamp(y*1.9,0.,1.),.60));float s=max(dot(d,normalize(vec3(-.5,.24,.8))),0.);c+=vec3(1.2,.62,.26)*(pow(s,8.)*.4);
 vec2 q=d.xz/(y+.12);q.y*=1.7;float n=fb(q*.42+uSeme*3.,6),n1=fb(q*.42+uSeme*3.+vec2(-.12,.12),5);float a=smoothstep(.44,.72,n);return mix(c,mix(vec3(.58,.46,.50),vec3(1.50,1.06,.78),clamp(.5+(n-n1)*4.,0.,1.)),a*smoothstep(0.,.1,y)*.85);}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.05;if(m<1.5){vec3 c=mix(vec3(.42,.27,.16),vec3(.62,.44,.28),fb(p.xz*vec2(.9,2.6),4));return p.y>4.?mix(vec3(.34,.20,.13),vec3(.56,.38,.24),fb3(p*.4,4)):c;}if(m<2.5)return vec3(.40,.30,.15);
 float c0=floor(p.x/8.6)+floor(p.z/20.)*7.;float asse=abs(n.y)>.5?p.z*4.:p.y*3.6;float fug=smoothstep(.0,.09,fract(asse))*(.80+.35*h11(floor(asse)+c0*13.));float ve=fb(vec2((abs(n.x)>.5?p.z:p.x)*1.3,asse*3.),4);
 if(m<3.5)return mix(vec3(.20,.125,.075),vec3(.46,.31,.19),ve)*fug;if(m<5.5){float a=h21(floor(p.xy*.3)+uSeme);if(a>.45){lu=-1.;return vec3(1.9,1.10,.42)*(.7+.3*n2(p.xy*4.));}lu=.9;return vec3(.05,.06,.08);}if(m<6.5){lu=.4;return vec3(.20,.19,.20);}
 if(m<13.5){float t=step(.34,abs(fract(p.x*1.6)-.5))*step(abs(fract(p.y*1.2)-.5),.34);return mix(vec3(.74,.62,.42),vec3(.30,.10,.06),t*.85)*(.7+.5*ve);}if(m<14.5)return mix(vec3(.24,.17,.12),vec3(.40,.30,.23),h21(floor(vec2(p.x*2.6,p.z*2.2+p.y*2.))))*(.7+.5*ve);
 if(m<15.5){float t=h11(c0+uSeme);vec3 v=t<.33?vec3(.48,.16,.12):t<.66?vec3(.22,.34,.32):vec3(.58,.46,.26);return mix(v,vec3(.40,.30,.22),smoothstep(.40,.62,ve)*.7)*fug;}if(m<16.5)return mix(vec3(.15,.095,.06),vec3(.32,.21,.13),ve);return mix(vec3(.56,.52,.46),vec3(.74,.70,.62),ve)*fug;}
)GLSL",
// ---- MONTAGNE: vette innevate, abeti carichi di neve, una baita col camino acceso ----
R"GLSL(
#define ACQUA -99.0
#define LONTANO 260.0
const vec3 SOLE=vec3(-.55,.42,-.20); const vec3 CS=vec3(1.50,1.36,1.20)*1.2; const vec3 CA=vec3(.34,.46,.66);
const vec3 NEB=vec3(.72,.82,.92); const float ND=.0055;
void cam(out vec3 ro,out vec3 ta,out float f){ro=vec3(0,5.2,-12.);ta=vec3(0,7.4,20.);f=1.30;}
float ter(vec2 p){float b=(fb(p*.06+uSeme,4)-.45)*5.+smoothstep(6.,20.,abs(p.x))*2.;float l=smoothstep(45.,120.,p.y);return b+(l>0.?l*(cresta(p*.0125+uSeme*1.7,6)*66.-6.):0.);}
vec2 mappa(vec3 p){vec2 r=vec2((p.y-ter(p.xz))*(p.z>45.?.40:.45),1.);
 for(int i=0;i<2;i++){float S=i==0?5.4:7.6;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme*7.+float(i)*31.);vec2 q=(c+.5+(h-.5)*.45)*S;if(h.x<.34||q.y<5.||q.y>105.||p.y>40.||length(q-vec2(9.,17.))<6.){r.x=min(r.x,S*.34);continue;}float al=4.+5.5*h.y;vec3 l=p-vec3(q.x,ter(q),q.y);float y=clamp(l.y/al,0.,1.);float an=atan(l.z,l.x);float st=fract(y*6.5+.08*sin(an*5.+h.x*9.));float f=cono(l-vec3(0,al*.10,0),al*.27,al*1.02)-(.34*(1.-st)-.12)*(1.-y)-.16*fb3(l*3.,3);r=un(r,vec2(f*.5,2.));r=un(r,vec2(cil(l-vec3(0,al*.08,0),.18,al*.12),3.));}
 {vec3 l=p-vec3(9.,ter(vec2(9.,17.))-.1,17.);l.xz=rot(.35)*l.xz;float d=cassa(l-vec3(0,1.6,0),vec3(3.,1.7,2.4));d+=.10*abs(sin(l.y*7.));r=un(r,vec2(d*.8,3.));float te=max(abs(l.z)*.64+(l.y-4.9)*.78,abs(l.x)-3.5);te=max(te,-(abs(l.z)*.64+(l.y-4.4)*.78));r=un(r,vec2(te*.85,14.));float ti=max(max(abs(l.z)*.64+(l.y-4.6)*.78,abs(l.x)-2.9),3.2-l.y);r=un(r,vec2(ti*.85,3.));r=un(r,vec2(cassa(l-vec3(1.6,4.7,.9),vec3(.45,1.5,.45)),4.));r=un(r,vec2(cassa(vec3(abs(l.x)-1.6,l.y-1.8,l.z+2.45),vec3(.5,.5,.06)),5.));r=un(r,vec2(cassa(l-vec3(0,1.2,-2.45),vec3(.5,1.05,.07)),16.));}
 {float S=5.;vec2 c=floor(p.xz/S);vec2 h=h22(c+uSeme+71.);vec2 q=(c+.5+(h-.5)*.5)*S;if(h.x>.60&&q.y<60.)r=un(r,vec2((uovo(p-vec3(q.x,ter(q),q.y),vec3(.7+.8*h.y,.5+.6*h.y,.7))-.35*fb3(p*1.6,3)+.1)*.6,4.));else r.x=min(r.x,S*.3);}
 return r;}
vec3 cielo(vec3 d){float y=max(d.y,0.);vec3 c=mix(vec3(.80,.86,.94),vec3(.20,.40,.74),pow(clamp(y*1.7,0.,1.),.62));vec2 q=d.xz/(y+.12);q.y*=1.6;float n=fb(q*.5+uSeme*5.,6),n1=fb(q*.5+uSeme*5.+vec2(-.14,.10),5);float a=smoothstep(.44,.74,n);return mix(c,mix(vec3(.60,.66,.76),vec3(1.20,1.16,1.12),clamp(.55+(n-n1)*4.,0.,1.)),a*smoothstep(0.,.12,y)*.9);}
vec3 pelle(float m,vec3 p,vec3 n,out float lu){lu=.12;vec3 ne=vec3(.80,.86,.94)*(.92+.14*fb(p.xz*2.,3));float e=fb3(p*(p.z>45.?.35:1.7),4);vec3 ro=mix(vec3(.13,.125,.14),vec3(.36,.33,.33),e)*(.75+.4*fb3(p*vec3(.5,2.2,.5),3));if(m<1.5)return mix(ro,ne,p.z>45.?smoothstep(.50,.72,n.y+.35*(e-.45)+.10*smoothstep(10.,45.,p.y)):smoothstep(.62,.80,n.y));
 if(m<2.5)return mix(mix(vec3(.030,.070,.045),vec3(.10,.17,.09),fb3(p*3.,3)),ne,smoothstep(.10,.55,n.y+.6*(fb3(p*2.,3)-.4)));if(m<3.5){lu=.05;return mix(vec3(.17,.10,.055),vec3(.36,.23,.13),n3(p*vec3(1.5,9.,1.5)));}if(m<4.5)return mix(ro,ne,smoothstep(.45,.7,n.y));if(m<5.5){lu=-1.;return vec3(2.2,1.25,.45);}if(m<14.5)return mix(vec3(.30,.20,.13),ne,smoothstep(.2,.5,n.y));lu=.05;return vec3(.20,.11,.06);}
)GLSL"
};

static const char* FS_LUOGHI_FINE = R"GLSL(
#ifndef LAMPADE
vec3 lampade(vec3 p,vec3 n){return vec3(0);}
#endif
vec2 marcia(vec3 ro,vec3 rd,float t0,int passi){float t=t0;vec2 r=vec2(-1.);for(int i=0;i<passi;i++){vec2 h=mappa(ro+rd*t);if(h.x<.0012*t+.002){r=vec2(t+min(h.x,0.),h.y);break;}t+=max(h.x,.004*t+.003);if(t>LONTANO)break;r=vec2(-t,0.);}return r;}
vec3 norm(vec3 p,float t){vec2 e=vec2(.0009*t+.0015,-(.0009*t+.0015));vec3 v=e.xyy*mappa(p+e.xyy).x+e.yyx*mappa(p+e.yyx).x+e.yxy*mappa(p+e.yxy).x+e.xxx*mappa(p+e.xxx).x;float l=length(v);return l>1e-12?v/l:vec3(0,1,0);}
float ombra(vec3 p,vec3 l){float r=1.,t=.06;for(int i=0;i<26;i++){float h=mappa(p+l*t).x;r=min(r,9.*h/t);t+=clamp(h,.05,1.8);if(r<.01||t>26.)break;}return clamp(r,0.,1.);}
float occl(vec3 p,vec3 n){float o=0.,s=1.;for(int i=0;i<5;i++){float h=.03+.19*float(i);o+=max(0.,h-mappa(p+n*h).x*1.3)*s;s*=.72;}return clamp(1.-1.05*o,0.,1.);}
vec3 luce(vec3 p,vec3 rd,float t,float m,bool pieno){vec3 n=norm(p,t);float lu;vec3 c=pelle(m,p,n,lu);if(lu<0.)return c;vec3 L=normalize(SOLE);float nl=max(dot(n,L),0.);float o=occl(p,n);
 float s=(pieno&&nl>0.)?ombra(p+n*(.02+.004*t),L):1.;if(m>1.5&&m<2.5||m>7.5&&m<8.5){nl=nl*.75+.25*max(dot(-n,L)*.6+.4,0.);}
 vec3 e=CS*nl*s+CA*(.55+.45*n.y)*o*1.15+CS*.09*max(dot(n,normalize(vec3(-L.x,0.,-L.z))),0.)*o;e+=lampade(p,n)*(.35+.65*o);vec3 r=c*e;
 if(m>1.5&&m<2.5||m>7.5&&m<8.5)r+=c*CS*pow(max(dot(rd,L),0.),3.)*.8*s;
 vec3 h=normalize(L-rd);float fr=pow(1.-clamp(dot(n,-rd),0.,1.),5.);r+=lu*(CS*pow(max(dot(n,h),0.),mix(12.,90.,lu))*s*(.5+lu)+CA*fr*o*1.6);
 if(m>8.5&&m<9.5){r+=c*(1.1+1.8*pow(1.-clamp(dot(n,-rd),0.,1.),2.));r+=c*2.*smoothstep(.80,.98,abs(sin(dot(n,vec3(7,3,5)))));}
 return r;}
vec3 nebbia(vec3 c,vec3 rd,float t,vec3 ro){float a=1.-exp(-t*ND-t*t*ND*ND*.6);
#ifdef DENTRO
 vec3 f=NEB;
#else
 vec3 f=mix(NEB,cielo(normalize(vec3(rd.x,max(rd.y,.05),rd.z))),.45);f+=CS*.10*pow(max(dot(rd,normalize(SOLE)),0.),6.);
#endif
 return mix(c,f,clamp(a,0.,1.));}
vec4 scena(vec2 px){vec3 ro,ta;float f;cam(ro,ta,f);vec3 w=normalize(ta-ro),u=normalize(cross(vec3(0,1,0),w)),v=cross(w,u);vec2 q=(px*2.-uRis)/uRis.y;vec3 rd=normalize(q.x*u+q.y*v+f*w);
 float tw=(ACQUA>-50.&&rd.y<0.)?(ACQUA-ro.y)/rd.y:1e5;vec2 r=marcia(ro,rd,.6,190);float t=r.x;vec3 c;
 if(t>0.&&t<tw){c=luce(ro+rd*t,rd,t,r.y,true);c=nebbia(c,rd,t,ro);}
 else if(tw<LONTANO*1.4){vec3 p=ro+rd*tw;t=tw;vec2 g=p.xz;float k=1./(1.+tw*.05);
#ifdef GELO
  vec3 n=normalize(vec3((fb(g*1.2,3)-.45)*.05,1.,(fb(g*1.2+9.,3)-.45)*.05));vec3 base=mix(vec3(.10,.26,.36),vec3(.55,.70,.80),smoothstep(.45,.75,fb(g*.35+uSeme,5)));float cr=0.;for(int i=0;i<2;i++){vec2 z=g*(.5+.7*float(i))+fb(g*.8,3)*1.4;cr+=smoothstep(.045,.0,abs(n2(z)-.5))*.5;}base+=cr*vec3(.35,.45,.5);float fr=.12+.7*pow(1.-clamp(-rd.y,0.,1.),4.);
#else
  vec3 n=normalize(vec3((fb(g*vec2(1.1,2.6),3)-.44)*.16*k,1.,(fb(g*vec2(1.1,2.6)+5.,3)-.44)*.22*k));
#ifdef DENTRO
  vec3 base=CA*.10;float fr=.10+.75*pow(1.-clamp(dot(n,-rd),0.,1.),4.);
#else
  vec3 base=CA*vec3(.10,.22,.20)+CS*vec3(.012,.035,.03);float fr=.05+.9*pow(1.-clamp(dot(n,-rd),0.,1.),4.);
#endif
#endif
  vec3 rr=reflect(rd,n);vec2 s=marcia(p+vec3(0,.01,0),rr,.05,90);vec3 ref=s.x>0.?nebbia(luce(p+rr*s.x,rr,s.x+tw,s.y,false),rr,s.x,p):cielo(rr);
  c=mix(base,ref,clamp(fr,0.,1.));
#ifdef GELO
  c=base*(CS*.45+CA)*ombra(p,normalize(SOLE))+ref*fr;
#endif
  c+=CS*pow(max(dot(rr,normalize(SOLE)),0.),260.)*1.6;
#ifdef PIANTE_ACQUA
  float a;vec3 nf=ninfe(p,a);if(a>0.)c=mix(c,nf*(CS*.75*ombra(p+vec3(0,.02,0),normalize(SOLE))+CA)+.10*ref,a);
#endif
  c=nebbia(c,rd,tw,ro);}
 else{t=LONTANO;
#ifdef DENTRO
  c=NEB;
#else
  c=cielo(rd);
#endif
 }
 return vec4(c,t);}
vec3 tono(vec3 x){x*=.92;return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.);}
void main(){vec2 px=gl_FragCoord.xy;vec4 a=scena(px);if(!(a.r>=0.&&a.g>=0.&&a.b>=0.&&a.r<1e4))a=vec4(NEB,LONTANO);vec3 c=pow(tono(a.rgb),vec3(1./2.2));float d=a.a;
 uscita=vec4(c,1.-exp(-d*.045));}
)GLSL";
