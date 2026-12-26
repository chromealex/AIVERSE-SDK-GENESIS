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
// Out: tint, n, rough, metal, open (1: sees the sky, less in cracks), thin (what goes through from behind), glow (share of its own light); sheen: thrown back straight on;
// leaf, wall: share of light that comes through a thin part of it and through a wall; creeps: metres it goes under the skin.
// What was grown, frozen, laid down or spun gets its numbers from src/Gleam.h: gleams() gives them for a place, mtGleam() takes them before a call of matter().
#include "engine/gfx/Gfx.h"
#include "../../src/Gleam.h"
#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

class Matter {
public:
    enum What { kClay, kGlaze, kLiving, kShell, kBark, kIce, kRock, kCoral, kVeil, kTimber, kRope, kWeave,
        kCob, kBrick, kRubble, kAshlar=kRubble+4, kHewn=kAshlar+4, kCast=kHewn+4, kThatch, kFelt, kTurf, kPlaster, kConcrete, kMetal, kGrown, kThread, kHide, kFrame, kWhats };      // from kCob on: what src/Fabric.h finds on a planet; kRubble, kAshlar, kHewn: four each, of basalt, granite, sandstone, limestone
    struct Sheet { const char* name; double metres, steep, deep, middle, rough; };      // as in materials/layers.json
    static constexpr std::array<Sheet,14> kSheets{{{"clay",1.5,3.7633,.030976,.5998,.95},{"duricrust",1.5,2.63,.031292,.5719,.96},{"limestone",1.2,2.1051,.038825,.8021,.88},{"sandstone",1.6,3.7141,.045081,.4863,.93},{"litter",1.4,1.503,.032263,.4079,.78},{"driftwood",.45,2.5372,.018409,.6813,.9},{"leaf",.055,1.3119,.00099,.409,.42},{"moss",.32,2.9555,.018809,.4578,.7},{"lichen",.35,1.864,.007164,.376,.93},{"frost",1.4,1.503,.032263,.4079,.5},{"soil",1.4,1.503,.032263,.4079,.96},{"bark_pine",.55,4.9314,.039911,.6166,.92},{"basalt",0.5,3.6451,0.022063,0.7413,0.88},{"granite",0.45,0.7106,0.005045,0.4848,0.58}}};
    /// Noise without sines, and moss, soil and dirt reckoned only where they lie. No graphics card has shown that it is cheaper, so it is off; on, the pattern of the walls is another one.
    static constexpr bool kSpare=false;
    static constexpr int kSize=512, kMips=10, kFew=12;      // kFew: how many a telephone keeps; dark rock and granite are drawn there from two others
    bool init(gfx::Device& dev, bool lean=false) {
        many_=lean ? kFew : int(kSheets.size()); gfx::TextureDesc d; d.width=d.height=kSize; d.repeat=true; d.dimension=gfx::TextureDimension::Texture2DArray; d.arrayLayers=many_; d.mipLevels=kMips; d.mipmaps=true; d.label="matter, forms"; form_=dev.createTexture(d); d.label="matter, looks"; look_=dev.createTexture(d); if (!form_.valid() || !look_.valid()) return false;
        // Until the pictures are here: flat, open, of its own colour.
        std::vector<std::uint8_t> flat(std::size_t(kSize*kSize*4)); for (std::size_t i=0;i<flat.size();i+=4) { flat[i]=flat[i+1]=127; flat[i+2]=128; flat[i+3]=235; } std::vector<std::uint8_t> plain(flat.size(),128); for (int i=0;i<many_;++i) for (int m=0;m<kMips;++m) { put(dev,form_,m,i,flat.data()); put(dev,look_,m,i,plain.data()); } return true;
    }
    /// Both pictures hold the mips of size s from the row 1024-2s on, in the left corner.
    void lay(gfx::Device& dev, int i, const std::uint8_t* form, const std::uint8_t* look) {
        if (i>=many_) return; std::vector<std::uint8_t> part; for (int k=0;k<2;++k) { const auto* p=k ? look : form; for (int m=0;m<kMips;++m) { const int s=std::max(kSize>>m,1), row=2*kSize-2*s; part.resize(std::size_t(s*s*4)); for (int y=0;y<s;++y) std::copy_n(p+(std::size_t(row+y)*kSize)*4,s*4,part.begin()+y*s*4); put(dev,k ? look_ : form_,m,i,part.data()); } } here_|=1u<<i;
    }
    static int sheet(const std::string& name) { for (std::size_t i=0;i<kSheets.size();++i) if (name==kSheets[i].name) return int(i); return -1; }
    /// The sheets this one keeps, in order.
    int many() const { return many_; }
    bool ready() const { return here_==(1u<<many_)-1; }
    void bind(gfx::Device& dev, int first) const { dev.setTexture(first,form_); dev.setTexture(first+1,look_); }
    void shutdown(gfx::Device& dev) { for (auto* t:{&form_,&look_}) { if (t->valid()) dev.destroyTexture(*t); *t={}; } here_=0; }

