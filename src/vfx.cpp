// MALZ Hollow Purple | 30 fps CPU compositor. Compile through render.py.
#include <sys/stat.h>
#include <omp.h>
#include<bits/stdc++.h>
#include<fcntl.h>
#include<sys/mman.h>
#include<unistd.h>
using namespace std;
constexpr float PI=3.14159265359f,TAU=PI*2;
inline float sat(float x){return max(0.f,min(1.f,x));}
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline float sc(float x){return x*x*(3-2*x);}
inline float sm(float a,float b,float x){return sc(sat((x-a)/(b-a)));}
inline float sq(float v){return v*v;}
inline float bell(float v){return 1/(1+v*v);}
inline float ga(float v){return 1/sq(1+v*v);}
inline float fract(float x){return x-floorf(x);}
struct V{
 float x=0,y=0;
 V operator+(V v)const{return {x+v.x,y+v.y};}
 V operator-(V v)const{return {x-v.x,y-v.y};}
 V operator*(float a)const{return {x*a,y*a};}
 V rot(float a)const{float s=sinf(a),c=cosf(a);return {x*c-y*s,y*c+x*s};}
 float len()const{return sqrtf(x*x+y*y);}
 float dot(V v)const{return x*v.x+y*v.y;}
 V perp()const{return {-y,x};}
};
inline V polar(float a,float r=1){return {cosf(a)*r,sinf(a)*r};}
struct C{
 float r=0,g=0,b=0;
 C operator+(C v)const{return {r+v.r,g+v.g,b+v.b};}
 C operator-(C v)const{return {r-v.r,g-v.g,b-v.b};}
 C operator*(float a)const{return {r*a,g*a,b*a};}
 C operator*(C v)const{return {r*v.r,g*v.g,b*v.b};}
 void operator+=(C v){r+=v.r;g+=v.g;b+=v.b;}
 float lum()const{return r*.28f+g*.60f+b*.12f;}
};
template<class T> T mix(T a,T b,float u){return a+(b-a)*u;}
constexpr C white{1,1,1}, violet{.291f,.016f,1.f}, uv{.174f,.053f,1.f}, pink{.71f,.055f,.95f},lilac{.615f,.36f,1.f},ice{.18f,.56f,1.f};
const C base[]={C{.012,.112,1},C{1,.008,.038},violet};
const C hot[]={C{.018,.40,1},C{1,.19,.043},C{.49,.191,1}};
const C shad[]={C{.005,.014,.145},C{.19,.002,.018},C{.058,.002,.14}};
inline uint32_t hash32(uint32_t x){x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;x^=x>>16;return x;}
float rd(int i){return float(hash32(i))/4294967296.f;}
float rn(int i){return rd(i)*2-1;}
float field[65536];
inline float no2(float x,float y){
 int i=floorf(x),j=floorf(y);float u=sc(x-i),v=sc(y-j);
 int a=i+251*j;
 return lerp(lerp(field[a&65535],field[(a+1)&65535],u),lerp(field[(a+251)&65535],field[(a+252)&65535],u),v);
}
inline float noise(float x,float y,float z){
 int i=floorf(x),j=floorf(y),k=floorf(z);
 float u=sc(x-i),v=sc(y-j),w=sc(z-k);int a=i+251*j+11351*k;
 auto l=[&](int n){return lerp(lerp(field[n&65535],field[(n+1)&65535],u),lerp(field[(n+251)&65535],field[(n+252)&65535],u),v);};
 return lerp(l(a),l(a+11351),w);
}
inline float fb(float x,float y,float z,int oct=5,float fall=.515f){
 float r=0,s=.575;
 for(int i=0;i<oct;i++){
  r+=s*noise(x,y,z);s*=fall;
  float t=x*1.72f-y*1.108f+17.23f;
  y=x*1.108f+y*1.72f+2.41f;x=t;z=z*1.76f+27.74f;
 }
 return r;
}
#include "track.h"
int S=1,W=540,H=960;
unsigned char *src;
struct Ball{
 V p;float r;int k;float power;V axis;float finger;float boost;
};
struct Shock{V p;float r,amp,ellipse,tilt; C col;};
struct Frame{
 int n;float f,tm;vector<Ball> balls;vector<Shock> waves;
 vector<C> light,scene;vector<unsigned char> out;
 float dim,burst,shake,push,impact,zoom,blur,ca,occ;
 V at,shift,focus;
 Frame(int i):n(i),f(timemap(i)),tm(i/30.f),light(W*H),scene(W*H),out(W*H*3){
  float separate=sm(166,162,f);
  if(f>=99&&f<=165){
   V tip=first[int(f)];
   float angle=.53f*sm(105,99,f)-.09f*sm(105,110,f)+.14f*sm(123,135,f)-.16f*sm(153,162,f)+.17f*sm(162,165,f);
   V up=V{0,-1}.rot(-angle);
   float r=(40+5*sm(111,124,f)+5*ga((f-105)/2.2f)-5*sm(126,132,f)-7*sm(156,164,f))*sm(98,104,f);
   balls.push_back({tip+up*(r*.78f),r,0,sm(98,102,f)*separate,up,1,ga((f-104)/1.9f)});
  }
  if(f>=136&&f<=165){
   V tip=second[int(f)];V up=V{0,-1}.rot(-.55f+.42f*sm(138,158,f));
   float r=(41+5*ga((f-141)/2.f)-8*sm(156,164,f))*sm(135,141,f);
   balls.push_back({tip+up*(r*.76f),r,1,sm(135,139,f)*separate,up,1,ga((f-141)/1.9f)});
  }
  if(f>=164&&f<=261){
   Point q=orb(f);V p={q.x,q.y};
   float shock=ga((f-167)/2.1f)+ga((f-217.5f)/1.7f)+ga((n-228)/2.3f)+ga((f-240)/1.5f);
   balls.push_back({p,q.r,2,sm(163.5,166,f),{0,-1},sm(197,191,f),shock});
  }
  occ=sm(227,230,n)*sm(257,253,n);
  float a=ga((f-104)/2),b=ga((f-141)/2),c=ga((f-167)/2),d=ga((f-217)/1.9f),e=ga((n-228)/2),g=ga((f-240)/2.2f);
  burst=f-261;
  impact=sm(253,261,f)*sm(283,264,f);
  dim=sm(89,104,f)*(.26f+.10f*sm(130,140,f)+.1f*sm(157,166,f)+.09f*sm(196,215,f)-.17f*sm(217,226,f)+.15f*sm(243,259,f))*sm(307,282,f);
  shake=1.8f*(a+b)+4*c+5*d+3*e+3*g+sm(190,216,f)*sm(219,215,f)*1.4f+2.7f*sm(247,258,f)*sm(263,258,f)+sm(259,262,f)*expf(-max(burst,0.f)/11)*19;
  shift={rn(n*87+32)*shake,rn(n*131+76)*shake};
  at=balls.empty()?V{267,475}:balls.back().p;
  if(f>=261)at={270,472};
  focus={270,480};
  push=sm(213,231,f)*sm(248,237,f);
  zoom=1+.045f*sm(5,48,f)*sm(92,53,f)+.02f*sm(94,125,f)+.035f*sm(155,189,f)*sm(195,191,f)+.055f*sm(195,214,f)*sm(220,217,f)
    +.30f*push+.022f*shake+.027f*sm(254,259,f);
  focus=mix(focus,united[227],push);focus=mix(focus,V{367,309},sm(5,48,f)*sm(92,53,f));
  blur=.003f*shake+.054f*impact;blur*=1-.63f*sm(2,8,burst); ca=shake*.29f+impact*2;
  auto wave=[&](float age,V loc,float r,float speed,float L,C color,float el=1,float tilt=0){
   if(age>=0&&age<L)waves.push_back({loc,r+speed*age,sm(L,0,age),el,tilt,color});
  };
  if(f>=103&&f<115)wave(f-103,balls[0].p,39,21,12,hot[0],.82,-.3);
  if(f>=140&&f<152)wave(f-140,balls[1].p,40,21,12,hot[1],.86,.35);
  if(f>=166&&f<181){wave(f-166,at,51,30,15,lilac);wave(f-167,at,58,34,10,pink,.43,-.16);}
  wave(f-217,united[217],84,34,10,lilac,.68,-.15);
  wave(n-228,united[225],39,21,13,lilac,.88,.38);
  wave(f-239,united[239],46,29,13,hot[2],.74,.41);
  wave(f-251,united[251],86,40,10,lilac);
  wave(burst,{270,470},30,76,11,lilac);
  wave(burst-4,{270,470},22,45,17,pink);
 }
 void line(V p,V q,float w,C ink){
  if(w<.03f)return;
  p=p*S;q=q*S;float rad=w*S*.5f;
  int lx=max(0,int(min(p.x,q.x)-rad-1)),hx=min(W-1,int(max(p.x,q.x)+rad+1)),
    ly=max(0,int(min(p.y,q.y)-rad-1)),hy=min(H-1,int(max(p.y,q.y)+rad+1));
  V v=q-p;float inv=1/(v.dot(v)+.00001f);
  for(int y=ly;y<=hy;y++)for(int x=lx;x<=hx;x++){
   V u={x+.5f-p.x,y+.5f-p.y};u=u-v*sat(u.dot(v)*inv);
   float alpha=sat(rad+.64f-u.len())*min(1.f,rad*1.85f);
   light[y*W+x]+=ink*alpha;
  }
 }
 void beam(V p,V q,float w,C ink,float intensity=1){
  line(p,q,5*w,ink*(intensity*.085f));line(p,q,w*2,ink*(intensity*.33f));line(p,q,w,mix(ink,white,.59)*intensity);
 }
 void bolt(V a,V b,int seed,float w,C col,float power,int fork=1,float jag=.11f){
  V v=b-a;float L=v.len();int count=std::clamp(int(L*.57f),8,130);
  V N=v.perp()*(1/(L+.001f));V old=a;
  float os=rd(seed)*340,phase=floorf((n+rd(seed+7)*7)*.44f);
  float j=rn(seed+22)*.15f;
  for(int i=1;i<=count;i++){
   float z=float(i)/count, s=sinf(z*PI);float t=os+z*4;
   float wiggle=no2(t,phase)+.52f*no2(2.4f*t,phase+9)+.31f*no2(5.1f*t,phase+9)+.18f*no2(12.3f*t,phase+12);
   V next=a+v*z+N*(L*(s*j+wiggle*jag*min(s*3,1.f)));
   float rw=w*(1-z*.79f)*(.98f+rn(seed+i)*.26f);
   beam(old,next,rw,col,power*(1-.5f*z));
   if(fork&&i==count*2/5)bolt(next,next+v.rot(rn(seed+209)*1.32f)*.41f,seed+37,w*.47f,col,power*.75f,0,.15);
   old=next;
  }
 }
 void bits();
 C plasma(C bg,V pt,const Ball& B,C src0,float& oc);
 C blast(C bg,V p);
 void compose();
 void finish();
 void draw(){bits();compose();finish();}
};
void Frame::bits(){
 if(f<90)return;
 if(balls.size()>=2&&f>=140&&f<=165){
  V h=balls[1].p,k=balls[0].p;
  for(int i=0;i<3;i++){
   float u=i*.5f-0.5f;
   V mid=mix(h,k,.5)+V{0,u*25+rn(n/2)*11};
   float power=(.25f+sm(147,164,f))*(.62f+.35f*rn(i+n/2));
   bolt(h,mid,211+i,1.9,hot[1],power,1,.13);
   bolt(k,mid,412+i,1.9,hot[0],power,1,.13);
  }
 }
 for(auto B:balls){
  V p=B.p;float r=B.r;int k=B.k;int seed=k*17771+904;
  float u=B.power,amp=B.boost;
  if(r<4)continue;
  // The main glowing filaments on oblique orbital planes
  for(int i=0;i<(k==2?13:8);i++){
   int id=seed+81*i;
   float th=rd(id)*TAU+tm*((i%2?1:-1)*(.63f+rd(id+34)));
   float head=tm*(5+rd(id+2)*4.6f)+rd(id+4)*TAU;
   float size=r*(1.09f+.85f*sq(rd(id+3)));
   float el=.205f+.63f*rd(id+27);
   float phase=tm*4+rd(id+773)*20;
   float len=.85f+rd(id+8)*2.93f;
   float width=(.65f+2.15f*sq(rd(id+5)))*min(1.7f,.52f+r/98);
   C col=k==2?mix(uv,pink,rd(id+93)):mix(base[k],hot[k],rd(id+93));
   V prev{};
   int count=clamp(int(len*r*.65f),40,180);
   for(int j=0;j<=count;j++){
    float t=float(j)/count,a=head-len*t;
    V v=V{cosf(a),sinf(a)*el}.rot(th);
    float height=sin(a);
    float d=1+.047f*no2(v.x*7+id,v.y*7+phase)+.015f*no2(v.x*23,v.y*23+phase);
    V pt=p+v*(size*d);
    if(j>0&&(height>0||(pt-p).len()>r*.99f)){
     float alpha=(.45f+.21f*sinf(phase))*(1-t)*u*(.65f+.35f*sm(.25,.85f,(pt-p).len()/r));
     line(prev,pt,width*4,col*(alpha*.17f));
     line(prev,pt,width*(1.07f-.88f*t),mix(col,white,.22f)*(alpha*1.13f));
    }
    prev=pt;
   }
  }
  // Lightning and branches
  int qty=(k==2?10:7)+int(amp*6);
  for(int i=0;i<qty;i++){
   int id=seed+33*i; float time=(n+rd(id+2)*10)/4.74f;
   float life=fract(time);int tok=id+int(time)*37;
   float ang=rd(tok+2)*TAU+life*.18f;
   float L=1.4f+rd(tok+41)*1.52f+amp*1.8f;
   V start=p+polar(ang,r*.8f),end=p+polar(ang+rn(tok+1)*.35f,r*L);
   float w=(.85f+2.6f*sq(rd(tok+3)))*min(1.7f,.66f+r/148);
   float pow=sinf(life*PI)*(.58f+.83f*rd(tok+534));
   C ink=k==2?mix(violet,pink,rd(tok+74)*.8f):base[k];
   bolt(start,end,tok,w,ink,u*pow,1,.139);
  }
  // Ionised air along the fingers
  if(B.finger>.01f){
   for(int i=0;i<(k==2?4:2);i++){
    V end=p-B.axis*(r*.7f+66+42*rd(seed+i+int(n/4)))+B.axis.perp()*((i%2?1:-1)*(k==2?32:15));
    bolt(p-B.axis*r*.54f,end,seed+i*13,1.36f,hot[k],B.finger*u*(.52f+.24f*rn(n/2+seed+i)));
   }
  }
  // Fine embers and streaks
  for(int i=0;i<(k==2?308:190);i++){
   int id=seed+i*65;
   float age=tm*(.91f+rd(id+1)*1.67f)+rd(id+8);
   float t=fract(age);id+=int(age)*29;
   bool drawin=rd(id+33)<(f>=194&&f<217?.93:.32);
   float a=rd(id+68)*TAU,L=1.4f+rd(id+4)*4.36f;
   float rad=r*(drawin?1+L*(1-t):.84f+L*t*(1.42f-.42f*t));
   V ray=polar(a+(drawin?-1:1)*t*(.14f+rd(id+24)*.82f));
   V pos=p+ray*rad+V{0,-t*t*43};
   float len=(1.4f+sq(rd(id+7))*12)*(1+amp*1.2f);
   V direction=ray.rot(.29f+rn(id+2)*.28f)*len;
   C ink=k==2?mix(uv,pink,rd(id+77)):mix(base[k],hot[k],rd(id+76));
   float mass=rd(id+99),power=(.22f+rd(id+15)*1.12f)*sinf(t*PI)*u;
   float w=.58f+2*mass*mass;
   line(pos,pos+direction,w*2.5f,ink*(power*.21f));
   line(pos,pos+direction*.82f,w,mix(ink,white,.29f)*power);
   if(mass>.93f){
    line(pos,pos+direction*.25f,w*1.18f,white*power);
    line(pos-ray.perp()*5,pos+ray.perp()*5,.9f,ink*power);
   }
  }
 }
 // Converging streaks as the two orbs fuse
 if(f>=165&&f<185)for(int i=0;i<140;i++){
  int id=990+i*31;float life=(f-165)/(11+rd(id+1)*12);
  if(life>1)continue;
  float a=rd(id)*TAU;V v=polar(a+life*1.65f);
  V start=at+v*(49+life*(135+rd(id+5)*198));
  line(start,start+v.rot(.49f)*((1-life)*48),rd(id+11)*3+.4f,(i%2?hot[0]:hot[1])*sq(1-life)*1.6f);
 }
 // Comet tracks, hand launch and hand return
 if((f>=217&&f<227)||(f>=240&&f<258)){
  float start=f<230?216:239;float power=sm(start,start+2,f)*sm(start+11,start+6,f);
  for(int i=0;i<47;i++){
   V prev{};
   for(int j=0;j<=24;j++){
    float t=float(j)/24;float ft=max(start,f-t*7.f);Point st=orb(ft);
    float a=TAU*rd(i*32+1)+t*2+tm*6;V pos=V{st.x,st.y}+polar(a,st.r*(.57f+rd(97*i)*.68f)*(1-t*.76f));
    if(j>0)line(prev,pos,(1-t)*(1.4f+rd(i*51)*8),mix(uv,pink,rd(i*36+2))*((1-t)*.34f*power));
    prev=pos;
   }
  }
 }
 // Sharp tapered strokes from the centre of the action
 float rush=sm(213,218,f)*sm(226,220,f)+sm(239,253,f)*sm(273,263,f);
 if(rush>0)for(int i=0;i<165;i++){
  float a=rd(i*67)*TAU;
  V ray=polar(a);
  float age=fract(rd(i*5+221)+tm*(2.2f+rd(i*56)*2.5f));
  float r=(.47f+age*.82f)*min(302/(abs(ray.x)+.01f),559/(abs(ray.y)+.01f));
  V p=mix(V{270,480},at,.57f)+ray*r;
  float len=r*(.2f+rd(i*24)*.51f);
  C ink=mix(uv,white,rd(i*73))*(rush*.46f*sinf(age*PI));
  for(int j=0;j<6;j++)line(p+ray*(len*j/6),p+ray*(len*(j+1)/6),(.36f+rd(13*i)*2.61f)*(.2f+j*.2f),ink*(.2f+j*.14f));
 }
 float s=burst;
 if(s>=-1){
  for(int i=0;i<34&&s<19;i++){
   float a=rd(i*12+3)*TAU;
   V start=at+polar(a,64+s*18);
   V end=at+polar(a+.21f*rn(i*613),195+rd(i*841)*305+s*25);
   bolt(start,end,981+i*71,2+rd(i*432)*5,mix(uv,pink,rd(i+681)),sm(17,1,s)*.60f,1,.095f);
  }
  for(int i=0;i<828;i++){
   int id=61*i+291;
   float age=s-rd(id+1)*12;
   if(age<0)continue;
   float life=(17+rd(id+2)*30);
   if(age>=life)continue;
   float a=TAU*rd(id+3),velocity=3+65*sq(rd(id+4)),r=rd(id+11)*98+velocity*age/(1+age*.027f);
   V v=polar(a),p=at+v*r+V{rn(id+86)*age,age*age*.28f-age*4};
   float w=.46f+3.7f*sq(rd(id+6)),len=(.1f+rd(id+7))*velocity/(1+age*.20f);
   float intensity=(.25f+rd(id+10)*1.8f)*sm(life,5,age)*sm(42,34,s);
   V dir=v*len+V{0,age*.17f-1};
   C color=i%5==0?C{1,.35,.15}:mix(violet,pink,rd(id+8));
   beam(p,p+dir,w,color,intensity);
   if(rd(id+41)>.95f)line(p,p,w*5,color*intensity*.25f);
  }
 }
}
C Frame::plasma(C bg,V pt,const Ball& B,C raw,float& oc){
 V delta=pt-B.p;float r=B.r;
 float d=delta.len()/r;if(d>8.5f)return bg;
 int k=B.k;float boost=B.boost;
 C col=base[k],hi=hot[k],dark=shad[k];
 float a=B.power;
 float loc=sm(8.5,6,d);
 float skin=sm(.026,.14,raw.r-raw.g)*sm(.006,.1,raw.r-raw.b);
 float u=delta.dot(B.axis.perp()),v=-delta.dot(B.axis);
 float pulse=1+.045f*sinf(tm*27)+boost*.62f;
 float grip=0;
 if(k==2&&occ>.01f&&d<2.7f){
  float h=sm(.016,.085,raw.r-raw.g)*sm(.02,.076,raw.r-raw.b);
  grip=occ*sm(5,17,v+.28f*u)*h*sm(1.9,1,d);
  oc=max(oc,grip*.84f);
 }
 float finger=sm(.32f,.95f,v/r)*sm(165,34,v-r*.78f)*sm(k==2?72:42,k==2?43:22,abs(u))*B.finger;
 // Local tone and illumination on the original plate
 float lit=bell(d*.56f)*loc;
 bg=bg*(1-(.36f-.23f*skin)*lit*a);
 bg+=col*(lit*(.19f+.42f*skin+.25f*raw.lum())*pulse*a);
 bg+=hi*(lit*(.09f+.15f*skin)*a);
 bg=mix(bg,bg*(col*.56f+white*.31f)+col*.42f+hi*(.16f+.32f*raw.lum()),a*finger*(.51f+.45f*skin));
 if(d>3.25f)return bg;
 V norm=delta*(1.f/r);
 float t=tm*(k==2?1.22f:1.64f)+k*27;
 // Fractal gas in differentially rotating coordinates
 V p=norm.rot((k==1?-1:1)*(.79f*t-1.49f*logf(d+.14f)));
 float w=fb(p.x*2.27f,p.y*2.27f,t,4);
 float j=fb(p.x*2.92f+7,p.y*2.92f,t*.79f,4);
 float m=fb(p.x*4+w*1.73f,p.y*4+j*1.73f,t*1.47f,5,.54);
 float rim=d+.122f*w+.068f*m+.063f*j;
 float outer=sm(3.21,2.13,d);
 float density=sm(1.43,.81,rim-.57f*m);
 float fil=ga((rim-1.03f+.33f*j+.37f*m)*21);
 float corona=sm(2.29f,.89f,d-.57f*m)*sm(-.24f,.44f,m+w*.52f+j*.26f);
 float glare=bell((d-.87f)*3.65f);
 C ext=col*(corona*1.36f+glare*.48f+density*.42f)+hi*(fil*.74f+glare*.21f);
 bg+=ext*(a*outer*pulse*(1-grip*.82f));
 if(d>1.54f)return bg;
 float edge=ga((rim-1)*33),edge2=ga((rim-.96f+.075f*m)*56);
 float sf=sqrtf(sat(1-d*d));
 float swirl=fb(p.x*5+j,p.y*5+w,t*.71f+sf*1.72f,5,.57);
 float hotflow=abs(swirl+j*.31f+m*.58f);
 float vein=ga((.045f-hotflow)*22.f)+.53f*ga((.33f-hotflow)*30.f);
 float shell=ga((rim-.94f)*7.75f);
 float middle=ga((d-.55f+.38f*m-.2f*w)*12);
 float light=sm(-.31f,.62f,m+.55f*w+.42f*swirl+.11f*j);
 float coreD=d+.104f*w+.095f*m+.07f*swirl;
 float core=bell(coreD*3.63f);
 C surface=dark*(.67f+light)+col*(.13f+.88f*light+.28f*vein+.53f*shell+.31f*middle)
   +hi*(.97f*sq(light)+vein*.28f+.48f*shell+.57f*middle+.53f*core)+white*(.18f*sq(vein)+.35f*sq(middle));
 if(k==2)surface+=pink*(sm(-.22,.35,j+w*.64f)*(.16f+.18f*shell));
 if(k==0)surface+=ice*(vein*.19f);
 surface+=hi*(1.20f*core)+white*(2.83f*sq(core)*(.76f+.24f*core)+.09f*core);
 surface=surface*(.94f+.2f*pulse);
 surface+=white*(edge*.89f+edge2*.71f)+hi*(edge*1.24f+edge2*.57f);
 float cover=sm(1.105,.976,rim);
 bg=mix(bg,surface,a*cover*(1-grip));
 bg+=(col*.20f+hi*.16f)*(grip*sm(1.39,.61,d));
 bg+=(hi*.59f+white*.57f)*(a*(1-grip)*edge);
 return bg;
}
C Frame::blast(C bg,V p){
 float s=burst;
 if(s<0)return bg;
 V v=p-at;float r=v.len(),a=atan2f(v.y,v.x);
 float rad=68+67*s/(1+.096f*s);
 float zoom=1/(.78f+.087f*s);
 V u=v*(.009f*zoom);
 float t=s*.063f;
 float w=fb(u.x*.89f,u.y*.89f+t*.69f,t,5,.54);
 float n=fb(u.x*1.58f+w,u.y*1.58f+w*.33f+t,t*1.66f,6,.53);
 float q=fb(u.x*3.5f+n*1.4f,u.y*3.5f+w*1.35f+t*2,t+2,6,.55);
 float pl=fb(v.x*.006f+q*.65f+t*.79f,v.y*.006f+w*.53f+t*2.1f,t*.67f,5);
 float rr=r/(rad+1);
 float ray=fb(cosf(a)*16,sinf(a)*16,t*.84f,4);
 float spear=sq(sm(.02f,.48f,ray));
 float d=rr+w*.38f+n*.47f+q*.27f-.59f*spear;
 float fire=sm(1.64,.32,d)*sm(21,4,s);
 float ring=ga((d-.91f)*9);
 float gas=n+.55f*q+.34f*w+.35f*pl+.22f*ray+fb(v.x*.027f*zoom+q*.73f,v.y*.027f*zoom+n*.5f,t*.94f,5)*.38f;
 float flames=sm(-.29f,.57f,gas)*1.15f;
 float sparks=ga((gas-d*.23f+.24f)*19);
 float smoke=sm(-.77,.62,gas+.21f)*sm(2.4,.67,rr-.42f*q)*sm(42,17,s);
 float base=sm(0,5,s)*sm(36,11,s)*sm(2.9,.33,rr-.7f*q);
 C cloud=mix(C{.042,.017,.11},C{.44,.23,.75},sm(-.62,.43,gas))*(.78f+.41f*pl);
 bg=mix(bg,cloud,sat(smoke*.75f+base*.33f));
 C plasma=uv*(.55f+flames+.48f*sparks)+pink*(.17f+flames*.78f+.37f*ring)+white*(.06f+.77f*sq(flames)+.26f*sparks);
 plasma+=C{1,.36,.16}*(sm(.29,.63,pl)*sm(4,12,s));
 float surge=sm(5,1,s);
 bg+=plasma*fire*(.57f+1.04f*surge)*(.39f+.91f*sm(-.48,.11,gas));
 bg+=lilac*(ring*sm(18,7,s)*sm(2,.76,rr)+spear*sm(17,4,s)*sm(3,.48,rr)*.65f);
 bg+=white*(sm(6.6f,1,s)*sm(1.7,.05,d)*1.53f);
 bg+=violet*(sm(26,10,s)*sm(.05,.6,gas)*sm(1.8,.3,rr)*.8f);
 return bg;
}
void Frame::compose(){
 auto read=[&](int i)->C{
  auto p=src+((long long)W*H*(int)f+i)*3;
  C a={p[0]/255.f,p[1]/255.f,p[2]/255.f};
  if(n>=223&&n<258&&n%2){p+=W*H*3;C b={p[0]/255.f,p[1]/255.f,p[2]/255.f};a=mix(a,b,.5f);}return a;
 };
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  int i=y*W+x;
  V pt{(x+.5f)/S,(y+.5f)/S},disp{};
  C shock{};
  for(auto& z:waves){
   V v=(pt-z.p).rot(-z.tilt);v.y/=z.ellipse;
   float d=v.len();float th=atan2f(v.y,v.x);
   float h=d-z.r*(1+.016f*no2(cosf(th)*9,sinf(th)*9+tm*1.5f));
   float l=bell(h/12.f);disp=disp+(pt-z.p)*(z.amp*l*15/(d+1));
   float shine=.58f+.57f*no2(4*cosf(th),4*sinf(th)+tm*2);
   shock+=(z.col*(.78f*l+ga((h+9)/2.f)*.32f)+white*ga(h/1.72f))*(shine*z.amp);
  }
  C raw=read(i);
  if(abs(disp.x)+abs(disp.y)>.35f/S){
   int xx=clamp(int(x+disp.x*S+.5f),0,W-1),yy=clamp(int(y+disp.y*S+.5f),0,H-1);
   raw=read(yy*W+xx);
  }
  float vig=sat(sq((pt.x-270)/350)+sq((pt.y-455)/650));
  float l=raw.lum();
  C grade=mix(raw,white*l,.06f+dim*.38f);
  grade=grade*C{.998f,1.0f,1.011f}*1.078f-C{.047,.036,.032};
  grade+=C{.011,.02,.04}*sm(.55,0,l);
  grade=grade*(1-.125f*vig-dim*(.58f+.37f*vig+.41f*l));
  C col=grade;
  if(!balls.empty()&&pt.y>530&&f<257){
   float plane=sm(530,629,pt.y)*sm(845,650,pt.y);
   float skin=sm(.015,.1,raw.r-raw.g);
   for(auto B:balls){
    float ref=bell((pt.x-B.p.x)/(1.3f*B.r))*plane*sm(980,400,pt.y);
    col+=base[B.k]*(ref*(.07f+.122f*raw.lum())*B.power*(1-.8f*skin));
   }
  }
  float oc=0;
  for(const auto &B:balls)col=plasma(col,pt,B,raw,oc);
  if(burst>=0) col=blast(col,pt);
  C emission=light[i]*(1-oc)+shock;
  if(!balls.empty()){
   for(auto& B:balls){
    V d=pt-B.p;
    float flare=ga(d.y/2.f)*ga(d.x/(2.67f*B.r))+ga(d.y/9.f)*ga(d.x/(4.41f*B.r))*.54f;
    emission+=(hot[B.k]+white*.24f)*(flare*(.092f+.50f*B.boost)*B.power);
   }
  }
  float flash=sm(259,261,f)*sm(264,261,f);
  col+=C{1,.84,1}*(flash*1.21f);
  scene[i]=col+emission;
  light[i]=emission*.8f+C{max(col.r-.58f,0.f),max(col.g-.63f,0.f),max(col.b-.58f,0.f)};
 }
}
void pass(C*img,C*tmp,int w,int h,int rad){
 float s=1.f/(2*rad+1);
 for(int y=0;y<h;y++){
  C*b=img+y*w;C line=b[0]*(rad+1);
  for(int i=1;i<=rad;i++)line+=b[i];
  for(int x=0;x<w;x++){
   tmp[h*x+y]=line*s;
   line+=b[min(x+rad+1,w-1)]-b[max(x-rad,0)];
  }
 }
}
#include "shards.h"
void Frame::finish(){
 int b=2*S,w=W/b,h=H/b;
 if(f>98){
 vector<C> glow(w*h),temp(w*h),acc(w*h);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)glow[(y/b)*w+x/b]+=light[y*W+x]*(1.f/(b*b));
 for(int r:{1,4,13,36}){
  for(int j=0;j<3;j++){
   pass(glow.data(),temp.data(),w,h,r);pass(temp.data(),glow.data(),h,w,r);
  }
  for(int i=0;i<w*h;i++)acc[i]+=glow[i]*(r==1?.21f:r==4?.31f:r==13?.304f:.35f);
 }
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  float ax=max(0.f,(x+.5f)/b-.5f),ay=max(0.f,(y+.5f)/b-.5f);
  int u=min(int(ax),w-2),v=min(int(ay),h-2);C*t=acc.data()+v*w+u;
  scene[y*W+x]+=mix(mix(t[0],t[1],sat(ax-u)),mix(t[w],t[w+1],sat(ax-u)),sat(ay-v))*C{.92f,.76f,1.06f};
 }
 }
 shards(scene,burst);
 auto sample=[&](V p)->C{
  float x=clamp(p.x*S-.5f,.0f,W-1.002f),y=clamp(p.y*S-.5f,.0f,H-1.002f);
  int u=int(x),v=int(y);C*t=scene.data()+v*W+u;
  return mix(mix(t[0],t[1],x-u),mix(t[W],t[W+1],x-u),y-v);
 };
 auto tone=[](float v){if(v>.77f)v=1-.23f/(1+(v-.77f)/.23f);return sat(v);};
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  int idx=y*W+x;
  V pt{(x+.5f)/S,(y+.5f)/S};
  V pos=focus+(pt-focus)*(1/zoom)+shift;
  C rgb=sample(pos);
  if(blur>.002f){
   V vel=(at-pos)*(blur*.167f);
   C sum=rgb;
   for(int j=1;j<=6;j++)sum+=sample(pos+vel*float(j));
   rgb=mix(rgb,sum*(1/7.f),.70f);
  }
  if(ca>.1f){
   V v=(pos-at)*(ca*.0026f);
   rgb.r=lerp(rgb.r,sample(pos+v).r,.61f);
   rgb.b=lerp(rgb.b,sample(pos-v).b,.61f);
  }
  float grain=rn(idx+n*1777)*.0043f;
  float fade=sm(320,313,n);
  rgb={tone(rgb.r),tone(rgb.g),tone(rgb.b)};
  float purple=sm(162,167,f)*sm(.042f,.32f,rgb.b-rgb.g)*sm(-.2f,.035f,rgb.b-rgb.r);
  rgb.r-=max(0.f,rgb.r-rgb.g)*purple*.435f;
  rgb.g-=sm(97,102,f)*sm(168,164,f)*sm(.07,.34,rgb.b-rgb.r)*sm(.01f,.25f,rgb.b-rgb.g)*max(0.f,rgb.g-rgb.r)*.175f;
  auto pack=[=](float v)->unsigned char{return (unsigned char)(.5f+255.f*fade*sat(v+grain));};
  out[idx*3]=pack(rgb.r);out[idx*3+1]=pack(rgb.g);out[idx*3+2]=pack(rgb.b);
 }
}

