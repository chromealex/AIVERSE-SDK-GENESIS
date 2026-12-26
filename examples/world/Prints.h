#pragma once
// Prints in snow, sand and soil: every foot that stands and every wheel that rolls presses the ground down, throws up a low rim, and the hollow stays when they are gone, until wind, rain or snow have filled it.
// How deep, tells the weight on the sole and what lies there (planet/Soil.h).
// A print is a place on the planet, a heading, two half widths and a depth, not a picture: it is as sharp from a metre as from twenty and does not
// move with the camera. The ground's shader draws them (kGlsl) wherever it is soft; Herd.h says where the feet are.
// All of them lie in one small picture of numbers. Its upper part is a table: a lattice of half a metre, the same again every 64 m, with up to eight
// prints in a cell, so a pixel looks at those beside it and at no others. The oldest give way to new ones.
// Heights are left out: a print counts at the sphere of the planet under it, so it stays in its place when finer ground is drawn.
#include "../planet/Soil.h"
#include "../planet/Tile.h"
#include "engine/gfx/Gfx.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

class Prints {
public:
    using Vec=planet::Vec;
    static constexpr int kSide=128, kTable=128, kCells=kSide*kTable, kRows=64, kMost=4095, kFew=1023, kEach=8, kSlot=13;     // kMost: numbers of twelve bits, two in a float; kFew: on a phone; kSlot: of the texture in the ground's shader
    static constexpr double kCell=.5, kLattice=64, kReach=1.72, kSlack=.1, kLoose=1.18;        // metres; kReach: of a half width, the end of the rim; kSlack: metres round it that the shader looks along a slanted ray; kLoose: snow gives way round a foot, the hollow is so much wider
    static constexpr double kFar=110, kGap=30, kTrail=24;                  // metres: nobody farther from the eye leaves any; a longer way between two pictures was not walked; how long a trail somebody has who is met on the snow

    struct Foot { double aside=0, ahead=0, wide=.05, length=.05, phase=0, down=.6; };      // of a body of size 1: the middle of its sole when it stands, half widths of the sole, the middle of its time on the ground and how long that is, in cycles
    /// How deep a foot goes into snow, metres: a light body on wide feet hardly, a heavy one down to the ground under it (Soil.h). newtons: the most it bears; wide, length: half widths of its sole.
    // GIVEN(snow-lies): it is 20 cm thick and holds back a leg at two fifths of its length; by the snowfall of the place.
    static double depth(double newtons, double wide, double length, double leg) { return std::clamp(planet::Soil::snow().sinks(newtons,planet::kPi*wide*length,std::min(wide,length)),.012,std::max(.012,std::min(.2,leg*.4))); }

    /// What works on them, each a second: m3 of sand and of snow that the wind carries over a metre (planet::blown), millimetres of rain, metres of new snow.
    struct Weather { double sand=0, drift=0, rain=0, falls=0; };
    explicit Prints(bool phone=false) : most_(phone ? kFew : kMost), data_(std::size_t(kSide)*(kTable+kRows)*4,0.f), dirty_(std::size_t(kTable+kRows),true) { all_.resize(std::size_t(most_)); }
    /// Once a frame before the feet of that frame.
    void step(int body, double now) { step(body,now,Weather()); }
    void step(int body, double now, const Weather& w) {
        if (body!=body_ || now<now_-1e-6) clear(); const double dt=count_ ? std::clamp(now-now_,0.,60.) : 0; body_=body; now_=now; past_.sand+=w.sand*dt; past_.drift+=w.drift*dt; past_.rain+=w.rain*dt; past_.falls+=w.falls*dt;
        // One line of the table in a frame, sixty prints: all of them come round about once a second.
        if (count_) { const int each=kSide/2, rows=(most_+each)/each; turn_=(turn_+1)%rows; for (int i=turn_*each;i<std::min(most_,(turn_+1)*each);++i) if (Print& p=all_[std::size_t(i)]; p.deep>0) { const double left=lasts(p); if (left<.1 || p.deep*left<1e-3) { drop(i); --count_; } else if (left<p.left-.02) { p.left=left; write(i); } } }
        if (walkers_.size()>400) std::erase_if(walkers_,[&](const auto& w) { return w.second.seen<now-600; }); }
    void clear() { if (count_) { std::fill(data_.begin(),data_.end(),0.f); std::fill(dirty_.begin(),dirty_.end(),true); for (auto& p:all_) p={}; } count_=0; next_=0; walkers_.clear(); }
    int count() const { return count_; }

