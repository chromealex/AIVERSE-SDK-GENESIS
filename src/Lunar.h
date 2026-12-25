#pragma once
// GENESIS, how a people settles the moons of its own planet: which moon comes first and why, where on it one can live, and how a base grows there from the
// first lander to a town with lights that are seen from home.
//
// Nothing here is chosen for its look. A moon is judged by what a tonne on its ground costs in the low orbit of the planet (Rocketry.h), by how much weight
// holds a walker down, by water, by the length and the cold of its night. On a moon of rock water is left only where the star never shines, so the place is a
// height near a pole with light almost all the time and such a shadow close by; on a moon of ice it is level ground in the light, in sight of the planet.
// What is built comes in the order in which it is needed and as fast as cargo lands; later the base makes part of it out of the ground.
//
//   const auto order=lunar::choose(moons,home);                    // best first; order[0].why, order[0].landed
//   const auto s=lunar::site(moon,high);                           // where; high asks the ground for metres over the radius
//   const auto b=lunar::grow(moon,order[0],s,seed,landing,cargo);  // once; cargo(year): tonnes to the low orbit of the planet in a year
//   const auto t=lunar::town(b,year);                              // nation::Town with its plots, body set to the moon
//
// Plausible for a game, not an engineering study. Assumptions stand beside their numbers. No engine, no renderer, no files. Metres of a base: x to the east,
// z to the north, from Site::dir, as in Nation.h; the axes turn with the moon.
#include "Nation.h"
#include "Rocketry.h"
#include <span>

