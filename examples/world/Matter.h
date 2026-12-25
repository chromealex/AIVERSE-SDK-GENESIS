#pragma once
// What houses that nobody of us built are made of, for any layer that lights its own things (docs/folk-houses.md): fired clay, glaze, living skin, shell, weave, ice, hewn
// rock, coral. The grain is that of the ground's materials (materials/NAME_form.webp, NAME_look.webp; tools/macro/pack.py), laid from three sides at its true size and
// mixed so that nothing repeats; what makes a house old lies over it.
//
//   Matter matter;  matter.init(dev);  matter.lay(dev,i,form,look);      // i: its place in kSheets; both pictures RGBA8, 512 x 1024 with their mips
//   matter.bind(dev,first);                                              // two texture slots
//   Matter::glsl(first)                                                  // Stuff matter(int what, vec3 p, vec2 uv, vec3 n, vec3 v, vec3 tint, float seed, float foot, vec4 weather, vec3 dust)
//
// p, n, v: place in metres, normal and the way to the eye, all in the axes of the house, z up from the ground; foot: metres a pixel covers; tint: linear colour.
// weather: x moss and running water, y dust or earth at the foot, z soot, w how old: each 0..1. dust: its colour. Nothing here is lit.
// Out: tint, n, rough, metal, open (1: sees the sky, less in cracks), thin (what goes through from behind), glow (share of its own light).
#include "engine/gfx/Gfx.h"
#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

class Matter {
public:
    enum What { kClay, kGlaze, kLiving, kShell, kBark, kIce, kRock, kCoral, kVeil, kTimber, kRope, kWeave };
    struct Sheet { const char* name; double metres, steep, deep, middle, rough; };      // as in materials/layers.json
    static constexpr std::array<Sheet,12> kSheets{{{"clay",1.5,3.7633,.030976,.5998,.95},{"duricrust",1.5,2.63,.031292,.5719,.96},{"limestone",1.2,2.1051,.038825,.8021,.88},{"sandstone",1.6,3.7141,.045081,.4863,.93},{"litter",1.4,1.503,.032263,.4079,.78},{"driftwood",.45,2.5372,.018409,.6813,.9},{"leaf",.055,1.3119,.00099,.409,.42},{"moss",.32,2.9555,.018809,.4578,.7},{"lichen",.35,1.864,.007164,.376,.93},{"frost",1.4,1.503,.032263,.4079,.5},{"soil",1.4,1.503,.032263,.4079,.96},{"bark_pine",.55,4.9314,.039911,.6166,.92}}};
    static constexpr int kSize=512, kMips=10;
    bool init(gfx::Device& dev) {
        gfx::TextureDesc d; d.width=d.height=kSize; d.repeat=true; d.dimension=gfx::TextureDimension::Texture2DArray; d.arrayLayers=int(kSheets.size()); d.mipLevels=kMips; d.mipmaps=true; d.label="matter, forms"; form_=dev.createTexture(d); d.label="matter, looks"; look_=dev.createTexture(d); if (!form_.valid() || !look_.valid()) return false;
        // Until the pictures are here: flat, open, of its own colour.
        std::vector<std::uint8_t> flat(std::size_t(kSize*kSize*4)); for (std::size_t i=0;i<flat.size();i+=4) { flat[i]=flat[i+1]=127; flat[i+2]=128; flat[i+3]=235; } std::vector<std::uint8_t> plain(flat.size(),128); for (int i=0;i<int(kSheets.size());++i) for (int m=0;m<kMips;++m) { put(dev,form_,m,i,flat.data()); put(dev,look_,m,i,plain.data()); } return true;
    }
    /// Both pictures hold the mips of size s from the row 1024-2s on, in the left corner.
    void lay(gfx::Device& dev, int i, const std::uint8_t* form, const std::uint8_t* look) {
        std::vector<std::uint8_t> part; for (int k=0;k<2;++k) { const auto* p=k ? look : form; for (int m=0;m<kMips;++m) { const int s=std::max(kSize>>m,1), row=2*kSize-2*s; part.resize(std::size_t(s*s*4)); for (int y=0;y<s;++y) std::copy_n(p+(std::size_t(row+y)*kSize)*4,s*4,part.begin()+y*s*4); put(dev,k ? look_ : form_,m,i,part.data()); } } here_|=1u<<i;
    }
    static int sheet(const std::string& name) { for (std::size_t i=0;i<kSheets.size();++i) if (name==kSheets[i].name) return int(i); return -1; }
    bool ready() const { return here_==(1u<<kSheets.size())-1; }
    void bind(gfx::Device& dev, int first) const { dev.setTexture(first,form_); dev.setTexture(first+1,look_); }
    void shutdown(gfx::Device& dev) { for (auto* t:{&form_,&look_}) { if (t->valid()) dev.destroyTexture(*t); *t={}; } here_=0; }