    /// A foot at `dir`, turned along `way`. radius: of the planet; metres. One that stands where there is a print already uses that.
    /// runs: how much of the ground there is dry sand; snow: whether it is in snow.
    void add(Vec dir, Vec way, double radius, double length, double wide, double deep, double runs=0, bool snow=true) {
        if (!(deep>1e-3) || !(wide>.004)) return; const Vec at=dir*radius; const double least=std::min(length,wide);
        for (const int i:in(cell(at))) { Print& p=all_[std::size_t(i)]; if (planet::length(p.at-at)>=.45*std::min(least,std::min(p.length,p.wide)) || std::fabs(p.length-length)>.3*length) continue; if (deep>p.deep*p.left*1.05) { p.deep=deep; p.left=1; p.from=past_; p.born=now_; p.runs=runs; p.snow=snow; write(i); } return; }
        const int i=next_; next_=(next_+1)%most_; Print& p=all_[std::size_t(i)]; if (p.deep>0) { drop(i); --count_; }
        p={at,planet::normalize(way-dir*planet::dot(way,dir)),length,wide,deep,1,runs,now_,past_,snow}; ++count_; write(i);
        cells(p,[&](int c, int axis, std::array<double,2> middle) { float* v=data_.data()+std::size_t(c)*4; int k=0; while (k<kEach && get(v,k)) ++k;
            // Full: the one that reaches least into the cell goes.
            const auto off=[&](const Print& o) { const auto q=flat(o.at,axis); return std::hypot(q[0]-middle[0],q[1]-middle[1])/std::max(o.length,o.wide); };
            if (k==kEach) { k=0; for (int j=1;j<kEach;++j) if (off(all_[std::size_t(get(v,j)-1)])>off(all_[std::size_t(get(v,k)-1)])) k=j; if (off(all_[std::size_t(get(v,k)-1)])<off(p)) return; }
            set(v,k,i+1); dirty_[std::size_t(c/kSide)]=true; });
    }
    /// Somebody walks. id: who; phase: of the walk now, in cycles; stride: metres in one, deep: 0 on bare ground. told: its feet were added one by one in this frame.
    /// Between two pictures, when nobody looked at its feet, they are laid along the way it went; who is met for the first time has come from somewhere: a trail
    /// lies behind it, shallower the farther back, along a gentle curve. `bare`(direction): how much snow there is, 0..1.
    template<class Bare> void walk(std::uint32_t id, Vec dir, Vec way, double radius, double size, double phase, double stride, double deep, bool told, const std::vector<Foot>& feet, const Bare& bare, double runs=0, bool snow=true) {
        runs_=runs; snow_=snow; auto [w,fresh]=walkers_.try_emplace(id); Walker& o=w->second; const double gone=fresh ? 1e9 : planet::length(dir-o.dir)*radius; const Walker was=o;
        if (fresh || gone>kGap) { o={dir,phase,now_}; if (deep>0) trail(id,dir,way,radius,size,phase,stride,deep,feet,bare); return; }
        if (told) { o={dir,phase,now_}; return; } o.seen=now_;
        if (gone<std::max(.02,stride*.04)) return;
        o={dir,phase,now_}; if (deep>0) lay(was.dir,dir,radius,size,phase-gone/stride,phase,deep*bare(dir),deep*bare(dir),feet);
    }

    bool init(gfx::Device& dev) {
        gfx::TextureDesc t; t.width=kSide; t.height=kTable+kRows; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.repeat=false; t.data=data_.data(); t.label="prints"; tex_=dev.createTexture(t); std::fill(dirty_.begin(),dirty_.end(),false); return tex_.valid();
    }
    void shutdown(gfx::Device& dev) { if (tex_.valid()) dev.destroyTexture(tex_); tex_={}; }
    /// Rows that have changed go to the card.
    void send(gfx::Device& dev) { if (!tex_.valid()) return; const int n=kTable+kRows; for (int y=0;y<n;++y) if (dirty_[std::size_t(y)]) { int e=y; while (e<n && dirty_[std::size_t(e)]) dirty_[std::size_t(e++)]=false; dev.updateTexture(tex_,0,y,kSide,e-y,data_.data()+std::size_t(y)*kSide*4,kSide*16); y=e; } }
    gfx::TextureHandle texture(int body) const { return body==body_ && count_ ? tex_ : gfx::TextureHandle{}; }