namespace aiverse::genesis::lunar {

using nation::V; using nation::Kind; using nation::Plot; using nation::Point; using nation::kNever;
inline constexpr double kPi=nation::detail::kPi, kG=9.80665;

/// Of a moon, SI. far: from the middle of the planet; day: seconds from one noon to the next; flux: light of the star against that at the Earth;
/// soil: share of the light its ground gives back; icy: its crust is water ice; caught: it was not born here and is not baked dry.
struct Moon { int body=1; std::uint64_t seed=1; double gravity=1.62, radius=1.737e6, far=3.844e8, day=2.55e6, flux=1, soil=.12, tilt=0; bool icy=false, caught=false; };
struct Home { double gravity=9.81, radius=6.371e6, orbit=2e5; double mu() const { return gravity*radius*radius; } };

enum class Why : std::uint8_t { Cheap, Near, Weight, Water, Night, Warm };      // what speaks for a moon, or against it
inline constexpr int kWhys=6;
inline constexpr std::array<const char*,kWhys> kWhyNames{"cheap","near","weight","water","night","warm"};

struct Judged {
    Moon moon; double score=0; std::array<double,kWhys> marks{};    // 0..1 each
    double days=0;                                                  // one way
    double landed=0;                                                // tonnes on its ground for one in the low orbit of the planet
    double noonC=0, nightC=0, night=0;                              // of open ground at its equator; seconds the night lasts there
    Why why=Why::Near, against=Why::Night;
};

namespace detail {
using nation::detail::chance; using nation::detail::mix; using nation::detail::ramp; using nation::detail::power;
/// Of so many tonnes in the low orbit of a moon without air, how many stand on its ground as a load: the way down costs its round speed and a sixth more, a lander weighs a tenth of what it carries down.
inline double descended(const Moon& m) {
    const double low=rocketry::orbitHeight({m.gravity,m.radius,0,250,.029,m.day}), speed=std::sqrt(m.gravity*m.radius*m.radius/(m.radius+low))*1.17; return std::max(dmath::exp(-speed/4200)-.10,0.);
}
}

/// What a people that weighs its chances thinks of a moon.
inline Judged judge(const Moon& m, const Home& h) {
    using detail::ramp; Judged j; j.moon=m; const double low=h.radius+h.orbit, lowThere=m.radius+rocketry::orbitHeight({m.gravity,m.radius,0,250,.029,m.day}), mu=m.gravity*m.radius*m.radius;
    const auto trip=rocketry::toMoon(h.mu(),low,m.far,mu,lowThere); j.days=trip.time/86400; j.landed=rocketry::carried(1,trip)*detail::descended(m);
    // Bare ground in balance with the light at noon; through the night it gives off what is left of the day, slower the longer it lasts: T falls with the eighth root of the time.
    constexpr double boltzmann=5.670374e-8; const double light=1361*m.flux*(1-m.soil); j.noonC=std::sqrt(std::sqrt(light/boltzmann))-273.15; j.night=m.day/2; j.nightC=95*std::sqrt(std::sqrt(std::sqrt(2.55e6/std::max(m.day,3600.))))*std::sqrt(std::sqrt(std::max(m.flux,.001)))-273.15;
    auto& k=j.marks; k[int(Why::Cheap)]=ramp(0,.45,j.landed); k[int(Why::Near)]=ramp(14,1,j.days);
    k[int(Why::Weight)]=ramp(.02,1.6,std::sqrt(m.gravity/1.62)*1.3);      // under a hundredth of our weight nothing stays where it is put down, and dust hangs for minutes
    k[int(Why::Water)]=m.icy ? 1 : m.caught ? .45 : ramp(5e4,4e5,m.radius)*(.25+.35*ramp(12,2,m.tilt));      // in the shadows of the poles: a small moon catches little, one that leans has no such shadows
    k[int(Why::Night)]=m.icy ? ramp(60*86400.,.4*86400,j.night) : .5+.5*ramp(60*86400.,.4*86400,j.night);        // at the pole of a moon of rock there is a way round the night
    k[int(Why::Warm)]=ramp(-220,-20,j.noonC)*ramp(260,120,j.noonC);
    static constexpr double weight[kWhys]{1.2,.6,1.0,.9,.5,.6}; double sum=0, all=0; int best=0, worst=0; for (int i=0;i<kWhys;++i) { const auto q=std::size_t(i); sum+=weight[i]*dmath::log(std::max(k[q],.01)); all+=weight[i]; if (k[q]*weight[i]>k[std::size_t(best)]*weight[best]) best=i; if (k[q]<k[std::size_t(worst)]) worst=i; }
    j.score=dmath::exp(sum/all); j.why=Why(best); j.against=Why(worst); return j;
}
/// Best first.
inline std::vector<Judged> choose(std::span<const Moon> moons, const Home& h) { std::vector<Judged> o; for (const auto& m:moons) o.push_back(judge(m,h)); std::stable_sort(o.begin(),o.end(),[](const Judged& a, const Judged& b) { return a.score>b.score; }); return o; }

/// Where the base stands. lit: share of the day in which some of the star is over the horizon; ice: where the nearest water is, metres off and radians from north to east.
struct Site { V dir{1,0,0}; bool pole=false; double lit=.5, slope=0, iceFar=0, iceWay=0, planet=0; };      // planet: how high it stands in the sky, radians

/// high(direction, step): metres over the radius. facing: the way to the planet in the axes of the moon, which always shows it the same side.
inline Site site(const Moon& m, const std::function<double(V, double)>& high, V facing={1,0,0}) {
    using namespace detail; const double R=m.radius; const auto away=[&](V up, double way, double r) { return nation::over(up,R,r*dmath::sin(way),r*dmath::cos(way)); };
    const auto skyline=[&](V d, double way, double h0) { double top=-1; for (double r=60;r<m.radius*.12;r*=1.9) top=std::max(top,(high(away(d,way,r),std::max(r*.06,8.))-h0-r*r/(2*R))/r); return top; };      // tangent of its height
    const auto slopeAt=[&](V d) { const double h=high(d,20); double s=0; for (int a=0;a<8;++a) for (double r:{70.,260.,480.}) s+=std::fabs(high(away(d,a*kPi/4,r),20)-h)/(r+60); return s/24; };
    std::vector<Site> all; const bool shadows=!m.icy && m.tilt<12; const std::uint64_t s0=mix(m.seed^0x5173u); const auto dice=[&](int i, int k) { return chance(s0,std::uint64_t(i),std::uint64_t(k)); };
    for (int i=0;i<420;++i) { const double lat=(shadows ? 80+7*dice(i,1) : 32*(2*dice(i,1)-1))*(shadows && dice(i,2)<.5 ? -1 : 1)*kPi/180, turn=(dice(i,3)-.5)*(shadows ? 1.3 : 1.5);
        const V side=nation::cross({0,1,0},facing), d=nation::unit(facing*(dmath::cos(lat)*dmath::cos(turn))+side*(dmath::cos(lat)*dmath::sin(turn))+V{0,dmath::sin(lat),0}); Site q; q.dir=d; q.pole=shadows; q.slope=slopeAt(d); { const double c=nation::dot(d,facing); q.planet=dmath::atan2(c,std::sqrt(std::max(1-c*c,0.))); } all.push_back(q); }
    std::stable_sort(all.begin(),all.end(),[](const Site& a, const Site& b) { return a.slope<b.slope; }); all.resize(shadows ? 40 : 6);
    if (!shadows) { Site q=all[0]; q.iceFar=m.icy ? 420 : 900; q.iceWay=2*kPi*dice(0,9); return q; }
    // Near a pole the star goes round low over the horizon: count the hours in which nothing hides it.
    const auto sun=[&](V d, double hour, double& way) { const V s=nation::unit(V{dmath::cos(hour),0,dmath::sin(hour)}), e=nation::east(d), n=nation::cross(d,e); way=dmath::atan2(nation::dot(s,e),nation::dot(s,n)); const double up=nation::dot(s,d); return up/std::sqrt(std::max(1-up*up,1e-9)); };
    const auto lit=[&](V d, int hours) { const double h=high(d,20)+8; int seen=0; for (int k=0;k<hours;++k) { double way=0; const double t=sun(d,2*kPi*k/hours,way); seen+=t+.004>skyline(d,way,h); } return double(seen)/hours; };
    for (auto& q:all) q.lit=lit(q.dir,24); std::stable_sort(all.begin(),all.end(),[](const Site& a, const Site& b) { return a.lit-2.5*a.slope>b.lit-2.5*b.slope; }); all.resize(8);
    Site best=all[0]; double top=-1; for (auto& q:all) { q.iceFar=1e9; for (int k=0;k<26;++k) { const double r=700*std::sqrt(1+k*1.6), way=k*2.39996; const V d=away(q.dir,way,r); if (high(d,60)>high(q.dir,60)-r*.03) continue; if (lit(d,12)<=0 && r<q.iceFar) { q.iceFar=r; q.iceWay=std::remainder(way,2*kPi); } }
        const double score=q.lit*(q.iceFar<1e8 ? 1.3-q.iceFar/9000 : .7)-2*q.slope+.5*ramp(0,.12,q.planet); if (score>top) { top=score; best=q; } }
    if (best.iceFar>1e8) { best.iceFar=5200; best.iceWay=2*kPi*dice(0,9); } return best;
}

/// How a people builds where there is nothing but ground, light and cold: what it does well at home it does here. Cast: hollow mounds of ground baked with gathered light, as at home of fired earth;
/// Grown: living stalks with swollen chambers, for those who never had fire; Spun: nests hung on needles and threads, where next to nothing weighs them down; Blown: lenses blown from ice.
enum class Manner : std::uint8_t { Cast, Grown, Spun, Blown };
inline constexpr std::array<const char*,4> kMannerNames{"cast","grown","spun","blown"};
/// Those who carve rock at home melt it here, for no cave is waiting; those who let a reef grow bring living skins along; who builds of ice finds it only on a moon of ice.
inline Manner manner(const Moon& m, nation::Craft c) { switch (c) { case nation::Craft::Grown: case nation::Craft::Reef: return Manner::Grown; case nation::Craft::Spun: return Manner::Spun; case nation::Craft::Frozen: return m.icy ? Manner::Blown : Manner::Cast; default: return m.icy ? Manner::Blown : Manner::Cast; } }

/// A covered way between two doors, or a road.
struct Way { Point a, b; double built=0; bool tunnel=false; };
/// What a base is made of and when: everything that will ever stand there, in the order in which it is built.
struct Base {
    Moon moon; Judged judged; Site site; std::uint64_t seed=0; double landing=kNever, ended=kNever, turn=0;     // turn: of the whole plan, radians from north to east
    std::vector<Plot> plots; std::vector<Way> ways; std::vector<float> mass;                                    // mass: tonnes that stand there, each year since the landing
    double tonnes(double year) const { if (mass.empty() || year<landing) return 0; const double u=year-landing; const auto i=std::min(std::size_t(u),mass.size()-1), j=std::min(i+1,mass.size()-1); return mass[i]+(mass[j]-mass[i])*std::min(u-double(i),1.); }
    bool alive(double year) const { return year>=landing && year<ended; }
};
/// Tonnes of a thing of its kind, people it sleeps, people who work there; metres: width along its front, depth.
struct Size { double tonnes, beds, jobs, width, depth; };
inline constexpr Size size(Kind k) {
    switch (k) {
        case Kind::Lander: return {8,2,0,9,9}; case Kind::LandingPad: return {6,0,2,44,44}; case Kind::Habitat: return {26,6,1,11,11}; case Kind::Dome: return {260,64,20,30,30};
        case Kind::CaveShelter: return {48,24,2,14,12}; case Kind::SolarField: return {14,0,0,56,34}; case Kind::Reactor: return {42,0,1,16,16}; case Kind::IceMine: return {22,0,3,18,18};
        case Kind::OreMine: return {64,0,5,60,60}; case Kind::Refinery: return {70,0,4,34,22}; case Kind::RoverPark: return {9,0,1,18,12}; case Kind::Greenhouse: return {38,0,3,12,12}; case Kind::Mast: return {3,0,0,4,4}; default: return {5,0,0,6,6}; }
}

namespace detail {
/// A place of the plan before it is turned: along the spine of the base and across it.
inline Point turned(double u, double v, double turn) { const double c=dmath::cos(turn), s=dmath::sin(turn); return {u*c+v*s,v*c-u*s}; }
}

/// The base from its landing on. cargo(year): tonnes a year the people bring to the low orbit of their planet. folkEnds: the year they die out, if they do.
inline Base grow(const Moon& m, const Judged& j, const Site& s, std::uint64_t seed, double landing, const std::function<double(double)>& cargo, double folkEnds=kNever, int years=1200) {
    using namespace detail; Base b; b.moon=m; b.judged=j; b.site=s; b.seed=mix(seed^0x1a9a5eull^std::uint64_t(m.body)); b.landing=landing; if (!(landing<kNever)) return b;
    // The plan runs along the line to the ice, so that nobody crosses the landing pads with it; pads lie the other way, half a kilometre off: without air a jet throws dust and grit as far as it likes.
    b.turn=s.iceWay+kPi/2; std::uint32_t id=0; std::vector<int> knot; const auto put=[&](Kind k, double u, double v, double way=0, int at=-1) { Plot p; const auto z=size(k); const Point q=turned(u,v,b.turn); p.id=++id; p.seed=std::uint32_t(mix(b.seed^id)); p.kind=k; p.material=nation::Material::Metal; p.x=q.x; p.z=q.z; p.heading=b.turn+way; p.width=z.width; p.depth=z.depth; p.beds=int(z.beds); p.jobs=int(z.jobs);
        p.door={q.x+z.depth/2*dmath::sin(p.heading),q.z+z.depth/2*dmath::cos(p.heading)}; b.plots.push_back(p); knot.push_back(at); };
    const double ice=s.iceFar<1300 ? std::max(s.iceFar,620.) : 1300; const bool nuclear=j.night>5*86400. && s.lit<.8, cave=!m.icy && m.radius>9e5 && chance(b.seed,3)<.5; int pads=0, reactors=0, spots=0;
    // It grows as a seed head does: each new knot of dwellings or garden of light takes the next place on a spiral, a golden angle on, and so does each dwelling round the heart of its knot.
    // Nobody has to plan ahead, every way stays short, and there is always room at the rim.
    struct Knot { double u, v; int count=0; }; std::vector<Knot> knots; const auto spot=[&] { const int i=spots++; const double r=62*std::sqrt(double(i)), a=i*2.399963229728653+.7; return Knot{r*dmath::cos(a),r*dmath::sin(a)}; };
    const auto dwell=[&](Kind k) { if (knots.empty() || knots.back().count>=12) knots.push_back(spot()); auto& q=knots.back(); const int i=q.count++; const double r=std::sqrt(23*23+96.*i), a=i*2.399963229728653+double(knots.size()); put(k,q.u+r*dmath::cos(a),q.v+r*dmath::sin(a),kPi/2-a,int(knots.size())-1); };
    const auto field=[&] { const auto q=spot(); put(Kind::SolarField,q.u,q.v,chance(b.seed,60,std::uint64_t(spots))*2*kPi); }; const auto pad=[&] { const int i=pads++; put(Kind::LandingPad,640+74*(i%3),90-100*i+(i/3)*250); }; const auto reactor=[&] { const int i=reactors++; put(Kind::Reactor,-60-60*i,-660+12*i); };
    const auto heart=[&](std::size_t i) { if (i<knots.size()) put(Kind::Dome,knots[i].u,knots[i].v,0,int(i)); };
    dwell(Kind::Habitat); b.plots.clear(); knot.clear(); knots[0].count=0; id=0;      // the first knot takes the middle
    put(Kind::Lander,120,58,1.1); field(); dwell(Kind::Habitat); put(Kind::RoverPark,64,-40,.4); put(Kind::Mast,30,48); pad(); dwell(Kind::Habitat); put(Kind::IceMine,-ice,20); if (nuclear) reactor(); else field(); dwell(Kind::Habitat); put(Kind::Refinery,-ice*.62,120);
    dwell(Kind::Greenhouse); dwell(Kind::Habitat); if (cave) put(Kind::CaveShelter,-430,250,.6); put(Kind::OreMine,-ice*.7,-230); pad(); dwell(Kind::Habitat); dwell(Kind::Habitat); field(); heart(0); if (nuclear) reactor(); dwell(Kind::Greenhouse);
    for (int r=0;r<16;++r) { for (int i=0;i<3;++i) dwell(Kind::Habitat); field(); dwell(Kind::Greenhouse); for (int i=0;i<3;++i) dwell(Kind::Habitat); if (r%2==0) field(); if (r%4==1) pad(); if (r%3==0) reactor(); if (r%2) heart(std::size_t(r/2+1)); }
    // What comes down in a year: of what the people lift most stays round home; a fiftieth to a thirtieth goes to the moon. The base makes more and more by itself once it melts ore, until ground, hands and heat set a limit.
    const double share=.018+.016*chance(b.seed,1); double mass=8, own=0, all=0; std::vector<double> need; for (const auto& p:b.plots) { all+=size(p.kind).tonnes; need.push_back(all); }
    const auto whenOf=[&](Kind k) { for (std::size_t i=0;i<b.plots.size();++i) if (b.plots[i].kind==k) return need[i]; return 1e18; }; const double smelts=whenOf(Kind::OreMine), eats=whenOf(Kind::Greenhouse), most=all*1.02; b.mass.push_back(float(mass));
    for (int y=0;y<years;++y) { const double year=landing+y; if (year>=folkEnds) break; mass+=std::clamp(cargo(year)*share*j.landed,2.,4000.); if (mass>smelts) own=std::min(own+.002,.035); mass=std::min(mass*(1+own),most); b.mass.push_back(float(mass)); }
    if (folkEnds<landing+years) b.ended=folkEnds+(mass>smelts ? 12+20*chance(b.seed,2) : mass>eats ? 3 : .6);      // without cargo they last as long as what they grow and mend themselves
    // Each thing is begun when the one before it stands, and stands when all of it has come down.
    std::size_t y=0; double before=0; for (std::size_t i=0;i<b.plots.size();++i) { auto& p=b.plots[i]; while (y+1<b.mass.size() && b.mass[y+1]<before) ++y; const auto next=std::min(y+1,b.mass.size()-1); const double a=b.mass[y], c=b.mass[next]; p.built=i==0 ? landing : b.mass.back()<=before && before>8 ? kNever : landing+double(y)+(c>a ? std::clamp((before-a)/(c-a),0.,1.) : 0); before=need[i]; }
    // Covered ways join every dwelling to the nearest older one of its knot, and each knot to the nearest older knot; roads lead to everything else.
    const auto tunnel=[&](Point a, Point c, double when) { if (when<kNever) b.ways.push_back({a,c,when,true}); }; const auto road=[&](Point a, Point c, double when) { if (when<kNever) b.ways.push_back({a,c,when,false}); }; const auto at=[&](double u, double v) { return turned(u,v,b.turn); }; const Point gate=at(76,-6);
    for (std::size_t i=0;i<b.plots.size();++i) { const auto& p=b.plots[i]; const Point here{p.x,p.z}; const bool heart=p.kind==Kind::Dome; if (knot[i]>=0) { double near=1e18; Point to=here; bool own=false; for (std::size_t k=0;k<i;++k) if (knot[k]>=0) { const bool same=knot[k]==knot[i]; const double d=std::hypot(b.plots[k].x-p.x,b.plots[k].z-p.z); if ((same && !own) || (same==own && d<near)) { near=d; own=same; to={b.plots[k].x,b.plots[k].z}; } } if (near<1e18) tunnel(to,here,p.built); if (heart) { int n=0; for (std::size_t k=0;k<b.plots.size() && n<5;++k) if (knot[k]==knot[i] && k!=i) { tunnel(here,{b.plots[k].x,b.plots[k].z},std::max(p.built,b.plots[k].built)); ++n; } } continue; }
        switch (p.kind) { case Kind::RoverPark: road(here,gate,p.built); break; case Kind::Lander: case Kind::LandingPad: road(gate,here,p.built); break; case Kind::IceMine: road(gate,at(-60,-470),p.built); road(at(-60,-470),at(-ice*.62,-60),p.built); road(at(-ice*.62,-60),here,p.built); break; case Kind::Refinery: case Kind::OreMine: case Kind::CaveShelter: road(at(-ice*.62,-60),here,p.built); break; case Kind::Reactor: road(at(-60,-470),here,p.built); break; default: break; } }
    std::erase_if(b.plots,[](const Plot& p) { return !(p.built<kNever); });
    return b;
}

/// The base in a year as a town: only what has been begun, `progress` tells how far. Its lights go out when it is given up; walls stand as they are, for nothing wears them down.
inline nation::Town town(const Base& b, double year) {
    nation::Town t; t.id=std::uint32_t(b.moon.body); t.body=b.moon.body; t.dir=b.site.dir; t.founded=b.landing; t.ended=b.ended; t.material=nation::Material::Metal; t.stock.ice=b.moon.icy ? 1 : .4; t.stock.ore=b.moon.icy ? .2 : .7; t.stock.stone=b.moon.icy ? .1 : 1; if (year<b.landing) return t;
    double beds=0, power=0, jobs=0; const double until=std::min(year,b.ended); for (std::size_t i=0;i<b.plots.size();++i) { Plot p=b.plots[i]; if (p.built>until) break; const double stands=i+1<b.plots.size() ? std::max(b.plots[i+1].built,p.built+.08) : p.built+1; p.progress=std::clamp((until-p.built)/(stands-p.built),0.,1.); if (i==0) p.progress=1; if (p.progress>=1) { beds+=p.beds; jobs+=p.jobs; power+=p.kind==Kind::SolarField ? 1 : p.kind==Kind::Reactor ? 6 : 0; }
        t.radius=std::max(t.radius,std::hypot(p.x,p.z)+p.width/2); t.plots.push_back(p); }
    if (b.alive(year)) { t.population=std::max(2,int(beds*(.72+.2*detail::ramp(0,60,year-b.landing)))); t.power=detail::ramp(0,.6,power/std::max(beds/12,1.)); t.wealth=detail::ramp(0,4000,b.tonnes(year)); double left=t.population, work=t.population*.8; for (auto& p:t.plots) { p.sleepers=int(std::min(left,double(p.beds))); left-=p.sleepers; p.workers=int(std::min(work,double(p.jobs))); work-=p.workers; } }
    t.version=detail::mix(std::uint64_t(t.plots.size())*131+(t.plots.empty() ? 0 : std::uint64_t(t.plots.back().progress*20))+(b.alive(year) ? 1u<<20 : 0u)); return t;
}

// ----- how one moves where little weight holds and no air slows ----------------------------------------------------------------------------------------------

/// Going on foot: long low leaps. Speed at a Froude number of 1.2, between a walk and a run; leaps no higher than a hand's breadth under the knee.
struct Gait { double speed=1, rise=.1, air=.3, ground=.35, stride=1; };      // m/s; m; seconds in the air and on the ground; m from one landing to the next
inline Gait gait(double g, double leg=.92) { Gait o; o.speed=std::clamp(std::sqrt(1.2*g*leg),.18,3.4); const double up=std::min(std::sqrt(2*g*.24),.62); o.rise=up*up/(2*g); o.air=2*up/g; o.ground=.28+.12*std::min(o.air,2.); o.stride=o.speed*(o.air+o.ground*.6); return o; }
/// Where a walker is in his leap: metres he is up, share of the leap; below zero share: on the ground, bending his knees.
struct Leap { double up=0, share=0, along=0; int step=0; };
inline Leap leap(const Gait& w, double seconds) {
    const double all=w.air+w.ground, n=std::floor(seconds/all), t=seconds-n*all; Leap o; o.step=int(std::fmod(n,2)); const double g=8*w.rise/(w.air*w.air), fly=w.speed*w.air;
    if (t<w.ground) { const double k=t/w.ground; o.share=-1+k; o.up=-.07*dmath::sin(kPi*k); o.along=n*w.stride+(w.stride-fly)*k; } else { const double q=t-w.ground; o.share=q/w.air; o.up=.5*g*q*(w.air-q); o.along=n*w.stride+(w.stride-fly)+w.speed*q; } return o;
}
/// A rover leaves the ground on a bump rounder than v*v/g: with bumps of 8 m it goes no faster than this.
inline double roverSpeed(double g) { return std::clamp(std::sqrt(g*8),.35,5.5); }
/// Dust from a wheel flies as a stone does, along a parabola, and falls in a sheet: no cloud hangs behind. Metres from where it left after t seconds; false: it is down.
inline bool thrown(double g, double ahead, double up, double t, double& x, double& y) { x=ahead*t; y=up*t-.5*g*t*t; return y>=0; }

/// How bright the base is from its planet on a dark night, as astronomers count: 6 is the last a man sees. Lamps of `watts` that give 90 lumens each, half of it upwards from bright ground.
inline double magnitude(double watts, double far) { const double lux=watts*90*.35/(kPi*far*far); return lux>0 ? -14.18-2.5*dmath::log(lux)/2.302585092994046 : 99; }
/// Watts of light a base burns outside and through its domes.
inline double lamps(const nation::Town& t) { double w=0; for (const auto& p:t.plots) if (p.progress>=1) w+=p.kind==Kind::Dome ? 1e6 : p.kind==Kind::LandingPad ? 6e4 : p.kind==Kind::Refinery || p.kind==Kind::OreMine ? 9e4 : p.kind==Kind::Greenhouse ? 2e4 : p.kind==Kind::Habitat ? 2500 : 4000; return t.population>0 ? w*std::max(t.power,.15) : 0; }

/// The mirror that melts the soil can be turned to the planet instead: `area` m2 of it send there a piece of the star itself, spread as wide as the star is seen, `half` rad.
/// flux: light of the star there beside that of the Sun on the Earth. In magnitudes; lamps are lost at such a distance, this is not.
inline double glint(double area, double flux, double half, double far) { const double r=half*far, lux=128000*flux*area*.85/(kPi*r*r); return lux>0 ? -14.18-2.5*dmath::log(lux)/2.302585092994046 : 99; }
/// It goes over the whole planet, so that every place there sees it once in kSweep seconds, for as long as the spot takes to pass. t: seconds; 0 dark .. 1.
inline constexpr double kSweep=24, kGlass=80;
inline double sweep(double t, double half, double wide) { const double p=t/kSweep-std::floor(t/kSweep), w=std::clamp(half/std::max(wide,1e-6)*.5,.03,.2), k=std::clamp(1-std::fabs(p-.5)/w,0.,1.); return k*k*(3-2*k); }

/// What the numbers of a moon say of its base, so that the ground (MoonGround.h) and what stands on it (MoonBase.h) come from the same plan.
struct Told { double lat=0, lon=0, lit=.5, iceFar=1300, iceWay=0, landing=0, landed=.3, night=1e6, cargo=1500, more=90; std::uint64_t seed=1; double year=0; Manner manner=Manner::Cast; };      // cargo, more: tonnes in the first year and how many more each year after
inline V direction(double lat, double lon) { const double a=lat*kPi/180, o=lon*kPi/180; return {dmath::cos(a)*dmath::cos(o),dmath::sin(a),-dmath::cos(a)*dmath::sin(o)}; }
inline Base base(const Moon& m, const Told& t) { Judged j; j.moon=m; j.landed=t.landed; j.night=t.night; Site s; s.dir=direction(t.lat,t.lon); s.lit=t.lit; s.iceFar=t.iceFar; s.iceWay=t.iceWay; return grow(m,j,s,t.seed,t.landing,[&](double y) { return t.cargo+t.more*std::max(y-t.landing,0.); }); }
/// The record of a base as a file keeps it (`moonbase` of a moon in systems.json): number(name) gives one of its numbers, `radius` is that of the moon. The ground and the forms both read it here.
struct Stored { Moon moon; Told told; unsigned people=1; };
inline Stored stored(const std::function<double(const char*)>& number, double radius) {
    Stored o; auto& t=o.told; auto& m=o.moon; m.radius=radius; m.gravity=number("gravity"); m.far=number("farKm")*1000; m.icy=number("icy")>.5; t.lat=number("lat"); t.lon=number("lon"); t.lit=number("lit"); t.iceFar=number("iceFar"); t.iceWay=number("iceWay"); t.landed=number("landed"); t.night=number("night"); t.cargo=number("cargo"); t.more=number("more"); t.seed=std::uint64_t(number("seed")); t.year=number("year"); t.manner=Manner(std::clamp(int(number("manner")),0,3)); o.people=unsigned(number("people")); return o;
}

} // namespace aiverse::genesis::lunar
