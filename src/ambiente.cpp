// Gli scenari realistici: vedi ambiente.h.
#include "ambiente.h"
#include "ambiente_luoghi.h"
#include "rlgl.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <string>

namespace amb {
// butta via una tela senza perdere quella su cui si sta disegnando
static void Butta(RenderTexture2D q) { unsigned f = rlGetActiveFramebuffer(); UnloadRenderTexture(q); if (f && f != q.id) rlEnableFramebuffer(f); }
namespace {

const char* VS2D = R"GLSL(
#version 330
in vec3 vertexPosition; in vec2 vertexTexCoord; in vec4 vertexColor;
out vec2 fragTexCoord; out vec4 fragColor; uniform mat4 mvp;
void main(){fragTexCoord=vertexTexCoord;fragColor=vertexColor;gl_Position=mvp*vec4(vertexPosition,1.0);}
)GLSL";

const char* FS_FONDALE = R"GLSL(
#version 330
in vec2 fragTexCoord; in vec4 fragColor; out vec4 uscita;
uniform sampler2D texture0; uniform float uT; uniform vec2 uOcchio; uniform float uVelo; uniform vec3 uNeb; uniform vec3 uSole; uniform vec4 uTipo;
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float n2(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y);}
float fb(vec2 p){float a=.5,s=0.;for(int i=0;i<4;i++){s+=a*n2(p);p=mat2(1.6,1.2,-1.2,1.6)*p;a*=.5;}return s;}
void main(){
 vec2 uv=fragTexCoord;uv=(uv-.5)*.965+.5;                 // un margine per la parallasse
 float d=texture(texture0,uv).a;
 vec2 o=uOcchio*vec2(.012,-.007);
 for(int i=0;i<3;i++)d=texture(texture0,uv+o*(1.-d)).a;    // i punti vicini si spostano di piu'
 vec2 u=uv+o*(1.-d);
 // acqua: onde lente (uTipo.x = quota dell'orizzonte dell'acqua sullo schermo, y = forza)
 float sotto=smoothstep(uTipo.x,uTipo.x-.05,u.y)*uTipo.y;
 if(sotto>0.)u+=sotto*vec2(sin(u.y*190.*(1.2-u.y)+uT*1.7)*.0011,sin(u.y*150.+u.x*30.-uT*1.3)*.0011);
 // sott'acqua tutto ondeggia piano (uTipo.z)
 u+=uTipo.z*vec2(sin(u.y*14.+uT*.9),cos(u.x*11.+uT*.7))*.0016;
 vec3 c=texture(texture0,u).rgb;
 // profondita' di campo leggera: il gioco sta davanti
 vec2 e=vec2(1./1920.,1./1080.)*1.6;c=c*.36+.16*(texture(texture0,u+vec2(e.x,0)).rgb+texture(texture0,u-vec2(e.x,0)).rgb+texture(texture0,u+vec2(0,e.y)).rgb+texture(texture0,u-vec2(0,e.y)).rgb);
 // foschia che scorre fra i piani
 float f=fb(vec2(u.x*3.2+uT*.03,u.y*5.5-uT*.008)+d*2.);float bassa=smoothstep(.75,.15,u.y);
 c=mix(c,uNeb,clamp((f-.42)*1.5,0.,1.)*bassa*smoothstep(.2,.8,d)*.26*uTipo.w);
 // raggi di luce
 vec2 s=uSole.xy;vec2 v=u-s;vec2 vd=v/max(length(v),1e-3);float r=n2(vd*6.5+vec2(uT*.06,1.3))*n2(vd*17.+vec2(7.,-uT*.09));c+=(uNeb*.6+.4)*pow(r,1.6)*.75*uSole.z*exp(-length(v)*1.25)*smoothstep(.02,.35,d+.18);
 float g=dot(c,vec3(.3,.59,.11));c=max(mix(vec3(g),c,1.28),0.);c=mix(c,c*c*(3.-2.*c),.55);c=mix(c,uNeb*.26+c*.45,uVelo*.5);c*=1.-uVelo*.5;
 vec2 b=fragTexCoord-.5;c*=1.-dot(b,b)*.62;
 uscita=vec4(c*fragColor.rgb,1.);}
)GLSL";

const char* FS_TERRENO = R"GLSL(
#version 330
in vec2 fragTexCoord; in vec4 fragColor; out vec4 uscita;
uniform sampler2D texture0; uniform vec2 uRis; uniform vec2 uGri; uniform vec2 uOri; uniform float uC; uniform int uRoba; uniform float uSeme; uniform vec3 uTinta; uniform float uForza; uniform int uManto;
float h11(float p){p=fract(p*.1031);p*=p+33.33;p*=p+p;return fract(p);}
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec2 h22(vec2 p){vec3 q=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return fract((q.xx+q.yz)*q.zy);}
float n2(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y);}
float fb(vec2 p,int o){float a=.5,s=0.;for(int i=0;i<o;i++){s+=a*n2(p);p=mat2(1.6,1.2,-1.2,1.6)*p;a*=.5;}return s;}
float g_(vec2 p){return fb(p*9.,3);}
float V(ivec2 c){c.x=clamp(c.x,0,int(uGri.x)-1);if(c.y<0||c.y>=int(uGri.y))c.y=clamp(c.y,0,int(uGri.y)-1);return texelFetch(texture0,c,0).r>.001?1.:0.;}
float tipo(vec2 c){return texelFetch(texture0,ivec2(clamp(c,vec2(0),uGri-1.)),0).r*255.;}
// distanza (in caselle) dal bordo del pieno piu' vicino: negativa dentro
float dist(vec2 p){vec2 c=floor(p);float de=1e3,di=1e3;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){vec2 k=c+vec2(i,j);vec2 q=max(max(k-p,p-k-1.),0.);float l=length(q);if(V(ivec2(k))>.5)de=min(de,l);else di=min(di,l);}return V(ivec2(c))>.5?-min(di,1.):min(de,1.);}
// Voronoi per pietre e squame: x distanza dal bordo, yz casella
vec3 vor(vec2 p){vec2 n=floor(p),f=fract(p);float m=8.;vec2 mr=vec2(0),mg=vec2(0);for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){vec2 g=vec2(i,j);vec2 r=g+h22(n+g)*.8+.1-f;float d=dot(r,r);if(d<m){m=d;mr=r;mg=g;}}m=8.;for(int j=-2;j<3;j++)for(int i=-2;i<3;i++){vec2 g=mg+vec2(i,j);vec2 r=g+h22(n+g)*.8+.1-f;if(dot(mr-r,mr-r)>1e-5)m=min(m,dot(.5*(mr+r),normalize(r-mr)));}return vec3(m,n+mg);}
float bordoRuv(){return uRoba==4||uRoba==5||uRoba==9?.035:uRoba==6?.03:uRoba==1?.05:.12;}
// altezza del rilievo e id
float alt(vec2 p,float d,out float id){id=0.;float t=1.-exp(d*7.);float h=clamp(t,0.,1.)*.30;
 if(uRoba==0||uRoba==2||uRoba==7){vec3 v=vor(p*vec2(1.25,1.55)+fb(p*2.,2)*.35+uSeme);id=h21(v.yz);h+=smoothstep(0.,.16,v.x)*.22*(uRoba==7?.45:1.)+fb(p*3.5,4)*.18+fb(p*13.,3)*.06;}
 else if(uRoba==1){float g=fract(p.y);float fila=floor(p.y);float y=(g-.5)*2.;h+=sqrt(max(0.,1.-y*y))*.55;float gi=h11(fila*3.+floor(p.x/4.)+uSeme);id=gi;h+=.07*fb(vec2(p.x*1.6,p.y*15.+gi*9.+fb(p*1.3,2)*3.),4);vec2 k=vec2(fract(p.x*.37+gi)-.5,y*.5);h-=.05*smoothstep(.0,.2,.12-abs(length(k*vec2(1.,.6))-.1));}
 else if(uRoba==3){vec3 v=vor(p*2.1+uSeme);id=h21(v.yz);h+=smoothstep(0.,.3,v.x)*.28+.10*fb(p*7.,3)+.05*sin(fb(p*3.,3)*50.);}
 else if(uRoba==4||uRoba==9){vec2 u=p*(uRoba==4?vec2(2.,4.):vec2(1.,2.));u.x+=.5*mod(floor(u.y),2.);vec2 f=fract(u);id=h21(floor(u)+uSeme);vec2 e=min(f,1.-f)/(uRoba==4?vec2(2.,4.):vec2(1.,2.));float m=min(e.x,e.y);h+=smoothstep(.0,.045,m+.012*(fb(p*9.,2)-.5))*.20+.10*fb(p*8.+id*9.,4)+.05*id;}
 else if(uRoba==5){vec2 f=fract(p);float m=min(min(f.x,1.-f.x),min(f.y,1.-f.y));h+=smoothstep(.01,.03,m)*.10;vec2 b=abs(f-.5)-.38;float r=length(b);h+=.13*sqrt(max(0.,1.-r*r/.0036));id=h21(floor(p)+uSeme);if(id>.62)h+=.05*smoothstep(.1,.0,abs(fract((f.x+f.y)*4.)-.5)-.12)*step(.14,m);h+=.02*fb(p*vec2(30.,3.),3);}
 else if(uRoba==6){vec2 f=fract(p*vec2(.5,1.));id=h21(floor(p*vec2(.5,1.))+uSeme);float m=min(min(f.x,1.-f.x)*2.,min(f.y,1.-f.y));h+=smoothstep(.0,.06,m)*.12+.02*fb(p*5.,3)-.05*smoothstep(.03,.0,abs(m-.17));}
 else if(uRoba==8){vec3 v=vor(p*.9+uSeme+fb(p,2)*.5);id=h21(v.yz);h+=smoothstep(.0,.08,v.x)*.14+(dot(fract(v.yz*.37)-.5,p-floor(p))*.22)+.06*fb(p*2.,3);}
 return h;}
