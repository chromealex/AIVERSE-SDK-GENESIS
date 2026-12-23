// The camera over the rings (RingEye.h) without a renderer: in by the wheel and by the keys from the planet's overview to a hand's breadth from a block,
// and out again; then the ring goes round and carries the camera (RingFlow.h). No jump, no turn, never inside a block, never stuck. The blocks here are balls on a shaken lattice, thinned as the rings of each planet are.
#include "RingEye.h"
#include "RingFlow.h"
#include <cstdio>
#include <string>

using namespace genesis::world;
using Vec=genesis::planet::Vec;
using genesis::planet::dot;
using genesis::planet::length;
using genesis::planet::normalize;

namespace {
int bad=0;
void fail(const std::string& s) { std::printf("FAIL %s\n",s.c_str()); ++bad; }

struct Field {
    double cell, share;                  // m between the places of blocks, share of them taken
    RingEye::Band band; double period=0; // m between narrow rings, a tenth of it filled; 0: no gaps
    bool full(double r) const { return r>band.inner && r<band.outer && (period<=0 || std::fmod(r-band.inner,period)<period*.1); }
    bool aim(Vec p, double reach, Vec& at) const { const double r=std::hypot(p.x,p.z); if (full(r)) { at=p; return true; } if (period<=0) return false; const double k=std::floor((r-band.inner)/period)*period+band.inner+period*.05, q=r-k<period*.5 ? k : k+period; if (std::fabs(q-r)>reach || !full(q)) return false; at=p*(q/r); return true; }
    static double hash(long x, long y, int k) { unsigned long long h=(unsigned long long)x*0x9E3779B97F4A7C15ull^(unsigned long long)y*0xC2B2AE3D27D4EB4Full^(unsigned long long)k*0x165667B19E3779F9ull; h^=h>>31; h*=0xBF58476D1CE4E5B9ull; h^=h>>29; return double(h>>11)*0x1p-53; }
    bool block(long x, long y, RingEye::Block& b) const {
        if (hash(x,y,0)>share) return false; b.radius=cell*(.1+.2*hash(x,y,1)); b.at={(x+.35+.3*hash(x,y,2))*cell,(hash(x,y,3)-.5)*6,(y+.35+.3*hash(x,y,4))*cell};
        return full(std::hypot(b.at.x,b.at.z)); }
    template<class F> void around(Vec p, int n, const F& f) const { const long x=long(std::floor(p.x/cell)), y=long(std::floor(p.z/cell)); for (long i=x-n;i<=x+n;++i) for (long k=y-n;k<=y+n;++k) if (RingEye::Block b;block(i,k,b)) f(b); }
    double gap(Vec p) const { double g=1e9; if (std::fabs(p.y)<3e3) around(p,4,[&](const RingEye::Block& b) { g=std::min(g,length(p-b.at)-b.radius); }); return g>1e8 ? std::max(cell*3,std::fabs(p.y)) : g; }
    std::pair<Vec,double> out(Vec p) const { double g=1e9; Vec d{0,1,0}; around(p,2,[&](const RingEye::Block& b) { if (const double q=length(p-b.at)-b.radius;q<g) { g=q; d=normalize(p-b.at); } }); return {d,g}; }
    void keep(RingEye::Block&) const {}
    void meet(Vec p, Vec d, double most, RingEye::Block& hit) const {
        double best=most; const double s=cell*.7; for (double t=0;t<most;t+=s) { const Vec q=p+d*t; if (std::fabs(q.y)>12+s) { if (q.y*d.y>=0) break; continue; }
            around(q,1,[&](const RingEye::Block& b) { const Vec o=b.at-p; const double m=dot(o,d), k=m*m-dot(o,o)+b.radius*b.radius; if (k>0 && m>0 && m-std::sqrt(k)<best) { best=m-std::sqrt(k); hit=b; } }); if (best<t) break; } }
    RingEye::Block near(Vec p) const { RingEye::Block n; double g=1e9; around(p,8,[&](const RingEye::Block& b) { if (const double q=length(p-b.at);q<g) { g=q; n=b; } }); return n; }
};
struct Watch {
    double turn=0, jump=0, inside=1e9; Vec eye; RingEye::Turn was; bool any=false;
    void see(const RingEye& e, const Field& f) {
        const auto a=e.axes(); const Vec p=e.eye(); if (!std::isfinite(length(p)+length(a.back)+length(a.up))) { fail("not a number"); return; }
        if (any) { for (const auto& [x,y]:{std::pair{a.back,was.back},{a.up,was.up}}) turn=std::max(turn,std::acos(std::clamp(dot(x,y),-1.,1.))*57.2958); jump=std::max(jump,length(p-eye)/std::max(length(p-eye)*.5+std::fabs(eye.y)+std::min(f.gap(eye),3e3)+4,1.)); }
        any=true; eye=p; was=a; if (std::fabs(p.y)<20) inside=std::min(inside,f.gap(p)); }
};
RingEye::Turn facing(Vec eye, Vec to) { const Vec f=normalize(to-eye), r=normalize(genesis::planet::cross(f,Vec{0,1,0})); return {r,genesis::planet::cross(r,f),f*-1}; }
Vec turned(Vec v, double a) { return {v.x*std::cos(a)-v.z*std::sin(a),v.y,v.x*std::sin(a)+v.z*std::cos(a)}; }
/// The same blocks after the ring has turned by `turn` and slid by `slide` metres along x past the camera.
struct Moving {
    const Field& f; double turn=0; Vec slide;
    Vec to(Vec p) const { return turned(p,-turn)-slide; } Vec from(Vec p) const { return turned(p+slide,turn); }
    double gap(Vec p) const { return f.gap(to(p)); }
    std::pair<Vec,double> out(Vec p) const { const auto [d,g]=f.out(to(p)); return {turned(d,turn),g}; }
    void keep(RingEye::Block& b) const { const auto n=f.near(to(b.at)); b={from(n.at),n.radius}; }
    void meet(Vec p, Vec d, double most, RingEye::Block& b) const { f.meet(to(p),turned(d,-turn),most,b); if (b.radius>0) b.at=from(b.at); }
    RingEye::Block near(Vec p) const { auto b=f.near(to(p)); b.at=from(b.at); return b; }
    bool aim(Vec p, double, Vec& at) const { at=p; return true; }
};

void rides() {
    constexpr double dt=1./60; const Field f{7,.8,{7.4658e7,1.36775e8},0}; Moving m{f}; const Vec eye{8.6e7*.8,30,8.6e7*.6}; RingEye e; e.start(1,eye,facing(eye,eye*.999-Vec{0,300,0}));
    const Vec d=e.axes().back*-1; for (int k=0;k<200;++k) { e.wheel(-.16,d); for (int q=0;q<6;++q) e.step(dt,f.band,6.0268e7,m); } for (int q=0;q<120;++q) e.step(dt,f.band,6.0268e7,m);
    if (e.rides()<.999) fail("the camera does not ride with the blocks it is among");
    // A quarter of an orbit: nothing stirs in the picture.
    const double gap=m.gap(e.eye()), high=e.eye().y; const Vec look=turned(e.axes().back,-m.turn);
    for (int k=0;k<4000;++k) { const double a=-4e-4; m.turn+=a; e.drift(a); e.step(dt,f.band,6.0268e7,m); }
    if (std::fabs(m.gap(e.eye())-gap)>1e-3 || std::fabs(e.eye().y-high)>1e-3) fail("the camera slips from the ring that carries it, by "+std::to_string(m.gap(e.eye())-gap)+" m"); if (length(turned(e.axes().back,-m.turn)-look)>1e-6) fail("the look turns as the ring goes round");
    // Blocks drift through the place of the eye, five centimetres a second: they shove it along and never swallow it.
    double least=1e9; for (int k=0;k<60*400;++k) { m.slide=m.slide+Vec{.05*dt,0,.02*dt}; e.step(dt,f.band,6.0268e7,m); least=std::min(least,m.gap(e.eye())); }
    if (least<.02) fail("a drifting block swallows the eye, "+std::to_string(least));
    if (RingEye far; far.start(1,{8.6e7,4e7,0},facing({8.6e7,4e7,0},{0,0,0})),far.rides()>1e-9) fail("high over the rings the camera is carried by them");
}
void flows() {
    RingFlow f; f.gm=3.7931e16; f.j2=.01629; f.radius=60268e3; f.spin=810.7939024/57.29577951/86400; const auto hours=[&](double r) { return 2*genesis::planet::kPi/f.rate(r)/3600; };
    // Measured: Pan goes round in 13.80 hours at 133584 km, Mimas in 22.62 at 185539.
    if (std::fabs(hours(133584e3)-13.80)>.03 || std::fabs(hours(185539e3)-22.62)>.05) fail("Pan would go round in "+std::to_string(hours(133584e3))+" h, Mimas in "+std::to_string(hours(185539e3))+" h");
    const double r=86e6; const Vec p{r*.6,0,-r*.8}; Vec q=p; const auto cells=[&](double x, double shift, std::int64_t& band) { const auto h=f.spot(q*((r+x)/r)); const auto w=f.row(h,shift); band=w.band; return w.along(w.band)*RingFlow::kBand; };
    // Neighbours part by one and a half turns of the orbit for every metre between them, the inner ahead, and the pattern stands still at the eye.
    std::int64_t b0,b1; const double in0=cells(-160,3,b0), at0=cells(0,3,b1); constexpr double t=600; for (int k=0;k<600;++k) { const double a=f.drift(r)*t/600; f.run(t/600,r); q=turned(q,a); }
    const double in1=cells(-160,3,b0), at1=cells(0,3,b1), slip=(at1-at0)-(in1-in0), want=1.5*f.rate(r)*160*t;
    if (std::fabs(std::fabs(slip)-want)>want*.08) fail("160 m apart they part by "+std::to_string(slip)+" m in ten minutes, not by "+std::to_string(want)); if (std::fabs(at1-at0)>1.5*f.rate(r)*8*t+.01) fail("the band of the eye runs away from it, "+std::to_string(at1-at0));
    // Every block of a band is where the band says, seen from anywhere, and a jump of the eye across a wall changes nothing.
    for (const double x:{-900.,-17.,-1e-3,1e-3,40.,3000.}) { const auto h=f.spot(q), g=f.spot(q*((r+x)/r)); const auto a=f.row(h,3), b=f.row(g,3); for (std::int64_t n=a.band-60;n<=a.band+60;n+=30) if (std::fabs(a.along(n)-b.along(n))>(std::fabs(x)<100 ? 1e-5 : 1e-3)) fail("a band lies elsewhere seen from "+std::to_string(x)+" m, "+std::to_string(a.along(n)-b.along(n))); }
    const Vec v{.3,-2,5}; const auto h=f.spot(q); if (length(h.in(h.out(v))-v)>1e-12) fail("there and back is another place"); if (dot(h.out({1,0,0}),normalize(q))<.999999) fail("outwards is not outwards");
}
}