    /// The numbers of all six such stuffs, four vectors each: deep and sheen; leaf and creeps; wall and wet; pore, layer, rough, glow.
    using Gleams=std::array<std::array<float,4>,4*aiverse::genesis::gleam::kSorts>;
    static Gleams gleams(const aiverse::genesis::fabric::Place& p, const aiverse::genesis::fabric::People& who={}, const aiverse::genesis::fabric::Stuff* own=nullptr) {      // own: the wall, if it is one of them
        namespace gl=aiverse::genesis::gleam; using K=aiverse::genesis::fabric::Kind; static constexpr K kinds[]{K::Living,K::Bone,K::Ice,K::Lime,K::Thread,K::Film}; Gleams o{};
        for (std::size_t i=0;i<gl::kSorts;++i) { const auto g=gl::look(own && own->kind==kinds[i] ? *own : aiverse::genesis::fabric::stuff(p,who,kinds[i]),p,who.can); const auto put=[&](std::size_t k, const std::array<double,3>& c, double w) { o[i*4+k]={float(c[0]),float(c[1]),float(c[2]),float(w)}; }; put(0,g.deep,g.sheen); put(1,g.leaf,g.creeps); put(2,g.wall,g.wet); put(3,{g.pore,g.layer,g.rough},g.glow); } return o;
    }
    static std::string glsl(int first, bool lean=false) {
        const auto n=[](double v) { std::string s=std::to_string(v); return s; }; std::string s="uniform highp sampler2DArray tex"+std::to_string(first)+"; uniform highp sampler2DArray tex"+std::to_string(first+1)+";\n#define MT_FORM tex"+std::to_string(first)+"\n#define MT_LOOK tex"+std::to_string(first+1)+(lean ? "\n#define MT_LEAN\n#define MT_BASALT 1\n#define MT_GRANITE 3\n" : "\n#define MT_BASALT 12\n#define MT_GRANITE 13\n")+"const vec4 mtOf["+std::to_string(kSheets.size())+"]=vec4[](";
        for (std::size_t i=0;i<kSheets.size();++i) s+=(i ? ",vec4(" : "vec4(")+n(1/kSheets[i].metres)+","+n(kSheets[i].steep)+","+n(kSheets[i].rough)+","+n(kSheets[i].middle)+")"; s+=");\nconst vec4 mtUsual["+std::to_string(4*aiverse::genesis::gleam::kSorts)+"]=vec4[]("; bool more=false; for (const auto& g:gleams({})) { s+=(more ? ",vec4(" : "vec4(")+n(g[0])+","+n(g[1])+","+n(g[2])+","+n(g[3])+")"; more=true; } return s+");\n"+kLook;
    }

private:
    static void put(gfx::Device& dev, gfx::TextureHandle t, int mip, int layer, const std::uint8_t* p) { gfx::TextureUploadDesc u; u.mipLevel=mip; u.arrayLayer=layer; u.width=u.height=std::max(kSize>>mip,1); u.rowPitchBytes=u.width*4; u.data=p; dev.updateTextureRegion(t,u); }
    gfx::TextureHandle form_, look_; unsigned here_=0; int many_=int(kSheets.size());
    static constexpr const char* kLook=R"glsl(
struct Stuff { vec3 tint, n; float rough, metal, open, thin, glow, sheen, creeps; vec3 leaf, wall; };
/// Of the stuff that comes next: deep and sheen; leaf and creeps; wall and wet; pore, layer, rough, glow. mtPlates: 0 where a wall has large cells of its own.
vec4 mtDeep=vec4(0.), mtLeaf=vec4(0.), mtWall=vec4(0.), mtMade=vec4(0.); float mtPlates=1.;
void mtGleam(vec4 a,vec4 b,vec4 c,vec4 d){ mtDeep=a; mtLeaf=b; mtWall=c; mtMade=d; }
/// Which of the six a stuff of Matter::What is; -1: none.
int mtSort(int what){ return what==2?0:what==3?1:what==5?2:what==7?3:what==34?4:what==8?5:-1; }
float mtDice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
#ifdef MT_SPARE
#define mtIf(x) (x)
float mtNoise(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*f*(f*(f*6.-15.)+10.); vec3 a=fract(i*.1031), b=fract((i+1.)*.1031); vec4 X=vec4(a.x,b.x,a.x,b.x), Y=vec4(a.yy,b.yy), s=Y*Y+31.32*(X+Y), l=s+(2.*X+31.32)*a.z, h=s+(2.*X+31.32)*b.z; l=mix(fract((X+Y+l+l)*(a.z+l)),fract((X+Y+h+h)*(b.z+h)),f.z); l.xy=mix(l.xy,l.zw,f.y); return mix(l.x,l.y,f.x); }      // eight corners at once and without a sine: a wall asks for some forty of these a pixel, and they were most of its price
#else
#define mtIf(x) true
float mtNoise(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*f*(f*(f*6.-15.)+10.); return mix(mix(mix(mtDice(i),mtDice(i+vec3(1,0,0)),f.x),mix(mtDice(i+vec3(0,1,0)),mtDice(i+vec3(1,1,0)),f.x),f.y),mix(mix(mtDice(i+vec3(0,0,1)),mtDice(i+vec3(1,0,1)),f.x),mix(mtDice(i+vec3(0,1,1)),mtDice(i+vec3(1,1,1)),f.x),f.y),f.z); }
#endif
float mtMany(vec3 p){ return mtNoise(p)*.5+mtNoise(p*2.13+7.)*.27+mtNoise(p*4.7+3.)*.15+mtNoise(p*9.9+1.)*.08; }
float mtFoot=0.;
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
)glsl" R"glsl(/// A slope across the surface out of the change of a height over the picture.
vec3 mtBump(float h,vec3 dx,vec3 dy,vec3 n){ vec3 r1=cross(dy,n), r2=cross(n,dx); float det=dot(dx,r1); return sign(det)*(dFdx(h)*r1+dFdy(h)*r2)/max(abs(det),1e-9); }
// Stones as they were found: x metres to the joint, y the stone's own number. They fill space, so they go round any form and never repeat.
vec2 mtStones(vec3 p,float size){
  vec3 g=p/size, i=floor(g-.5), A=vec3(9.), B=vec3(9.); float a=99., b=99., num=0.; for(int k=0;k<8;k++){ vec3 c=i+vec3(k&1,k>>1&1,k>>2); float h=mtDice(c); vec3 o=c+.5+.27*(vec3(h,fract(h*57.31),fract(h*113.7))*2.-1.)-g; float d=dot(o,o); if(d<a){ b=a; B=A; a=d; A=o; num=fract(h*31.7); } else if(d<b){ b=d; B=o; } }
  return vec2(dot(.5*(A+B),normalize(B-A+1e-6))*size,num);
}
/// Blocks in level courses: the joints of a course stand upright wherever the wall goes. size: length, height.
vec2 mtCourse(vec3 p,vec2 size,float loose){
  float z=p.z/size.y, r=floor(z), e=min(z-r,1.-(z-r))*size.y; vec2 g=p.xy/size.x+vec2(mtDice(vec3(r,3.,1.)),mtDice(vec3(r,5.,2.)))*17., i=floor(g-.5), A=vec2(9.), B=vec2(9.); float a=99., b=99., num=0.; for(int k=0;k<4;k++){ vec2 c=i+vec2(k&1,k>>1); float h=mtDice(vec3(c,r)); vec2 o=c+.5+loose*(vec2(h,fract(h*57.31))*2.-1.)-g; float d=dot(o,o); if(d<a){ b=a; B=A; a=d; A=o; num=fract(h*31.7); } else if(d<b){ b=d; B=o; } }
  return vec2(min(e,dot(.5*(A+B),normalize(B-A+1e-6))*size.x),num);
}
/// What walls are laid of, before a call of matter(); mtGreen: the leaves of the place, of which tufts and moss are: metres along, across, high, of the joint; mtOff: how untrue a piece is; mtRaw: dried, not burnt. All 0: as this file has them.
vec3 mtGreen=vec3(.075,.085,.028); vec4 mtPiece=vec4(0.); float mtOff=0., mtRaw=0., mtFlat=0., mtShape=0., mtSlant=0., mtBulge=0., mtFace=0., mtRound=0.;      // mtFlat: 2: the same, and round bends and up domes too; 1 where uv.x runs in metres along flat walls, so boards stand side by side and not round a trunk
/// Pieces of other outlines than a box, on the wall as it is unrolled. mtShape: 1 combs, 2 scales that hang over the row below, 3 plates as they broke, 4 lozenges, 5 wedges, each second one upside down, 6 cushions, 7 waves.
/// mtSlant: tangent by which the beds of 1 and 4 go up and down, 0: as fits the piece; mtBulge: 0 flat faces, 1 round ones, mtFace: how far the face stands out here.
vec2 mtShaped(vec2 w,vec2 size){
  float least=min(size.x,size.y); vec2 q=w/size;
  if(mtShape<1.5||(mtShape>3.5&&mtShape<4.5)){ vec2 S=size; float T; if(mtSlant>0.) T=min(S.y,S.x*.5*mtSlant); else if(mtShape<1.5){ S.y=S.x*.866; T=S.x*.2887; } else T=S.y;
    float r=floor(w.y/S.y)-1.; vec2 o=vec2(0.,.5); for(int k=0;k<3;k++,r+=1.){ float x=w.x/S.x+.5*mod(r,2.), i=floor(x), c=T*(abs(x-i-.5)*2.-.5), lo=w.y-r*S.y-c, hi=(r+1.)*S.y-c-w.y; if(lo>=0.&&hi>0.) o=vec2(min(min(lo,hi)/sqrt(1.+4.*T*T/(S.x*S.x)),min(x-i,1.-x+i)*S.x),mtDice(vec3(i,r,7.))); } return o; }
  if(mtShape>2.5&&mtShape<3.5){ float a=99., b=99., n=0.; vec2 A=vec2(0.), B=vec2(1.), S=vec2(max(size.x,size.y)*1.15); q=w/S; float r0=floor(q.y); for(int k=-1;k<=1;k++){ float r=r0+float(k), i0=floor(q.x-.5*mod(r,2.)); for(int e=-1;e<=1;e++){ float i=i0+float(e), h=mtDice(vec3(i,r,2.)); vec2 o=(vec2(i+.5+.5*mod(r,2.),r+.5)+.36*(vec2(h,fract(h*57.31))*2.-1.)-q)*S; float d=dot(o,o); if(d<a){ b=a; B=A; a=d; A=o; n=fract(h*31.7); } else if(d<b){ b=d; B=o; } } } return vec2(dot(.5*(A+B),normalize(B-A+1e-6)),n); }
  if(mtShape<2.5){ float r=floor(q.y)+1., e=99.; for(int k=0;k<3;k++,r-=1.){ float s=.5*mod(r,2.), i=floor(q.x-s); vec2 o=vec2((q.x-s-i-.5)*2.,(r-q.y)*.72); float l=length(o); if(q.y<r&&l<1.) return vec2(min(e,(1.-l)*least*.62),mtDice(vec3(i,r,7.))); e=min(e,max(l-1.,0.)*least*.62); } return vec2(0.,.5); }
  if(mtShape>6.5) q.y+=.42*sin(q.x*3.1416);
  float r=floor(q.y), f=q.y-r, x=q.x+.5*mod(r,2.), i=floor(x), lean=mtShape<5.5?.17:0., s=mod(i,2.)<.5?1.:-1., a=i+lean*s*(f-.5), b=i+1.-lean*s*(f-.5); if(x<a){ i-=1.; b=a; a-=1.; } else if(x>b){ i+=1.; a=b; b+=1.; } return vec2(min(min(f,1.-f)*size.y,min(x-a,b-x)*size.x),mtDice(vec3(i,r,7.)));
}
float mtCushion(float d,vec2 size){ if(mtBulge<=0.) return 0.; float h=min(size.x,size.y)*.5, t=1.-clamp(d/h,0.,1.); return mtBulge*h*.45*sqrt(max(1.-t*t,0.)); }
/// The same as mtCourse for pieces of one size: each course shifted by half, on top as they lie. at: metres along the wall and up it, on a slope up its fall.
vec2 mtRow(vec3 p,vec2 at,float lift){
  bool top=abs(lift)>(mtFlat>1.5?.985:.62); vec2 size=top?mtPiece.xy:mtPiece.xz, w=at+vec2(0.,mtOff*.8*(mtNoise(vec3(p.xy*1.1,1.))-.5)); size=max(size,vec2(.02)); if(mtShape>.5){ vec2 o=mtShaped(w,size); mtFace=mtCushion(o.x,size); return o; } w/=size; float r=floor(w.y), x=w.x+.5*mod(r,2.)+.10*(mtDice(vec3(r,3.,1.))-.5), i=floor(x), f=x-i, j=clamp(mtOff*1.5/size.x,.0,.12), a=(mtDice(vec3(i,r,2.))-.5)*j, b=1.+(mtDice(vec3(i+1.,r,2.))-.5)*j; if(f<a){ i-=1.; b=a; a=-9.; } else if(f>b){ i+=1.; a=b; b=9.; }
  float e=w.y-r, d=min(min(e,1.-e)*size.y,min(f-a,b-f)*size.x); mtFace=mtCushion(d,size); return vec2(d,mtDice(vec3(i,r,7.)));
}
/// What years and weather make of it (src/Wear.h), before a call of matter(). mtBoards: metres of a board not under the next row, wide, thick, share of a gap; mtEarth: a lift, crack to crack, a crack, how high rain throws the ground;
/// mtYears: share bleached, metres worn, share stained, share overgrown, a year; mtAge: years it stands, 0: nobody says, all as this file has it; mtLife: until such a wall falls.
/// In the axes of the house: mtSun to the star; mtNoon where it stands at noon, as long as it is slanted; mtRain where the wind brings rain from, as long as it leans. Out: mtCast, share of the star's light that one piece leaves to the next.
vec4 mtBoards=vec4(.45,.2067,.025,.03), mtEarth=vec4(.46,.2,.003,.35), mtYears=vec4(.4,.0002,.04,.02); vec3 mtSun=vec3(0.); vec2 mtNoon=vec2(0.), mtRain=vec2(0.); float mtAge=0., mtLife=100., mtCast=1., mtRun=-1.; vec4 mtKeep=vec4(0.), mtSmoke=vec4(0.), mtPaint=vec4(0.);      // mtKeep: share mended, share left open, years since it was done over; mtPaint: the paint on it and how much of it holds; mtSmoke: where smoke comes out, how wide it is there; mtRun: how much rain runs here from all that is over it, 0..1; below 0: nobody knows
bool mtTakes(int what){ return what==0||what==6||(what>=12&&what<27)||what==28||(what>=30&&what<33)||what==36; }
/// 0..1 and back, without a jump.
float mtSway(float x){ return abs(fract(x)*2.-1.); }
float mtDone(float rate,float years){ return 1.-exp(-rate*years); }
/// The two ways on a surface along which uv runs, both one long.
void mtWays(vec3 dx,vec3 dy,vec2 uv,out vec3 T,out vec3 B){ vec2 ux=dFdx(uv), uy=dFdy(uv); float s=sign(ux.x*uy.y-ux.y*uy.x); T=normalize((dx*uy.y-dy*ux.y)*s+1e-9); B=normalize((dy*ux.x-dx*uy.x)*s+1e-9); }
/// Of the star's light what is left under an edge that stands out by `out_`: d metres below it. far: how much of the edge is seen, 0: only the mean over `each` metres.
float mtUnder(float d,float out_,float each,vec3 n,vec3 up,float seen){ float in_=dot(mtSun,n); if(in_<=0.) return 1.; float L=out_*max(dot(mtSun,up),0.)/max(in_,.12); return mix(1.-min(L/each,1.),smoothstep(L*.75,L*1.15+.002+mtFoot*.7,d+.0005),seen); }
)glsl" R"glsl(/// Lines thinner than a pixel would break into dashes: from afar they get as wide as the pixel and as much fainter. mtFoot: metres of a pixel here; d: metres to the middle of the line, w: half its width.
float mtLine(float d,float w){ float e=w+mtFoot*1.5; return smoothstep(e,0.,d)*w/e; }
float mtRise(float d,float w){ return smoothstep(0.,w+mtFoot*1.5,d); }
/// How deep in the joint, for what mtRow gives.
float mtJoint(float d){ float h=max(mtPiece.w*.5,.0012)+min(mtAge*mtYears.y*.10,.003), e=mtFoot*1.5; return (1.-smoothstep(max(h*.7-e,0.),h*1.3+.002+mtOff*.25+e,d))*(h+.001)/(h+.001+e*.5); }
/// Earth that dried: x how deep in a crack, y the piece's own number, z metres of height; the edges curl up a little and crumble with the years. worn: 0..1.
vec3 mtChaps(vec3 q,float worn,float foot){ float S=mtEarth.y; vec2 c=mtStones(q+S*.35*(vec3(mtNoise(q*2.1/S),mtNoise(q*2.1/S+7.),mtNoise(q*2.1/S+13.))-.5),S); float some=smoothstep(.36,.56,mtNoise(q*1.1+3.)), half_=mtEarth.z*(.5+1.2*worn), s=mtSeen(S*.7,foot), x=mtLine(c.x,half_)*some; return vec3(min(x*1.6,1.),c.y,(-.004*x+.0025*smoothstep(S*.22,0.,c.x)*some)*s); }
/// The two ways across the side a wall turns to us, for small things that lie in its face.
vec2 mtFlatOn(vec3 q,vec3 n){ vec3 a=abs(n); return a.z>a.x&&a.z>a.y?q.xy:a.x>a.y?q.yz:q.xz; }
/// Cut straw in earth: 0..1 how much of it lies here; no two alike in place, turn and length.
float mtStraw(vec3 q,vec3 n){ vec2 g=mtFlatOn(q,n)*13.; float all=0.; for(int k=0;k<2;k++){ g=g.yx*vec2(1.,-1.)+float(k)*7.3; vec2 i=floor(g), f=g-i-.5; float h=mtDice(vec3(i,3.+float(k))), a=h*40., l=.16+.22*fract(h*31.7); vec2 d=vec2(cos(a),sin(a)); f-=(vec2(fract(h*57.3),fract(h*113.7))-.5)*.3; float t=clamp(dot(f,d),-l,l); all=max(all,mtLine(length(f-d*t)/13.,.0013+.0012*fract(h*17.3))*step(fract(h*77.7),.75)); } return all; }
/// Pits that bubbles left: a slope that needs no neighbour pixel, and how deep, 0..1.
vec4 mtPits(vec3 q,float each){ vec3 g=q/each, i=floor(g); float h=mtDice(i), r=.10+.33*pow(fract(h*57.31),5.); vec3 d=g-i-.5-(vec3(fract(h*13.7),fract(h*113.7),fract(h*31.7))-.5)*(1.-2.*r)*.9; float k=length(d)/r, seen=mtSeen(r*each*1.6,mtFoot)*step(fract(h*7.7),.62), in_=smoothstep(1.,.75,k)*seen; return vec4(d/r*1.5*in_,in_); }
/// Rods woven round stakes: x their height 0..1, y the rod's own number, z the shade between rods; uv in metres along and up. each: between stakes, thick: of a rod.
vec3 mtWattle(vec2 uv,float each,float thick){ float row=uv.y/thick+.35*(mtNoise(vec3(uv*vec2(1.3,.8),2.))-.5)/max(thick*8.,.2), no=floor(row), f=row-no-.5, h=mtDice(vec3(no,1.,2.)), len=1.6+1.7*h, at=uv.x/len+h*9., piece=floor(at), one=mtDice(vec3(no,piece,5.)), end=min(fract(at),1.-fract(at))*len, u=uv.x/each, wave=cos(3.14159*(u+mod(no,2.))), fat=.40+.12*one-.05*smoothstep(.5,0.,end); float round_=sqrt(max(1.-f*f/(fat*fat),0.)); return vec3((.30+.35*wave+.35*(1.-abs(wave)*.3))*step(.001,round_)*round_*smoothstep(0.,.02,end),one,round_); }
/// Fresh rock, a different piece of it for every `num`. r: 0 basalt, 1 granite, 2 sandstone, 3 limestone.
Laid mtRock(int r,vec3 q,vec3 dx,vec3 dy,vec3 n,float num,float seed,float foot,out vec3 grain){
  vec3 o=q+num*vec3(13.7,29.3,7.1); Laid a=mtLay(r==0?MT_BASALT:r==1?MT_GRANITE:r==2?3:2,o,dx,dy,n,r==0?.9:1.1,seed); float g=dot(a.look,vec3(.333)); a.look=mix(vec3(g),a.look,.45); grain=vec3(1.);
  if(r==1){ float s=mtSeen(.012,foot), c=mtNoise(o*170.), k=mtNoise(o*95.+5.); grain=mix(vec3(1.),mix(mix(vec3(1.),vec3(.22,.21,.22),smoothstep(.62,.72,c)),vec3(1.30,1.02,.90),smoothstep(.60,.70,k)),s); }
  else if(r==2){ float bed=mtNoise(vec3(o.xy*.6,o.z*17.)); grain=mix(vec3(.88,.80,.72),vec3(1.10,1.09,1.05),bed); }
  else if(r==0){ float s=mtSeen(.02,foot), pit=smoothstep(.70,.80,mtNoise(o*75.)); grain=vec3(1.-.55*pit*s); a.open*=1.-.5*pit*s; }
  else { float s=mtSeen(.03,foot), shell=smoothstep(.74,.80,mtNoise(o*vec3(60.,60.,110.))); grain=vec3(1.+.18*shell*s); }
  return a;
}
/// Trodden earth, moss and what fell from the trees. forest: how much of it lies there; damp: moss.
Stuff mtGround(vec3 p,vec3 n,vec3 soil,vec3 leaf,float forest,float damp,float seed){
  vec3 dx=dFdx(p), dy=dFdy(p), q=p; float foot=max(length(dx),length(dy))*.7; Stuff o; o.metal=0.; o.thin=0.; o.glow=0.; o.sheen=.04; o.creeps=0.; o.leaf=vec3(0.); o.wall=vec3(0.); float slow=mtMany(q*.21+seed), mid=mtMany(q*1.3+seed); Laid e=mtLay(10,q,dx,dy,n,1.3,seed); o.tint=soil*e.look*mix(.62,1.25,mid); vec3 g=e.slope; o.rough=.97; o.open=e.open; float h=e.high;
  if(forest>0.){ Laid l=mtLay(4,q,dx,dy,n,1.15,seed+1.); float k=forest*smoothstep(.22,.40,slow*.6+mid*.4+.22*l.high); o.tint=mix(o.tint,vec3(.130,.088,.050)*mix(vec3(dot(l.look,vec3(.333))),l.look,.6)*mix(.55,1.35,mid),k); g=mix(g,l.slope*1.3,k); o.open=mix(o.open,l.open,k); o.rough=mix(o.rough,.82,k); }
  if(damp>0.){ Laid m=mtLay(7,q,dx,dy,n,1.7,seed+2.); float k=smoothstep(.47,.60,mtMany(q*.33+seed+31.)*.75+mid*.25+.10*m.high-(.35-.35*damp)); o.tint=mix(o.tint,mix(vec3(.060,.078,.022),leaf*.7,.25)*vec3(1.15,1.,1.1)*m.look*mix(.6,1.5,mid),k); g=mix(g,m.slope,k); o.open=mix(o.open,m.open,k); o.rough=mix(o.rough,.95,k); }
  g+=mtBump(mid*.10+slow*.25,dx,dy,n)*.7; g-=n*dot(g,n); o.n=normalize(n-g*mix(.25,1.,mtSeen(1.2,foot))); return o;
}
Stuff matter(int what,vec3 p,vec2 uv,vec3 n,vec3 v,vec3 tint,float seed,float foot,vec4 weather,vec3 dust){
  mtCast=1.; float aged=mtAge>0.?mtDone(.033,mtAge)*1.36:1., shady=mtAge>0.?clamp(1.-1.3*dot(n.xy,mtNoon)+.9*dot(n.xy,mtRain),.3,1.7):1.; weather.w=min(weather.w*aged,1.); weather.x=min(weather.x*min(aged,1.15)*shady,1.);      // water stays where the star does not come and where the wind throws it
  vec3 dx=dFdx(p), dy=dFdy(p), g=vec3(0.), own=vec3(seed*3.7,seed*1.3,seed*.7), q=p+own; Stuff o; o.metal=0.; o.thin=0.; o.glow=0.; o.sheen=.04; o.creeps=0.; o.leaf=vec3(-1.); o.wall=vec3(0.); o.open=1.; o.tint=tint; o.rough=.8; float slow=mtMany(q*.45), mid=mtMany(q*1.9), rise=0., nv=clamp(dot(n,v),0.,1.);
  float anew=0., broke=0.; if(mtAge>0.){
    if(what==27||what==30||what==12||(what==13&&mtRaw>.5)) mtAge=min(mtAge,max(mtKeep.z,.3));
    if(what!=36&&mtKeep.x+mtKeep.y>.02){ float f=mtNoise(q*vec3(.62,.62,.85)+31.)+.16*(mid-.5), e=.05+foot*.6; anew=smoothstep(-e,e,f-mix(.80,.36,min(mtKeep.x*1.7,1.)))*step(.005,mtKeep.x); broke=smoothstep(-e,e,mix(.18,.64,min(mtKeep.y*1.7,1.))-f)*step(.005,mtKeep.y); }      // what was made good and what nobody paid for
    tint*=mix(vec3(1.),vec3(1.16,1.11,1.03)*(.86+.34*mtDice(vec3(floor(seed*8.),3.,1.))),anew); mtAge=mix(mtAge,min(mtAge,.4+.12*mtAge),anew); weather.w=mix(mix(weather.w,1.,broke),weather.w*.2,anew); weather.x*=1.-.8*anew; }
  float lift=n.z, column=mtNoise(vec3(p.xy*4.3+own.xy,p.z*.22))*.65+mtNoise(vec3(p.xy*13.,p.z*.6)+own)*.35, down=1.-smoothstep(.55,.95,abs(lift)); mtFoot=max(foot,mix(length(vec2(dx.z,dy.z)),max(length(dx),length(dy)),smoothstep(.4,.8,abs(lift))));
  int kin=mtSort(what); if(kin>=0){ if(mtMade.x<=0.) mtGleam(mtUsual[kin*4],mtUsual[kin*4+1],mtUsual[kin*4+2],mtUsual[kin*4+3]); o.sheen=mtDeep.w; o.creeps=mtLeaf.w; o.leaf=mtLeaf.rgb; o.wall=mtWall.rgb; o.thin=1.; o.glow=1.; }
  if(mtFlat>.5&&mtPiece.x<=0.){ if(what==13) mtPiece=vec4(.25,.12,.082,.009), mtOff=.003; else if(what>=18&&what<22) mtPiece=vec4(.62,.32,.34,.010), mtOff=.006; else if(what==29) mtPiece=vec4(.46,.24,.17,.012), mtOff=.02; }      // nobody said how large: flat walls still have level courses
  if(what==0){      // earth pressed on by hand in rings, fired by the fire within: pale where it was hottest, a net of cracks, flakes gone from it
    Laid a=mtLay(0,q,dx,dy,n,.62,seed), b=mtLay(1,q,dx,dy,n,.55,seed+3.), fine_=mtLay(3,q,dx,dy,n,.30,seed+7.); float crust=smoothstep(.42,.60,slow+.25*(mid-.5)+.3*a.high); vec3 look=mix(mix(vec3(1.),a.look,.62),b.look,crust*.8)*mix(vec3(1.),fine_.look,.40); g=mix(a.slope*.42,b.slope*.75,crust)+fine_.slope*.28; o.open=mix(a.open,b.open,crust);
    float ring=sin((p.z+.10*(mtNoise(q*vec3(.9,.9,2.))-.5)+.02*sin(atan(p.y,p.x)*3.))*46.), rs=mtSeen(.13,foot)*(1.-crust*.7)*down; g+=vec3(0,0,1)*cos((p.z+.10*(mtNoise(q*vec3(.9,.9,2.))-.5))*46.)*.16*rs; look*=1.+.06*ring*rs;
    vec3 hot=tint*vec3(1.22,1.10,.98)+.025, cold=tint*vec3(.72,.62,.58); o.tint=mix(cold,hot,smoothstep(.25,.75,slow*.7+mid*.35))*mix(vec3(1.),look,.8); o.rough=mix(.86,.96,crust);
    float net=mtNoise(q*vec3(1.4,1.4,1.1)+.35*mtNoise(q*6.))-.5; net=abs(net)/max(length(vec2(dFdx(net),dFdy(net)))/max(foot,1e-5),.35); float crack=smoothstep(max(.016,foot*1.2),0.,net)*smoothstep(.50,.62,mtNoise(q*.7+9.)); o.tint*=1.-.7*crack; o.open*=1.-.6*crack; }
  else if(what==1){      // glaze: glass over clay, thick where it ran together, crazed all over, chipped at the edges
    Laid a=mtLay(2,q,dx,dy,n,.7,seed); float pool=mtMany(q*vec3(1.6,1.6,.5)); o.tint=tint*mix(.55,1.25,pool)*mix(vec3(1.),a.look,.18); g=a.slope*.05; float cr=abs(mtNoise(q*64.+2.*mtNoise(q*30.))-.5)*mtSeen(.05,foot); o.tint*=1.-.35*smoothstep(.05,0.,cr)*mtSeen(.05,foot);
    float chip=smoothstep(.70,.74,mtMany(q*2.7+5.)+.10*a.high); Laid c=mtLay(0,q,dx,dy,n,.6,seed); o.tint=mix(o.tint,vec3(.34,.20,.13)*c.look,chip); g=mix(g,c.slope*.6,chip); o.rough=mix(.13+.16*mid,.93,chip); }
  else if(what==2){      // a living skin: plates of dead crust, split as what is under them grew, a ring in each for every stretch; between them young skin, wet and full of sap
    float P=mtMade.x, age=clamp(.62-.07*p.z+1.5*(slow-.5)+.5*(mid-.5),0.,1.); Laid a=mtLay(6,q,dx,dy,n,3.2,seed), b=mtLay(11,q,dx,dy,n,.9,seed+5.); vec3 w=q+P*.34*(vec3(mtNoise(q*1.6/P),mtNoise(q*1.6/P+7.),mtNoise(q*1.6/P+13.))-.5); w.z*=.78; vec2 c=mtStones(vec3(w.x*.80+w.z*.48+w.y*.36,w.y*.80-w.x*.6,w.z*.80-w.x*.48-w.y*.36),P); float ps=mtSeen(P*.8,foot)*mtPlates, gap=P*mix(.030,.085,age), young=smoothstep(gap,gap*.35,c.x)*ps, edge=max(c.x-gap,0.), fs=mtSeen(.05,foot);
    float rings=mtMade.y, line=smoothstep(.30,.0,abs(fract(edge/rings+.3*mtNoise(q*9.))-.5))*mtSeen(rings*1.4,foot)*smoothstep(rings*4.5,0.,edge)*age; vec3 sap=mtLeaf.rgb/max(max(mtLeaf.r,mtLeaf.g),max(mtLeaf.b,.02)); float cork=smoothstep(.50,.85,age+.25*(b.high+c.y-.5));
    vec3 leafy=tint*mix(.72,1.30,c.y*ps+.5*(1.-ps))*mix(.80,1.18,mid)*mix(vec3(1.),a.look,.42), dead=mix(vec3(dot(tint,vec3(.33)))*vec3(1.25,1.02,.80),tint,.45)*b.look*mix(.75,1.25,c.y); o.tint=mix(leafy,dead,cork*.75); o.tint*=1.-.30*line; o.tint=mix(o.tint,mix(mtDeep.rgb*1.5,sap*(.10+.45*dot(tint,vec3(.33))),.62)*mix(.8,1.25,mid),young);
    g=a.slope*.20+b.slope*mix(.05,.40,cork)*fs+mtBump((P*.085*(1.-exp(-edge/(P*.10)))+.0016*line+.010*(c.y-.5))*ps,dx,dy,n); float pore=smoothstep(.60,.80,mtNoise(q*68.))*mtSeen(.03,foot)*(1.-young); o.tint*=1.-.22*pore; o.rough=mix(mix(min(mtMade.z*mix(.9,1.5,mid)+.22*a.rough+.2*pore,.95),.92,cork),mix(.40,.14,mtWall.w),young); o.open=a.open*mix(1.,b.open,.6*cork)*(1.-.45*smoothstep(gap*1.8,0.,c.x)*ps); o.thin=1.-.7*cork; o.glow=mix(.16,1.,young*ps+.35*(1.-ps)); }
  else if(what==3){      // shell laid down line by line at its lip, a dark one for the cold of every year; worn, the mother of pearl under it plays in colours
    Laid a=mtLay(2,q,dx,dy,n,1.1,seed), b; float L=mtMade.y, h=uv.y+.10*(mtNoise(q*1.1)-.5)+.02*mtNoise(q*7.), y=h/(L*3.), no=floor(y), f=y-no, ls=mtSeen(L*3.,foot), fs=mtSeen(L*.35,foot), one=mtDice(vec3(no,seed,2.)), stop=smoothstep(.16,.0,f)*ls, fine_=mtNoise(vec3(q.xy*1.3,h/L*7.)), worn=smoothstep(.46,.66,mid*.55+slow*.45+.10*stop);
    float flame=smoothstep(.52,.62,mtNoise(q*vec3(2.2,2.2,.6)+.6*mtNoise(q*2.))); vec3 rust=mix(tint,tint*vec3(.62,.34,.20),flame*.75); o.tint=rust*mix(.78,1.15,mix(.5,one,ls))*mix(1.,.86+.28*fine_,fs)*mix(vec3(1.),a.look,.45)*(1.-.38*stop); g=a.slope*.22*(1.-worn)+mtBump(((1.-f)*f*L*.55+L*.10*one)*ls*(1.-.6*worn)+fine_*L*.035*fs,dx,dy,n);
    float film=nv*2.1+.8*mtNoise(q*1.3)+.35*fine_+.2*one; vec3 pearl=.5+.5*cos(6.2832*(film+vec3(0.,.33,.67))); o.tint=mix(o.tint,mix(mtDeep.rgb*1.12,vec3(.74,.72,.70),.4)*(.74+.42*pearl),worn*.88); o.rough=mix(mtMade.z*1.25,mtMade.z*.48,worn); o.sheen=mix(mtDeep.w,mtDeep.w*1.7,worn); o.open=a.open*(1.-.25*stop); float dirt=smoothstep(.58,.78,mtMany(q*2.3+4.)); if(mtIf(dirt*weather.w>.004)) { b=mtLay(8,q,dx,dy,n,1.3,seed); o.tint=mix(o.tint,o.tint*b.look*vec3(.62,.58,.48),dirt*.4*weather.w); } o.thin=1.-.5*dirt; }
  else if(what==4){      // the bark of a giant: soft red fibre in long strips, deep furrows that part and meet (Fibre in Closeup.h), limbs smoother
    vec3 c=q*100.; float w6=mtSeen(.06,foot), w1=mtSeen(.012,foot), w25=mtSeen(.30,foot), w80=mtSeen(.9,foot);
    vec3 w=c+(vec3(mtNoise(c*vec3(.05,.05,.012)),mtNoise(c*vec3(.05,.05,.012)+9.),.5)-.5)*14., b=c+(vec3(mtNoise(c*vec3(.012,.012,.0022)+41.),mtNoise(c*vec3(.012,.012,.0022)+50.),.5)-.5)*46.;
    float rift=mtNoise(vec3(b.xy*.040,b.z*.0015)+43.)+.22*(mtNoise(vec3(b.xy*.10,b.z*.005)+44.)-.5)-.5, cleft=mix(.19,exp(-rift*rift/.0030),w80), cut_=mtNoise(vec3(w.xy*.13,w.z*.011)+2.)-.5, f=mix(.21,exp(-cut_*cut_/.0030),w25), less=mtNoise(vec3(w.xy*.42,w.z*.035)+3.)-.5, k=mix(.12,exp(-less*less/.0020),w6)*(1.-f);
)glsl" R"glsl(    float strand=(mtNoise(vec3(w.xy*1.9,w.z*.07)+4.)-.5)*w6, hair=(mtNoise(vec3(c.xy*9.,c.z*.45)+5.)-.5)*w1, loose=smoothstep(.63,.72,mtNoise(vec3(w.xy*.9,w.z*.05)+7.))*w6, broad=mtNoise(q*vec3(1.7,1.7,.10)+3.)-.5;
    float x=.655-.18*f-.16*k+.24*strand+.26*hair+.10*loose-.34*cleft; x*=1.+.55*broad; o.tint=tint*(.30+1.67*x*x)*mix(vec3(1.),vec3(1.16,.95,.80),clamp(.5+strand+.5*broad,0.,1.)); o.tint=mix(o.tint,vec3(dot(o.tint,vec3(.33)))*vec3(1.08,1.,.92),.35*smoothstep(.45,.7,slow));
    g=mtBump((-8.*f-5.*k-62.*cleft+3.4*strand+1.2*hair+2.4*loose+14.*broad)*.001*down,dx,dy,n); o.open=(1.-.35*f-.3*k)*(1.-.65*cleft); o.rough=.95; Laid c2=mtLay(8,q,dx,dy,n,1.1,seed+4.); float pale=smoothstep(.60,.70,mtMany(q*1.3+11.)+.05*c2.high)*mtSeen(.5,foot); o.tint=mix(o.tint,vec3(.20,.21,.16)*c2.look,pale*.45*down); }
  else if(what==5){      // ice let on in coats, one a night: bubbles where each began to freeze, cracks that move against them as one walks by; hoar only where the air lies still
    vec3 in_=-(v+n*(sqrt(max(.716+nv*nv,0.))-nv))*.763; float L=mtMade.y; vec3 p1=q+in_*L*.8, p2=q+in_*min(L*4.,.45); float wave=.35*(mtNoise(p1*vec3(1.1,1.1,.4))-.5), y=p1.z/L+wave*3., no=floor(y), f=y-no, ls=mtSeen(L,foot), one=mtDice(vec3(no,seed,2.)), coat=mix(.45,smoothstep(.55,.0,f)*mix(.35,1.,one),ls);
    float cloud=mtNoise(p2*vec3(1.5,1.5,2.4))*.62+mtNoise(p2*vec3(4.1,4.1,6.)+7.)*.38, s1=smoothstep(.007+foot,.0,mtStones(p1+.05*mtNoise(p1*5.),.62).x)*smoothstep(.46,.60,mtNoise(p1*1.1+3.)), s2=smoothstep(.030+foot,.0,mtStones(p2+4.,1.15).x)*smoothstep(.40,.60,mtNoise(p2*.8+9.)), bs=mtSeen(.05,foot), bub=smoothstep(.76,.86,mtNoise(p1*vec3(34.,34.,20.)))*coat*bs;
    float milk=clamp(.75*smoothstep(.34,.70,cloud)+.42*(coat-.35),0.,1.); vec3 clear_=mtDeep.rgb*mtDeep.rgb*mix(.34,.80,cloud), white=tint*mix(vec3(1.),mtDeep.rgb,.42); o.tint=mix(clear_,white,milk*.80)+vec3(.26,.31,.33)*(s1+s2*.55+bub*.8)*(1.-milk*.6);
    float rime=smoothstep(.56,.74,mid*.42+slow*.40+.26*max(lift,0.))*(1.-mtWall.w); Laid a; a.look=vec3(1.); a.slope=vec3(0.); a.open=1.; if(rime>.01) a=mtLay(9,q,dx,dy,n,1.2,seed); o.tint=mix(o.tint,tint*mix(vec3(1.),a.look,.45),rime*.9); float drip=mtNoise(vec3(q.xy*7.,q.z*1.1))*down, sag=mtNoise(vec3(q.xy*1.6,q.z*5./max(L*9.,.4))); g=a.slope*.55*rime+mtBump(((1.-f)*f*L*.22*ls+.018*drip*mtSeen(.14,foot)+.030*sag)*(1.-.5*rime),dx,dy,n); o.rough=mix(mix(mtMade.z,.30,smoothstep(.55,.75,mtMany(q*2.3+9.))*(1.-mtWall.w)),.74,rime); o.open=mix(1.,a.open,rime); o.thin=1.-.4*rime; o.glow=mix(1.15,.60,milk)*(1.-.35*rime)*(1.-.5*s1); }
  else if(what==6){      // rock cut where it stood: its beds, the comb of the tool, edges gone soft
    vec3 bed=vec3(p.xy*.10,p.z*1.5+.5*mtNoise(vec3(p.xy*.33+own.xy,1.)))+own; Laid a=mtLay(3,q,dx,dy,n,1.25,seed), b=mtLay(2,q,dx,dy,n,1.6,seed+1.); float layer=mtNoise(bed*vec3(1,1,2.1)), k=smoothstep(.38,.62,layer+.2*(mid-.5)); vec3 look=mix(a.look*vec3(.80,1.04,1.36),b.look,k); o.tint=tint*mix(vec3(.86,.72,.60),vec3(1.14,1.10,1.04),k)*mix(vec3(1.),look,.85); g=mix(a.slope*.7,b.slope*.6,k); o.open=mix(a.open,b.open,k); o.rough=.92; float comb=mtNoise(vec3((uv.x+uv.y*2.6)*9.,(uv.y-uv.x*.2)*1.7,seed)), cs=mtSeen(.10,foot)*(1.-smoothstep(.5,.7,slow)); g+=mtBump(comb*.010*cs,dx,dy,n); }
  else if(what==7){      // lime let fall by small beings: cups with their walls and rays, set along ridges that wander; a line for every few years; the tops bleached by the sun
    Laid a=mtLay(2,q,dx,dy,n,.8,seed); float P=mtMade.x, L=mtMade.y, cs=mtSeen(P*.62,foot), rs=mtSeen(P*3.5,foot)*.75; vec3 w=q+.16*(vec3(mtNoise(q*3.),mtNoise(q*3.+5.),mtNoise(q*3.+11.))-.5); float wander=abs(mtNoise(w/(P*4.)*vec3(1.,1.,.22))-.5)*2., ridge=smoothstep(.0,.50,wander), dead=smoothstep(.50,.72,slow*.45+mid*.25+.30*lift+.10*p.z*.4), pit=0., ray=0., rim=0., num=.5;
    if(cs>0.){ vec2 c=uv/P, i=floor(c); float d1=9.; vec2 at=vec2(0.); for(int x=-1;x<2;x++) for(int y=-1;y<2;y++){ vec2 e=i+vec2(x,y); float h=mtDice(vec3(e,1.)); vec2 r=c-(e+.5+.30*(vec2(h,fract(h*57.31))*2.-1.)); float d=dot(r,r); if(d<d1){ d1=d; at=r; num=fract(h*113.7); } } float d=sqrt(d1), r0=.30+.10*num; pit=smoothstep(r0,r0*.45,d); rim=smoothstep(.13,.0,abs(d-r0)); ray=(.5+.5*cos(atan(at.y,at.x)*floor(10.+6.*num)))*smoothstep(.52,r0*.7,d)*smoothstep(.04,.14,d); }
    float line=smoothstep(.22,.0,abs(fract((p.z+.10*mtNoise(q*1.4))/L*.5)-.5))*mtSeen(L*2.,foot)*down; vec3 flesh=mix(mtDeep.rgb,tint,.72)*mix(vec3(1.),tint/max(dot(tint,vec3(.33)),.02),.7)*mix(vec3(1.),a.look,.40)*mix(.78,1.26,mid), bone=mix(tint,vec3(dot(tint,vec3(.33)))*vec3(1.16,1.12,1.04),.65)*mix(vec3(1.),a.look,.5); o.tint=mix(flesh,bone,clamp(dead*.85+.45*ridge*rs,0.,1.))*mix(1.,mix(.80,1.10,ridge),rs); o.tint*=(1.-.36*pit*cs*(1.-.6*ray))*(1.+.14*(rim+ray*.4)*cs)*(1.-.09*line);
    g=a.slope*.35+mtBump(ridge*P*.34*rs+(rim*.16-pit*.26+ray*.08)*P*mtSeen(P*.30,foot)-line*.004,dx,dy,n); o.open=a.open*mix(1.,mix(.55,1.,ridge),rs)*(1.-.4*pit*cs*(1.-.4*ray)); o.rough=mix(mtMade.z,.52,(1.-dead)*mtWall.w*2.*(1.-.5*ridge)); o.thin=1.-.6*pit; o.glow=.3+.7*pit*cs; }
)glsl" R"glsl(  else if(what==9&&mtRound>.5){      // a pole as it grew: bark in long strips, bare wood where hands have worn it, a knot here and there; uv: metres round, metres along
    vec2 ux=dFdx(uv), uy=dFdy(uv); float det=ux.x*uy.y-ux.y*uy.x; vec3 T=normalize((dx*uy.y-dy*ux.y)*sign(det)+1e-9), B=normalize((dy*ux.x-dx*uy.x)*sign(det)+1e-9); float one=mtDice(vec3(floor(tint.r*977.),floor(tint.g*613.),seed)), k=mtOf[5].x, w6=mtSeen(.06,foot), w1=mtSeen(.012,foot);
    vec4 fa, la; vec2 c=vec2(uv.x,uv.y*.6)*k+one*7.; mtSide(5,c,vec2(ux.x,ux.y*.6)*k,vec2(uy.x,uy.y*.6)*k,one,fa,la); vec2 sl=(fa.rg*255.-127.5)/127.5*mtOf[5].y; vec3 look=4.*la.rgb*la.rgb; float hair=mtNoise(vec3(uv.x*160.,uv.y*5.,one*40.)), strip=mtNoise(vec3(uv.x*34.,uv.y*1.3,one*31.));
    float bare=smoothstep(.56,.68,mtNoise(vec3(uv.x*7.,uv.y*.9,one*53.))+.18*(strip-.5)); vec2 kn=vec2(uv.x/.11,uv.y/.9)+one*17.; vec3 at=vec3(floor(kn),one*9.); vec2 to=(fract(kn)-.25-.5*vec2(mtDice(at),mtDice(at+5.)))*vec2(.11,.9); float knot=step(.6,mtDice(at+11.))*smoothstep(.016,.006,length(to*vec2(1.,.6)))*w6;
    o.tint=mix(tint*mix(vec3(dot(look,vec3(.333))),look,.5)*mix(1.,.70+.6*strip,w6),mix(tint*vec3(1.7,1.45,1.15)+.02,vec3(.26,.235,.20),.55*slow+.2)*mix(1.,.82+.36*hair,w1),bare); o.tint*=1.-.55*knot; o.open=mix(fa.a,1.,bare*.7)*(1.-.4*knot); o.rough=.9; g=(T*sl.x+B*sl.y)*.6*mtSeen(.03,foot)*(1.-bare)+mtBump((.0016*hair*bare-.003*bare+.004*knot)*w6,dx,dy,n); }
  else if(what==9){      // boards of split wood laid across the way, no two alike, silver where the rain reaches; uv: metres across, metres along
    vec2 ux=dFdx(uv), uy=dFdy(uv); float det=ux.x*uy.y-ux.y*uy.x; vec3 T=normalize((dx*uy.y-dy*ux.y)*sign(det)+1e-9), B=normalize((dy*ux.x-dx*uy.x)*sign(det)+1e-9); float along=uv.y+.05*(mtNoise(vec3(uv*1.1,seed))-.5), wide=.21, no=floor(along/wide), at=fract(along/wide), one=mtDice(vec3(no,seed,3.)), two=mtDice(vec3(no,seed,8.)), gs=mtSeen(.06,foot), bs=mtSeen(.42,foot);
    vec4 fa, la; vec2 c=vec2(uv.y+one*3.,uv.x*.8+two*5.)*mtOf[5].x; mtSide(5,c,vec2(ux.y,ux.x*.8)*mtOf[5].x,vec2(uy.y,uy.x*.8)*mtOf[5].x,mtNoise(vec3(c*.3,seed)),fa,la); vec2 sl=(fa.rg*255.-127.5)/127.5*mtOf[5].y; vec3 look=4.*la.rgb*la.rgb; float e=min(at,1.-at)*wide, gap=smoothstep(.022,.006,e+.006*(mtNoise(vec3(uv.x*9.,no,1.))-.5))*gs;
    float grey=smoothstep(.2,.8,.45*one+.6*slow+.25*lift); vec3 fresh=tint*vec3(1.35,1.12,.86)+.02, old=vec3(.26,.235,.20); o.tint=mix(fresh,old,grey*.7)*mix(vec3(dot(look,vec3(.333))),look,.5)*mix(1.,mix(.62,1.22,two),bs); o.tint*=1.-.88*gap; o.open=la.a*0.+fa.a*(1.-.8*gap); o.rough=.86; g=(B*sl.x+T*sl.y)*.7*mtSeen(.03,foot)+mtBump((-.03*gap+.012*(one-.5)*bs)*1.,dx,dy,n)*.7;
    float tread=smoothstep(.35,.7,mtNoise(vec3(uv.x*2.,uv.y*.6,seed)))*smoothstep(.4,.9,lift); o.tint=mix(o.tint,o.tint*vec3(.72,.66,.58),tread); }
  else if(what==10){      // cord twisted of three; uv: a quarter round, 2.5 m along
    float s3=mtSeen(.05,foot), a=fract(uv.x*.75+uv.y*2.5/.16), bulge=sqrt(max(1.-pow(abs(a-.5)*2.,2.),0.)), hair=mtNoise(vec3(uv.x*22.+uv.y*90.,uv.y*30.,seed)); o.tint=(tint*.6+vec3(.17,.12,.065))*mix(.8,(.45+.62*bulge)*(.7+.6*hair),s3)*mix(.7,1.2,mid); g=mtBump(bulge*.012*s3,dx,dy,n); o.open=mix(.9,.4+.6*bulge,s3); o.rough=.95; }
  else if(what==11&&mtFlat>.5){      // rods woven round stakes: each goes before one and behind the next, ends where it was thin; split ones are pale
    float T=.030, E=.30, ts=mtSeen(T*1.5,foot), es=mtSeen(E,foot); vec2 w=uv+.02*(vec2(mtNoise(q*2.3),mtNoise(q*2.3+7.))-.5); vec3 c=mtWattle(w,E,T); float stake=smoothstep(.055,.02,abs(fract(w.x/E+.5)-.5)*E)*(1.-c.z), bark=mtNoise(vec3(w.x*7.,w.y*160.,c.y*50.)), split_=step(.72,c.y), bent=.5+.5*cos(6.28318*w.x/E), tone_=mix(.55,1.42,fract(c.y*7.7));
    vec3 straw=mix(vec3(.21,.155,.085),tint*.85+.02,.80); o.tint=straw*mix(1.,tone_*mix(1.,1.3,split_)*(.72+.5*bark),ts)*mix(.62,1.30,slow*.6+mid*.4)*mix(1.,.42+.72*c.x,ts); o.tint*=mix(1.,.86+.20*bent*bent,es*(1.-ts)); o.tint=mix(o.tint,straw*.5,stake*ts); g=mtBump((c.x*T*.62+bark*.0012)*ts+bent*.004*es,dx,dy,n)*.9; o.open=mix(.8,.30+.70*c.x,ts); mtCast*=mix(1.,.45+.55*smoothstep(.10,.55,c.x),ts); o.rough=.90; o.thin=.10*(1.-c.z); o.glow=.5*(1.-c.z)*ts; }
  else if(what==11){      // twigs, roots and long leaves woven over and under by many hands, tufts of moss pushed in
    float s1=mtSeen(.05,foot), s2=mtSeen(.5,foot), top=0.; vec3 tone_=vec3(0.); vec3 bend=q+.16*(vec3(mtNoise(q*1.3),mtNoise(q*1.3+7.),mtNoise(q*1.3+13.))-.5);
    for(int i=0;i<5;i++){ float fi=float(i); vec3 A=i==0?vec3(.95,.31,.0):i==1?vec3(-.42,.88,.22):i==2?vec3(.25,.35,.90):i==3?vec3(.70,-.62,.35):vec3(-.55,-.45,.70); A=normalize(A); float lies=1.-abs(dot(A,n)); vec3 r=(bend-A*dot(bend,A)*.955)*(i<2?17.:26.)+fi*11.; float m=mtNoise(r), num=mtNoise(r*.37+5.), h=(1.-abs(m*2.-1.))*lies*(.62+.55*mtNoise(q*2.6+fi*9.)); if(h>top){ top=h; tone_=mix(vec3(.60,.52,.40),vec3(1.35,1.12,.80),smoothstep(.25,.75,num)); if(i==4) tone_*=mix(vec3(1.),mtGreen/max(dot(mtGreen,vec3(.333)),.02),.35); } }
    float deep=smoothstep(.62,.30,top); vec3 straw=mix(vec3(.21,.155,.085),tint*.85+.02,.80); o.tint=straw*mix(vec3(.92),tone_*(1.-.82*deep),s1)*mix(.62,1.30,slow*.6+mid*.4); g=mtBump(top*.034*s1,dx,dy,n)*.9; o.open=mix(.8,1.-.75*deep,s1); o.rough=.93; float tuft=smoothstep(.64,.74,mtMany(q*2.2+17.)+.12*(1.-top)); Laid m2=mtLay(7,q,dx,dy,n,1.,seed); o.tint=mix(o.tint,mtGreen*mix(vec3(1.),m2.look/max(dot(m2.look,vec3(.333)),.05),.25)*dot(m2.look,vec3(.333))*(.6+.8*mid),tuft*.7); g=mix(g,m2.slope,tuft*.7); o.thin=.10*(1.-deep); o.glow=.5*deep; }
  else if(what==12){      // raw earth laid on wet in lifts, stroked smooth by hands, straw in it; dry it shrinks and cracks, rain cuts runnels
    Laid a=mtLay(10,q,dx,dy,n,.8,seed), b=mtLay(0,q,dx,dy,n,1.1,seed+2.); float hs=mtSeen(.10,foot), ls=mtSeen(.9,foot), near_=mtSeen(.07,foot), z=p.z+.16*(mtNoise(q*vec3(.9,.9,.3))-.5)+.05*(mtNoise(q*vec3(4.3,4.3,1.))-.5), L=mtEarth.x, lift_=fract(z/L), seam=mtLine(min(lift_,1.-lift_)*L,.074)*ls*down*(.25+.75*smoothstep(.3,.7,mtNoise(q*vec3(1.7,1.7,.5)+5.))), one=mtDice(vec3(floor(z/L),seed,2.)); float hand=mtNoise(vec3(q.xy*3.2,q.z*7.)+.8*mtNoise(q*2.1));
    float stalk=mtSeen(.045,foot)>0.?mtStraw(q,n):0.;
    o.tint=tint*mix(.80,1.20,slow*.55+mid*.45)*mix(1.,.90+.20*one,ls)*mix(vec3(1.),vec3(dot(a.look,vec3(.333))),.55); o.tint=mix(o.tint,vec3(.42,.33,.18),stalk*.8); float dry=smoothstep(.46,.64,mtMany(q*.8+3.)); o.tint*=mix(vec3(1.),mix(vec3(1.),b.look,.7),dry*.8); o.tint*=1.-.16*seam; g=a.slope*.28+b.slope*.34*dry+mtBump(hand*.022*hs-.022*seam*near_,dx,dy,n);
    float gully=down*smoothstep(.60,.82,column+(mtRun<0.?0.:.40*mtRun-.14))*weather.w; o.tint*=1.-.25*gully; g+=mtBump(-.03*gully,dx,dy,n)*mtSeen(.2,foot); o.open=mix(1.,mix(a.open,b.open,dry),.8)*(1.-.35*seam); o.rough=.96;
    if(mtAge>0.){ vec3 at=mtChaps(q,weather.w,foot); o.tint*=mix(1.,.86+.28*at.y,.6*mtSeen(mtEarth.y,foot))*(1.-.62*at.x); o.open*=1.-.55*at.x; mtCast*=1.-.8*at.x; g+=mtBump(at.z,dx,dy,n); } }
  else if(what==13){      // bricks of the same earth, burnt: no two of one colour, the ones by the fire dark and glassy, joints of clay
    bool rows=mtPiece.x>0.; vec2 c=rows?mtRow(p,uv,lift):mtCourse(q+vec3(0.,0.,.01*(mtNoise(q*2.)-.5)),vec2(.25,.082),.16); float bs=mtSeen(rows?mtPiece.z*1.3:.11,foot), joint=(rows?mtJoint(c.x):smoothstep(.011,.004,c.x+.004*(mtNoise(q*40.)-.5)))*bs; Laid a=mtLay(mtRaw>.5?10:0,q+c.y*vec3(9.1,5.3,3.7),dx,dy,n,mtRaw>.5?.6:.8,seed); float over=smoothstep(.80,.95,c.y)*(1.-mtRaw), pale=smoothstep(.25,.0,c.y)*(1.-mtRaw);
    vec3 b=tint*mix(1.,mix(mix(.72,.86,mtRaw),mix(1.26,1.13,mtRaw),fract(c.y*7.3)),bs)*mix(.84,1.14,slow); b=mix(b,b*vec3(.42,.38,.42),over*.8*bs); b=mix(b,b*vec3(1.18,1.22,1.25)+.015,pale*bs); b*=mix(vec3(1.),vec3(dot(a.look,vec3(.333))),.6); if(mtRaw>.5&&mtSeen(.045,foot)>0.) b=mix(b,vec3(.42,.33,.18),mtStraw(q+c.y*3.,n)*.7); vec3 mortar=mix(dust*1.15+.03,tint*.82,mtRaw); float salt=smoothstep(.62,.75,mtMany(q*.9+21.))*down; b=mix(b,vec3(.60,.57,.52),salt*.22);
    float eaten=min(mtAge*mtYears.y,.03), chip=smoothstep(.60,.74,mtNoise(q*9.+c.y*31.)+.35*smoothstep(.03,.0,c.x)-.2+4.*eaten)*step(.001,eaten)*bs; b=mix(b,b*vec3(1.20,1.08,.98),chip); mtCast*=1.-joint*.45;
    o.tint=mix(b,mortar*(1.-.12*joint),joint); g=a.slope*(.35+.5*chip)*(1.-joint)+mtBump(mtRise(c.x,.014+eaten*.6)*(.007+eaten*.15)*bs-.004*chip+c.y*.003*bs,dx,dy,n); o.open=mix(a.open,.58,joint); o.rough=mix(mix(.90,.45,over*bs),.96,joint); }
  else if(what>=14&&what<26){      // rock: 14 stones as they were found, 18 squared blocks, 22 cut where it stood; of each basalt, granite, sandstone, limestone
    int way=(what-14)/4, r=(what-14)%4; vec2 c=vec2(1.,.5); float js=1.; vec3 mortar=dust*.95;
    bool rows=way==1&&mtPiece.x>0.; if(rows){ c=mtRow(p,uv,lift); js=mtSeen(mtPiece.z*.9,foot); } else if(way==0||(way==1&&lift>.80)){ c=mtStones(q*vec3(1.,1.,1.45)+.05*mtNoise(q*3.),.40); js=mtSeen(.30,foot); } else if(way==1){ c=mtCourse(q,r==0?vec2(.52,.30):vec2(.74,.38),.22); js=mtSeen(.32,foot); }
    vec3 grain; Laid a=mtRock(r,q,dx,dy,n,way==2?0.:c.y,seed,foot,grain); float joint=way==2?0.:(rows?mtJoint(c.x):smoothstep(way==0?.030:.010,way==0?.008:.003,c.x+.006*(mtNoise(q*23.)-.5)))*js;
    vec3 b=tint*mix(1.,mix(.70,1.28,c.y),way==2?0.:mix(.25,1.,js))*mix(.82,1.16,slow*.5+mid*.5)*mix(vec3(1.),a.look,.85)*grain; float rusty=smoothstep(.58,.74,mtMany(q*1.7+13.)); if(r!=3) b=mix(b,b*vec3(1.32,.95,.66),rusty*.5);
    if(way==2){ float bed=mtNoise(vec3(p.xy*.10+own.xy,p.z*3.1+.5*mtNoise(vec3(p.xy*.33+own.xy,1.)))+own.z); b*=mix(1.,mix(.74,1.20,bed),r==2||r==3?1.:.35); float comb=mtNoise(vec3((q.x+q.y+q.z*2.6)*9.,(q.z-q.x*.2+q.y*.2)*1.7,seed)), cs=mtSeen(.10,foot)*(1.-smoothstep(.5,.7,slow)); g=a.slope*.55+mtBump(comb*.011*cs+bed*.05*mtSeen(.4,foot)*(r==2||r==3?1.:.3),dx,dy,n); }
    else { float round_=way==0?.055*sqrt(clamp(c.x/.09,0.,1.)):.012*mtRise(c.x,.016)+(rows?mtOff*.6:.012)*c.y; g=a.slope*.60*(1.-joint)+mtBump(round_*js,dx,dy,n); }
    o.tint=mix(b,mortar*mix(.6,1.,mid),joint); o.open=a.open*mix(1.,way==0?mix(.35,1.,smoothstep(0.,.05,c.x)):mix(.6,1.,smoothstep(0.,.012,c.x)),js); o.rough=r==0?.82:r==1?.78:.92; if(rows) mtCast*=1.-joint*.7; if(way==1) o.rough-=.06; }
)glsl" R"glsl(  else if(what==26){      // melt poured into a form of sand: a glassy black skin where it met the air, dull where it met the sand, a line at the end of every pour
    vec3 grain; Laid a=mtRock(0,q,dx,dy,n,.0,seed,foot,grain); float ps=mtSeen(1.1,foot), z=p.z+.10*(mtNoise(vec3(q.xy*.8,2.))-.5)+.03*mtNoise(q*4.), pour=fract(z/.72), line=mtLine(min(pour,1.-pour)*.72,.0216)*ps*down, no=mtDice(vec3(floor(z/.72),seed,4.)), rope=mtNoise(vec3(q.xy*2.6,q.z*9.)+1.7*mtNoise(q*1.3)), skin_=smoothstep(.42,.60,slow*.55+mid*.45+.10*(no-.5));
    o.tint=tint*mix(1.18,.66,skin_)*mix(vec3(1.),a.look*grain,mix(.85,.35,skin_))*mix(1.,.88+.24*no,ps); o.tint=mix(o.tint,o.tint*vec3(1.5,.92,.62)+vec3(.012,.004,0.),smoothstep(.60,.76,mtMany(q*1.2+7.))*.7); o.tint*=1.-.45*line; g=a.slope*mix(.50,.10,skin_)+mtBump(rope*.020*mtSeen(.12,foot)-.018*line,dx,dy,n); o.rough=mix(.80,.26+.20*mid,skin_); o.open=mix(a.open,1.,skin_*.7)*(1.-.4*line); }
  else if(what==27){      // straw or reed in coats, each over the one below
    float w=((mtFlat>.5?uv.y:p.z)+(mtFlat>.5?.05:.10)*(mtNoise(q*vec3(2.1,2.1,.6))-.5))/.34, coat=fract(w), cs=mtSeen(.34,foot), ss=mtSeen(.02,foot); vec2 a2=mtFlat>.5?uv:vec2(atan(p.y,p.x)*max(length(p.xy),.3),p.z); float stem=mtNoise(vec3(a2.x*55.,a2.y*3.,seed+floor(w))), fine_=mtNoise(vec3(a2.x*150.,a2.y*6.,seed)); o.tint=tint*mix(.72,1.22,slow*.6+mid*.4)*mix(1.,.55+.85*stem,ss*.9)*mix(1.,.8+.4*fine_,mtSeen(.008,foot))*mix(1.,.62+.45*smoothstep(0.,.35,coat),cs); o.tint=mix(o.tint,vec3(dot(o.tint,vec3(.33)))*vec3(1.02,1.,.96),.55*weather.w*smoothstep(.3,.7,mid)); g=mtBump((stem*.012*ss+(1.-coat)*.035*cs),dx,dy,n); o.open=mix(.85,.45+.55*smoothstep(0.,.3,coat),cs); o.rough=.96; o.thin=.05; }
  else if(what==28||what==29){      // 28 mats of what grows there, beaten to felt and sewn; 29 sods, still alive at their edges
    Laid a=mtLay(what==28?8:7,q,dx,dy,n,what==28?.9:1.5,seed); bool rows=what==29&&mtPiece.x>0.; vec2 c=rows?mtRow(p,uv,lift):what==28?mtStones(q,.85):mtCourse(q,vec2(.46,.17),.25); float js=mtSeen(what==28?.10:rows?mtPiece.z*.7:.12,foot), joint=smoothstep(rows?.012+mtPiece.w:.022,.004,c.x)*js; o.tint=tint*mix(.74,1.24,c.y)*mix(.75,1.25,mid)*mix(vec3(1.),a.look,.65); if(what==29) o.tint=mix(o.tint,dust*.85,smoothstep(.35,.65,mtNoise(q*vec3(4.,4.,11.)))*.6); float hair=mtNoise(q*vec3(90.,90.,60.)); o.tint*=mix(1.,.75+.5*hair,mtSeen(.012,foot)); o.tint*=1.-.6*joint; g=a.slope*.8+mtBump(min(c.x,.05)*.5*js,dx,dy,n); o.open=a.open*(1.-.5*joint); o.rough=.97; }
  else if(what==30||what==31){      // 30 lime over a wall, worn off in places; 31 lime and ash poured between boards
    Laid a=mtLay(2,q,dx,dy,n,what==30?.8:1.4,seed); float trowel=mtNoise(vec3(q.xy*2.3,q.z*5.)); o.tint=tint*mix(.84,1.12,slow*.6+mid*.4)*mix(vec3(1.),vec3(dot(a.look,vec3(.333))),what==30?.22:.5); g=a.slope*(what==30?.12:.35)+mtBump(trowel*.010*mtSeen(.2,foot),dx,dy,n); o.rough=.92; o.open=mix(1.,a.open,.5);
    if(what==30&&mtAge>0.){ vec3 at=mtChaps(q*.7,weather.w,foot); o.tint*=1.-.45*at.x; o.open*=1.-.3*at.x; g+=mtBump(at.z*.5,dx,dy,n); }
    if(what==30){ float off=smoothstep(.66,.69,mtMany(q*1.1+31.)+.10*a.high+.06*weather.w); Laid b=mtLay(10,q,dx,dy,n,.8,seed); o.tint=mix(o.tint,dust*1.1*b.look,off); g=mix(g,b.slope*.4,off); o.open*=1.-.2*off; } else { float bs=mtPiece.x>0.?0.:mtSeen(.16,foot), z=p.z/.16, no=mtDice(vec3(floor(z),seed,5.)), line=mtLine(min(fract(z),1.-fract(z))*.16,.0096)*bs*down; vec4 holes=mtPits(q,.055)+.6*mtPits(q+3.3,.17); float pit=min(holes.w,1.); o.tint*=mix(1.,.93+.14*no,bs)*(1.-.22*line)*(1.-.5*pit); g+=mtBump(.004*no*bs-.006*line,dx,dy,n)-holes.xyz*.8; o.open*=1.-.5*pit; mtCast*=1.-.45*pit; } }
  else if(what==32||what==33){      // 32 plates of iron from the ore of the place, rust where the air has oxygen (weather.w); 33 a skin grown atom by atom: fine scales, no seams
    vec2 c=what==32?mtCourse(q,vec2(1.9,.95),.08):mtStones(q,.16); float js=mtSeen(what==32?.12:.05,foot), joint=smoothstep(.012,.004,c.x)*js; Laid a=mtLay(3,q,dx,dy,n,.7,seed); float drip=what==32?mtNoise(vec3(q.xy*8.,q.z*.7+c.y*9.)):0., rust=what==32?smoothstep(.62,.74,mtMany(q*1.5+c.y)*.55+.30*drip+.14*column+.25*weather.w+.16*smoothstep(.10,.0,c.x)-.10+(mtRun<0.?0.:.22*mtRun*drip)):0.; o.tint=tint*mix(1.,.90+.2*c.y,mtSeen(1.,foot))*mix(.92,1.08,mid); o.tint=mix(o.tint,vec3(.19,.080,.034)*mix(.6,1.4,mid)*a.look,rust*.9); o.tint*=1.-.6*joint; g=a.slope*(.03+.35*rust)+mtBump(what==32?-.006*joint+.010*mtNoise(q*.8+c.y*7.):min(c.x,.02)*.18*js,dx,dy,n); o.metal=what==32?.85*(1.-rust):.25; o.rough=mix(what==32?.34+.10*mid+.14*drip:.26+.12*c.y*js,.92,rust); o.open=1.-.3*joint; }
  else if(what==34){      // thread wound and glued, band over band, each its own way; it shines along itself, and where few bands lie one sees through
    float B=mtMade.y, hs=mtSeen(.014,foot), bs=mtSeen(B,foot), an=mtFlat>.5?uv.x:atan(p.y,p.x)*max(length(p.xy),.4), y=mtFlat>.5?uv.y:p.z, bend=.10*(mid-.5); vec2 A=vec2(an+y*.8+bend,an-y*.8-bend); float k1=mtNoise(vec3(A.x/B*1.6,A.y*.35,seed+8.)), k2=mtNoise(vec3(A.y/B*1.6,A.x*.35,seed+9.)), over=smoothstep(-.16,.16,k1-k2+.10*(mid-.5)), cs=mtSeen(.022,foot), few=smoothstep(.40,.26,max(k1,k2));
    vec2 way=over>.5?vec2(1.,1.):vec2(1.,-1.), T=over>.5?A:A.yx; float cord=mix(mtNoise(vec3(A.x*64.,A.y*.7,seed+1.)),mtNoise(vec3(A.y*64.,A.x*.7,seed)),1.-over), thread=hs>.02?mix(cord,mtNoise(vec3(T.x*310.,T.y*2.5,seed+4.)),.5*hs):cord; vec3 run=normalize(vec3(-n.y,n.x,0.)*way.x*.8+vec3(0.,0.,1.)*way.y+1e-4); float along=dot(run,v), silk=pow(max(1.-along*along,0.),6.); o.tint=tint*mix(.84,1.14,slow)*mix(1.,.62+.76*thread,cs)*mix(1.,mix(.86,1.08,over),bs); o.tint=mix(o.tint,mtDeep.rgb*(.7+.5*thread),few*.8); o.tint*=.86+.30*silk; g=mtBump(thread*.0028*cs+(max(k1,k2)*.026+over*.003)*bs,dx,dy,n); o.rough=mtMade.z*mix(.75,1.25,thread); o.open=mix(.92,.62+.38*thread,cs)*(1.-.2*few); o.thin=.45+1.2*few; o.glow=.35+1.6*few; }
  else if(what==36&&mtFlat>.5){      // boards in rows, the lower end of each over the row below; long ones where the wall is flat enough to bear it. Split wood: no two alike, gaps as wide as it has shrunk, silver on the side of star and rain
    float H=mtBoards.x, W=mtBoards.y, D=mtBoards.z, y=uv.y/H, r=floor(y), w6=mtSeen(.06,foot), w1=mtSeen(.012,foot), ws=mtSeen(W*1.3,foot), hs=mtSeen(H*.8,foot), es=mtSeen(D*2.4,foot), ragged=min(.05/H,.16);
    float x=uv.x/W+.5*mod(r+1.,2.)+floor(mtDice(vec3(r+1.,3.,1.))*3.)*.25, i=floor(x), hang=ragged*mtDice(vec3(mod(i,3.),r+1.,5.)), above=(r+1.-hang-y)*H; if(above<0.) r+=1., above=(1.-ragged)*H; else { x=uv.x/W+.5*mod(r,2.)+floor(mtDice(vec3(r,3.,1.))*3.)*.25; i=floor(x); hang=ragged*mtDice(vec3(mod(i,3.),r,5.)); }
    vec3 T, B; mtWays(dx,dy,uv,T,B);
    // Which board it is follows from where its middle lies: how often uv has gone round is not the same on all triangles.
    float f=x-i, rise=(y-r+hang)*H; float same=mtDice(vec3(mod(i,3.),r,9.)), slide=mtNoise((q-T*((f-.5)*W))*.55)*2.6, one=mtSway(same*7.+slide), two=mtSway(same*13.+slide*.8+.31), three=mtSway(same*29.+slide*.9+.57), years=mtAge>0.?mtAge:12., own_=min(years,mtLife*(.08+1.1*two)), lot=mtSway(same*41.+slide*1.3+.77), anew_=mtAge>0.?smoothstep(.03,-.03,lot-mtKeep.x)*step(.005,mtKeep.x):0., lost=mtAge>0.?smoothstep(-.012,.012,lot-1.+.05*mtKeep.y)*step(.01,mtKeep.y):0.; own_=mix(own_,min(own_,.3+.10*own_),anew_);
    float e=min(f,1.-f)*W, half_=W*mtBoards.w*(.25+.5*one), gap=mtLine(max(e-half_,0.),.0015+half_*.5)*mix(.4,1.,w6), t=f*W+same*7., ring=mtNoise(vec3(t*75.+1.5*mtNoise(vec3(uv.y*2.1,same*31.,1.)),uv.y*1.6+seed,same*40.)), hair=mtNoise(vec3(t*420.,uv.y*9.,same*9.)), broad=mtNoise(vec3(t*13.,uv.y*.7+seed,same*23.));
    vec2 kn=vec2(f*W/.09,uv.y/.55)+floor(same*97.); vec3 at=vec3(floor(kn),same*9.); vec2 to=(fract(kn)-.3-.4*vec2(mtDice(at),mtDice(at+5.)))*vec2(.09,.55); float knot=step(.72,mtDice(at+11.))*smoothstep(.013,.005,length(to*vec2(1.,.55)))*w6;
    float split_=step(.55,two)*smoothstep(.0035+foot*.5,.0,abs(f-.3-.4*three+.03*(mtNoise(vec3(uv.y*6.,same*31.,2.))-.5))*W)*smoothstep(H*.55*two,0.,rise)*w1*mtDone(.08,own_);
    float sunny=.55+.45*lift+.9*dot(n.xy,mtNoon), rainy=.5+1.2*dot(n.xy,mtRain)+.5*max(lift,0.), grey=mtDone(mtYears.x*max(.35*sunny+.65*rainy,.06),own_), damp=mtDone(mtYears.w*max(1.15-sunny,.1),own_)*smoothstep(.30,.62,mid*.6+.4*two+.25*smoothstep(H*.4,0.,above));
    vec3 fresh=tint*mix(vec3(1.16,1.04,.88),vec3(.94,.88,.82),two)+.012, silver=vec3(dot(tint,vec3(.33)))*mix(vec3(.80,.77,.73),vec3(1.14,1.11,1.04),three)*.70+tint*.10+vec3(.045,.042,.038);
    o.tint=mix(fresh,silver,grey*.88)*mix(1.,.76+.48*ring,mtSeen(.022,foot))*mix(1.,.82+.36*hair,w1)*mix(1.,.94+.12*broad,w6)*mix(1.,.88+.24*one,ws); o.tint=mix(o.tint,mix(vec3(.035,.036,.024),mtGreen*.55,.4)*(.7+.6*broad),damp*.8);
    float wet=smoothstep(H*.30,0.,above)*(.4+.6*broad); o.tint*=1.-.30*wet*mtDone(mtYears.z,own_)*hs; o.tint*=(1.-.5*knot)*(1.-.75*split_); o.tint*=1.-.80*lost;
    float end_=smoothstep(.007+foot*.5,.002,rise)*es, deep_=exp(-above/(D*1.6)); o.tint*=1.-.45*end_; o.open=(1.-.65*deep_*es-.25*(1.-es)*min(D*3./H,1.))*(1.-.75*gap)*(1.-.25*ring*grey*w6); o.tint*=1.-.80*gap;
    mtCast=mtUnder(above,D*(1.1+.5*three),H,n,B,es)*(1.-.85*gap)*(1.-.7*lost);
    g=-B*(D/H)*1.4+T*((one-.5)*.16+(f-.5)*.22*grey*two)*ws+B*(two-.5)*.05*hs+mtBump((ring*.0013*(.4+grey)*mtSeen(.022,foot)+hair*.0005*w1)*w6-.007*gap*w6-.003*split_+.002*knot,dx,dy,n)-B*end_*.9; o.rough=mix(.72,.94,grey); }
  else if(what==36){      // posts and boards of what grows there: the grain runs up, long checks in it, silver on the weather side
    bool roof=mtFlat>.5&&abs(lift)>.75; vec3 c=(roof?q.xzy:q)*100.; float w1=mtSeen(.012,foot), w6=mtSeen(.06,foot), an=(mtFlat>.5?uv.x:atan(p.y,p.x)*max(length(p.xy),.4))/.23, no=floor(an), e=min(fract(an),1.-fract(an))*.23, one=mtDice(vec3(no,seed,3.)), gap=smoothstep(.012,.003,e)*w6*down; float ring=mtNoise(vec3(c.xy*.9+one*40.,c.z*.018)), hair=mtNoise(vec3(c.xy*5.,c.z*.12)), check=smoothstep(.045,.0,abs(mtNoise(vec3(c.xy*.35+one*9.,c.z*.012))-.5))*w6*step(.35,one); float grey=smoothstep(.25,.75,.5*slow+.35*one+.2*column)*weather.w;
    o.tint=mix(tint*vec3(1.18,1.05,.88),vec3(.25,.235,.21),grey*.6)*mix(1.,.62+.76*ring,w6)*mix(1.,.80+.4*hair,w1)*mix(.78,1.18,one)*(1.-.75*gap)*(1.-.55*check); g=mtBump((ring*.005+hair*.0015*w1)*w6-.012*gap-.006*check,dx,dy,n); o.open=1.-.6*gap-.4*check; o.rough=.88; }
  else if(what==35){      // skins sewn with their own sinew
    Laid a=mtLay(6,q,dx,dy,n,6.,seed); vec2 c=mtStones(q,1.05); float js=mtSeen(.08,foot), joint=smoothstep(.018,.006,c.x)*js, stitch=step(.5,fract((q.x+q.y+q.z*1.3)*18.))*smoothstep(.05,.02,c.x)*mtSeen(.04,foot); o.tint=tint*mix(.66,1.30,c.y)*mix(.72,1.22,mid)*mix(vec3(1.),a.look,.35)*(1.-.55*joint); o.tint=mix(o.tint,vec3(.40,.32,.22),stitch*.5); g=a.slope*.15+mtBump(slow*.10+mid*.04-.012*joint,dx,dy,n); o.rough=.78; o.thin=.25; o.open=1.-.3*joint; }
  else {      // a membrane stretched thin between veins that part and part again
    Laid a=mtLay(6,q,dx,dy,n,4.5,seed); float V=mtMade.y, vs=mtSeen(V*.5,foot), rib=abs(fract(uv.x)-.5)*2., rs=mtFlat>.5?0.:smoothstep(.86,1.,rib); float bent=mtNoise(q*.7/V); vec3 w=q+V*.8*(vec3(bent,mid,1.-bent)-.5); float big=mtStones(w,V*4.).x, small=mtStones(w,V).x, vein=max(smoothstep(V*.16,V*.04,big),.55*smoothstep(V*.07,V*.015,small)*vs); rs=max(rs,vein);
    o.tint=mix(mix(mtDeep.rgb,tint,.68)*mix(vec3(1.),a.look,.4),tint*1.12,rs)*mix(.78,1.18,slow*.6+mid*.4); g=a.slope*.10+mtBump(vein*V*.07*vs+.05*mid,dx,dy,n); o.rough=mtMade.z*mix(.7,1.2,mid)+.25*rs; float dry=smoothstep(.60,.72,slow*.7+mid*.3); o.tint=mix(o.tint,o.tint*vec3(.70,.55,.40),dry*.7); o.thin=(1.-.7*rs)*(1.-.4*dry); o.open=a.open; o.glow=(1.-.7*rs); }
  // Anything else that comes in pieces, blocks of concrete, of turf, of snow: its own look, and the joints of its courses.
  if(mtPiece.x>0.&&what!=13&&what!=29&&!(what>=18&&what<22)){ vec2 c=mtRow(p,uv,lift); float bs=mtSeen(mtPiece.z*1.1,foot), joint=mtJoint(c.x)*mtSeen(.05+mtPiece.w,foot); o.tint*=mix(1.,.90+.20*c.y,bs)*(1.-.50*joint); mtCast*=1.-.6*joint; g+=mtBump(mtRise(c.x,.012+mtOff)*(.003+mtOff*.5)*bs+c.y*(.001+mtOff*.5)*bs,dx,dy,n); o.open*=1.-.35*joint; }
  if(mtAge>0.&&(what==11||what==27)) o.tint=mix(o.tint,vec3(dot(o.tint,vec3(.33)))*vec3(1.10,1.05,.97),.62*mtDone(mtYears.x*clamp(.55+.45*lift+.9*dot(n.xy,mtNoon),.06,1.4),min(mtAge,mtLife*.5)));      // stalks go grey as boards do
  if(anew+broke>.001){ bool soft=what==12||what==30||what==31; g+=mtBump((soft?.006*anew:0.)-(soft?.016:.008)*broke,dx,dy,n)*mtSeen(.25,foot); o.tint*=1.-(what==11||what==27?.30:.10)*broke*(.55+.9*mid); o.open*=1.-.30*broke; }
  if(mtFace>0.) g+=mtBump(mtFace*mtSeen(mtPiece.z,foot),dx,dy,n);
  // What years do to all of them: water runs down and leaves stains, moss sits where it stays wet, earth splashes up from the ground, smoke settles.
  float run=down*mix(smoothstep(.52,.78,column+(mtRun<0.?0.:.42*mtRun-.16)),1.,mtRun<0.?0.:.6*mtRun*mtRun)*(.35+.65*weather.w)*(mtRun<0.?1.:min(1.6*mtRun+.1,1.15)); o.tint*=1.-(mtRun<0.?.42:.56)*run*max(max(weather.x,.35*weather.y),mtRun<0.?0.:.65*weather.w); o.rough=mix(o.rough,max(o.rough,.7),run*.5);
  if(mtRun>.5&&down>.05){ float k=smoothstep(.5,.95,mtRun)*down, fine=mtNoise(vec3(q.xy*13.,q.z*.45)), wide=mtNoise(vec3(q.xy*4.3+9.,q.z*.25)); k*=smoothstep(.42,.85,fine*.55+wide*.6)*mtSeen(.10,foot); o.tint*=1.-.42*k*max(weather.x,.5*weather.y); o.rough=mix(o.rough,.85,.4*k); }      // under a sill the dust of the glass comes down in threads
  if(weather.z>0.) { float soot=weather.z*smoothstep(.25,.75,column*.6+mid*.5); o.tint=mix(o.tint,vec3(.022,.019,.017),soot*.85); o.rough=mix(o.rough,.95,soot); o.thin*=1.-soot; }
  if(mtPaint.a>.01&&mtTakes(what)){ float left=smoothstep(-.12,.12,mtPaint.a*1.25-.18-(.45*mid+.35*column+.20*mtNoise(q*9.))+.10*(o.open-.5))*(1.-.6*broke); vec3 c=mtPaint.rgb*(.92+.16*slow)*(.82+.36*mtDice(vec3(floor(seed*11.),5.,2.)))*mix(1.,clamp(dot(o.tint,vec3(.333))/max(dot(tint,vec3(.333)),.01),.35,1.5),.45); o.tint=mix(o.tint,c,left*.84); o.rough=mix(o.rough,.82,left*.6); }
  if(mtSmoke.w>0.){ vec3 d=p-mtSmoke.xyz; float a_=length(d.xy)/mtSmoke.w, by=mtDone(.12,mtAge>0.?max(mtKeep.z,1.):0.), k=by*smoothstep(3.4,.9,a_+1.6*(column-.5)+.7*(mid-.5)+max(d.z,0.)*.4-min(d.z,0.)*.22)*step(-4.,d.z); o.tint=mix(o.tint,vec3(.024,.021,.019),k*.82); o.rough=mix(o.rough,.95,k); o.thin*=1.-k; }
  float wet=weather.x*(smoothstep(-.1,.9,lift)*.55+.55*smoothstep(1.6,.0,p.z))+.35*(mid-.5)+.45*(slow-.5)+(mtRun<0.?0.:weather.x*(.55*mtRun-.16)); if(weather.x>0.&&mtIf(wet>.24)) { Laid m=mtLay(7,q,dx,dy,n,1.2,seed); wet+=.25*m.high; float k=smoothstep(.40,.56,wet); o.tint=mix(o.tint,vec3(.060,.075,.022)*m.look*mix(vec3(1.),vec3(1.7,1.4,.7),slow),k); g=mix(g,m.slope*.8,k); o.rough=mix(o.rough,.92,k); o.open=mix(o.open,m.open,k); o.thin*=1.-k; o.glow*=1.-k; }
  if(weather.y>0.) { float k=weather.y*mix(1.,shady,.35)*smoothstep(mtEarth.w*1.77,.02,p.z*(1.1-.5*mid)-.42*(column-.35)+.12*(mid-.5)); k=max(k,weather.y*.55*smoothstep(.55,.95,lift)*smoothstep(.45,.7,slow)); if(mtIf(k>.002)) { Laid e=mtLay(10,q,dx,dy,n,1.,seed); o.tint=mix(o.tint,dust*e.look*.95,clamp(k*1.05,0.,1.)); g=mix(g,e.slope,k*.8); o.rough=mix(o.rough,.97,k); o.thin*=1.-k; o.glow*=1.-k; } }
  // Slopes finer than the picture are gone from it; what is left lies in the surface.
  if(o.leaf.r<0.) o.leaf=o.tint*sqrt(max(o.tint,vec3(0.)))*1.5;
  g-=n*dot(g,n); o.n=normalize(n-g*mtSeen(1.2,foot)); return o;
}
)glsl";
};
} // namespace genesis::world