void colore(vec2 p,float d,float h,float id,vec3 n,out vec3 c,out float sp,out float em){em=0.;sp=.15;float f=fb(p*2.2+uSeme,4),g=fb(p*9.,3);
 if(uRoba==0){c=mix(vec3(.15,.145,.13),vec3(.40,.37,.32),f*.6+id*.4);c*=.75+.5*g;}
 else if(uRoba==1){float w=fb(vec2(p.x*1.6,p.y*15.+id*9.),4);c=mix(vec3(.13,.08,.045),vec3(.40,.27,.16),w)*(.8+.4*id);sp=.08;}
 else if(uRoba==2){c=mix(vec3(.10,.095,.12),vec3(.33,.29,.30),f*.6+id*.4)*(.7+.6*g);sp=.45;float ve=smoothstep(.035,.0,abs(fb(p*1.1+uSeme*3.,4)-.47));c=mix(c,vec3(.12,.55,.75),ve*.8);em=ve*.55;}
 else if(uRoba==3){vec3 a=id<.16?vec3(.50,.20,.18):id<.28?vec3(.48,.34,.18):id<.38?vec3(.36,.18,.34):mix(vec3(.24,.24,.23),vec3(.38,.34,.29),f);c=a*(.55+.8*g)*(.8+.5*f);sp=.2;}
 else if(uRoba==4){c=mix(vec3(.34,.13,.08),vec3(.56,.28,.17),id)*(.65+.7*g);c=mix(vec3(.42,.38,.33)*(.6+.5*g),c,smoothstep(.30,.42,h));}
 else if(uRoba==5){float ru=smoothstep(.45,.70,fb(p*1.4+uSeme,4)+.12*smoothstep(-.25,0.,d));c=mix(vec3(.25,.27,.30)*(.8+.4*g),mix(vec3(.22,.09,.04),vec3(.46,.21,.08),g),ru*.85);sp=mix(.9,.1,ru);}
 else if(uRoba==6){float ve=abs(fb(p*1.3+fb(p*2.1,3)*1.4+uSeme,5)-.48);c=mix(vec3(.42,.40,.42),vec3(.80,.77,.72),smoothstep(.0,.09,ve))*(.9+.15*id);sp=.75;}
 else if(uRoba==7){c=mix(vec3(.055,.04,.035),vec3(.20,.14,.10),f)*(.7+.6*g);c=mix(c,vec3(.24,.22,.22),step(.72,id)*.8);sp=.12;}
 else if(uRoba==8){c=mix(vec3(.16,.42,.62),vec3(.62,.84,.95),f*.7+.3*h+id*.2);float cr=smoothstep(.03,.0,abs(fb(p*2.4+uSeme,4)-.46));c+=cr*.25;c*=.8+.25*smoothstep(-.6,0.,d);sp=1.;em=.10;}
 else {c=mix(vec3(.17,.16,.165),vec3(.38,.355,.34),id*.6+f*.4)*(.7+.6*g);}
 c*=.72+.56*fb(p*.32+uSeme*2.,3);if(uRoba==0||uRoba==2||uRoba==7||uRoba==9){float mu=smoothstep(.52,.70,fb(p*.7+uSeme*5.,4)+.10*g);c=mix(c,(uRoba==2?vec3(.09,.10,.16):uRoba==9?vec3(.10,.12,.07):vec3(.09,.13,.04))*(.6+.9*g),mu*.8);}c=mix(c,c*uTinta*2.,uForza);}