    static std::string glsl(int first, bool lean=false) {
        const auto n=[](double v) { std::string s=std::to_string(v); return s; }; std::string s="uniform highp sampler2DArray tex"+std::to_string(first)+"; uniform highp sampler2DArray tex"+std::to_string(first+1)+";\n#define MT_FORM tex"+std::to_string(first)+"\n#define MT_LOOK tex"+std::to_string(first+1)+(lean ? "\n#define MT_LEAN\n" : "\n")+"const vec4 mtOf["+std::to_string(kSheets.size())+"]=vec4[](";
        for (std::size_t i=0;i<kSheets.size();++i) s+=(i ? ",vec4(" : "vec4(")+n(1/kSheets[i].metres)+","+n(kSheets[i].steep)+","+n(kSheets[i].rough)+","+n(kSheets[i].middle)+")"; return s+");\n"+kLook;
    }

private:
    static void put(gfx::Device& dev, gfx::TextureHandle t, int mip, int layer, const std::uint8_t* p) { gfx::TextureUploadDesc u; u.mipLevel=mip; u.arrayLayer=layer; u.width=u.height=std::max(kSize>>mip,1); u.rowPitchBytes=u.width*4; u.data=p; dev.updateTextureRegion(t,u); }
    gfx::TextureHandle form_, look_; unsigned here_=0;
    static constexpr const char* kLook=R"glsl(
struct Stuff { vec3 tint, n; float rough, metal, open, thin, glow; };
float mtDice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float mtNoise(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*f*(f*(f*6.-15.)+10.); return mix(mix(mix(mtDice(i),mtDice(i+vec3(1,0,0)),f.x),mix(mtDice(i+vec3(0,1,0)),mtDice(i+vec3(1,1,0)),f.x),f.y),mix(mix(mtDice(i+vec3(0,0,1)),mtDice(i+vec3(1,0,1)),f.x),mix(mtDice(i+vec3(0,1,1)),mtDice(i+vec3(1,1,1)),f.x),f.y),f.z); }
float mtMany(vec3 p){ return mtNoise(p)*.5+mtNoise(p*2.13+7.)*.27+mtNoise(p*4.7+3.)*.15+mtNoise(p*9.9+1.)*.08; }
float mtSeen(float size,float foot){ return smoothstep(.5,.14,foot/size); }
// One sheet from one side; two shifted copies of it are mixed by a slow noise, so its square is never seen again. f: slope across, slope down, height, openness.
void mtSide(int i,vec2 q,vec2 dx,vec2 dy,float pick,out vec4 f,out vec4 l){
  vec3 c=vec3(q,float(i));
#ifdef MT_LEAN
  f=textureGrad(MT_FORM,c,dx,dy); l=textureGrad(MT_LOOK,c,dx,dy);
#else
  float k=pick*8., a=floor(k), w=smoothstep(.25,.75,k-a); vec2 A=vec2(sin(a*3.1)*7.,sin(a*7.7)*5.), B=vec2(sin((a+1.)*3.1)*7.,sin((a+1.)*7.7)*5.); vec4 f0=textureGrad(MT_FORM,c+vec3(A,0.),dx,dy), f1=textureGrad(MT_FORM,c+vec3(B,0.),dx,dy); w=clamp(w+(f1.b-f0.b)*(1.-abs(w*2.-1.))*1.5,0.,1.); f=mix(f0,f1,w); l=mix(textureGrad(MT_LOOK,c+vec3(A,0.),dx,dy),textureGrad(MT_LOOK,c+vec3(B,0.),dx,dy),w);
#endif
}
struct Laid { vec3 look, slope; float rough, high, open; };
/// size: how many times larger than life.
Laid mtLay(int i,vec3 p,vec3 dx,vec3 dy,vec3 n,float size,float seed){
  float k=mtOf[i].x/size, steep=mtOf[i].y; vec3 w=pow(abs(n),vec3(5.)); w=max(w-.03,0.); w/=w.x+w.y+w.z; float pick=mtNoise(p*k*.45+seed*3.); vec4 f, l; Laid o; o.look=vec3(0.); o.slope=vec3(0.); float a=0., b=0., c=0.; vec2 s;
#ifdef MT_LEAN
  w=w.x>w.y&&w.x>w.z?vec3(1,0,0):w.y>w.z?vec3(0,1,0):vec3(0,0,1);
#endif
  if(w.x>0.){ mtSide(i,p.yz*k,dx.yz*k,dy.yz*k,pick,f,l); s=(f.rg*255.-127.5)/127.5*steep; o.look+=4.*l.rgb*l.rgb*w.x; o.slope+=vec3(0.,s)*w.x; a+=l.a*w.x; b+=f.b*w.x; c+=f.a*w.x; }
  if(w.y>0.){ mtSide(i,p.xz*k+.37,dx.xz*k,dy.xz*k,pick,f,l); s=(f.rg*255.-127.5)/127.5*steep; o.look+=4.*l.rgb*l.rgb*w.y; o.slope+=vec3(s.x,0.,s.y)*w.y; a+=l.a*w.y; b+=f.b*w.y; c+=f.a*w.y; }
  if(w.z>0.){ mtSide(i,p.xy*k+.71,dx.xy*k,dy.xy*k,pick,f,l); s=(f.rg*255.-127.5)/127.5*steep; o.look+=4.*l.rgb*l.rgb*w.z; o.slope+=vec3(s,0.)*w.z; a+=l.a*w.z; b+=f.b*w.z; c+=f.a*w.z; }
  o.rough=a; o.high=b-mtOf[i].w; o.open=c; return o;
}
/// A slope across the surface out of the change of a height over the picture.
vec3 mtBump(float h,vec3 dx,vec3 dy,vec3 n){ vec3 r1=cross(dy,n), r2=cross(n,dx); float det=dot(dx,r1); return sign(det)*(dFdx(h)*r1+dFdy(h)*r2)/max(abs(det),1e-9); }
/// Trodden earth, moss and what fell from the trees. forest: how much of it lies there; damp: moss.
Stuff mtGround(vec3 p,vec3 n,vec3 soil,vec3 leaf,float forest,float damp,float seed){
  vec3 dx=dFdx(p), dy=dFdy(p), q=p; float foot=max(length(dx),length(dy))*.7; Stuff o; o.metal=0.; o.thin=0.; o.glow=0.; float slow=mtMany(q*.21+seed), mid=mtMany(q*1.3+seed); Laid e=mtLay(10,q,dx,dy,n,1.3,seed); o.tint=soil*e.look*mix(.62,1.25,mid); vec3 g=e.slope; o.rough=.97; o.open=e.open; float h=e.high;
  if(forest>0.){ Laid l=mtLay(4,q,dx,dy,n,1.15,seed+1.); float k=forest*smoothstep(.22,.40,slow*.6+mid*.4+.22*l.high); o.tint=mix(o.tint,vec3(.130,.088,.050)*mix(vec3(dot(l.look,vec3(.333))),l.look,.6)*mix(.55,1.35,mid),k); g=mix(g,l.slope*1.3,k); o.open=mix(o.open,l.open,k); o.rough=mix(o.rough,.82,k); }
  if(damp>0.){ Laid m=mtLay(7,q,dx,dy,n,1.7,seed+2.); float k=smoothstep(.47,.60,mtMany(q*.33+seed+31.)*.75+mid*.25+.10*m.high-(.35-.35*damp)); o.tint=mix(o.tint,mix(vec3(.060,.078,.022),leaf*.7,.25)*vec3(1.15,1.,1.1)*m.look*mix(.6,1.5,mid),k); g=mix(g,m.slope,k); o.open=mix(o.open,m.open,k); o.rough=mix(o.rough,.95,k); }
  g+=mtBump(mid*.10+slow*.25,dx,dy,n)*.7; g-=n*dot(g,n); o.n=normalize(n-g*mix(.25,1.,mtSeen(1.2,foot))); return o;
}
Stuff matter(int what,vec3 p,vec2 uv,vec3 n,vec3 v,vec3 tint,float seed,float foot,vec4 weather,vec3 dust){
  vec3 dx=dFdx(p), dy=dFdy(p), g=vec3(0.), own=vec3(seed*3.7,seed*1.3,seed*.7), q=p+own; Stuff o; o.metal=0.; o.thin=0.; o.glow=0.; o.open=1.; o.tint=tint; o.rough=.8; float slow=mtMany(q*.45), mid=mtMany(q*1.9), rise=0., nv=clamp(dot(n,v),0.,1.);
  float lift=n.z, column=mtNoise(vec3(p.xy*4.3+own.xy,p.z*.22))*.65+mtNoise(vec3(p.xy*13.,p.z*.6)+own)*.35, down=1.-smoothstep(.55,.95,abs(lift));
  if(what==0){      // earth pressed on by hand in rings, fired by the fire within: pale where it was hottest, a net of cracks, flakes gone from it
    Laid a=mtLay(0,q,dx,dy,n,.62,seed), b=mtLay(1,q,dx,dy,n,.55,seed+3.), fine_=mtLay(3,q,dx,dy,n,.30,seed+7.); float crust=smoothstep(.42,.60,slow+.25*(mid-.5)+.3*a.high); vec3 look=mix(mix(vec3(1.),a.look,.62),b.look,crust*.8)*mix(vec3(1.),fine_.look,.40); g=mix(a.slope*.42,b.slope*.75,crust)+fine_.slope*.28; o.open=mix(a.open,b.open,crust);
    float ring=sin((p.z+.10*(mtNoise(q*vec3(.9,.9,2.))-.5)+.02*sin(atan(p.y,p.x)*3.))*46.), rs=mtSeen(.13,foot)*(1.-crust*.7)*down; g+=vec3(0,0,1)*cos((p.z+.10*(mtNoise(q*vec3(.9,.9,2.))-.5))*46.)*.16*rs; look*=1.+.06*ring*rs;
    vec3 hot=tint*vec3(1.22,1.10,.98)+.025, cold=tint*vec3(.72,.62,.58); o.tint=mix(cold,hot,smoothstep(.25,.75,slow*.7+mid*.35))*mix(vec3(1.),look,.8); o.rough=mix(.86,.96,crust);
    float net=abs(mtNoise(q*vec3(1.4,1.4,1.1)+.35*mtNoise(q*6.))-.5), crack=smoothstep(max(.012,foot*.8),0.,net)*smoothstep(.50,.62,mtNoise(q*.7+9.)); o.tint*=1.-.7*crack; o.open*=1.-.6*crack; }
  else if(what==1){      // glaze: glass over clay, thick where it ran together, crazed all over, chipped at the edges
    Laid a=mtLay(2,q,dx,dy,n,.7,seed); float pool=mtMany(q*vec3(1.6,1.6,.5)); o.tint=tint*mix(.55,1.25,pool)*mix(vec3(1.),a.look,.18); g=a.slope*.05; float cr=abs(mtNoise(q*64.+2.*mtNoise(q*30.))-.5)*mtSeen(.05,foot); o.tint*=1.-.35*smoothstep(.05,0.,cr)*mtSeen(.05,foot);
    float chip=smoothstep(.70,.74,mtMany(q*2.7+5.)+.10*a.high); Laid c=mtLay(0,q,dx,dy,n,.6,seed); o.tint=mix(o.tint,vec3(.34,.20,.13)*c.look,chip); g=mix(g,c.slope*.6,chip); o.rough=mix(.13+.16*mid,.93,chip); }
  else if(what==2){      // a living skin: veins that part and part again, wax on it, spots where it is old
    Laid a=mtLay(6,q,dx,dy,n,3.2,seed), b=mtLay(5,q.zxy,dx.zxy,dy.zxy,n.zxy,1.5,seed+5.); float fs=mtSeen(.05,foot), old=smoothstep(.40,.72,slow*.55+mid*.45+.10*a.high), grey=dot(tint,vec3(.3,.6,.1)); vec3 live=mix(vec3(grey),tint,.62)*vec3(1.06,.98,.80); o.tint=live*mix(vec3(1.),a.look,.38)*mix(vec3(1.),vec3(dot(b.look,vec3(.333))),.55)*mix(.60,1.30,slow); g=a.slope*.22+b.slope.yzx*.42*fs;
    vec3 cork=mix(vec3(.20,.135,.075),vec3(.30,.24,.15),mid)*b.look; float spot=smoothstep(.61,.67,mtMany(q*3.1+2.)+.08*b.high); o.tint=mix(o.tint,cork,old*.62*(.4+.8*weather.w)); o.tint=mix(o.tint,o.tint*vec3(.50,.40,.30),spot*.7); o.rough=mix(.58,.90,max(old,spot)); o.thin=.40*(1.-.6*max(old,spot)); o.open=a.open*mix(1.,b.open,.7); o.glow=.6+.4*smoothstep(.10,.55,a.high+.35); }
  else if(what==3){      // shell laid down a line a day, mother of pearl where it is worn
    Laid a=mtLay(2,q,dx,dy,n,1.1,seed), b=mtLay(8,q,dx,dy,n,1.3,seed); float line=mtNoise(vec3(uv.x*.7,(uv.y+.05*mtNoise(q*1.3))*34.,seed)), ls=mtSeen(.07,foot), worn=smoothstep(.45,.70,mid*.6+slow*.45); o.tint=tint*mix(vec3(1.),a.look,.55)*mix(1.,.82+.36*line,.7*ls)*mix(.84,1.10,slow); g=a.slope*.35+mtBump(line*.006*ls,dx,dy,n);
    float film=nv*1.6+.9*mtNoise(q*1.1)+.25*line; vec3 pearl=.5+.5*cos(6.2832*(film+vec3(0.,.33,.67))); o.tint=mix(o.tint,o.tint*(.72+.62*pearl),worn*.55); o.rough=mix(.62,.27,worn)+.10*line*ls; o.thin=.10; o.open=a.open; float dirt=smoothstep(.55,.75,mtMany(q*2.3+4.)); o.tint=mix(o.tint,o.tint*b.look*vec3(.62,.58,.48),dirt*.55*weather.w); }
  else if(what==4){      // the bark of a giant: soft red fibre in long strips, deep furrows that part and meet (Fibre in Closeup.h), limbs smoother
    vec3 c=q*100.; float w6=mtSeen(.06,foot), w1=mtSeen(.012,foot), w25=mtSeen(.30,foot), w80=mtSeen(.9,foot);
    vec3 w=c+(vec3(mtNoise(c*vec3(.05,.05,.012)),mtNoise(c*vec3(.05,.05,.012)+9.),.5)-.5)*14., b=c+(vec3(mtNoise(c*vec3(.012,.012,.0022)+41.),mtNoise(c*vec3(.012,.012,.0022)+50.),.5)-.5)*46.;
    float rift=mtNoise(vec3(b.xy*.040,b.z*.0015)+43.)+.22*(mtNoise(vec3(b.xy*.10,b.z*.005)+44.)-.5)-.5, cleft=mix(.19,exp(-rift*rift/.0030),w80), cut_=mtNoise(vec3(w.xy*.13,w.z*.011)+2.)-.5, f=mix(.21,exp(-cut_*cut_/.0030),w25), less=mtNoise(vec3(w.xy*.42,w.z*.035)+3.)-.5, k=mix(.12,exp(-less*less/.0020),w6)*(1.-f);
)glsl" R"glsl(    float strand=(mtNoise(vec3(w.xy*1.9,w.z*.07)+4.)-.5)*w6, hair=(mtNoise(vec3(c.xy*9.,c.z*.45)+5.)-.5)*w1, loose=smoothstep(.63,.72,mtNoise(vec3(w.xy*.9,w.z*.05)+7.))*w6, broad=mtNoise(q*vec3(1.7,1.7,.10)+3.)-.5;
    float x=.655-.18*f-.16*k+.24*strand+.26*hair+.10*loose-.34*cleft; x*=1.+.55*broad; o.tint=tint*(.30+1.67*x*x)*mix(vec3(1.),vec3(1.16,.95,.80),clamp(.5+strand+.5*broad,0.,1.)); o.tint=mix(o.tint,vec3(dot(o.tint,vec3(.33)))*vec3(1.08,1.,.92),.35*smoothstep(.45,.7,slow));
    g=mtBump((-8.*f-5.*k-62.*cleft+3.4*strand+1.2*hair+2.4*loose+14.*broad)*.001*down,dx,dy,n); o.open=(1.-.35*f-.3*k)*(1.-.65*cleft); o.rough=.95; Laid c2=mtLay(8,q,dx,dy,n,1.1,seed+4.); float pale=smoothstep(.60,.70,mtMany(q*1.3+11.)+.05*c2.high)*mtSeen(.5,foot); o.tint=mix(o.tint,vec3(.20,.21,.16)*c2.look,pale*.45*down); }
  else if(what==5){      // ice: white frost outside, sheets and cracks at some depth that move against it as one walks by
    Laid a=mtLay(9,q,dx,dy,n,1.2,seed); vec3 in_=-v+n*2.*nv*0.; float d1=.10/max(nv,.35), d2=.34/max(nv,.35); vec3 p1=q-v*d1, p2=q-v*d2; float c1=abs(mtNoise(p1*vec3(2.3,2.3,1.7))-.5), c2=abs(mtNoise(p2*vec3(1.3,1.3,1.)+4.)-.5), s1=smoothstep(.030+foot,.0,c1), s2=smoothstep(.045+foot,.0,c2), cloud=mtMany(p2*1.1), bub=smoothstep(.80,.90,mtNoise(p1*17.))*mtSeen(.06,foot);
    vec3 deep=tint*vec3(.22,.50,.62); o.tint=mix(deep,tint*vec3(.70,.92,1.),smoothstep(.30,.72,cloud)*.75); o.tint+=vec3(.30,.36,.38)*(s1*.55+s2*.30+bub*.35); float rime=smoothstep(.44,.66,mid*.55+slow*.45+.22*lift+.25*a.high); o.tint=mix(o.tint,vec3(.80,.86,.90)*mix(vec3(1.),a.look,.5),rime); g=a.slope*mix(.10,.65,rime); o.rough=mix(.09+.10*mid,.72,rime); o.thin=mix(.65,.35,rime); o.open=mix(1.,a.open,rime); o.glow=.45+.55*cloud*(1.-.5*rime); }
  else if(what==6){      // rock cut where it stood: its beds, the comb of the tool, edges gone soft
    vec3 bed=vec3(p.xy*.10,p.z*1.5+.5*mtNoise(vec3(p.xy*.33+own.xy,1.)))+own; Laid a=mtLay(3,q,dx,dy,n,1.25,seed), b=mtLay(2,q,dx,dy,n,1.6,seed+1.); float layer=mtNoise(bed*vec3(1,1,2.1)), k=smoothstep(.38,.62,layer+.2*(mid-.5)); vec3 look=mix(a.look*vec3(.80,1.04,1.36),b.look,k); o.tint=tint*mix(vec3(.86,.72,.60),vec3(1.14,1.10,1.04),k)*mix(vec3(1.),look,.85); g=mix(a.slope*.7,b.slope*.6,k); o.open=mix(a.open,b.open,k); o.rough=.92; float comb=mtNoise(vec3((uv.x+uv.y*2.6)*9.,(uv.y-uv.x*.2)*1.7,seed)), cs=mtSeen(.10,foot)*(1.-smoothstep(.5,.7,slow)); g+=mtBump(comb*.010*cs,dx,dy,n); }
  else if(what==7){      // lime let fall by water and by small beings: cups in rows, dead white where the sun got it
    Laid a=mtLay(2,q,dx,dy,n,.8,seed), b=mtLay(8,q,dx,dy,n,.9,seed); vec2 c=uv*vec2(7.,7.); vec2 i=floor(c), best=vec2(9.); float num=0.; for(int x=-1;x<2;x++) for(int y=-1;y<2;y++){ vec2 e=i+vec2(x,y), r=e+.5+.36*(vec2(mtDice(vec3(e,1.)),mtDice(vec3(e,2.)))*2.-1.)-c; float d=length(r); if(d<best.x){ best.y=best.x; best.x=d; num=mtDice(vec3(e,3.)); } else best.y=min(best.y,d); } float s=mtSeen(.16,foot), r0=.20+.12*num, wall=smoothstep(.10,.0,abs(best.x-r0)), pit=smoothstep(r0,r0-.10,best.x);
    float dead=smoothstep(.52,.70,slow*.6+mid*.3+.18*lift); vec3 live=tint*mix(.62,1.25,mid)*mix(vec3(1.),b.look,.35); o.tint=mix(live,vec3(.62,.57,.50),dead*.75)*mix(vec3(1.),a.look,.6); o.tint*=1.-.55*pit*s; g=a.slope*.5+mtBump((wall*.012-pit*.012)*s,dx,dy,n); o.open=a.open*(1.-.5*pit*s); o.rough=.86; o.glow=pit*s*step(.6,num); }
  else if(what==9){      // boards of split wood laid across the way, no two alike, silver where the rain reaches; uv: metres across, metres along
    vec2 ux=dFdx(uv), uy=dFdy(uv); float det=ux.x*uy.y-ux.y*uy.x; vec3 T=normalize((dx*uy.y-dy*ux.y)*sign(det)+1e-9), B=normalize((dy*ux.x-dx*uy.x)*sign(det)+1e-9); float along=uv.y+.05*(mtNoise(vec3(uv*1.1,seed))-.5), wide=.21, no=floor(along/wide), at=fract(along/wide), one=mtDice(vec3(no,seed,3.)), two=mtDice(vec3(no,seed,8.)), gs=mtSeen(.06,foot), bs=mtSeen(.42,foot);
    vec4 fa, la; vec2 c=vec2(uv.y+one*3.,uv.x*.8+two*5.)*mtOf[5].x; mtSide(5,c,vec2(ux.y,ux.x*.8)*mtOf[5].x,vec2(uy.y,uy.x*.8)*mtOf[5].x,mtNoise(vec3(c*.3,seed)),fa,la); vec2 sl=(fa.rg*255.-127.5)/127.5*mtOf[5].y; vec3 look=4.*la.rgb*la.rgb; float e=min(at,1.-at)*wide, gap=smoothstep(.022,.006,e+.006*(mtNoise(vec3(uv.x*9.,no,1.))-.5))*gs;
    float grey=smoothstep(.2,.8,.45*one+.6*slow+.25*lift); vec3 fresh=tint*vec3(1.35,1.12,.86)+.02, old=vec3(.26,.235,.20); o.tint=mix(fresh,old,grey*.7)*mix(vec3(dot(look,vec3(.333))),look,.5)*mix(1.,mix(.62,1.22,two),bs); o.tint*=1.-.88*gap; o.open=la.a*0.+fa.a*(1.-.8*gap); o.rough=.86; g=(B*sl.x+T*sl.y)*.7*mtSeen(.03,foot)+mtBump((-.03*gap+.012*(one-.5)*bs)*1.,dx,dy,n)*.7;
    float tread=smoothstep(.35,.7,mtNoise(vec3(uv.x*2.,uv.y*.6,seed)))*smoothstep(.4,.9,lift); o.tint=mix(o.tint,o.tint*vec3(.72,.66,.58),tread); }
  else if(what==10){      // cord twisted of three; uv: a quarter round, 2.5 m along
    float s3=mtSeen(.05,foot), a=fract(uv.x*.75+uv.y*2.5/.16), bulge=sqrt(max(1.-pow(abs(a-.5)*2.,2.),0.)), hair=mtNoise(vec3(uv.x*22.+uv.y*90.,uv.y*30.,seed)); o.tint=(tint*.6+vec3(.17,.12,.065))*mix(.8,(.45+.62*bulge)*(.7+.6*hair),s3)*mix(.7,1.2,mid); g=mtBump(bulge*.012*s3,dx,dy,n); o.open=mix(.9,.4+.6*bulge,s3); o.rough=.95; }
  else if(what==11){      // twigs, roots and long leaves woven over and under by many hands, tufts of moss pushed in
    float s1=mtSeen(.05,foot), s2=mtSeen(.5,foot), top=0.; vec3 tone_=vec3(0.); vec3 bend=q+.16*(vec3(mtNoise(q*1.3),mtNoise(q*1.3+7.),mtNoise(q*1.3+13.))-.5);
    for(int i=0;i<5;i++){ float fi=float(i); vec3 A=i==0?vec3(.95,.31,.0):i==1?vec3(-.42,.88,.22):i==2?vec3(.25,.35,.90):i==3?vec3(.70,-.62,.35):vec3(-.55,-.45,.70); A=normalize(A); float lies=1.-abs(dot(A,n)); vec3 r=(bend-A*dot(bend,A)*.955)*(i<2?17.:26.)+fi*11.; float m=mtNoise(r), num=mtNoise(r*.37+5.), h=(1.-abs(m*2.-1.))*lies*(.62+.55*mtNoise(q*2.6+fi*9.)); if(h>top){ top=h; tone_=mix(vec3(.60,.52,.40),vec3(1.35,1.12,.80),smoothstep(.25,.75,num)); if(i==4) tone_*=vec3(.80,1.05,.62); } }
    float deep=smoothstep(.62,.30,top); vec3 straw=mix(vec3(.21,.155,.085),tint*.85+.02,.50); o.tint=straw*mix(vec3(.92),tone_*(1.-.82*deep),s1)*mix(.62,1.30,slow*.6+mid*.4); g=mtBump(top*.034*s1,dx,dy,n)*.9; o.open=mix(.8,1.-.75*deep,s1); o.rough=.93; float tuft=smoothstep(.56,.66,mtMany(q*2.2+17.)+.12*(1.-top)); Laid m2=mtLay(7,q,dx,dy,n,1.,seed); o.tint=mix(o.tint,vec3(.075,.085,.028)*m2.look*(.6+.8*mid),tuft*.8); g=mix(g,m2.slope,tuft*.7); o.thin=.10*(1.-deep); o.glow=.5*deep; }
  else {      // a membrane stretched thin
    Laid a=mtLay(6,q,dx,dy,n,4.5,seed); float rib=abs(fract(uv.x)-.5)*2., rs=smoothstep(.86,1.,rib); o.tint=tint*mix(vec3(1.),a.look,.7)*mix(.62,1.25,slow*.6+mid*.4)*(1.-.35*rs); g=a.slope*.6; o.rough=.55+.2*mid; float dry=smoothstep(.60,.72,mtMany(q*1.7+8.)); o.tint=mix(o.tint,o.tint*vec3(.70,.55,.40),dry*.7); o.thin=.8*(1.-.6*rs)*(1.-.4*dry); o.open=a.open; o.glow=.7; }
  // What years do to all of them: water runs down and leaves stains, moss sits where it stays wet, earth splashes up from the ground, smoke settles.
  float run=down*smoothstep(.52,.78,column)*(.35+.65*weather.w); o.tint*=1.-.42*run*max(weather.x,.35*weather.y); o.rough=mix(o.rough,max(o.rough,.7),run*.5);
  if(weather.z>0.) { float soot=weather.z*smoothstep(.25,.75,column*.6+mid*.5); o.tint=mix(o.tint,vec3(.022,.019,.017),soot*.85); o.rough=mix(o.rough,.95,soot); o.thin*=1.-soot; }
  if(weather.x>0.) { Laid m=mtLay(7,q,dx,dy,n,1.2,seed); float wet=weather.x*(smoothstep(-.1,.9,lift)*.55+.55*smoothstep(1.6,.0,p.z))+.35*(mid-.5)+.45*(slow-.5)+.25*m.high, k=smoothstep(.40,.56,wet); o.tint=mix(o.tint,vec3(.060,.075,.022)*m.look*mix(vec3(1.),vec3(1.7,1.4,.7),slow),k); g=mix(g,m.slope*.8,k); o.rough=mix(o.rough,.92,k); o.open=mix(o.open,m.open,k); o.thin*=1.-k; o.glow*=1.-k; }
  if(weather.y>0.) { Laid e=mtLay(10,q,dx,dy,n,1.,seed); float k=weather.y*smoothstep(.62,.02,p.z*(1.1-.5*mid)-.42*(column-.35)+.12*(mid-.5)); k=max(k,weather.y*.55*smoothstep(.55,.95,lift)*smoothstep(.45,.7,slow)); o.tint=mix(o.tint,dust*e.look*.95,clamp(k*1.05,0.,1.)); g=mix(g,e.slope,k*.8); o.rough=mix(o.rough,.97,k); o.thin*=1.-k; o.glow*=1.-k; }
  // Slopes finer than the picture are gone from it; what is left lies in the surface.
  g-=n*dot(g,n); o.n=normalize(n-g*mtSeen(1.2,foot)); return o;
}
)glsl";
};
} // namespace genesis::world
