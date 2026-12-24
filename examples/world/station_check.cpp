// The armoured ball of Station.h without a picture: its forms where the page says they are, blocks one can neither fall through nor fly through.
#include "Deck.h"
#include "Station.h"
#include "Course.h"
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace genesis::world;
using genesis::planet::direction; using genesis::planet::normalize;
static void must(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"station: %s\n",what); std::exit(1); } }

/// The camera of the page over it.
struct Eyes final : SpaceWorlds {
    const Station& of; Eyes(const Space& s, const Station& o) : SpaceWorlds(s), of(o) {}
    double ground(int, Vec d, double) const override { return of.heightAt(d); }
    double stone(int i, Vec eye, Vec d, double far) const override { return of.solidHit(i,eye,d,far); }
    double room(int, Vec at) const override { return std::max(of.gap(at),0.); }
    Vec away(int, Vec at) const override { Vec n; of.gap(at,&n); return n; }
    Vec pass(int, Vec from, Vec to) const override { return of.pass(from,to,.02); }
};
/// Every way of moving it: nothing is gone through, the picture never leaps, and it comes to where it was sent.
static void flights(const Station& s) {
    using B=genesis::world::Body; Space space; B sun; sun.id="sun"; sun.look=B::Star; sun.radius=7e8; space.bodies.push_back(sun); B b; b.id="station"; b.parent=-1; b.look=B::Station; b.radius=s.spec().radius; space.bodies={b};
    const double R0=s.spec().radius; Eyes w(space,s); Course c; const double dt=1/60.; Vec was{}; bool first=true; double jump=0, near=1e9; int frames=0, bad=0; std::string at;
    const auto see=[&] {
        const View& v=c.view(); const Vec e=w.anchor(0).axes.in(v.eye); const double g=s.gap(e); near=std::min(near,g); if (g<-.001) { if (++bad<9) std::fprintf(stderr,"%s: %.3f m in a wall\n",at.c_str(),g); }
        if (!first) { const Vec d=e-was; const double l=genesis::planet::length(d), room=std::max(s.gap(was),.05), j=l/std::max({v.focus,s.gap(was)*2,.5}); if (j>jump) jump=j; 
            // Between two pictures there is no wall either.
            if (l>room) for (int i=1;i<8;++i) if (const double q=s.gap(was+d*(i/8.));q<-.6-l*.4) { if (++bad<9) std::fprintf(stderr,"%s: through %.2f m, step %.2f\n",at.c_str(),q,l); break; } }
        was=e; first=false; ++frames; };
    const auto run=[&](double seconds) { for (double t=0;t<seconds;t+=dt) { c.step(w,dt); see(); } };
    struct To { const char* name; Spot spot; }; const auto spot=[](double lat, double lon, double d, double tilt, double heading) { Spot q; q.direction=direction(lat,lon); q.distance=d; q.tilt=tilt*genesis::planet::kPi/180; q.heading=heading*genesis::planet::kPi/180; return q; };
    const To places[]={{"great trench",spot(0,50,1900,80,90)},{"narrow trench",spot(24,90,170,80,0)},{"dish",spot(16,-14,60000,40,55)},{"hangar",spot(0,20,260,0,0)},{"the owner's place",spot(.061285,-19.244054,60,70,40)},{"port",spot(s.spec().bays[3].lat,90,26,38,0)},{"end of the narrow trench",spot(s.spec().bays[3].lat-.05,90,120,82,0)},{"emitter",spot(s.spec().lat+s.spec().dish*.79,0,3000,30,0)},{"projector",spot(.62,17,400,70,120)},{"armour",spot(14,33,40,82,200)}};
    c.start(w,0); run(.5);
    for (const To& p:places) {
        at=std::string("flight to ")+p.name; c.fly(w,0,p.spot); run(5); const Vec e=w.anchor(0).axes.in(c.view().eye);
        if (s.gap(e)<.015) { std::fprintf(stderr,"%s: ends %.3f m from a wall\n",at.c_str(),s.gap(e)); ++bad; }
        { auto [to,look]=c.over(w.anchor(0),c.spot(),s.heightAt(c.spot().direction)); const double off=genesis::planet::length(e-to); if (off>p.spot.distance*.35+5) { std::fprintf(stderr,"%s: %.1f m from where it was sent\n",at.c_str(),off); ++bad; } if (genesis::planet::length(c.spot().direction-p.spot.direction)*R0>1) ++bad; }
        for (const double turn:{0.,2.1,4.2}) {
            at=std::string("keys at ")+p.name; for (double t=0;t<3;t+=dt) { c.drive(std::sin(turn),std::cos(turn),dt); c.step(w,dt); see(); }
            at=std::string("pointer at ")+p.name; for (double t=0;t<1.2;t+=dt) { c.pan(9*std::cos(turn),7*std::sin(turn+1),900); c.step(w,dt); see(); } run(.4);
            at=std::string("wheel at ")+p.name; Course::Aim a; a.tall=std::tan(.31); a.wide=a.tall*1.6; a.x=.5*std::cos(turn); a.y=.4*std::sin(turn); for (int i=0;i<22;++i) { c.wheel(-.16,a); run(.06); } run(.5);
            for (int i=0;i<16;++i) { c.wheel(.16,a); run(.06); } run(1);
        }
    }
    std::printf("%d pictures of the camera: nearest %.3f m, longest step %.2f of the way to what it looks at\n",frames,near,jump); must(!bad,"the camera goes through a wall"); must(jump<.75,"the picture leaps");
}

