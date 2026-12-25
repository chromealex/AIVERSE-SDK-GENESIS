// The warship of Destroyer.h without a picture: its form is as large as the page says, and the camera of the page goes round it and never through it.
//   world_destroyer examples/world/destroyer.bin
#include "Destroyer.h"
#include "Course.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>

using namespace genesis::world;
using genesis::planet::direction; using genesis::planet::normalize;
static void must(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"destroyer: %s\n",what); std::exit(1); } }

/// The camera of the page beside it.
struct Eyes final : SpaceWorlds {
    const Destroyer& of; Eyes(const Space& s, const Destroyer& o) : SpaceWorlds(s), of(o) {}
    double ground(int, Vec d, double) const override { return of.heightAt(d); }
    double stone(int i, Vec eye, Vec d, double far) const override { return of.solidHit(i,eye,d,far); }
    double room(int, Vec at) const override { return std::max(of.gap(at),0.); }
    Vec away(int, Vec at) const override { Vec n; of.gap(at,&n); return n; }
    Vec pass(int, Vec from, Vec to) const override { return of.pass(from,to,.02); }
};
static void flights(const Destroyer& s) {
    using B=genesis::world::Body; Space space; B b; b.id="ship"; b.parent=-1; b.look=B::Ship; b.radius=DestroyerForm::kRadius; b.fit=1.15; space.bodies={b};
    Eyes w(space,s); Course c; const double dt=1/60.; Vec was{}; bool first=true; double near=1e9; int frames=0, bad=0; std::string at;
    const auto see=[&] {
        const Vec e=w.anchor(0).axes.in(c.view().eye); const double g=s.gap(e); near=std::min(near,g); if (g<-.02 && ++bad<9) std::fprintf(stderr,"%s: %.3f m too near a face\n",at.c_str(),g);
        if (!first) { const Vec d=e-was; const double l=genesis::planet::length(d); if (l>1e-6 && s.form().hit(DestroyerForm::model(was),DestroyerForm::model(d*(1/l)),l)>=0 && ++bad<9) std::fprintf(stderr,"%s: through a face, step %.2f\n",at.c_str(),l); }
        was=e; first=false; ++frames; };
    const auto run=[&](double seconds) { for (double t=0;t<seconds;t+=dt) { c.step(w,dt); see(); } };
    struct To { const char* name; Spot spot; }; const auto spot=[](double lat, double lon, double d, double tilt, double heading) { Spot q; q.direction=direction(lat,lon); q.distance=d; q.tilt=tilt*genesis::planet::kPi/180; q.heading=heading*genesis::planet::kPi/180; return q; };
    const To places[]={{"whole",spot(14,150,6000,0,0)},{"bridge",spot(24,170,500,40,90)},{"deck",spot(20,120,200,60,0)},{"bow",spot(1,0,300,30,20)},{"main hangar",spot(-60,0,400,10,0)},{"engines",spot(0,180,500,20,0)},{"side",spot(0,90,150,70,90)}};
    c.start(w,0); run(.5);
    for (const To& p:places) {
        at=std::string("flight to ")+p.name; c.fly(w,0,p.spot); run(5);
        for (const double turn:{0.,2.1,4.2}) {
            at=std::string("keys at ")+p.name; for (double t=0;t<3;t+=dt) { c.drive(std::sin(turn),std::cos(turn),dt); c.step(w,dt); see(); }
            at=std::string("pointer at ")+p.name; for (double t=0;t<1.2;t+=dt) { c.pan(9*std::cos(turn),7*std::sin(turn+1),900); c.step(w,dt); see(); } run(.4);
            at=std::string("wheel at ")+p.name; Course::Aim a; a.tall=std::tan(.31); a.wide=a.tall*1.6; a.x=.5*std::cos(turn); a.y=.4*std::sin(turn); for (int i=0;i<22;++i) { c.wheel(-.16,a); run(.06); }
            for (int i=0;i<16;++i) { c.wheel(.16,a); run(.06); } run(1);
        }
    }
    std::printf("%d pictures of the camera: nearest %.3f m, %d bad\n",frames,near,bad); must(!bad,"the camera goes through the hull");
}

int main(int argc, char** argv) {
    must(argc>1,"which file?"); std::ifstream in(argv[1],std::ios::binary); std::vector<std::uint8_t> file{std::istreambuf_iterator<char>(in),{}}; must(!file.empty(),"no file");
    { DestroyerForm f; for (std::size_t cut:{std::size_t(0),std::size_t(3),std::size_t(79),file.size()/2,file.size()-1}) must(!f.read(file.data(),cut),"half a file opens"); auto bad=file; bad[0]='X'; must(!f.read(bad.data(),bad.size()) && !f.there(),"another file opens"); }
    Destroyer ship([]{},[](int) -> const Air* { return nullptr; }); ship.set(0); must(ship.gap({0,0,0})>1e299,"there before its file"); must(ship.look(file.data(),file.size()),"the file does not open");
    const auto& f=ship.form(); must(f.facets().size()>500 && f.turrets==8 && f.guns>40,"what stands on it");
    // 2.6 km from the stern to the bow, 1.4 km across, the bridge high over the stern.
    const auto from=[&](Vec e, Vec d) { return f.hit(e,d,1e4); }; double bow=0, stern=0, side=0; for (double y=-60;y<=60;y+=2) for (double z=-20;z<=20;z+=2) { if (const double t=from({3000,y,z},{-1,0,0});t>0) bow=std::max(bow,3000-t); }
    for (double y=-300;y<=300;y+=10) for (double z=-100;z<=500;z+=10) if (const double t=from({-3000,y,z},{1,0,0});t>0) stern=std::max(stern,3000-t);
    for (double x=-1290;x<=0;x+=10) for (double z=-40;z<=40;z+=4) if (const double t=from({x,3000,z},{0,-1,0});t>0) side=std::max(side,3000-t);
    std::printf("bow %.0f, stern %.0f, half its width %.0f m\n",bow,stern,side); must(std::fabs(bow+stern-2600)<15,"length"); must(std::fabs(side-720)<15,"width"); must(from({-1050,0,2000},{0,0,-1})>0 && 2000-from({-1050,0,2000},{0,0,-1})>400,"the bridge");
    // Distance and ray tell the same story, and nothing reaches out of the ball of its radius.
    int n=0; for (int i=0;i<4000;++i) { const Vec d=direction(std::asin(std::fmod(i*.61803398875,1.)*2-1)*180/genesis::planet::kPi,std::fmod(i*137.507764,360.)), e=d*2000; const double t=f.hit(e,d*-1,2200), q=f.distance(e); if (t<0) continue; ++n; must(q<=t+1e-6 && q>=2000-DestroyerForm::kRadius-1e-3,"a face out of its ball"); const Vec at=e-d*t; must(f.distance(at)<1e-3,"a ray ends beside the face"); must(std::fabs(ship.heightAt(DestroyerForm::body(d))+DestroyerForm::kRadius-DestroyerForm::kStands-(2000-t))<.01,"height"); }
    must(n==4000,"it is closed round its middle"); flights(ship);
}
