#pragma once
// From star to star without anything faster than light: what is carried, how it is kept, what pushes it and what stops it are tried with each other, and a people
// takes the crossing that ends soonest, the years of saving up for it counted in. No engine, no renderer, no chance. docs/starfaring.md.
//
//   const auto c=starflight::cross(folk, might, {metres, gas});      // c.can, c.speed, c.years, c.joules, c.why; starflight::said(c)
//
// Nothing here is a ship with a name. Three things can be carried of a people: its bodies, its cells, or only the record of them; a body can live at any pace.
// "A ship of generations" or "a sleeper" is what the numbers turn out to be. Units: kg, m, s, W, J, but years where it says so.
// Assumed numbers stand beside their use; they are right to a factor of some.
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace aiverse::genesis::starflight {
inline constexpr double kC=299792458, kYear=3.15576e7, kLy=9.4607e15, kPc=3.0857e16, kPi=3.14159265358979323846, kProton=1.6726e-27, kSigma=5.670374e-8, kSunL=3.828e26, kSunM=1.98847e30, kG=6.674e-11;

struct Folk { double kg=65, lives=70, births=.007, enough=5e4, urge=.01; bool sleeps=false; };      // births: growth a year in plenty; enough: W a head; urge: share of all their power that goes into ships to other stars; sleeps: its body knows a winter sleep
/// An engine that carries its own force (src/Thrust.h gives those a people has). exhaust: m/s; watts, pull: jet and N that a kilogram of it gives; joules: what a kilogram of its fuel costs; tank: kg for a kg; id: of Thrust.h.
struct Engine { int id=0; double exhaust=.045*kC, watts=1e5, pull=1, joules=1e13, tank=.05; bool deadly=false; };      // deadly: its rays need a wall of their own
struct Might { double watts=1e24, star=1, mass=1, film=1e-3, hotK=1500, mirror=1e6; bool sheets=true; std::vector<Engine> engines{Engine{}}; };              // star, mass: of their star, in suns; film: kg/m2 of a sheet for light; mirror: m, how wide their lens of many mirrors is
struct Road { double metres=10*kLy, gas=3e5; };                                                       // gas: atoms a cubic metre between the ends
enum class Kept { Bodies, Cells, Record };             // who comes out at the end was aboard, was a frozen cell, was written down
enum class Push { Tank, Beam, Star, Herd };            // what is thrown out of its own tank; light sent after it from home; the bare light of its star; the star itself is pushed by its own light and takes all along
enum class Stop { Tank, Field };                     // its tank again; a ring of current that drags in the gas of the galaxy it comes to
struct Crossing {
    bool can=false; const char* why=""; Kept kept=Kept::Bodies; Push push=Push::Tank; Stop stop=Stop::Tank; Engine engine{0,0,0,0,0,0,false}; double pace=1, heads=0;      // pace: how fast those aboard live against waking life
    double speed=0, years=0, saving=0, joules=0, mass=0, payload=0, lives=0;      // m/s; under way; years of saving; J; kg at the start and at the end; how many lives long the way is for those aboard
    double founders=0, all() const { return years+saving; }
};
/// What it would be called.
enum class Name { Sleepers, Lifetime, Generations, Seeds, Records, Star };
inline Name named(const Crossing& c) { if (c.push==Push::Herd) return Name::Star; if (c.kept==Kept::Cells) return Name::Seeds; if (c.kept==Kept::Record) return Name::Records; if (c.lives>.6) return Name::Generations; return c.pace<1 ? Name::Sleepers : Name::Lifetime; }
inline constexpr std::array<const char*,6> kNames{"sleepers","one lifetime","generations","frozen cells","a record","their star"}, kNamesRu{"сон","одна жизнь","корабль поколений","замороженные клетки","запись, по которой их вырастят","вся звезда с планетами"};
inline constexpr std::array<const char*,4> kPushes{"its own tank","a beam from home","light of the star","the star itself"}, kPushesRu{"свои баки","луч из дома","свет своей звезды","сама звезда"};

/// What is carried, for a way of so many years at so fast: kg, or why it cannot be.
inline double carried(const Folk& f, Kept k, double pace, double heads, double years, double speed, const Road& r, const char*& why, double& founders) {
    founders=heads; double live=0, machines=5e6, thick=4500;      // kg/m2 against the rays between the stars
    if (k==Kept::Bodies) {
        const double life=f.lives*.6/std::max(pace,1e-9); if (pace<1 && years>life) { why="sleepers grow old on the way"; return 0; }
        // Sleeping flesh does not mend itself: its own potassium and what comes through the shield add up, 0.3 mSv a year. 3 Sv is the end.
        if (pace<.5 && years*3e-4>3) { why="their own potassium kills them in their sleep"; return 0; }
        live=heads*(f.kg*4+(pace<1 ? 400 : 45000)+(pace<1 ? 0 : 6000)); founders=heads; }      // walls, gardens, water for a head
    else if (k==Kept::Cells) { if (years*2e-4>60) { why="too many of the cells are dead"; return 0; } live=2e4; machines=4e7; founders=300; }      // a tenth of the cells is left after 10 Gy, and a million is taken for each that must live
    else { live=1e3; machines=9e7; founders=300; thick=600; }      // what writes flesh from letters is the heaviest
    // All that is closed still leaks and wears: a hundred-thousandth a year of what lives, three of a million of machines that mend each other.
    double m=live*(1+years*1e-5)+machines*(1+years*3e-6); m+=(k==Kept::Bodies ? heads*pace*3000 : 1e6)*years*kYear/1e14;      // and helium to keep it warm and lit
    const double r0=std::cbrt(m/250/(4*kPi/3)), hide=4*kPi*r0*r0*thick; const double dust=.5*r.gas*kProton*.01*speed*speed*r.metres/1e7;      // kg/m2 that the dust ahead digs away, 1e7 J for each kg
    if (dust>1e6) { why="the dust ahead eats the ship"; return 0; } return m+hide+kPi*r0*r0*.25*dust*2;
}
inline Crossing attempt(const Folk& f, const Might& w, const Road& r, Kept k, double pace, double heads, Push push, Stop stop, double speed, const Engine& engine={}) {
    Crossing c; c.kept=k; c.pace=pace; c.heads=k==Kept::Bodies ? heads : 0; c.push=push; c.stop=stop; c.speed=speed; if (push==Push::Tank || stop==Stop::Tank) c.engine=engine;
    if (push==Push::Herd) { // the light of the star goes out to one side only; half of what a perfect mirror would do
        const double a=.5*w.star*kSunL/(kC*w.mass*kSunM), t=2*std::sqrt(r.metres/a); c.speed=a*t/2; c.years=t/kYear; c.joules=0; c.payload=c.mass=w.mass*kSunM; c.lives=c.years/f.lives; const double left=1e10*w.mass/std::max(w.star,1e-4)*.5; if (c.years>left) { c.why="the star burns out on the way"; return c; } c.founders=1e9; c.saving=0; c.can=true; return c; }
    // A fifth of the ship at its end is engine. Its tanks go along to the end, so they count against what the fuel gives; the way up to speed is as slow as its force or its pull allow.
    if (push==Push::Star && !w.sheets) { c.why="no sheet for light"; return c; }
    const auto burn=[&](double end, double& took) { const double ratio=std::exp(speed/engine.exhaust), fuel=ratio-1, tank=1-engine.tank*fuel; if (ratio>60 || tank<=.05) { c.why="more fuel than a ship can hold"; return 0.; } took=std::max(speed*speed*.5*std::sqrt(ratio)/(.2*engine.watts),speed*std::sqrt(ratio)/(.2*engine.pull))/kYear; return end*(1+fuel/tank); };
    double years=r.metres/speed/kYear, load=0, joules=0, start=0; for (int i=0;i<4;++i) { joules=0;
        load=carried(f,k,pace,heads,years,speed,r,c.why,c.founders); if (load<=0) return c;
        if (engine.deadly && c.engine.exhaust>0) load*=1.2;
        double end=load*1.25, slow=0, fast=0; if (stop==Stop::Field) { end=load*1.4; slow=90; if (speed>.35*kC) { c.why="no ring holds such a wind"; return c; } } else { const double dry=end; end=burn(dry,slow); if (end<=0) return c; joules=(end-dry)*engine.joules; }
        start=end; if (push==Push::Tank) { start=burn(end,fast); if (start<=0) return c; joules+=(start-end)*engine.joules; }
        else if (push==Push::Beam) { const double hot=2*.1*kSigma*std::pow(w.hotK,4)/.005, a=std::min(2*hot/(kC*2*w.film),12.), glow=a*kC*w.film, area=end/w.film, wide=std::sqrt(area/kPi), far=w.mirror*wide/1.2e-6; if (speed*speed>2*a*far) { c.why="the beam spreads before the sheet is fast enough"; return c; } start=end*2; fast=speed/a/kYear; joules+=glow*area*fast*kYear*3; if (glow*area>w.watts*.3) { c.why="more light than they have"; return c; } }
        else { const double near=std::sqrt(w.star*kSunL*.005/(4*kPi*2*.1*kSigma*std::pow(w.hotK,4))), light=w.star*kSunL/(2*kPi*kC*kG*w.mass*kSunM*2*w.film); const double most=light>1 ? std::sqrt(2*kG*w.mass*kSunM*(light-1)/near) : 0; if (speed>most) { c.why="the light of the star is too weak for that"; return c; } start=end*2; fast=1; joules+=start*1e10; }
        years=r.metres/speed/kYear+.5*(fast+slow); }
    joules+=load*3e9; c.years=years; c.joules=joules; c.mass=start; c.payload=load; c.lives=years*pace/f.lives; c.saving=joules/std::max(w.watts*f.urge,1.)/kYear; c.can=true; return c;
}
/// The one that is there first. Cells and records lose the years it takes to bring up the first of them: `grown` years and what three hundred lag behind thousands.
struct Best : Crossing { std::array<double,6> rivals{}; std::array<const char*,3> whyKept{}; std::array<const char*,4> whyPush{}; long tried=0; };      // rivals: years of the best of each Name, 0 where it cannot be
inline Best cross(const Folk& f, const Might& w, const Road& r) {
    Best b; double least=1e300; std::array<bool,3> kept{}; std::array<bool,4> pushed{};
    const auto look=[&](const Crossing& c) { ++b.tried; const auto k=std::size_t(c.kept), p=std::size_t(c.push); if (!c.can) { if (p!=3 && !kept[k]) b.whyKept[k]=c.why; if (!pushed[p]) b.whyPush[p]=c.why; return; }
        if (p!=3) kept[k]=true;
        pushed[p]=true; const double t=c.all()+(c.push==Push::Herd ? 0 : std::log(1e4/std::max(c.founders,1.))/f.births*(c.founders<1e4)+(c.kept==Kept::Bodies ? 0 : 25)); auto& q=b.rivals[std::size_t(named(c))]; if (q<=0 || t<q) q=t; if (t<least) { least=t; static_cast<Crossing&>(b)=c; } };
    for (int v=0;v<44;++v) { const double speed=kC*2e-4*std::pow(1.19,v); if (speed>.4*kC) break; for (int s=0;s<2;++s) for (int p=0;p<3;++p) for (std::size_t e=0;e<std::max<std::size_t>(w.engines.size(),1);++e) {
        if (w.engines.empty() ? p==0 || s==0 : e && p!=0 && s!=0) continue;      // no engine, or an engine that has nothing to do
        const Engine own=w.engines.empty() ? Engine{} : w.engines[e]; if ((p==0 || s==0) && (speed>4.2*own.exhaust || speed<.02*own.exhaust)) continue;
        if (p==1 && !w.sheets) continue;
        for (double heads:{1e3,1e4,1e5}) for (double pace:{1.,.1,.01,.001}) { if (pace<1 && pace<(f.sleeps ? .0005 : .005)) continue; look(attempt(f,w,r,Kept::Bodies,pace,heads,Push(p),Stop(s),speed,own)); }      // a body that knows no winter is not brought below a hundredth
        look(attempt(f,w,r,Kept::Cells,0,0,Push(p),Stop(s),speed,own)); look(attempt(f,w,r,Kept::Record,0,0,Push(p),Stop(s),speed,own)); } }
    look(attempt(f,w,r,Kept::Bodies,1,1e9,Push::Herd,Stop::Field,1)); return b;
}

/// How a colony comes to send ships of its own, and how fast the front of all of them goes when stars worth a stay are `apart` metres from each other.
struct Front { double speed=0, hop=0, wait=0; Best way; };      // m/s; m; years from landing to the next start
inline Front front(const Folk& f, Might w, double apart, double gas=3e5, double most=0) {
    Front o; if (f.urge<=1e-5) return o; for (double k:{1.,1.5,2.2,3.3,5.}) { const double hop=apart*k; for (int g=0;g<9;++g) { // so many heads they wait for before they go on
        const double heads=1e6*std::pow(10,g); Might m=w; m.watts=std::min(heads*f.enough,most>0 ? most : w.watts); const auto c=cross(f,m,{hop,gas}); if (!c.can) continue; const double wait=std::log(heads/std::max(c.founders,1.))/f.births+c.saving, v=hop/((wait+c.years)*kYear); if (v>o.speed) { o.speed=v; o.hop=hop; o.wait=wait; o.way=c; } if (m.watts<heads*f.enough) break; } } return o;
}
} // namespace aiverse::genesis::starflight