    /// The same sum as in the shader, for the test: height of the snow over its level at a direction, metres.
    double height(Vec dir, double radius) const {
        const Vec at=dir*radius; double near=9, deep=0;
        for (const int i:in(cell(at))) { const Print& p=all_[std::size_t(i)]; const Vec d=at-p.at; const double u=planet::dot(d,p.way)/p.length, v=planet::dot(d,planet::cross(dir,p.way))/p.wide, r=std::hypot(u,v)+.06*std::cos(9*v)*smooth(.1,.8,u);
            if (r>2.2) continue; const double t=std::clamp(.5+(near-r)/.9,0.,1.); near+=(r-near)*t-.45*t*(1-t); deep+=(p.deep*p.left-deep)*t; }
        return deep*(.26*smooth(.84,1.12,near)*(1-smooth(1.12,1.6,near))-1+smooth(.62,1.04,near));
    }

    /// snowPrints(): at: the place on the lattice of 64 m, planet's axes; upB: the upright there; high: metres over the sphere; turn: from those axes to the scene's;
    /// v, sun: to the eye and the star, scene; much: share of snow; soft: of bare ground that gives way; px: width of a pixel, metres. Changed in place: base, n, rough, open, shade.
    /// The wall throws a shadow into the hollow; on a computer the ray also goes down into it, under SNOW_LEAN it stays flat.
    static constexpr const char* kGlsl=R"(
uniform highp sampler2D tex13;
int printN=0; vec4 printA[8],printB[8]; float printMost=0.0001;
float printHeight(vec3 q,vec3 up,float wob) {
    float near=9.0,deep=0.0;
    for(int i=0;i<printN;i++) {
        vec4 A=printA[i],B=printB[i]; vec3 d=q-A.xyz; d-=64.0*floor(d/64.0+0.5);
        float l=dot(B.xyz,B.xyz),u=dot(d,B.xyz)/l,v=dot(d,cross(up,B.xyz))/(sqrt(l)*B.w),r=length(vec2(u,v))+0.06*cos(9.0*v)*smoothstep(0.1,0.8,u)+wob;
        if(r>2.2)continue;
        float t=clamp(0.5+(near-r)/0.9,0.0,1.0); near=mix(near,r,t)-0.45*t*(1.0-t); deep=mix(deep,A.w,t);      // the wall between two that touch has fallen in
    }
    return deep*(0.26*smoothstep(0.84,1.12,near)*(1.0-smoothstep(1.12,1.6,near))-1.0+smoothstep(0.62,1.04,near));
}
void snowPrints(vec3 at,vec3 up,float high,mat3 turn,vec3 v,vec3 sun,float much,float soft,float px,inout vec3 base,inout vec3 n,inout float rough,inout float open,inout float shade) {
    float on=max(smoothstep(0.25,0.7,much),soft)*smoothstep(0.16,0.06,px); if(on<=0.0||textureSize(tex13,0).x<128)return;
    vec3 q=at-up*high; ivec3 c=ivec3(floor(q*2.0))&127; vec3 a=abs(up);
    vec4 cell=texelFetch(tex13,a.x>=a.y&&a.x>=a.z?c.yz:a.y>=a.z?c.zx:c.xy,0); if(cell.x<0.5)return;
    printN=0; printMost=0.0001;
    for(int i=0;i<8;i++) {
        float two=cell[i>>1]; int id=(i&1)==0?int(mod(two,4096.0)+0.5):int(floor(two/4096.0)); if(id==0)break; id=(id-1)*2;
        vec4 A=texelFetch(tex13,ivec2(id&127,128+(id>>7)),0),B=texelFetch(tex13,ivec2((id&127)+1,128+(id>>7)),0); vec3 d=q-A.xyz; d-=64.0*floor(d/64.0+0.5);
        float far=1.72*max(length(B.xyz),B.w)+0.1; if(dot(d,d)>far*far)continue;
        printA[printN]=A; printB[printN]=B; printN++; printMost=max(printMost,A.w);
    }
    if(printN==0)return;
    float wob=snowNoise(at*16.0,ivec3(1024)).w*0.07*smoothstep(0.05,0.015,px),h=printHeight(q,up,wob),deep=printMost; vec3 V=v*turn,S=sun*turn;
#ifndef SNOW_LEAN
    // The level the mesh has is that of the snow round about: where it is lower the ray goes on, away from the eye.
    if(h<0.0) {
        vec3 slide=(V-up*dot(V,up))/max(dot(V,up),0.25); slide*=min(1.0,0.1/max(length(slide)*deep,1e-5)); float t=0.0,was=0.0,before=-h,part=deep/8.0;
        for(int i=0;i<8;i++) { was=t; t+=part; float g=printHeight(q-slide*t,up,wob); if(-g<=t) { float a=before-was,b=t+g; t=was+part*a/max(a+b,1e-6); break; } before=-g; }
        q-=slide*t; h=printHeight(q,up,wob);
    }
#endif
    float e=max(px*0.7,0.005); vec3 X=normalize(cross(up,abs(up.y)<0.9?vec3(0.0,1.0,0.0):vec3(1.0,0.0,0.0))),Y=cross(up,X);
    vec3 slope=X*(printHeight(q+X*e,up,wob)-printHeight(q-X*e,up,wob))+Y*(printHeight(q+Y*e,up,wob)-printHeight(q-Y*e,up,wob)); slope/=2.0*e;
    float low=clamp(-h/deep,0.0,1.0),lift=dot(S,up);
#ifdef SNOW_LEAN
    const int kLook=2;
#else
    const int kLook=6;
#endif
    if(lift>0.02&&h<deep*0.2) {
        vec3 to=(S-up*lift)/lift; float far=min(deep*1.3-h,0.1/max(length(to),1e-3)),hid=0.0; for(int i=1;i<=kLook;i++) { float s=far*(float(i)-0.4)/float(kLook); hid=max(hid,(printHeight(q+to*s,up,wob)-h-s)/(0.12*deep+0.10*s)); }
        shade*=1.0-on*clamp(hid,0.0,1.0);
    }
    n=normalize(mix(n,normalize(turn*up),0.5*low*on)-turn*slope*on);      // trodden flat: the ledges of the wind are gone in it
    open*=1.0-0.55*low*on; base*=mix(vec3(1.0),mix(vec3(0.86,0.84,0.82),vec3(0.80,0.88,0.96),smoothstep(0.25,0.7,much)),low*on); rough=mix(rough,0.7,low*on*smoothstep(0.25,0.7,much));
}
)";
private:
    struct Print { Vec at, way; double length=0, wide=0, deep=0, left=1, runs=0, born=0; Weather from; bool snow=true; };       // deep 0: none; left: share of the hollow that is not filled yet; from: what had blown and fallen when it was made
    struct Walker { Vec dir; double phase=0, seen=0; };
    /// The share of a hollow that is left. The wind fills it when as much has come over its edge as it holds: a quarter of what passes is caught, damp soil gives the wind a tenth of what dry sand does.
    // GIVEN(prints-wear): that quarter and that tenth; 15 mm of rain, and three days of small feet and drying, take two thirds of it; by the splash of drops and the life of the ground.
    double lasts(const Print& p) const {
        const double hole=p.deep*2*std::min(p.length,p.wide), blew=p.snow ? past_.drift-p.from.drift : (past_.sand-p.from.sand)*(.1+.9*p.runs), fell=past_.rain-p.from.rain, white=past_.falls-p.from.falls;
        return std::exp(-.25*blew/std::max(hole,1e-6)-fell/15-white/p.deep-(now_-p.born)/259200);
    }
    static double smooth(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    /// The axis of the planet that is nearest to the upright: seen along it the lattice has two numbers, and no two places within 64 m share a cell.
    static int axis(Vec up) { const double x=std::fabs(up.x), y=std::fabs(up.y), z=std::fabs(up.z); return x>=y && x>=z ? 0 : y>=z ? 1 : 2; }
    static int cell(std::int64_t u, std::int64_t v) { return int((v&127)*kSide+(u&127)); }
    static std::array<double,2> flat(Vec p, int a) { return a==0 ? std::array{p.y,p.z} : a==1 ? std::array{p.z,p.x} : std::array{p.x,p.y}; }
    static int cell(Vec p) { const auto q=flat(p,axis(p)); return cell(std::int64_t(std::floor(q[0]/kCell)),std::int64_t(std::floor(q[1]/kCell))); }
    static int get(const float* v, int k) { const int two=int(v[k>>1]); return k&1 ? two>>12 : two&4095; }
    static void set(float* v, int k, int id) { const int two=int(v[k>>1]); v[k>>1]=float(k&1 ? (two&4095)|id<<12 : (two&~4095)|id); }
    std::vector<int> in(int c) const { std::vector<int> o; const float* v=data_.data()+std::size_t(c)*4; for (int k=0;k<kEach;++k) if (const int i=get(v,k)) o.push_back(i-1); else break; return o; }
    /// Cells beside a print, each once. Where two axes are as near to the upright, pixels on both sides of that line have to find it.
    template<class F> void cells(const Print& p, const F& f) const {
        const double r=kReach*std::max(p.length,p.wide)+kSlack, half=kCell*.5, all=planet::length(p.at), most=std::max({std::fabs(p.at.x),std::fabs(p.at.y),std::fabs(p.at.z)})/all; std::array<int,1024> done; std::size_t n=0;
        for (int a=0;a<3;++a) { if (std::fabs(a==0 ? p.at.x : a==1 ? p.at.y : p.at.z)/all<most-(r+1)*2/all) continue; const auto q=flat(p.at,a);
            const auto lo=[&](double v) { return std::int64_t(std::floor((v-r)/kCell)); }; const auto hi=[&](double v) { return std::int64_t(std::floor((v+r)/kCell)); };
            for (auto y=lo(q[1]);y<=hi(q[1]);++y) for (auto x=lo(q[0]);x<=hi(q[0]);++x) {
                const double u=std::max(0.,std::fabs((double(x)+.5)*kCell-q[0])-half), v=std::max(0.,std::fabs((double(y)+.5)*kCell-q[1])-half); if (u*u+v*v>r*r) continue;
                const int k=cell(x,y); if (n==done.size() || std::find(done.begin(),done.begin()+std::ptrdiff_t(n),k)!=done.begin()+std::ptrdiff_t(n)) continue; done[n++]=k; f(k,a,std::array{(double(x)+.5)*kCell,(double(y)+.5)*kCell}); } }
    }
    void drop(int i) { cells(all_[std::size_t(i)],[&](int c, int, std::array<double,2>) { float* v=data_.data()+std::size_t(c)*4; int to=0; for (int k=0;k<kEach;++k) { const int id=get(v,k); if (id && id!=i+1) { set(v,k,0); set(v,to++,id); } else set(v,k,0); } dirty_[std::size_t(c/kSide)]=true; }); all_[std::size_t(i)]={}; }
    void write(int i) {
        const Print& p=all_[std::size_t(i)]; float* v=data_.data()+(std::size_t(kCells)+std::size_t(i)*2)*4; const auto wrap=[](double x) { return float(x-kLattice*std::floor(x/kLattice)); }; const Vec w=p.way*p.length;
        v[0]=wrap(p.at.x); v[1]=wrap(p.at.y); v[2]=wrap(p.at.z); v[3]=float(p.deep*p.left); v[4]=float(w.x); v[5]=float(w.y); v[6]=float(w.z); v[7]=float(p.wide); dirty_[std::size_t(kTable+i*2/kSide)]=true;
    }
    /// The prints of a straight way from a to b, between two phases of the walk.
    void lay(Vec a, Vec b, double radius, double size, double from, double to, double deepA, double deepB, const std::vector<Foot>& feet) {
        const Vec d=b-a; const double l=planet::length(d), span=to-from; if (l<=0 || span<=0) return; const Vec way=d*(1/l);
        for (const auto& f:feet) for (double n=std::floor(from-f.phase)+1;n+f.phase<=to;++n) { const double t=(n+f.phase-from)/span; const Vec m=a+d*t, side=planet::cross(planet::normalize(m),way);
            add(planet::normalize(m+(side*f.aside+way*f.ahead)*(size/radius)),way,radius,f.length*size*kLoose,f.wide*size*kLoose,deepA+(deepB-deepA)*t,runs_,snow_); }
    }
    template<class Bare> void trail(std::uint32_t id, Vec dir, Vec way, double radius, double size, double phase, double stride, double deep, const std::vector<Foot>& feet, const Bare& bare) {
        const double bend=(double(id*2654435761u>>8&1023)/511.5-1)*.05, wave=double(id*0x85ebca77u>>8&1023)*.0061, step=std::min(1.,stride), all=std::min(kTrail,stride*14);
        for (double s=0;s<all;s+=step) { const Vec back=planet::normalize(dir-way*(step/radius)); const double k=bare(back); const auto fade=[&](double x) { return deep*k*(1-.7*x/all); };
            if (k>0) lay(back,dir,radius,size,phase-step/stride,phase,fade(s+step),fade(s),feet);
            const double a=(bend+.05*std::sin(s*.45+wave))*step; way=planet::normalize(way-back*planet::dot(way,back)); way=way*std::cos(a)+planet::cross(back,way)*std::sin(a); dir=back; phase-=step/stride; }
    }
    int most_, count_=0, next_=0, body_=-1, turn_=0; double now_=0, runs_=0; bool snow_=true; Weather past_; std::vector<Print> all_; std::vector<float> data_; std::vector<char> dirty_; std::unordered_map<std::uint32_t,Walker> walkers_; gfx::TextureHandle tex_;
};

} // namespace genesis::world