void main(){
 vec2 px=vec2(gl_FragCoord.x,uRis.y-gl_FragCoord.y);vec2 p=(px-uOri)/uC;
 float br=bordoRuv();vec2 w=vec2(fb(p*2.6+uSeme,3)-.45,fb(p*2.6+17.+uSeme,3)-.45)*br*1.6;
 // il piano dove si cammina resta dritto: il bordo e' irregolare solo di lato e sotto
 float sopra=fract(p.y);bool vuotoSopra=V(ivec2(floor(p)-vec2(0,1)))<.5;
 float d=dist(p+w*vec2(1.,smoothstep(.0,.35,(vuotoSopra||V(ivec2(floor(p)))<.5)?min(sopra,1.):1.)));
 d+=br*.5;float dPiano=dist(p);if(V(ivec2(floor(p)))<.5&&sopra>.5&&V(ivec2(floor(p)+vec2(0,1)))>.5)d=max(d,.0+(1.-sopra));
 float e=1.6/uC;float id,a;float h=alt(p,d,id);float hx=alt(p+vec2(e,0),d+ (dist(p+w+vec2(e,0))-dist(p+w)),a),hy=alt(p+vec2(0,e),d+(dist(p+w+vec2(0,e))-dist(p+w)),a);
 vec3 n=normalize(vec3(-(hx-h)/e,(hy-h)/e,2.4));   // y in alto
 vec3 L=normalize(vec3(-.45,.75,.62));vec3 c;float sp,em;colore(p,d,h,id,n,c,sp,em);
 float df=max(dot(n,L),0.);float ao=.45+.55*smoothstep(-.02,-.34,d)*1.+0.;ao=mix(1.,ao,.0)*(.55+1.05*h);
 // quanto manca al primo vuoto sopra (per la luce che cade dall'alto e l'erba)
 vec2 ce=floor(p);float gi=0.;for(int i=0;i<4;i++){if(V(ivec2(ce-vec2(0,float(i)+1.)))<.5){gi=float(i)+sopra;break;}gi=4.;}
 float lu=mix(1.18,.50,smoothstep(0.,2.4,gi));{float T=tipo(ce);if(T<1.5||T>2.5&&T<3.5)lu*=mix(.40,.80,smoothstep(-1.,0.,d));}
 vec3 r=c*(vec3(1.25,1.15,1.)*df*1.25+vec3(.30,.36,.46)*(.6+.4*n.y))*ao*lu;
 vec3 H=normalize(L+vec3(0,0,1));r+=sp*vec3(1.,.96,.9)*pow(max(dot(n,H),0.),mix(18.,70.,sp))*.55*lu;r+=c*em*1.6;
 if(uRoba==8)r+=vec3(.25,.5,.65)*pow(1.-n.z,1.5)*.8;
 float al=smoothstep(.7/uC,-.7/uC,d);
 // ---- la copertura del piano: muschio, corteccia, erba, neve, velluto... ----
 float m=0.;vec3 cm=vec3(0);bool cop=uRoba==0||uRoba==1||uRoba==6||uRoba==7||uRoba==8||uRoba==9||uRoba==4||uRoba==3;
 int R=uManto==1?0:uManto==3?8:uManto==2?20:uRoba;if(uManto==4&&(R==0||R==1||R==6||R==7))R=30;
 for(int s=0;s<2;s++){   // s=0 dentro la casella piena, s=1 fili che spuntano sopra il piano
  vec2 k=s==0?ce:ce+vec2(0,1);if(V(ivec2(k))<.5||V(ivec2(k-vec2(0,1)))>.5)continue;float y=p.y-k.y;   // y>0 sotto il piano
  if(R==0||R==1||R==7||R==6){
   float sp0=R==6?.13:.17;float fr=sp0+.20*fb(vec2(p.x*2.2,uSeme+k.y),3)+.13*n2(vec2(p.x*7.,k.y))+.05*n2(vec2(p.x*22.,k.y));float bl=0.;
   for(int q=0;q<3;q++){float D=11.+float(q)*4.;float x=p.x*D+float(q)*.37;float c0=floor(x);float rr=h21(vec2(c0,k.y*7.+float(q)));float al2=(.10+.20*rr)*(R==1?.6:1.);float yy=-y/al2;float cx=fract(x)-.5-(rr-.5)*.9*yy*yy;float ww=.42*(1.-clamp(yy,0.,1.));if(yy>-1.&&yy<1.&&abs(cx)<ww)bl=max(bl,.5+.5*clamp(yy,0.,1.)*rr+.1);}
   float dentro=smoothstep(fr+.02,fr-.02,y)*step(-.03,y);float t=max(dentro,step(.01,bl)*step(y,.03));if(t>m){m=t;float ff=fb(p*vec2(14.,9.),3);vec3 A=R==7?vec3(.03,.12,.10):vec3(.045,.085,.015),B=R==7?vec3(.05,.23,.20):vec3(.16,.21,.055);cm=mix(A,B,clamp(ff*.9+bl*.55-y*1.4,0.,1.))*(1.15-.9*smoothstep(0.,fr,max(y,0.))*.8);
     vec2 fc=floor(vec2(p.x*3.,k.y));float fx=h21(fc+uSeme);if(fx>.80&&R!=1){vec2 q=vec2((fract(p.x*3.)-.5)/3.,y+.05+.08*h21(fc+3.));float an=atan(q.y,q.x);float ra=.035+.012*cos(an*5.);if(length(q)<ra){vec3 fiore=fx>.93?vec3(.95,.90,.80):fx>.87?vec3(.92,.45,.60):vec3(.95,.72,.25);cm=length(q)<.012?vec3(.9,.6,.1):fiore;m=1.;if(R==7)cm=cm*vec3(.6,.9,1.2);}}}
  }else if(R==8){float fr=.16+.18*fb(vec2(p.x*1.8,uSeme+k.y),3);float to=-.035-.05*n2(vec2(p.x*1.7,k.y+uSeme));float t=smoothstep(fr+.02,fr-.02,y)*smoothstep(to-.015,to+.015,y);if(t>m){m=t;cm=mix(vec3(.62,.74,.90),vec3(1.02,1.03,1.05),smoothstep(fr,to,y))*(.93+.1*n2(p*30.));}}
  else if(R==20){float fr=.17+.22*fb(vec2(p.x*1.6,uSeme+k.y),3)+.03*n2(vec2(p.x*9.,k.y));float to=-.02-.05*n2(vec2(p.x*1.3,k.y+uSeme));float t=smoothstep(fr+.02,fr-.02,y)*smoothstep(to-.015,to+.015,y);if(t>m){m=t;float on=.5+.5*sin((y+.05*n2(p*3.))*70.+4.*n2(vec2(p.x*1.5,uSeme)));vec3 sa=pow(uTinta,vec3(2.2));cm=sa*mix(.42,1.02,smoothstep(fr,to,y))*(.86+.10*on+.16*n2(p*46.));}}
  else if(R==9){float t=smoothstep(.17,.155,y)*smoothstep(-.02,.0,y);if(t>m){m=t;float fg=step(.12,y);cm=mix(vec3(.50,.47,.44),vec3(.30,.28,.27),smoothstep(0.,.16,y))*(.8+.4*fb(p*7.,3))*(1.-.35*smoothstep(.45,.5,abs(fract(p.x)-.5)));}}
  else if(R==4){float t=smoothstep(.20,.19,y)*smoothstep(-.02,0.,y);if(t>m){m=t;float w2=fb(vec2(p.x*2.,y*40.+floor(p.x/2.)*5.),4);cm=mix(vec3(.20,.12,.06),vec3(.52,.35,.19),w2)*(1.25-2.8*max(0.,y))*(1.-.6*smoothstep(.47,.5,abs(fract(p.x/2.)-.5)));}}
  else if(R==3){float fr=.10+.22*fb(vec2(p.x*3.,uSeme+k.y),3);float x=p.x*15.;float rr=h21(vec2(floor(x),k.y));float yy=-y/(.08+.12*rr);float bl=step(abs(fract(x)-.5-.2*sin(yy*3.+rr*6.)),.32*(1.-clamp(yy,0.,1.)))*step(-1.,yy)*step(yy,1.)*step(.35,n2(vec2(p.x*.8,k.y+uSeme)));float t=max(bl,smoothstep(fr+.02,fr-.02,y)*step(-.01,y));if(t>m){m=t;cm=mix(vec3(.10,.22,.14),mix(vec3(.70,.30,.45),vec3(.30,.55,.35),rr),bl*clamp(yy+.3,0.,1.));cm*=.7+.6*g_(p);}}
 }
 if(m>0.){r=mix(r,cm*vec3(1.35,1.25,1.1),m);al=max(al,m);}
 // radici, stalattiti, ghiaccioli e gocce sotto le piattaforme
 {vec2 k=ce-vec2(0,1);if(V(ivec2(ce))<.5&&V(ivec2(k))>.5&&ce.y>=1.){float y=sopra;float D=uRoba==8?5.:uRoba==2?3.2:6.;float x=p.x*D;float c0=floor(x);float rr=h21(vec2(c0,k.y+uSeme));bool si=(uRoba==0||uRoba==1||uRoba==7||uRoba==8||uRoba==2)&&uManto<2||uRoba==8;if(si&&rr>.42){float lun=(rr-.35)*(uRoba==8?1.05:uRoba==2?.9:.95);float cx=(fract(x)-.5)/D+(uRoba==8||uRoba==2?0.:.03*sin(y*11.+rr*20.));float ww=(uRoba==8?.055:uRoba==2?.10:.016)*(1.-y/lun);if(y<lun&&abs(cx)<ww){float z=cx/ww;vec3 q=uRoba==8?mix(vec3(.45,.72,.88),vec3(.95,1.,1.05),pow(1.-abs(z+.3),3.)):uRoba==2?vec3(.20,.18,.19)*(1.2-z*.6):uRoba==7?vec3(.10,.20,.15):vec3(.16,.17,.06)*(1.2-z*.5);float a2=smoothstep(1.,.7,abs(z));r=mix(q,r,al);al=max(al,a2);}}}}
 float bordo=smoothstep(-.10,.0,d)*(1.-m);r*=1.-.35*bordo;
 r=pow(clamp((r*(2.51*r+.03))/(r*(2.43*r+.59)+.14),0.,1.),vec3(1./2.2));
 uscita=vec4(r,al);}
)GLSL";