int main() {
    StationSpec spec; for (int i=0,k=0;i<deck::kLevels;++i) if (const auto& g=deck::kGates[i]; g.wide>0) spec.bays[k++]={g.lon,g.high,g.wide,g.lat}; const double R=spec.radius, turn=genesis::planet::kPi/180; Station s([] {},[](int) -> const Air* { return nullptr; }); s.set(0,spec);
    // Armour everywhere but in the trenches and the dish; nothing on it is higher than a tower.
    double top=0, low=0; int blocks=0, bare=0;
    for (int i=0;i<40000;++i) { const double lat=(std::fmod(i*.61803398875,1.)-.5)*50+(i%2 ? 55 : -30), lon=std::fmod(i*137.507764,360.); const Vec d=direction(std::clamp(lat,-89.,89.),lon); const double h=s.heightAt(d); if (h<0) { low=std::min(low,h); continue; } top=std::max(top,h); ++(h>0 ? blocks : bare); }
    must(top>40 && top<190,"height of the towers"); must(blocks>2000 && bare>2000,"blocks and bare armour");
    const auto floor=[&](double lat, double lon) { double least=1e9; for (int i=0;i<60;++i) least=std::min(least,s.heightAt(direction(lat,lon+i*.0007))); return least; };
    const double trench=floor(0,62), run=floor(24,90), dish=floor(spec.lat,spec.lon);
    must(std::fabs(trench+spec.deep+spec.half*spec.half/(2*R))<20,"depth of the great trench"); must(std::fabs(run+spec.low)<2,"depth of the narrow trench"); must(std::fabs(dish+spec.rim+spec.bowl*.831+R*(1-std::cos(spec.dish*turn)))<60,"depth of the dish");
    must(s.heightAt(direction((spec.half+400)/R/turn,62))>-1 && s.heightAt(direction((spec.half-20)/R/turn,62))<-spec.deep*.9,"a wall between them");
    // The narrow trench ends behind the port: a wall, and the armour goes on over it. South of the port it is open along its whole length.
    { const auto& b=spec.bays[3]; const double a=1/R/turn, foot=R-spec.low+30; must(s.heightAt(direction(b.lat+(spec.back+40)*a,b.lon))>-1 && s.heightAt(direction(b.lat+(spec.back-6)*a,b.lon))<-spec.low+12,"the end of the narrow trench");
      const double to=s.solidHit(0,direction(b.lat-100*a,b.lon)*foot,normalize(Vec{0,1,0}-direction(b.lat,b.lon)*direction(b.lat,b.lon).y),1e4); must(to>40 && to<100+spec.back+1,"the wall behind the port"); must(s.heightAt(direction(-40,-90))>-1 || spec.bays[3].lon!=90,"no trench on the other side"); }
    // The emitters stand in the bowl, all eight.
    { int stand=0; const Vec c=direction(spec.lat,spec.lon), e1=normalize(genesis::planet::cross(Vec{0,1,0},c)), e2=genesis::planet::cross(c,e1); for (int i=0;i<3600;++i) { const double z=(i+225)*genesis::planet::kPi/1800, th=spec.dish*turn*.79; const Vec q=c*std::cos(th)+(e1*std::cos(z)+e2*std::sin(z))*std::sin(th); static bool was=false; const bool in=s.gap(q*(R+s.heightAt(q)+200))<20; stand+=in && !was; was=in; } must(stand==8,"eight emitters"); }
    // Round every opening the floor is bare, for the camera as in the picture.
    for (const auto& b:spec.bays) { const double least=floor(b.lat,b.lon), a=9/R/turn; for (int i=0;i<400;++i) { const double r=a*std::sqrt((i+.5)/400), t=i*2.399963; must(s.heightAt(direction(b.lat+r*std::cos(t),b.lon+r*std::sin(t)/std::cos(b.lat*turn)))<least+3,"a block over an opening"); } }
    // In a trench the wall is nearer than the floor, and a flight across it ends there.
    const Vec eye=direction(0,62)*(R-900), north{0,1,0}; must(s.nearest(0,eye,0)>50 && s.nearest(0,eye,0)<=spec.half,"nearest wall");
    const double hit=s.solidHit(0,eye,north,1e5); must(hit>spec.half-190 && hit<spec.half+1,"the wall is solid"); must(s.solidHit(0,direction(40,200)*(R+5000),direction(40,200),1e5)<0,"nothing above");
    // Down on a roof: the ray ends where heightAt() says.
    int roofs=0; for (int i=0;i<4000 && roofs<50;++i) { const Vec d=direction(-40+i*.0021,150+i*.0013); const double h=s.heightAt(d); if (h<5) continue; ++roofs; const double t=s.solidHit(0,d*(R+h+30),d*-1,1e3); double low=h, high=h; for (int k=0;k<8;++k) { const double q=s.heightAt(normalize(d+direction(k*45-180,k*77)*(.06/R))); low=std::min(low,q); high=std::max(high,q); } must(t>30+h-high-.05 && t<30+h-low+.05,"a roof under the eye"); }      // in a groove the ray stops at its edge
    must(roofs==50,"roofs");
    flights(s);
    std::printf("towers up to %.0f m, trenches %.0f and %.0f m, dish %.0f m\n",top,-trench,-run,-dish);
}