int main() {
    flows(); rides();
    constexpr double dt=1./60;
    struct Case { const char* name; double R, inner, outer, cell, share, period; } cases[]={{"saturn",6.0268e7,7.4658e7,1.36775e8,7,.8,0},{"uranus",2.5559e7,4.18e7,5.12e7,5,.7,1.2e6},{"neptune",2.4764e7,6.28e7,6.305e7,90,.5,0},{"jupiter",7.1492e7,1.224e8,1.291e8,200,.4,0}};
    for (const auto& c:cases) for (const double side:{1.,-1.}) for (const double tilt:{.12,.5,1.2}) for (const double aim:{.2,.5,.8}) {
        const std::string what=std::string(c.name)+" "+std::to_string(side*tilt)+" "+std::to_string(aim); const Field f{c.cell,c.share,{c.inner,c.outer},c.period}; const auto b=f.band;
        const double r=std::lerp(c.inner,c.outer,aim); const Vec spot{r*.8,0,r*.6}, eye=normalize(Vec{.8*std::cos(tilt),side*std::sin(tilt),.6*std::cos(tilt)})*(r*1.9);
        const auto t=facing(eye,{0,0,0}); const Vec d=normalize(spot-eye);
        if (RingEye::ahead(b,c.R,eye,d)>1e29) { fail(what+": the ray misses the rings"); continue; }
        RingEye e; e.start(1,eye,t); Watch w; w.see(e,f);
        if (length(e.axes().back-t.back)+length(e.axes().up-t.up)>1e-6) fail(what+": another look at the very start");
        // In by the wheel, the pointer resting on one place of the picture.
        const Vec own{dot(d,t.right),dot(d,t.up),dot(d,t.back)}; const auto ray=[&] { const auto a=e.axes(); return a.right*own.x+a.up*own.y+a.back*own.z; };
        const auto notches=[&](int n, double s) { for (int k=0;k<n && !e.gone();++k) { e.wheel(s,ray()); for (int q=0;q<6 && !e.gone();++q) { e.step(dt,b,c.R,f); w.see(e,f); } } for (int q=0;q<120 && !e.gone();++q) { e.step(dt,b,c.R,f); w.see(e,f); } };
        notches(260,-.16); const double end=f.gap(e.eye());
        if (e.gone()) fail(what+": let go on the way in"); if (end>c.cell*.5) fail(what+": the wheel ends "+std::to_string(end)+" m from the nearest block, "+std::to_string(e.eye().y)+" m over the plane");
        if (w.turn>1.2) fail(what+": the wheel in turns the picture by "+std::to_string(w.turn)+" degrees in a frame"); if (w.jump>.35) fail(what+": a jump on the way in "+std::to_string(w.jump)); if (w.inside<.02) fail(what+": into a block "+std::to_string(w.inside));
        // Among the blocks by the keys.
        w.turn=w.jump=0; const Vec was=e.eye(); for (int k=0;k<1500;++k) { e.stroke(1,k%400<200 ? .4 : -.4,e.eye().y>3 ? -.4 : e.eye().y<-3 ? .4 : 0,false); if (k%50==0) e.look(9,-2*std::sin(k*.01)); e.step(dt,b,c.R,f); w.see(e,f); } e.stroke(0,0,0,false);
        if (length(e.eye()-was)<3 && !e.gone()) fail(what+": stuck among the blocks"); if (w.inside<.02) fail(what+": the keys lead into a block "+std::to_string(w.inside)); if (w.jump>.35) fail(what+": a jump among the blocks "+std::to_string(w.jump));
        // Out by the wheel, till the planet's camera takes over, looking at the planet.
        w.turn=w.jump=0; notches(400,.16); if (!e.gone()) fail(what+": the wheel does not lead out, "+std::to_string(e.eye().y)); if (w.turn>4) fail(what+": the way out turns "+std::to_string(w.turn)+" degrees in a frame"); if (w.jump>.35) fail(what+": a jump on the way out "+std::to_string(w.jump));
        if (const double look=dot(e.axes().back,normalize(e.eye()));look<.97) fail(what+": does not look at the planet at the end, "+std::to_string(look));
        // In by the keys alone.
        RingEye k; k.start(1,eye,facing(eye,spot)); Watch v; v.see(k,f); int n=0; for (;n<60*90 && std::fabs(k.eye().y)>10;++n) { k.stroke(1,0,0,false); k.step(dt,b,c.R,f); v.see(k,f); }
        if (c.period>0 && !f.full(std::hypot(k.eye().x,k.eye().z))) fail(what+": W leads into a gap"); if (std::fabs(k.eye().y)>10) fail(what+": W does not lead to the rings in 90 s"); if (v.turn>.01 || v.jump>.35) fail(what+": W jumps "+std::to_string(v.jump)+", turns "+std::to_string(v.turn));
        if (side>0 && tilt==.5 && aim==.5) std::printf("%s: the wheel stops %.2f m from a block, W reaches the rings in %.0f s\n",c.name,end,n*dt);
    }
    std::printf("%d failures\n",bad); return bad ? 1 : 0;
}