const char* FS_BOLLE = R"GLSL(
#version 330
in vec2 fragTexCoord; in vec4 fragColor; out vec4 uscita; uniform float uT; uniform sampler2D texture0;
// fragTexCoord: x = u + fase*4 (interi), y = v + riempi*... (vedi Bolla)
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float n2(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y);}
void main(){float fase=floor(fragTexCoord.x/4.),pieno=floor(fragTexCoord.y/4.)/10.;vec2 q=(vec2(mod(fragTexCoord.x,4.),mod(fragTexCoord.y,4.))-1.)*2.-1.;q*=1.06;
 float r=length(q);float aa=fwidth(r)*1.2;float al=smoothstep(1.,1.-aa,r);if(al<=0.)discard;float z=sqrt(max(0.,1.-r*r));vec3 n=vec3(q.x,-q.y,z);
 float fr=pow(1.-z,2.6);
 // pellicola di sapone: lo spessore scende verso il basso e si muove
 float sp=2.2+1.7*n.y+1.1*n2(q*1.8+vec2(uT*.22+fase*3.,fase*7.-uT*.15))+.5*n2(q*4.5-uT*.3+fase);sp*=1.+.8*(1.-z);
 vec3 iri=.5+.5*cos(6.2831*(sp*vec3(1.,1.16,1.38)+vec3(0.,.12,.28)));
 vec3 c=mix(iri,vec3(.85,.95,1.),.25)*mix(vec3(1.),fragColor.rgb*1.35,.55);float a=.17+fr*1.15+.12*pieno;
 a=max(a,smoothstep(.86,.97,r)*.95);c=mix(c,fragColor.rgb,pieno*.35*(1.-fr));
 // riflesso di una finestra di luce in alto a sinistra e del suolo in basso a destra
 vec2 w=n.xy-vec2(-.42,.46);w=mat2(.8,.6,-.6,.8)*w;float f1=smoothstep(.20,.12,abs(w.x)*1.0+0.)*smoothstep(.13,.07,abs(w.y+.55*w.x*w.x));vec2 k=n.xy-vec2(.44,-.50);float f2=smoothstep(.17,.0,length(k*vec2(1.,1.5)))*.55;float arc=smoothstep(.06,.0,abs(r-.86))*smoothstep(.35,.9,dot(normalize(n.xy+1e-4),normalize(vec2(.6,-.8))))*.5;
 float l=f1*.9+f2+arc;c=mix(c,vec3(1.),clamp(l,0.,1.));a=clamp(max(a,l*.95),0.,1.);
 uscita=vec4(c,a*al*fragColor.a);}
)GLSL";

const char* FS_OMBRA = R"GLSL(
#version 330
in vec2 fragTexCoord; in vec4 fragColor; out vec4 uscita; uniform sampler2D texture0;
void main(){float a=0.,w=0.;for(int i=0;i<20;i++){float k=sqrt((float(i)+.5)/20.);float t=float(i)*2.39996;vec2 o=vec2(cos(t),sin(t))*k*vec2(17./1920.,17./1080.);float g=exp(-k*k*1.6);a+=texture(texture0,fragTexCoord+o).a*g;w+=g;}uscita=vec4(0.,0.,0.,a/w*fragColor.a);}
)GLSL";

const char* FS_CUBO = R"GLSL(
#version 330
in vec2 fragTexCoord; in vec4 fragColor; out vec4 uscita; uniform sampler2D texture0; uniform vec2 uRis; uniform vec3 uSopra; uniform vec3 uLati; uniform float uSeme; uniform float uLuce; uniform int uRoba;
float h31(vec3 p){p=fract(p*.1031);p+=dot(p,p.zyx+31.32);return fract((p.x+p.y)*p.z);}
float n3(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(h31(i),h31(i+vec3(1,0,0)),f.x),mix(h31(i+vec3(0,1,0)),h31(i+vec3(1,1,0)),f.x),f.y),mix(mix(h31(i+vec3(0,0,1)),h31(i+vec3(1,0,1)),f.x),mix(h31(i+vec3(0,1,1)),h31(i+vec3(1,1,1)),f.x),f.y),f.z);}
float fb(vec3 p){return .5*n3(p)+.25*n3(p*2.03+7.)+.125*n3(p*4.1+3.)+.0625*n3(p*8.3+1.);}
float cas(vec3 p,vec3 b){vec3 d=abs(p)-b;return min(max(d.x,max(d.y,d.z)),0.)+length(max(d,0.));}
// 1 pietra, 2 smalto, 3 bordo di bronzo
vec2 mappa(vec3 p){float n=fb(p*3.2+uSeme*7.);float d=cas(p,vec3(.455))-.045;d+=.020*(fb(p*9.+uSeme)-.45);d+=.05*smoothstep(.60,.80,n)*smoothstep(.62,.80,length(max(abs(p)-.18,0.))*1.5);
 vec3 a=abs(p);float f=max(a.x,a.z);                                             // incavi sui lati: una cornice e un motivo inciso
 if(p.y<.40){vec2 u=a.x>a.z?vec2(p.z,p.y):vec2(p.x,p.y);float q=max(abs(u.x),abs(u.y));float so=smoothstep(.025,.0,abs(q-.335));d+=so*.026;float r=length(u);float g=smoothstep(.022,.0,abs(r-.20));float an=atan(u.y,u.x);g=max(g,smoothstep(.10,.0,abs(sin(an*3.)*r))*step(r,.19)*step(.05,r));d+=g*.022;}
 vec2 r=vec2(d,1.);vec3 s=p-vec3(0,.5,0);float t=cas(s,vec3(.385,.020,.385))-.016;t+=.004*(fb(p*14.)-.5);if(t<r.x)r=vec2(t,2.);float b=max(cas(s,vec3(.425,.012,.425))-.012,-cas(s,vec3(.395,.2,.395)));if(b<r.x)r=vec2(b,3.);return r;}