// Stream RGB frames to FFmpeg in order, rendering in parallel.
int main(int argc, char **argv) {
    if (argc < 4 || (string(argv[1]) != "1" && string(argv[1]) != "2")) {
        cerr << "usage: vfx SCALE RGB_FILE SAMPLED_TRACKS [FRAME ...]\n";
        return 2;
    }
    S = atoi(argv[1]);
    W = S * 540;
    H = S * 960;
    if (!readTracks(argv[3])) {
        cerr << "Invalid or incomplete tracks\n";
        return 2;
    }

    vector<int> list;
    for (int i = 4; i < argc; ++i) {
        char *end = nullptr;
        long frame = strtol(argv[i], &end, 10);
        if (*argv[i] == '\0' || *end || frame < 0 || frame >= 320) {
            cerr << "Frame outside 0..319\n";
            return 2;
        }
        list.push_back(int(frame));
    }
    if (list.empty()) {
        list.resize(320);
        iota(list.begin(), list.end(), 0);
    }

    const size_t length = 302ull * W * H * 3;
    int fd = open(argv[2], O_RDONLY);
    struct stat info{};
    if (fd == -1 || fstat(fd, &info) || info.st_size != static_cast<off_t>(length)) {
        cerr << "Expected exactly 302 RGB frames\n";
        return 2;
    }
    void *data = mmap(nullptr, length, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (data == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    src = static_cast<unsigned char *>(data);
    for (int i = 0; i < 65536; ++i) field[i] = rn(i*45457u);
    bool failed = false;
    #pragma omp parallel for ordered schedule(dynamic,1)
    for (size_t i = 0; i < list.size(); ++i) {
        Frame frame(list[i]);
        frame.draw();
        #pragma omp ordered
        {
            if (fwrite(frame.out.data(), 1, frame.out.size(), stdout) != frame.out.size())
                failed = true;
            if ((i+1) % 32 == 0 || i+1 == list.size())
                cerr << "Render " << i+1 << "/" << list.size() << "\n";
        }
    }
    munmap(data, length);
    return failed || fflush(stdout) != 0;
}