void main(){vec2 q=(gl_FragCoord.xy-.5*uRis)/uRis.x*2.;q*=.90;vec3 w=normalize(vec3(-1.,-.8165,-1.));vec3 u=normalize(vec3(1.,0.,-1.)),v=cross(u,w);v=normalize(v);if(v.y<0.)v=-v;vec3 c=vec3(0.);float al=0.;
 for(int k=0;k<4;k++){vec2 o=(vec2(float(k%2),float(k/2))-.5)*.5*2./uRis.x;vec3 ro=(q.x+o.x)*u+(q.y+o.y)*v-w*3.;float t=1.6;vec2 h=vec2(1.,0.);bool ok=false;for(int i=0;i<90;i++){h=mappa(ro+w*t);if(h.x<.0009){ok=true;break;}t+=h.x*.7;if(t>4.6)break;}if(!ok)continue;
  vec3 p=ro+w*t;vec2 e=vec2(.0022,-.0022);vec3 n=normalize(e.xyy*mappa(p+e.xyy).x+e.yyx*mappa(p+e.yyx).x+e.yxy*mappa(p+e.yxy).x+e.xxx*mappa(p+e.xxx).x);float ao=0.;for(int i=1;i<5;i++){float g=.035*float(i);ao+=max(0.,g-mappa(p+n*g).x);}ao=clamp(1.-ao*3.6,0.,1.);
  vec3 L=normalize(vec3(-.18,.86,.56));float nl=max(dot(n,L),0.);vec3 H=normalize(L-w);float f=fb(p*5.+uSeme*3.);vec3 a;float sp=.12,po=18.,em=0.;
  if(h.y<1.5){a=uLati*(.45+1.0*f);float cr=smoothstep(.022,.0,abs(fb(p*3.1+uSeme*5.)-.46));a*=1.-.6*cr;if(uRoba==0){a=mix(a,vec3(.09,.15,.035)*(.6+f),smoothstep(.50,.66,fb(p*2.6+uSeme*9.)+.18*p.y+.1*n.y));}else if(uRoba==1){a=mix(a,vec3(.80,.86,.95),smoothstep(.35,.7,n.y+.7*fb(p*5.)-.15));sp=.5;po=50.;}else if(uRoba==2){em=smoothstep(.030,.0,abs(fb(p*3.1+uSeme*5.)-.46))*1.6;}}
  else if(h.y<2.5){vec2 g=(p.xz+.4)*5.;vec2 ff=min(fract(g),1.-fract(g));float fu=smoothstep(.02,.07,min(ff.x,ff.y));float id=h31(vec3(floor(g),uSeme));a=uSopra*(.62+.40*id+.35*(f-.4));a*=mix(.35,1.,fu);sp=.9;po=70.;n=normalize(n+.05*(vec3(id,0.,h31(vec3(floor(g),3.)))-.5)*vec3(2,0,2));em=0.;}
  else{a=vec3(.52,.36,.15)*(.55+.8*f);sp=1.1;po=36.;}
  vec3 lu=vec3(1.30,1.20,1.04)*nl*1.5+vec3(.34,.42,.56)*(.55+.45*n.y)+vec3(.34,.24,.16)*max(dot(n,normalize(vec3(.8,.1,.2))),0.)*.8;vec3 r=a*lu*(.25+.75*ao);float s=pow(max(dot(n,H),0.),po);r+=sp*s*vec3(1.2,1.12,1.)*ao;if(h.y>1.5&&h.y<2.5){float fr=pow(1.-max(dot(n,-w),0.),3.);r+=vec3(.5,.65,.9)*fr*.5+uSopra*uLuce*1.4;}r+=vec3(1.,.32,.05)*em;
  r*=.55+.45*smoothstep(-.6,.35,p.y);c+=pow(clamp((r*(2.51*r+.03))/(r*(2.43*r+.59)+.14),0.,1.),vec3(1./2.2));al+=1.;}
 uscita=al>0.?vec4(c/al,al/4.):vec4(0.);}
)GLSL";

struct Progr { Shader s{}; std::map<std::string, int> l; bool ok = false;
    int L(const char* n) { auto i = l.find(n); if (i != l.end()) return i->second; int v = GetShaderLocation(s, n); l[n] = v; return v; }
    void F(const char* n, float v) { int k = L(n); if (k >= 0) SetShaderValue(s, k, &v, SHADER_UNIFORM_FLOAT); }
    void I(const char* n, int v) { int k = L(n); if (k >= 0) SetShaderValue(s, k, &v, SHADER_UNIFORM_INT); }
    void V2(const char* n, float x, float y) { int k = L(n); float v[2] = { x, y }; if (k >= 0) SetShaderValue(s, k, v, SHADER_UNIFORM_VEC2); }
    void V3(const char* n, float x, float y, float z) { int k = L(n); float v[3] = { x, y, z }; if (k >= 0) SetShaderValue(s, k, v, SHADER_UNIFORM_VEC3); }
    void V4(const char* n, float x, float y, float z, float w) { int k = L(n); float v[4] = { x, y, z, w }; if (k >= 0) SetShaderValue(s, k, v, SHADER_UNIFORM_VEC4); }
};
Progr gCubo, gOmbra, gFondale, gTerreno, gBolle, gLuogo; int gLuogoQuale = -1;
Texture2D gMac[5]{}; Texture2D gBianca{};

void Carica(Progr& p, const char* fs) { if (p.ok) return; p.s = LoadShaderFromMemory(VS2D, fs); p.l.clear(); p.ok = true; }
void Scarica(Progr& p) { if (p.ok) UnloadShader(p.s); p = Progr{}; }

// Riempie una tela con uno shader, a strisce (cosi' le schede lente non si bloccano). Si puo' chiamare in ogni momento:
// lo stato della scheda grafica torna com'era.
void Cuoci(RenderTexture2D& rt, Progr& pr, Texture2D tex, int strisce, float da = 0, float a = 1) {
    rlDrawRenderBatchActive();
    unsigned fbo = rlGetActiveFramebuffer(); int fw = rlGetFramebufferWidth(), fh = rlGetFramebufferHeight();
    Matrix mp = rlGetMatrixProjection(), mv = rlGetMatrixModelview();
    int W = rt.texture.width, H = rt.texture.height;
    rlEnableFramebuffer(rt.id); rlViewport(0, 0, W, H);
    rlPushMatrix(); rlLoadIdentity();
    rlSetMatrixProjection(MatrixOrtho(0, W, H, 0, -1, 1)); rlSetMatrixModelview(MatrixIdentity());
    rlDisableColorBlend(); rlDisableDepthTest(); rlDisableBackfaceCulling();
    BeginShaderMode(pr.s);
    for (int i = 0; i < strisce; i++) {
        float y0 = std::floor(H * (da + (a - da) * i / strisce)), y1 = std::floor(H * (da + (a - da) * (i + 1) / strisce));
        if (y1 <= y0) continue;
        rlSetTexture(tex.id);
        rlBegin(RL_QUADS); rlColor4ub(255, 255, 255, 255); rlNormal3f(0, 0, 1);
        rlTexCoord2f(0, y0 / H); rlVertex2f(0, y0); rlTexCoord2f(0, y1 / H); rlVertex2f(0, y1);
        rlTexCoord2f(1, y1 / H); rlVertex2f((float)W, y1); rlTexCoord2f(1, y0 / H); rlVertex2f((float)W, y0);
        rlEnd(); rlDrawRenderBatchActive();
    }
    EndShaderMode(); rlSetTexture(0);
    rlEnableColorBlend(); rlEnableBackfaceCulling();
    rlPopMatrix();
    rlSetMatrixProjection(mp); rlSetMatrixModelview(mv);
    if (fbo) rlEnableFramebuffer(fbo); else rlDisableFramebuffer();
    rlViewport(0, 0, fw, fh); rlSetFramebufferWidth(fw); rlSetFramebufferHeight(fh);
}
RenderTexture2D NuovaTela(int w, int h) {
    rlDrawRenderBatchActive();
    unsigned fb = rlGetActiveFramebuffer();
    RenderTexture2D t = LoadRenderTexture(w, h); SetTextureFilter(t.texture, TEXTURE_FILTER_BILINEAR); SetTextureWrap(t.texture, TEXTURE_WRAP_CLAMP);
    if (fb) rlEnableFramebuffer(fb); else rlDisableFramebuffer();
    return t;
}
const Vector3 NEBBIE[LUOGHI] = { { .80f,.88f,.90f }, { .52f,.68f,.50f }, { .16f,.28f,.48f }, { .10f,.48f,.64f }, { .95f,.72f,.55f }, { .38f,.28f,.22f }, { .66f,.82f,1.0f }, { .16f,.28f,.48f }, { .46f,.70f,.80f }, { .46f,.34f,.32f }, { .86f,.66f,.56f }, { .22f,.28f,.42f }, { .72f,.86f,.94f }, { .24f,.29f,.42f }, { .42f,.24f,.14f }, { .92f,.76f,.62f }, { .90f,.70f,.54f }, { .78f,.86f,.94f } };
// sole sullo schermo (x, y dal basso) e forza dei raggi
const Vector3 RAGGI[LUOGHI] = { { .10f,1.05f,.25f }, { .62f,1.12f,.55f }, { .5f,1.2f,.12f }, { .55f,1.15f,.60f }, { .68f,.62f,.22f }, { .15f,1.1f,.28f }, { .12f,1.1f,.20f }, { .68f,.86f,.18f }, { .3f,1.2f,.0f }, { .10f,1.0f,.45f }, { .12f,.72f,.26f }, { .20f,.90f,.16f }, { .10f,1.1f,.16f }, { .82f,.90f,.14f }, { .5f,1.2f,.14f }, { .12f,1.05f,.10f }, { .16f,1.02f,.10f }, { .14f,1.1f,.09f } };
// quota dell'acqua sullo schermo, forza delle onde, sott'acqua, foschia
const Vector4 TIPI[LUOGHI] = { { .47f,1,0,1 }, { .33f,1,0,1 }, { .36f,1,0,.8f }, { 0,0,1,.5f }, { 0,0,0,.9f }, { .33f,.5f,0,1 }, { 0,0,0,.7f }, { .36f,1,0,1 }, { .40f,0,0,.8f }, { .30f,.0f,0,.8f }, { 0,0,0,.6f }, { 0,0,0,1.3f }, { .42f,1,0,.4f }, { .40f,1,0,.9f }, { 0,0,0,.5f }, { 0,0,0,.4f }, { 0,0,0,.35f }, { 0,0,0,.45f } };
}  // namespace

const char* NomeLuogo(int l) {
    static const char* n[LUOGHI] = { "Stagno delle ninfee", "Bosco della cascata", "Grotta dei cristalli", "In fondo al mare", "Valle dei mulini", "Vecchia fonderia", "Isole nel cielo", "Giardino di notte", "Valle di ghiaccio", "Castello", "Citta' al tramonto", "Cimitero sotto la luna", "Spiaggia delle palme", "Porto di notte", "Sala della pagoda", "Canyon rosso", "Villaggio di frontiera", "Montagne innevate" };
    return l >= 0 && l < LUOGHI ? n[l] : "";
}

scu::Luci LuciDi(int l) {
    scu::Luci u;
    auto C = [](int h) { return Color{ (unsigned char)(h >> 16), (unsigned char)(h >> 8), (unsigned char)h, 255 }; };
    struct D { float x, y, z; int chiave; float f; int cielo, terra, contro; float fc; };
    static const D d[LUOGHI] = {
        { -.5f,.75f,.55f, 0xfff0d6, 1.20f, 0x9ab8d8, 0x5a6a4a, 0xffe8c0, .7f }, { .35f,.85f,.45f, 0xfff2cc, 1.10f, 0x8ab09a, 0x465a34, 0xe8ffc8, .8f },
        { -.3f,.7f,.6f, 0xcfe0ff, .95f, 0x5a78b0, 0x3a3a60, 0x58d8ff, 1.2f }, { .2f,.9f,.45f, 0xc8f4f0, 1.10f, 0x3a90b0, 0x3a6a68, 0x9af0ff, 1.0f },
        { .5f,.6f,.55f, 0xffcf96, 1.20f, 0x8a80b0, 0x70502e, 0xff9a50, 1.3f }, { -.5f,.65f,.6f, 0xffd8b0, 1.05f, 0x6a6e80, 0x6a3a1e, 0xff8a3a, 1.3f },
        { -.45f,.75f,.55f, 0xfff6e4, 1.25f, 0x9ac0f0, 0x8a94a8, 0xffffff, .8f }, { -.35f,.75f,.55f, 0xb8ccff, .95f, 0x4a64a8, 0x2a4a48, 0x60e0ff, 1.2f },
        { -.55f,.65f,.55f, 0xe0ecff, 1.10f, 0x6aa0c8, 0x7a98b0, 0x70ffc0, 1.0f }, { -.5f,.7f,.55f, 0xffe0b8, 1.05f, 0x6a6a90, 0x5a3a28, 0xffa850, 1.1f },
        { -.55f,.6f,.55f, 0xffe0b4, 1.20f, 0x8a98c0, 0x6a5a50, 0xffa860, 1.2f }, { .35f,.7f,.6f, 0xc0d0ff, .95f, 0x4a5c90, 0x2c3440, 0x90b8ff, 1.3f }, { -.5f,.75f,.5f, 0xfff4da, 1.25f, 0x90c0e8, 0x9a7e58, 0xffffff, .8f },
        { -.35f,.7f,.6f, 0xc4d0f8, 1.0f, 0x50628e, 0x34343c, 0xffc070, 1.1f }, { -.4f,.75f,.55f, 0xffd8a8, 1.1f, 0x7a4e38, 0x5a2a14, 0xff8a40, 1.2f },
        { -.55f,.7f,.5f, 0xffe8c4, 1.25f, 0x90a8d0, 0x8a5434, 0xffc890, 1.0f }, { -.55f,.65f,.55f, 0xffe0b4, 1.20f, 0x8898c0, 0x7a5434, 0xffb070, 1.1f }, { -.5f,.7f,.55f, 0xfff2e2, 1.15f, 0x90b4e0, 0x98a8c0, 0xe0f0ff, 1.1f } };
    const D& q = d[std::max(0, std::min(LUOGHI - 1, l))];
    u.dir = { q.x, q.y, q.z }; u.chiave = C(q.chiave); u.forza = q.f; u.cielo = C(q.cielo); u.terra = C(q.terra); u.contro = C(q.contro); u.forzaContro = q.fc;
    return u;
}

int gQualita = 0;   // 0 = si affina mentre si gioca; altrimenti larghezza in pixel, calcolata subito
void CalcolaSubito(int larghezza) { gQualita = larghezza; }

void Fondale::Libera() { if (!IsWindowReady()) { tela = fine = RenderTexture2D{}; return; }      // la finestra e' gia' chiusa: la scheda grafica ha liberato tutto
    if (tela.id) Butta(tela); if (fine.id) Butta(fine); tela = fine = RenderTexture2D{}; luogo = -1; fatto = 1; }
void Fondale::Prepara(int l, float s) {
    l = std::max(0, std::min(LUOGHI - 1, l));
    if (tela.id && luogo == l && seme == s) return;
    if (fine.id) { Butta(fine); fine = RenderTexture2D{}; }
    luogo = l; seme = s;
    int w = gQualita ? gQualita : 400, h = w * 9 / 16;
    if (tela.id && tela.texture.width != w) { Butta(tela); tela = RenderTexture2D{}; }
    if (!tela.id) tela = NuovaTela(w, h);
    Pronta(); gLuogo.V2("uRis", (float)w, (float)h); gLuogo.F("uSeme", s);
    Cuoci(tela, gLuogo, gBianca, gQualita ? 36 : 6);
    fatto = gQualita ? 1.0f : 0.0f; pezzo = 0.004f;
}
void Fondale::Pronta() {
    if (gLuogoQuale != luogo) {
        Scarica(gLuogo);
        std::string fs = std::string("#version 330\n") + FS_LUOGHI_BASE + FS_LUOGO[luogo] + FS_LUOGHI_FINE;
        gLuogo.s = LoadShaderFromMemory(VS2D, fs.c_str());
        // se la scheda grafica non regge il paesaggio, un cielo sfumato al suo posto
        if (!gLuogo.s.id || gLuogo.s.id == rlGetShaderIdDefault()) gLuogo.s = LoadShaderFromMemory(VS2D, "#version 330\nin vec2 fragTexCoord;out vec4 finalColor;void main(){finalColor=vec4(mix(vec3(.62,.74,.86),vec3(.20,.34,.56),fragTexCoord.y),1.);}");
        gLuogo.ok = true; gLuogoQuale = luogo;
    }
    if (!gBianca.id) { Image i = GenImageColor(4, 4, WHITE); gBianca = LoadTextureFromImage(i); UnloadImage(i); }
}
void Fondale::Affina() {
    if (!tela.id || fatto >= 1) return;
    if (!fine.id) fine = NuovaTela(1920, 1080);
    // quanto lavoro fare in questo fotogramma: di piu' se la scheda e' veloce, di meno se rallenta
    float ft = GetFrameTime();
    if (ft < 0.0185f) pezzo = std::min(0.05f, pezzo * 1.12f); else if (ft > 0.022f) pezzo = std::max(0.0012f, pezzo * 0.6f);
    Pronta(); gLuogo.V2("uRis", 1920, 1080); gLuogo.F("uSeme", seme);
    float f = std::min(1.0f, fatto + pezzo);
    Cuoci(fine, gLuogo, gBianca, 1, fatto, f);
    fatto = f;
    if (fatto >= 1) { Butta(tela); tela = fine; fine = RenderTexture2D{}; }
}
void Fondale::Disegna(float t, Vector2 o, float velo, Color tinta) const {
    if (!tela.id) return;
    Carica(gFondale, FS_FONDALE);
    int l = std::max(0, luogo);
    gFondale.F("uT", t); gFondale.V2("uOcchio", o.x, o.y); gFondale.F("uVelo", velo);
    gFondale.V3("uNeb", NEBBIE[l].x, NEBBIE[l].y, NEBBIE[l].z); gFondale.V3("uSole", RAGGI[l].x, RAGGI[l].y, RAGGI[l].z);
    gFondale.V4("uTipo", TIPI[l].x, TIPI[l].y, TIPI[l].z, TIPI[l].w);
    BeginShaderMode(gFondale.s);
    // la tela e' capovolta (come tutte le RenderTexture): v = 0 in basso
    rlSetTexture(tela.texture.id); rlBegin(RL_QUADS); rlColor4ub(tinta.r, tinta.g, tinta.b, 255); rlNormal3f(0, 0, 1);
    rlTexCoord2f(0, 1); rlVertex2f(0, 0); rlTexCoord2f(0, 0); rlVertex2f(0, 1080); rlTexCoord2f(1, 0); rlVertex2f(1920, 1080); rlTexCoord2f(1, 1); rlVertex2f(1920, 0);
    rlEnd(); rlSetTexture(0);
    EndShaderMode();
}

void Terreno::Libera() { if (!IsWindowReady()) { tela = RenderTexture2D{}; mappa = Texture2D{}; return; }
    if (tela.id) Butta(tela); if (mappa.id) UnloadTexture(mappa); tela = RenderTexture2D{}; mappa = Texture2D{}; }
void Terreno::Prepara(const std::vector<unsigned char>& c, int l, int a, float cella, Vector2 o, int roba, float s, Color tinta, int L, int A) {
    if (mappa.id) UnloadTexture(mappa);
    Image im = GenImageColor(l, a, BLANK); ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    for (int i = 0; i < l * a; i++) { unsigned char* q = (unsigned char*)im.data + i * 4; q[0] = q[1] = q[2] = c[i]; q[3] = 255; }
    mappa = LoadTextureFromImage(im); UnloadImage(im);
    if (tela.id && (tela.texture.width != L || tela.texture.height != A)) { Butta(tela); tela = RenderTexture2D{}; }
    if (!tela.id) tela = NuovaTela(L, A);
    Carica(gTerreno, FS_TERRENO);
    gTerreno.V2("uRis", (float)L, (float)A); gTerreno.V2("uGri", (float)l, (float)a); gTerreno.V2("uOri", o.x, o.y); gTerreno.F("uC", cella);
    gTerreno.I("uRoba", roba); gTerreno.F("uSeme", s); gTerreno.F("uForza", forza); gTerreno.I("uManto", manto); gTerreno.V3("uTinta", tinta.r / 255.0f, tinta.g / 255.0f, tinta.b / 255.0f);
    Cuoci(tela, gTerreno, mappa, 12);
}
void Terreno::Disegna(Color tinta) const { if (tela.id) DrawTextureRec(tela.texture, { 0, 0, (float)tela.texture.width, -(float)tela.texture.height }, { 0, 0 }, tinta); }
const char* NomeRoba(int r) { static const char* n[ROBE] = { "Pietra col muschio", "Tronchi", "Roccia di grotta", "Corallo", "Mattoni", "Metallo coi bulloni", "Marmo", "Terra e radici", "Ghiaccio", "Pietra da castello" }; return r >= 0 && r < ROBE ? n[r] : ""; }
void Terreno::Ombra(Vector2 s, float f) const {
    if (!tela.id) return;
    Carica(gOmbra, FS_OMBRA);
    BeginShaderMode(gOmbra.s);
    DrawTextureRec(tela.texture, { 0, 0, (float)tela.texture.width, -(float)tela.texture.height }, s, Color{ 0, 0, 0, (unsigned char)(255 * std::min(1.0f, f)) });
    EndShaderMode();
}

void Cubo::Libera() { if (tela.id && IsWindowReady()) Butta(tela); tela = RenderTexture2D{}; }
void Cubo::Prepara(int roba, Color so, Color la, float usura, float luce, int lato) {
    if (tela.id && tela.texture.width != lato) Libera();
    if (!tela.id) tela = NuovaTela(lato, lato);
    if (!gBianca.id) { Image i = GenImageColor(4, 4, WHITE); gBianca = LoadTextureFromImage(i); UnloadImage(i); }
    Carica(gCubo, FS_CUBO); auto Li = [](unsigned char v) { return std::pow(v / 255.0f, 2.2f); };
    gCubo.V2("uRis", (float)lato, (float)lato); gCubo.V3("uSopra", Li(so.r), Li(so.g), Li(so.b)); gCubo.V3("uLati", Li(la.r), Li(la.g), Li(la.b)); gCubo.F("uSeme", usura); gCubo.F("uLuce", luce); gCubo.I("uRoba", roba);
    Cuoci(tela, gCubo, gBianca, 1);
}
void Cubo::Disegna(Vector2 c, float larg, Color t, float rot) const {
    if (!tela.id) return;
    // il rombo di sopra (lato 1, visto di tre quarti) e' largo 1.414 su 1.8 del riquadro
    float w = larg * 1.8f / 1.41421f, ay = 0.5f - 0.5f * 0.8165f / 1.8f * 1.0f;
    DrawTexturePro(tela.texture, { 0, 0, (float)tela.texture.width, -(float)tela.texture.height }, { c.x, c.y, w, w }, { w * 0.5f, w * ay }, rot, t);
}
void IniziaBolle(float t) { Carica(gBolle, FS_BOLLE); if (!gBianca.id) { Image i = GenImageColor(4, 4, WHITE); gBianca = LoadTextureFromImage(i); UnloadImage(i); } gBolle.F("uT", t); BeginShaderMode(gBolle.s); rlSetTexture(gBianca.id); }
void Bolla(Vector2 c, float r, Vector2 f, float gradi, Color t, float pieno, float fase) {
    float a = gradi * DEG2RAD, ca = std::cos(a), sa = std::sin(a);
    float U = 4 * std::floor(std::fmod(std::fabs(fase), 50.0f)) + 1, V = 4 * std::floor(std::max(0.0f, std::min(1.0f, pieno)) * 10) + 1;
    rlBegin(RL_QUADS); rlColor4ub(t.r, t.g, t.b, t.a);
    const float q[4][2] = { { -1, -1 }, { -1, 1 }, { 1, 1 }, { 1, -1 } };
    for (auto& k : q) { float x = k[0] * r * 1.06f, y = k[1] * r * 1.06f;
        // si allunga lungo 'gradi' ma il disegno (riflessi) resta dritto
        float u = (x * ca + y * sa) * f.x, w = (-x * sa + y * ca) * f.y;
        rlTexCoord2f(U + (k[0] * 0.5f + 0.5f), V + (k[1] * 0.5f + 0.5f)); rlVertex2f(c.x + u * ca - w * sa, c.y + u * sa + w * ca); }
    rlEnd();
}
void FineBolle() { rlSetTexture(0); EndShaderMode(); }

void Macchia(int tipo, Vector2 c, float r, Color col, float gradi, float allunga) {
    tipo = std::max(0, std::min(4, tipo));
    if (!gMac[tipo].id) {
        const int N = 128; Image im = GenImageColor(N, N, BLANK); ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); unsigned char* q = (unsigned char*)im.data;
        auto Rum = [](float x, float y) { float s = 0, a = 0.5f; for (int o = 0; o < 4; o++) { auto h = [](int i, int j) { unsigned v = (unsigned)i * 374761393u + (unsigned)j * 668265263u; v = (v ^ (v >> 13)) * 1274126177u; return ((v ^ (v >> 16)) & 0xffff) / 65535.0f; };
            int i = (int)std::floor(x), j = (int)std::floor(y); float f = x - i, g = y - j; f = f * f * (3 - 2 * f); g = g * g * (3 - 2 * g);
            s += a * ((h(i, j) * (1 - f) + h(i + 1, j) * f) * (1 - g) + (h(i, j + 1) * (1 - f) + h(i + 1, j + 1) * f) * g); x = x * 2 + 3.7f; y = y * 2 + 1.3f; a *= 0.5f; } return s; };
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
            float u = (x + 0.5f) / N * 2 - 1, v = (y + 0.5f) / N * 2 - 1, d = std::sqrt(u * u + v * v), a = 0, b = 1;
            if (tipo == 0) { a = std::max(0.0f, 1 - d); a = a * a * (3 - 2 * a); a *= a; }
            else if (tipo == 1) { float n = Rum(u * 2.4f + 9, v * 2.4f + 5); a = std::max(0.0f, std::min(1.0f, (1 - d) * 1.9f - (1 - n) * 0.9f)); a = a * a * (3 - 2 * a) * 0.9f; b = 0.72f + 0.45f * n - 0.18f * v; }
            else if (tipo == 2) { a = d < 0.80f ? 1.0f : std::max(0.0f, 1 - (d - 0.80f) / 0.1f); float z = std::sqrt(std::max(0.0f, 1 - d * d / 0.75f)); b = 0.45f + 0.55f * (1 - z); a *= 0.45f + 0.5f * (1 - z); float l = std::max(0.0f, 1 - std::sqrt((u + 0.3f) * (u + 0.3f) + (v + 0.34f) * (v + 0.34f)) / 0.22f); b += l * 2; a = std::min(1.0f, a + l); }
            else if (tipo == 3) { float k = (d - 0.84f) / 0.085f; a = std::exp(-k * k); if (d < 0.84f) a = std::max(a, 0.22f * d * d); if (d > 0.98f) a = 0; }
            else { float s1 = std::max(0.0f, 1 - std::fabs(u)) * std::exp(-std::fabs(v) * 26) + std::max(0.0f, 1 - std::fabs(v)) * std::exp(-std::fabs(u) * 26); a = std::min(1.0f, s1 + std::exp(-d * d * 40)); a *= std::max(0.0f, 1 - d * 0.9f); }
            unsigned char g = (unsigned char)(255 * std::max(0.0f, std::min(1.0f, b)));
            unsigned char* p = q + (y * N + x) * 4; p[0] = p[1] = p[2] = g; p[3] = (unsigned char)(255 * std::max(0.0f, std::min(1.0f, a)));
        }
        gMac[tipo] = LoadTextureFromImage(im); UnloadImage(im); GenTextureMipmaps(&gMac[tipo]); SetTextureFilter(gMac[tipo], TEXTURE_FILTER_TRILINEAR);
    }
    float w = 2 * r * allunga, h = 2 * r;
    DrawTexturePro(gMac[tipo], { 0, 0, 128, 128 }, { c.x, c.y, w, h }, { w / 2, h / 2 }, gradi, col);
}
void ChiudiAmbiente() { Scarica(gFondale); Scarica(gOmbra); Scarica(gCubo); Scarica(gTerreno); Scarica(gBolle); Scarica(gLuogo); gLuogoQuale = -1; for (auto& t : gMac) { if (t.id) UnloadTexture(t); t = Texture2D{}; } if (gBianca.id) UnloadTexture(gBianca); gBianca = Texture2D{}; }

}  // namespace amb
