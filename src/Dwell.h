#pragma once
// GENESIS, how a place where people live comes to be: where the next house goes, where feet tread out a way, what they put up together and why. There is no plan of a
// town here and no list of buildings. A household looks for the spot where a year costs it least: water, field, neighbours, warmth, flood, steep ground, what it
// would stand in the way of. Everybody walks where it is quickest, and what is walked on becomes quicker. What several need is done at home, by a few together or by
// all, under the open sky or under a roof, whatever leaves most; one place may serve many needs. Names are given afterwards, by what a place does.
//
//   const auto land=dwell::land(128,5,high,water,good);         // a square of ground, metres; functions of metres east and north of its middle
//   const auto told=dwell::live(land,{place,body,mores},life,from,to);     // life(year): what a year is like then and what house they build (Life)
//   told.sites: every house and common place with place, turn, years, sizes and reasons; told.ways, told.rings, told.fields: by year; told.years: the reckoning; told.events
//
// Everything is counted in hours of bare hands a year, as in Shelter.h. Physical: ways over the ground, walking and carrying, digging, surfaces and volumes. Estimates,
// all in kGuess and `demands`: what neighbours help and disturb, what stores lose, what a meeting is worth, how often strangers come to rob.
// Where trees are told (land's last argument), a house may stand in the open, among trunks or up on them, whatever leaves most (src/Grove.h). Who flies treads no paths,
// and a ring keeps nobody out who comes through the air.
// Rough: one square of ground, some hundreds of buildings; a large city is not told house by house. No engine, no files; chance only in how long a house lasts.
#include "DetMath.h"
#include "Dig.h"
#include "Grove.h"
#include "Shelter.h"
#include "Taste.h"
#include "Woods.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <queue>
#include <string>
#include <vector>

namespace aiverse::genesis::dwell {
using nation::Said; using shelter::kPi; using shelter::kHours;

// ---- The ground ---------------------------------------------------------------------------------------------------------------------------------------

using Map=std::function<double(double,double)>;
inline constexpr int kSectors=24, kFar=24; inline constexpr double kFarStep=150;       // fields lie in sectors about the place, in steps of that many metres
/// wet: metres of open water; good: 0..1, how well it bears; stands: metres of height over what lies about it, 60 m round; far: of every sector and step how much of it bears; table: level of the water in the ground; wood: 0..1, how full of trees, empty: nobody has said.
struct Land { int n=0; double c=5; std::vector<float> high, wet, east, north, stands, wood; std::array<std::array<float,kFar>,kSectors> far{}; double table=0;
    int at(int x, int y) const { return y*n+x; } bool in(int x, int y) const { return x>=0 && y>=0 && x<n && y<n; } double m(int i) const { return (i+.5-n*.5)*c; } int cell(double v) const { return std::clamp(int(std::floor(v/c+n*.5)),0,n-1); }
    double steep(int i) const { return std::sqrt(double(east[std::size_t(i)])*east[std::size_t(i)]+double(north[std::size_t(i)])*north[std::size_t(i)]); } };
/// good is asked out to kFar*kFarStep metres, high, water and wood only on the square.
inline Land land(int n, double c, const Map& high, const Map& water, const Map& good, const Map& wood={}) {
    Land l; l.n=n; l.c=c; const auto N=std::size_t(n)*std::size_t(n); for (auto* v:{&l.high,&l.wet,&l.east,&l.north,&l.stands}) v->assign(N,0); if (wood) for (int y=0;y<n;++y) for (int x=0;x<n;++x) l.wood.push_back(float(water(l.m(x),l.m(y))>0 ? 0 : std::clamp(wood(l.m(x),l.m(y)),0.,1.)));
    for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const auto i=std::size_t(l.at(x,y)); l.high[i]=float(high(l.m(x),l.m(y))); l.wet[i]=float(std::max(0.,water(l.m(x),l.m(y)))); }
    const auto h=[&](int x, int y) { return double(l.high[std::size_t(l.at(std::clamp(x,0,n-1),std::clamp(y,0,n-1)))]); };
    const int r=std::max(1,int(60/c)); for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const auto i=std::size_t(l.at(x,y)); l.east[i]=float((h(x+1,y)-h(x-1,y))/(2*c)); l.north[i]=float((h(x,y+1)-h(x,y-1))/(2*c)); double s=0; for (int k=0;k<8;++k) s+=h(x+int(std::lround(r*dmath::cos(k*kPi/4))),y+int(std::lround(r*dmath::sin(k*kPi/4)))); l.stands[i]=float(h(x,y)-s/8); }
    for (int s=0;s<kSectors;++s) for (int k=0;k<kFar;++k) { double v=0; for (int q=0;q<4;++q) { const double a=2*kPi*(s+.25+.5*(q&1))/kSectors, d=(k+.25+.5*(q>>1))*kFarStep; v+=std::clamp(good(d*dmath::cos(a),d*dmath::sin(a)),0.,1.)/4; } l.far[std::size_t(s)][std::size_t(k)]=float(v); }
    double low=1e18; bool any=false; for (std::size_t i=0;i<N;++i) if (l.wet[i]>0) { any=true; low=std::min(low,double(l.high[i])+l.wet[i]); } if (!any) for (std::size_t i=0;i<N;++i) low=std::min(low,double(l.high[i])-3); l.table=low; return l;
}

// ---- Who and when -------------------------------------------------------------------------------------------------------------------------------------

struct People { shelter::Place place; shelter::Body body; taste::Mores mores; double births=.012; int most=1500; std::uint64_t seed=1; grove::Stand stand{}; grove::Mover mover{}; std::vector<grove::Beast> beasts{}; };      // seed: of what is luck, one for every teller of this planet (src/Own.h), none of our own; births: growth a year where there is plenty; most: people that are still told one by one; stand: the trees; mover: how a body gets about; beasts: who hunts them, none: something that walks
/// The house of a year as Shelter.h or Cells.h found it. wallHours: for a square metre of its outside, what common places are reckoned with; mass: number of its shape, for a scene.
struct House { double wide=5, deep=5, high=2.5, heads=5, hours=300, lasts=20, wallHours=3, loss=.35, burns=.5; bool roof=true; int mass=-1; int storeys=1; double kg=0, net=0; };      // kg: of the whole house; net: hours a year it leaves a head when all is paid; hours: of the whole house; loss: share of a store that spoils in it; burns: 0..1
/// fieldM2: for one head; carry: harvest is carried that much easier than on a back (beasts, carts); heat: 0..10 as weigh::Skill, how much of their work wants a fire; light: the best house out of what may hang in the air, if hangs; burns: kg of wood a head a year.
struct Life { shelter::Time time; House house; double fieldM2=4000, carry=1, heat=0; House light{}; bool hangs=false; double burns=525; };
using Lives=std::function<Life(double year, double landHours)>;
inline House house(const shelter::View& v, double hand) {
    House o; if (v.parts.nothing()) { o.wide=o.deep=2; o.high=0; o.heads=4; o.hours=0; o.lasts=1; o.roof=false; o.loss=.5; o.wallHours=3*hand; return o; }
    o.wide=v.wideM; o.deep=v.deepM; o.high=std::max(.4,v.highM); o.heads=std::max(1.,v.heads); o.hours=v.hours*v.heads; o.lasts=v.lasts; o.storeys=v.storeys; const double skin=2*(v.wideM+v.deepM)*std::max(v.highM,.5)+v.footM2*1.2; o.wallHours=std::max(.5,(v.hours-v.dig)*v.heads/std::max(skin,1.)); o.loss=v.coverOf() ? v.parts.sides==4 ? .14 : .25 : .4;
    double all=1e-9, fed=0; for (int i=0;i<shelter::kFabrics;++i) { o.kg+=v.kg[std::size_t(i)]*v.heads; all+=v.kg[std::size_t(i)]; if (shelter::kFabric[i].burns) fed+=v.kg[std::size_t(i)]; } o.burns=fed/all; return o;
}

// ---- What they need beside a bed ------------------------------------------------------------------------------------------------------------------------

// GIVEN(needs): the five needs beside a bed; to be replaced by what their days show they lack.
/// Not buildings: what has to be done or kept. Where, by how many together and under what is found.
enum class Need : std::uint8_t { Water, Keep, Make, Meet, Dead }; inline constexpr int kNeeds=5;
inline constexpr std::array<Said,kNeeds> kNeedSaid{{{"брать воду","draw water"},{"хранить еду","keep food"},{"работать с огнём и шумом","work with fire and noise"},{"сходиться вместе","come together"},{"хоронить","bury the dead"}}};
enum class Shell : std::uint8_t { Open, Roof, Shut, Dug }; inline constexpr int kShells=4;      // what is over it: the sky, a cover, a cover with walls, ground
inline constexpr std::array<Said,kShells> kShellSaid{{{"под небом","under the sky"},{"под кровлей","under a cover"},{"закрыто со всех сторон","shut all round"},{"в земле","in the ground"}}};
// GIVEN(neighbours): what neighbours, crowding, robbers and meetings are worth in hours; to be replaced by what the lives of the inhabitants show.
/// Every number that is not physics.
struct Guess { double help=90, disturb=26, sick=40, raid=.012, robs=.5, exchange=.16, agree=10, talk=38, tread=900, ahead=40; };      // help: hours a year a head saves with many in earshot; disturb: loses by a neighbour at the wall; raid: a year, of being robbed by others, for the most quarrelsome; robs: of a store and of lives; exchange: of their work saved where many trades are near; agree: hours a head to run a thing together, for every tenfold; talk: hours a head a meeting is worth for every e-fold of people; tread: passes a year that keep ground bare; ahead: years of growth they leave room for within a wall
inline constexpr Guess kGuess{};
/// One need for one head, a year. value: hours lost if it is not met at all; trips; m2, m3: of place while it is used or kept; tool: hours once for the thing it takes, however many use it.
/// home: hours lost at home; loses: under every shell; noise: disturbs others; hates: hours lost where others are loud; far: it wants to be away from beds and water.
struct Demand { double value=0, trips=0, m2=0, m3=0, tool=0, home=0; std::array<double,kShells> loses{}; double noise=0, hates=0, far=0; bool athome=true; };
inline std::array<Demand,kNeeds> demands(const People& p, const Life& q, double people) {
    const auto& pl=p.place; const auto& b=p.body; const auto& t=q.time; const auto ramp=&nation::Ground::ramp; std::array<Demand,kNeeds> o; const double wet=ramp(150,1500,pl.rainMm), cold=ramp(12,-8,pl.warmC-.5*pl.seasonC), hot=ramp(24,38,pl.warmC+pl.seasonC), kin=q.house.heads, food=b.watts*shelter::kYear/1e6*std::min(t.foodHours,3.)*std::max(1.,t.hand*.4);
    { auto& d=o[int(Need::Water)]; d.trips=365*.31*b.kg/std::max(b.loadKg,1.)*(1+hot); d.home=1e9; }           // three tenths of the body's weight a day, to drink, cook and wash
    { auto& d=o[int(Need::Keep)]; const double lean=t.stay<2 ? 0 : std::min(.6,.15+pl.seasonC/30+ramp(700,250,pl.rainMm)*.2), kept=lean*food; d.value=kept; d.trips=t.stay<2 ? 0 : 365/kin*.5; d.m3=lean*b.watts*shelter::kYear/14e6/550*1.6; d.home=kept*q.house.loss; d.loses={kept*(.35+.4*wet),kept*(.12+.12*wet),kept*.035,kept*(.03+.16*wet)}; d.hates=.15*kept; }
    { auto& d=o[int(Need::Make)]; const double loud=(.06+.035*q.heat)*(b.fire ? 1 : .6), hours=t.indoor*kHours*loud; d.value=hours*t.hand; d.trips=std::min(300.,hours/5); d.m2=.35*b.heightM*b.heightM*hours/600; d.tool=30*(1+q.heat*q.heat*1.2)*t.byHand(.4); d.home=.06*hours*t.hand+.12*d.m2*365; const double out=(.25*wet+.3*cold+.12*hot)*d.value; d.loses={out,out*.3,out*.1+.05*hot*d.value,out*.12+.1*d.value}; d.noise=1; }
    { auto& d=o[int(Need::Meet)]; const double bond=p.mores.oneMind ? 0 : .3+p.mores.bond, worth=kGuess.talk*bond*dmath::log(std::max(1.,people/12.))*std::min(2.5,.7+.3*t.hand); d.value=worth; d.trips=6+24*bond*(t.stay>=2); d.m2=.5*b.heightM*b.heightM*.45; d.home=worth; const double out=std::min(.8,.35*wet+.45*cold+.15*hot); d.loses={worth*out,worth*(.45*out),worth*.08,worth*(.1+.1*wet)}; d.hates=.5*worth; d.athome=false; }
    { auto& d=o[int(Need::Dead)]; const double memory=p.mores.oneMind ? .1 : .4+.6*p.mores.memory; d.value=14*memory; d.home=d.value; d.trips=2.5*memory; d.m2=.7*b.heightM*b.heightM/b.lifeYears*60; d.far=1; d.hates=.4*d.value; d.athome=false; if (t.stay<2) d.value=d.home=0; }
    return o;
}

// ---- What came of it -----------------------------------------------------------------------------------------------------------------------------------

/// Why a spot was taken: hours a year for a household it saves against the mean spot they looked at.
enum class Why : std::uint8_t { Water, Field, Company, Quiet, Warmth, Dry, Level, Way, Safe, Shared, Pride, Wood, High }; inline constexpr int kWhys=13;
inline constexpr std::array<Said,kWhys> kWhySaid{{{"близко вода","water is near"},{"близко поле","the field is near"},{"рядом соседи","neighbours in call"},{"тихо","quiet"},{"теплее","warmer"},{"не зальёт","no flood"},{"ровно","level ground"},{"никому не мешает пройти","in nobody's way"},{"за стеной","behind the wall"},{"общая стена","a shared wall"},{"видно издалека","seen from afar"},{"лес рядом не мешает","the wood is no burden"},{"высоко над землёй","high above the ground"}}};
/// A house (needs 0) or a common place. renewed: the year it was last built anew on its own spot. x, y: metres east and north of the middle; turn: of its long side, against the clock from the east; users: heads.
struct Site { int id=0; double x=0, y=0, turn=0, wide=0, deep=0, high=0, below=0, from=0, to=1e9, renewed=0; int users=0, storeys=1, mass=-1; std::uint8_t needs=0; Shell shell=Shell::Shut; double glory=0, joy=0, saves=0, cost=0, holds=0, floor=0, kg=0; int on=0, posts=0; int with=-1; std::array<float,kWhys> why{}; std::array<int,2> led{-1,-1};
    bool home() const { return needs==0; } bool does(Need n) const { return needs>>int(n)&1; } };        // glory: m3 put up for its looks alone, joy: hours a year for a head it is worth; saves, cost: hours a year for all, of a common place; holds: m3 kept; floor: metres from the ground to its floor, held by so many living trunks (on) or posts of its own; kg: of all that hangs there; with: the house whose wall it shares; led: the two strongest of why
struct Way { std::vector<std::array<float,2>> line; double width=1, passes=0; bool paved=false, bridge=false; double from=0, to=1e9; };
struct Ring { std::vector<std::array<float,2>> line; std::vector<std::vector<std::array<float,2>>> dry; std::vector<std::array<float,2>> gates; double high=2, from=0, to=1e9; int inside=0; double saves=0, cost=0, free=0; };        // dry: what of the line has to be built, without the stretches that deep water shuts; free: share of it that water and cliffs give
/// A piece of tended ground, the middle of it, how far it goes from the middle of the place, and between which angles; m2: tended.
struct Field { double x=0, y=0, near=0, far=0, angle=0, wide=0, m2=0, from=0, to=1e9; int sector=0, step=0; };
struct Year { double year=0; int people=0, houses=0, shared=0, left=0; double hereNet=0, awayNet=0, landHours=0, walk=0, wayM=0, pavedM=0; };     // left: heads that went to begin elsewhere; walk: hours a head walks
struct Event { double year=0; std::string ru, en; int site=-1; };
/// A grown tree, by its place; gone: the year it was felled, 1e9 while it stands.
struct Trunk { double x=0, y=0, gone=1e9; };
struct Told { std::vector<Site> sites; std::vector<Way> ways; std::vector<Ring> rings; std::vector<Field> fields; std::vector<Year> years; std::vector<Event> events; std::vector<float> wood; std::vector<Trunk> trunks; };      // wood: what is left of the trees in the last year told, as Land::wood; trunks: the grown ones among them, felled ones too
/// What a place is called, once it stands: from what it does and by how many.
inline Said name(const Site& s) {
    if (s.home()) return s.shell==Shell::Open ? Said{"место для сна","a place to sleep"} : Said{"дом","a house"}; const bool open=s.shell==Shell::Open; int many=0; for (int i=0;i<kNeeds;++i) many+=s.needs>>i&1;
    if (many>1) return s.does(Need::Meet) ? open ? Said{"площадь","a square"} : Said{"общий дом","a common house"} : Said{"общий двор","a common yard"};
    if (s.does(Need::Water)) return {"колодец","a well"}; if (s.does(Need::Keep)) return {"склад","a store"}; if (s.does(Need::Make)) return open ? Said{"рабочий двор","a working yard"} : Said{"мастерская","a workshop"};
    if (s.does(Need::Dead)) return {"кладбище","a burial ground"}; return s.glory>20 ? Said{"святилище","a holy place"} : open ? Said{"место схода","a meeting ground"} : Said{"дом схода","a meeting house"};
}

namespace detail {
inline double soft(double x) { return 1-dmath::exp(-std::max(0.,x)); }
inline double pow(double x, double y) { return x>0 ? dmath::exp(y*dmath::log(x)) : 0; }
inline constexpr int kStep[16][2]{{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{-1,-1},{1,-1},{2,1},{1,2},{-1,2},{-2,1},{-2,-1},{-1,-2},{1,-2},{2,-1}};
struct Home { int site=0; int sector=0, step=0; double heads=5; std::array<int,kNeeds> at{-1,-1,-1,-1,-1}; bool gone=false; };

struct Town {
    const Land& l; const People& p; Told& o; Life q; std::array<Demand,kNeeds> need{}; double year=0, walk=1.3, people=0; int n; std::vector<float> trail, slow, passes, climb, uneven; std::vector<std::uint8_t> paved, bridge, wall, gate; std::vector<int> stood; std::vector<float> near, call, crowd, noise; std::vector<Home> homes; std::vector<int> shared;
    /// Where a floor may hang: at a trunk (b -1), or half way between two.
    struct Spot { double x=0, y=0; int i=0, a=-1, b=-1; };
    /// What is the same at every spot of a year: of the trees, and of a floor so high.
    struct Trees { double degree=0, cold=0, hot=0, under=0, clears=0; };
    struct Rung : grove::Perch { double wild=1, theft=1, rises=1, damp=1, leaves=1; };
    std::array<double,kSectors> taken{}; std::array<int,kSectors> out{}; std::vector<float> toWater; std::array<std::vector<float>,kSectors> toField; std::vector<float> wood; std::vector<Rung> rungs[2]; std::vector<Spot> spots; Trees among; bool trees=false, airy=false; int ring=-1; double missed=0, feared=0, landHours=0, awayNet=0; std::array<bool,4> said{}; std::array<std::array<double,16>,kNeeds> told_{};
    Town(const Land& a, const People& b, Told& t, bool walks=true) : l(a), p(b), o(t), n(a.n) { const auto N=std::size_t(n)*std::size_t(n); for (auto* v:{&trail,&slow,&passes,&near,&call,&crowd,&noise}) v->assign(N,0); for (auto* v:{&paved,&bridge,&wall,&gate}) v->assign(N,0); stood.assign(N,-1); wood=l.wood; trees=!wood.empty(); airy=p.mover.flies(); if (!walks) return; stand();
        // How much longer every step takes for its slope: the ground does not change.
        uneven.assign(N,1.f); for (int i=0;i<n*n;++i) { double v=0; for (int o_=0;o_<2;++o_) { const double w=o_ ? 11 : 29, x=l.m(i%n)/w, y=l.m(i/n)/w, fx=std::floor(x), fy=std::floor(y), u=x-fx, q_=y-fy, a=u*u*(3-2*u), b=q_*q_*(3-2*q_); const auto at=[&](int e, int g) { return taste::detail::chance(std::uint64_t(std::int64_t(fx)+e+4096),std::uint64_t(std::int64_t(fy)+g+4096),std::uint64_t(o_)); }; v+=(at(0,0)*(1-a)+at(1,0)*a)*(1-b)+(at(0,1)*(1-a)+at(1,1)*a)*b; } uneven[std::size_t(i)]=float(.75+.5*v*.5); }      // tussocks, stones, thickets: a quarter either way, until feet have made it even
        climb.assign(N*16,0.f); const double heavy=airy ? 0 : 3.2*std::sqrt(p.place.gravity/9.81); for (int i=0;i<n*n;++i) for (int k=0;k<16;++k) { const int X=i%n+kStep[k][0], Y=i/n+kStep[k][1]; if (!l.in(X,Y)) continue; const double len=(k<4 ? 1 : k<8 ? 1.41421356 : 2.23606798)*l.c, up=std::fabs(double(l.high[std::size_t(l.at(X,Y))])-l.high[std::size_t(i)])/len; climb[std::size_t(i)*16+std::size_t(k)]=float(.5*len*dmath::exp(std::min(heavy*up,6.))); }
        // Where they leave the square towards the fields of each sector: the point of its edge that is easiest to stand on.
        for (int s=0;s<kSectors;++s) { double best=1e18; for (int k=-3;k<=3;++k) { const double a=2*kPi*(s+.5+k*.12)/kSectors, cx=dmath::cos(a), cy=dmath::sin(a), r=(n*.5-2)*l.c/std::max(std::fabs(cx),std::fabs(cy)); const int i=l.at(l.cell(r*cx),l.cell(r*cy)); const double v=l.steep(i)*3+(l.wet[std::size_t(i)]>.3 ? 10 : 0)+std::abs(k)*.02; if (v<best) { best=v; out[std::size_t(s)]=i; } } } }
    double value(double hours) const { return hours*q.time.hand; }
    double pay(double hours, double lasts) const { return hours*(1/std::max(lasts,.5)+1/std::max(std::min(q.time.patience,std::max(q.time.stay,.5)),.1)); }

    // ----- ways
    /// Seconds for a metre over a cell on level ground. Untrodden ground holds the foot, water more; deep water is swum or crossed on a raft.
    void ground() { if (airy) { std::fill(slow.begin(),slow.end(),float(1/p.mover.flyMps)); return; } for (int i=0;i<n*n;++i) { const auto I=std::size_t(i); const double wood_=trees ? wood[I] : p.place.trees; double f=1+((.28+.5*wood_+.25*p.place.grow)*uneven[I]+uneven[I]-1)*(1-trail[I]); if (paved[I]) f=.86; if (bridge[I]) f=1; else if (l.wet[I]>1) f=9; else if (l.wet[I]>.02) f=2.2+3*l.wet[I]; if (wall[I] && !gate[I]) f=60; if (stood[I]>=0) f=40; slow[I]=float(f/walk); } }
    /// Seconds from the nearest of `from` to everywhere; back: the way.
    void reach(const std::vector<int>& from, std::vector<float>& far, std::vector<int>* back=nullptr) const {
        far.assign(std::size_t(n*n),1e9f); if (back) back->assign(std::size_t(n*n),-1); using Q=std::pair<float,int>; std::priority_queue<Q,std::vector<Q>,std::greater<Q>> line; for (int i:from) { far[std::size_t(i)]=0; line.push({0.f,i}); }
        while (!line.empty()) { const auto [d,i]=line.top(); line.pop(); if (d>far[std::size_t(i)]) continue; const int x=i%n, y=i/n; for (int k=0;k<16;++k) { const int X=x+kStep[k][0], Y=y+kStep[k][1]; if (!l.in(X,Y)) continue; const int j=l.at(X,Y); float s=slow[std::size_t(j)]; if (k>=8) { const int a=l.at(x+kStep[k][0]/2,y+kStep[k][1]/2), b=l.at(X-kStep[k][0]/2,Y-kStep[k][1]/2); s=(s+std::max(slow[std::size_t(a)],slow[std::size_t(b)]))*.5f; }
            const float flat=float((k<4 ? .5 : k<8 ? .70710678 : 1.11803399)*l.c), v=d+(s+slow[std::size_t(i)])*(bridge[std::size_t(j)] ? flat : climb[std::size_t(i)*16+std::size_t(k)]); if (v<far[std::size_t(j)]) { far[std::size_t(j)]=v; if (back) (*back)[std::size_t(j)]=i; line.push({v,j}); } } } }
    /// Walks from i back along the way and counts.
    void tread(int i, const std::vector<int>& back, double times) { for (int k=0;k<n*8 && i>=0;++k) { passes[std::size_t(i)]+=float(times); const int j=back[std::size_t(i)]; if (j>=0) { const int x=i%n, y=i/n, X=j%n, Y=j/n; if (std::abs(X-x)+std::abs(Y-y)==3) passes[std::size_t(l.at(x+(X-x)/2,y+(Y-y)/2))]+=float(times); } i=j; } }
    int door(const Site& s) const { const double r=s.deep*.5+l.c*.8; return l.at(l.cell(s.x+r*dmath::sin(s.turn)),l.cell(s.y-r*dmath::cos(s.turn))); }

    // ----- what stands
    template<class F> void under(const Site& s, double more, F&& f) const { const double c=dmath::cos(s.turn), z=dmath::sin(s.turn), a=s.wide*.5+more, b=s.deep*.5+more, r=std::sqrt(a*a+b*b); const int x0=l.cell(s.x-r), x1=l.cell(s.x+r), y0=l.cell(s.y-r), y1=l.cell(s.y+r); bool any=false; for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const double dx=l.m(x)-s.x, dy=l.m(y)-s.y; if (std::fabs(dx*c+dy*z)<=a && std::fabs(-dx*z+dy*c)<=b) { any=true; f(l.at(x,y)); } } if (!any) f(l.at(l.cell(s.x),l.cell(s.y))); }
    /// Two oblongs with less than `gap` between them.
    static bool touch(const Site& a, const Site& b, double gap) { if (a.floor>=b.floor+b.high+gap || b.floor>=a.floor+a.high+gap) return false; const auto side=[&](const Site& s, const Site& t) { const double c=dmath::cos(s.turn), z=dmath::sin(s.turn), dx=t.x-s.x, dy=t.y-s.y, u=std::fabs(dmath::cos(t.turn-s.turn)), v=std::fabs(dmath::sin(t.turn-s.turn)); return std::fabs(dx*c+dy*z)>=(s.wide+t.wide*u+t.deep*v)*.5+gap || std::fabs(-dx*z+dy*c)>=(s.deep+t.wide*v+t.deep*u)*.5+gap; }; return !side(a,b) && !side(b,a); }
    void stamp(std::vector<float>& to, double x, double y, double r, double v) { const int k=int(3*r/l.c)+1, X=l.cell(x), Y=l.cell(y); for (int b=std::max(0,Y-k);b<=std::min(n-1,Y+k);++b) for (int a=std::max(0,X-k);a<=std::min(n-1,X+k);++a) { const double dx=l.m(a)-x, dy=l.m(b)-y; to[std::size_t(l.at(a,b))]+=float(v*dmath::exp(-(dx*dx+dy*dy)/(r*r))); } }
    double earshot() const { return 45*std::sqrt(p.body.heightM/1.7)*std::sqrt(std::clamp(p.place.airDense/1.22,.2,3.)); }
    /// Puts a site on the maps of who is near, or takes it off.
    void mark(int id, int sign) { const auto& s=o.sites[std::size_t(id)]; if (sign>0) { if (s.shell!=Shell::Open && s.floor<p.body.heightM*1.3) under(s,0,[&](int i) { stood[std::size_t(i)]=id; }); if (trees && s.floor<=0) under(s,3,[&](int i) { wood[std::size_t(i)]=0; }); } else for (int& i:stood) if (i==id) i=-1; if (s.home()) { stamp(near,s.x,s.y,220,sign*s.users); stamp(call,s.x,s.y,earshot(),sign*s.users); stamp(crowd,s.x,s.y,9+.8*s.wide,sign*s.users); } else if (s.does(Need::Make)) stamp(noise,s.x,s.y,28,sign*s.users); if (s.does(Need::Dead)) stamp(noise,s.x,s.y,22,sign*s.users*.5); }

    // ----- where a house goes
    struct Costs { std::array<double,kWhys> v{}; double all() const { double s=0; for (double x:v) s+=x; return s; } };
    /// How far the edge of the square lies in a sector, and the cell where they work: in it, or where they leave the square.
    double rim(int s) const { const double a=2*kPi*(s+.5)/kSectors; return (n*.5-2)*l.c/std::max(std::fabs(dmath::cos(a)),std::fabs(dmath::sin(a))); }
    int work(int s, int k) const { const double a=2*kPi*(s+.5)/kSectors, d=(k+.5)*kFarStep; if (d>=rim(s)) return out[std::size_t(s)]; const int i=l.at(l.cell(d*dmath::cos(a)),l.cell(d*dmath::sin(a))); return l.wet[std::size_t(i)]>1 ? out[std::size_t(s)] : i; }
    double workdays() const { return std::max(20.,260*q.time.farm*std::min(1.,q.time.stay)); }
    /// Hours a year for one head that lives at a cell and works in a field of that sector so many steps out.
    double field(int i, int s, int k) const { const double a=2*kPi*(s+.5)/kSectors, d=(k+.5)*kFarStep, dx=l.m(i%n)-d*dmath::cos(a), dy=l.m(i/n)-d*dmath::sin(a), pace=walk*std::sqrt(std::max(1.,q.time.speed)), way=d<rim(s) ? 1.35*std::sqrt(dx*dx+dy*dy)/pace : toField[std::size_t(s)][std::size_t(i)]+(d-rim(s))*1.1/pace, loads=q.fieldM2>0 ? p.body.watts*shelter::kYear/14e6/(p.body.loadKg*q.carry) : 0; return value((workdays()*.55+loads)*2*way/3600); }
    /// Everybody has some plots in every field of the place, and a third of them in one that is his own.
    static constexpr double kCommon=.65; std::vector<float> common; std::array<int,kSectors> half{};
    void fields() { std::array<double,kSectors> w=taken; double all=0; for (double v:w) all+=v; if (all<=0) { const double wants=people*q.fieldM2; int k=0; for (;k<kFar-1;++k) { double a=0; for (int s=0;s<kSectors;++s) a+=bears(s,k); if (a>=wants) break; } for (int s=0;s<kSectors;++s) all+=w[std::size_t(s)]=bears(s,k); } common.assign(std::size_t(n*n),0.f); if (all<=0) return;
        for (int s=0;s<kSectors;++s) { const auto S=std::size_t(s); if (w[S]<=0) continue; int k=0; while (k<kFar-1 && bears(s,k)<w[S]*.5) ++k; half[S]=k; for (int i=0;i<n*n;++i) common[std::size_t(i)]+=float(w[S]/all*field(i,s,k)); } }
    Costs costs(int i, double heads, int sector, int step) const {
        const auto I=std::size_t(i); Costs c; const auto& b=p.body; const auto& pl=p.place; const auto& h=q.house; const auto set=[&](Why w, double v) { c.v[std::size_t(w)]=v*heads; };
        double wet=toWater[I]; for (int s:shared) if (o.sites[std::size_t(s)].does(Need::Water)) { const auto& w=o.sites[std::size_t(s)]; const double dx=l.m(i%n)-w.x, dy=l.m(i/n)-w.y; wet=std::min(wet,1.25*std::sqrt(dx*dx+dy*dy)/walk); } set(Why::Water,value(need[0].trips*2*wet*1.15/3600)); set(Why::Field,(1-kCommon)*field(i,sector,step)+kCommon*common[I]);
        const double danger=pl.beasts*(b.fire ? .6 : 1)*(people>400 ? .5 : 1), c0=call[I]+heads, bond=p.mores.oneMind ? 1.4 : .5+p.mores.bond; set(Why::Company,(kGuess.help*bond+danger*8*365/6.*.35)*dmath::exp(-c0/22)*std::min(q.time.hand,3.)-kGuess.exchange*q.time.indoor*kHours*q.time.hand*soft(near[I]/260));
        set(Why::Quiet,disturbs()*dmath::log(1+crowd[I]/7)+need[int(Need::Make)].value*.6*soft(noise[I]/30)+h.burns*soft(crowd[I]/20)*(pl.oxygen<.16 ? 0 : .012*(1+20*nation::Ground::ramp(.21,.36,pl.oxygen)))*h.hours/h.heads);
        // Slopes to the sun are warmer, tops are blown on, hollows gather cold air. An hour for a degree follows from the food or fire it takes.
        const double cold=nation::Ground::ramp(16,-6,pl.warmC-.6*pl.seasonC), hot=nation::Ground::ramp(20,34,pl.warmC+.6*pl.seasonC), sun=-l.north[I]*(.5+.5*pl.clear)*9, top=std::clamp(l.stands[I]/6.,-1.5,1.5); const double degree=16*std::min(q.time.hand,3.)*b.skinM2/1.8; set(Why::Warmth,degree*(cold*(1.6*std::max(top,0.)*pl.windMps/3.5+1.2*std::max(-top,0.)-std::clamp(sun,-3.,3.))+hot*(std::clamp(sun,-3.,3.)-1.0*top)));
        const double over=l.high[I]-l.table, flood=.9+1.4*nation::Ground::ramp(300,1800,pl.rainMm), often=.35*dmath::exp(-std::max(0.,over)/(flood*.45)); set(Why::Dry,often*(h.hours/h.heads*.5+60*q.time.hand)+30*dmath::exp(-std::max(0.,over)/.8));
        const double cut=h.wide*h.deep*h.deep*l.steep(i)/8; set(Why::Level,pay(cut*(q.time.digSoil>0 ? q.time.digSoil : 2)*q.time.byHand(.8)*1.6,60)/h.heads+(l.steep(i)>.5 ? 400*(l.steep(i)-.5) : 0));
        set(Why::Way,value(passes[I]*h.wide*.7/walk/3600)/heads); set(Why::Safe,ring>=0 && !inside(i) ? robbed()*.8 : 0); if (trees && wood[I]>0) wooded(c,i,heads,0); set(Why::Pride,p.mores.oneMind ? 0 : -q.time.charm*q.time.spare*kHours*.12*p.mores.rival*std::clamp(top,-1.,1.)); return c;
    }
    double disturbs() const { const double kind=p.mores.oneMind ? .15 : 1.25-.7*p.mores.bond; return (kGuess.disturb*kind+kGuess.sick*p.place.rainMm/900*.5)*std::min(q.time.hand,4.); }
    /// Hours a head is spared because neighbours are over it or under it and so further off than the map says.
    double apart(int i, double floor) const { double all=crowd[std::size_t(i)], less=0; const double x=l.m(i%n), y=l.m(i/n); for (const auto& h:homes) if (!h.gone) { const auto& t=o.sites[std::size_t(h.site)]; const double r=9+.8*t.wide, dx=t.x-x, dy=t.y-y, dz=t.floor-floor, d=dx*dx+dy*dy; if (dz!=0 && d<9*r*r) less+=t.users*dmath::exp(-d/(r*r))*(1-dmath::exp(-dz*dz/(r*r))); } all=std::max(all,0.); return disturbs()*(dmath::log(1+all/7)-dmath::log(1+std::max(0.,all-less)/7)); }
    /// What trees about it change, for a floor that high: shade, still air, damp and falling trees, the work of clearing. How far one sees and how one walks there is in the ways.
    void wooded(Costs& c, int i, double heads, double floor, double leaves=1) const {
        const double w=wood[std::size_t(i)]; const auto& pl=p.place; const auto& a=among; const double still=1-grove::wind(p.stand,w,floor), shade=w*std::clamp(2-2*floor/p.stand.tallM,0.,1.);
        c.v[int(Why::Warmth)]+=heads*a.degree*(-a.cold*still*1.6*pl.windMps/3.5+a.hot*(still-shade*.35*pl.sunK)+a.cold*shade*.1*pl.sunK); const auto& h=q.house; const double m2=h.wide*h.deep/h.heads*heads;
        c.v[int(Why::Wood)]+=w*leaves*a.under*heads+(floor>0 ? 0 : pay(w*a.clears*(m2+4*std::sqrt(m2)*3),60)); }
    /// The floors they could hang this year, by height; [1] on trunks, [0] on posts of their own.
    void raise() {
        for (auto& v:rungs) v.clear(); if (!trees) return; const auto& pl=p.place; among={16*std::min(q.time.hand,3.)*p.body.skinM2/1.8,nation::Ground::ramp(16,-6,pl.warmC-.6*pl.seasonC),nation::Ground::ramp(20,34,pl.warmC+.6*pl.seasonC),grove::under(p.stand,pl,p.body,q.time,q.house.hours/q.house.heads),grove::clears(p.stand,q.time)}; if (!q.hangs) return; const auto& h=q.light; const double most=p.stand.any() ? std::max(6.,p.stand.tallM*.75) : 6; const grove::Where w{p.place,p.body,q.time,p.stand,p.mover,p.beasts}; const grove::Load load{h.wide*h.deep,h.high,h.heads,h.kg};
        for (double at=.6*p.body.heightM;at<most;at*=1.25) for (int living=0;living<2;++living) if (living || at<=6) { Rung o; static_cast<grove::Perch&>(o)=grove::perch(w,load,at,living!=0); o.wild=wild(at); o.theft=grove::robbed(p.mover,at); o.rises=dmath::exp(-at/deluge()); o.damp=dmath::exp(-at/.8); o.leaves=1-soft(at/2.5); if (o.no==grove::No::None) rungs[std::size_t(living)].push_back(o); } }
    /// What it costs `heads` to live on that floor and not on the ground, whose costs are c: the same sum, and hours for the other house.
    Costs lifted(const Costs& ground, int i, double heads, const Rung& r) const {
        const auto I=std::size_t(i); Costs c=ground; const double part=heads/q.light.heads, over=l.high[I]-l.table, often=.35*std::min(1.,dmath::exp(-over/deluge())*r.rises), damp=std::min(1.,dmath::exp(-over/.8)*r.damp), left=away(r.wild,r.theft); const auto& h=q.light;
        c.v[int(Why::Dry)]=heads*(often*(h.hours/h.heads*.5+60*q.time.hand)+30*damp); c.v[int(Why::Level)]=0; if (r.h>1.3*p.body.heightM) c.v[int(Why::Way)]=0; c.v[int(Why::Safe)]=ground.v[int(Why::Safe)]*left;
        if (wood[I]>0) { Costs a, b; wooded(a,i,heads,0); wooded(b,i,heads,r.h,r.leaves); for (auto k:{Why::Warmth,Why::Wood}) c.v[int(k)]+=b.v[int(k)]-a.v[int(k)]; } c.v[int(Why::High)]=(pay(r.once,h.lasts*1.5)+r.year)*part+(q.house.net-h.net)*heads-heads*robbed()*.8*(1-left); return c; }
    /// Trunks stand as far apart as their crowns are wide, not in rows; of a thin wood some are missing.
    void stand() {
        if (!trees || !p.stand.any()) return; const auto luck=[&](int k, int what) { std::uint64_t h=(std::uint64_t(k)*8+std::uint64_t(what))^(p.seed*0x9e3779b97f4a7c15ull); h=(h^(h>>30))*0xbf58476d1ce4e5b9ull; h=(h^(h>>27))*0x94d049bb133111ebull; return double((h^(h>>31))>>11)/9007199254740992.; };
        const double S=std::max(p.stand.apartM,2.), side=n*l.c, from=-side*.5; const int m=int(side/S); for (int k=0;k<m*m;++k) { const double x=from+(k%m+.15+.7*luck(k,0))*S, y=from+(k/m+.15+.7*luck(k,1))*S; const int i=l.at(l.cell(x),l.cell(y)); if (luck(k,2)<wood[std::size_t(i)]) o.trunks.push_back({x,y}); }
        for (int a=0;a<int(o.trunks.size());++a) { const auto& t=o.trunks[std::size_t(a)]; spots.push_back({t.x,t.y,l.at(l.cell(t.x),l.cell(t.y)),a,-1}); }
        for (int a=0;a<int(o.trunks.size());++a) for (int b=a+1;b<int(o.trunks.size());++b) { const auto& t=o.trunks[std::size_t(a)]; const auto& u=o.trunks[std::size_t(b)]; const double dx=t.x-u.x, dy=t.y-u.y; if (dy<-1.2*S*2) break; if (dx*dx+dy*dy<1.44*S*S) { const double x=(t.x+u.x)*.5, y=(t.y+u.y)*.5; spots.push_back({x,y,l.at(l.cell(x),l.cell(y)),a,b}); } } }
    /// Felled where the wood about them is gone; those that bear a house stay.
    void felled() { for (auto& t:o.trunks) { const bool up=wood[std::size_t(l.at(l.cell(t.x),l.cell(t.y)))]>.2; if (!up) t.gone=std::min(t.gone,year); else t.gone=1e9; } }
    bool grown(int i) const { return wood[std::size_t(i)]>.2; }
    /// Can so many trunks be had there?
    bool holds(const Spot& s, int on) const { const auto up=[&](int k) { return o.trunks[std::size_t(k)].gone>1e8; }; if (!up(s.a) || (s.b>=0 && !up(s.b)) || (on==2)!=(s.b>=0)) return false; if (on<3) return true; int have=0; const double r=std::sqrt(double(on))*.7*p.stand.apartM; for (const auto& t:o.trunks) have+=t.gone>1e8 && (t.x-s.x)*(t.x-s.x)+(t.y-s.y)*(t.y-s.y)<r*r; return have>=on; }
    /// Share of raids and beasts that is left for whoever lives so high, 1 on the ground; of beasts alone, of others alone.
    double wild(double h) const { return grove::reached(p.beasts,p.place,p.stand,h); }
    double away(double beasts, double others) const { const double all=robbed(); return all>0 ? ((all-feared)*beasts+feared*others)/all : 1; }
    double deluge() const { return .45*(.9+1.4*nation::Ground::ramp(300,1800,p.place.rainMm)); }      // m a flood rises, as in costs()
    /// Trees burnt, felled for fields and grown again, for dt years; those that bear a house and those about them stay.
    void fell(double dt) {
        if (!trees || !p.stand.any()) return; double low[2]{1e18,1e18}; for (int k=0;k<2;++k) for (const auto& r:rungs[k]) low[k]=std::min(low[k],pay(r.once,q.light.lasts*1.5)+r.year); const bool dear=low[1]<low[0];      // a trunk that saves a neighbour his posts is worth more alive than on the hearth
        const auto g=woods::growth(p.place); const double old=std::max(g.old,.1), back=dt*g.wood/old, cell=l.c*l.c; std::vector<std::uint8_t> keep(wood.size(),0); std::vector<std::pair<float,int>> near_; for (const auto& h:homes) if (!h.gone) { const auto& s=o.sites[std::size_t(h.site)]; if (s.on>0) under(s,p.stand.apartM*(dear ? 2.5 : .6),[&](int i) { keep[std::size_t(i)]=1; }); }
        std::array<std::array<float,4>,kSectors> open{}; for (int s=0;s<kSectors;++s) for (int k=0;k<4;++k) { const double have=bears(s,k)-(k ? bears(s,k-1) : 0), had=k ? bears(s,k-1) : 0; open[std::size_t(s)][std::size_t(k)]=float(have>1 ? .7*std::clamp((taken[std::size_t(s)]-had)/have,0.,1.) : 0); }
        const int m=middle(); const double mx=l.m(m%n), my=l.m(m/n); for (int i=0;i<n*n;++i) { const auto I=std::size_t(i); if (l.wood[I]<=0 || stood[I]>=0) continue; const double x=l.m(i%n), y=l.m(i/n); int s=int(std::floor(dmath::atan2(y,x)/(2*kPi)*kSectors)); s=(s%kSectors+kSectors)%kSectors; const int k=std::min(3,int(std::sqrt(x*x+y*y)/kFarStep));
            const float full=keep[I] ? l.wood[I] : l.wood[I]*(1-open[std::size_t(s)][std::size_t(k)]); wood[I]=std::min(full,wood[I]+float(back)*l.wood[I]); if (!keep[I] && wood[I]>0) near_.push_back({float((x-mx)*(x-mx)+(y-my)*(y-my)),i}); }
        double want=people*q.burns*dt; std::sort(near_.begin(),near_.end()); for (const auto& [d,i]:near_) { if (want<=0) break; auto& w=wood[std::size_t(i)]; const double kg=w*old*cell, cut=std::min(kg,want); want-=cut; w=float(w-cut/(old*cell)); if (w<.02f) w=0; } }
    std::vector<std::uint8_t> within; bool inside(int i) const { return ring>=0 && within[std::size_t(i)]; }
    /// What strangers and beasts cost a head that lives in the open, a year.
    /// What a head thinks it loses a year to others and to beasts: beasts come every year, of others they know only what has happened here and is still remembered.
    double robbed() const { return feared+p.place.beasts*(p.body.fire ? .4 : 1)*4; }
    /// Others come in years of their own. They take from the stores and kill; behind a wall a quarter of it. Those who saw it remember it as long as they live, and are the fewer.
    void raided(double dt) {
        const double tau=std::max(5.,p.body.lifeYears*.6), others=p.mores.oneMind ? .1 : p.mores.rival, band=soft(people/60)*dmath::exp(-people/6000), store=need[int(Need::Keep)].value, life=p.body.lifeYears*.4*kHours*std::min(q.time.hand,6.); feared*=dmath::exp(-dt/tau);
        const auto when=std::uint64_t(std::int64_t(std::floor(year*4))+4000000), here=p.seed; if (taste::detail::chance(when,here,5)>=1-dmath::exp(-kGuess.raid*others*band*dt)) return;
        double hit=0, all=0, dead=0; for (auto& h:homes) if (!h.gone) { const auto& s=o.sites[std::size_t(h.site)]; const double share=(!airy && inside(l.at(l.cell(s.x),l.cell(s.y))) ? .25 : 1)*(s.floor>0 ? grove::robbed(p.mover,s.floor) : 1); all+=h.heads; hit+=h.heads*share; const double lost=h.heads*.12*share; dead+=lost; h.heads-=lost; } if (all<=0) return; feared+=hit/all*(kGuess.robs*store+.12*life)/tau; people=all-dead;
        const auto n=std::to_string(int(std::lround(dead))); say(ring<0 ? "набег: погибших "+n+", запасы унесены" : "набег: погибших "+n+", ограда защитила тех, кто внутри",ring<0 ? "a raid: "+n+" dead, the stores taken" : "a raid: "+n+" dead, the wall kept those inside"); }
    bool fits(const Site& s, double gap) const { bool ok=true; const double edge=n*l.c*.5-l.c*3; if (std::fabs(s.x)>edge || std::fabs(s.y)>edge) return false; const bool high=s.floor>1.3*p.body.heightM; under(s,gap*.5,[&](int i) { const auto I=std::size_t(i); if (l.wet[I]>0 || (l.steep(i)>.75 && !high) || bridge[I] || wall[I]) ok=false; }); if (!high) under(s,0,[&](int i) { if (paved[std::size_t(i)] || passes[std::size_t(i)]>kGuess.tread*3) ok=false; }); if (!ok) return false; for (const auto& t:o.sites) if (t.to>year && t.id!=s.id && std::fabs(t.x-s.x)<60 && std::fabs(t.y-s.y)<60 && touch(s,t,s.with==t.id ? -.05 : t.shell==Shell::Open ? 1 : gap)) return false; return true; }
    /// What of a sector bears out to step k, m2; seven tenths of it can be tended, the rest is ways, banks and stones.
    double bears(int s, int k) const { double a=0; for (int j=0;j<=k;++j) a+=kPi*kFarStep*kFarStep*(2*j+1)/kSectors*l.far[std::size_t(s)][std::size_t(j)]*.7; return a; }
    /// The field a household at a cell would take: the nearest with room, sector -1: none is left within reach. A large house tills some way into the sectors beside.
    std::pair<int,int> pick(int i, double heads) const { const double wants=q.fieldM2*heads; double all=0; int bs=-1, bk=0; double best=1e18; for (int s=0;s<kSectors;++s) { const double most=bears(s,kFar-1); all+=most-taken[std::size_t(s)]; double room=-taken[std::size_t(s)]; for (int k=0;k<kFar;++k) { room+=kPi*kFarStep*kFarStep*(2*k+1)/kSectors*l.far[std::size_t(s)][std::size_t(k)]*.7; if (room<std::min(wants,most*.3)) continue; const double v=field(i,s,k); if (v<best) { best=v; bs=s; bk=k; } break; } } if (all<wants) bs=-1; return {bs,bk}; }
    void take(const Home& h) { double left=h.heads*q.fieldM2; for (int e=0;e<kSectors && left>0;++e) { const int s=(h.sector+(e&1 ? (e+1)/2 : kSectors-e/2))%kSectors; const double had=std::min(left,std::max(0.,bears(s,kFar-1)-taken[std::size_t(s)])); taken[std::size_t(s)]+=had; left-=had; } }
    void retake() { taken.fill(0); for (const auto& h:homes) if (!h.gone) take(h); }
    int middle() const { double x=0, y=0, w=0; for (const auto& h:homes) if (!h.gone) { const auto& s=o.sites[std::size_t(h.site)]; x+=s.x; y+=s.y; ++w; } return w>0 ? l.at(l.cell(x/w),l.cell(y/w)) : l.at(n/2,n/2); }
    /// Finds a spot and builds; answers what a head there pays in a year, or a great number if there is none; where that is more than `most` nothing is built. old: the spot it had.
    /// A long house is as long as there are people in it; any other is what it is.
    double broad(double heads) const { const auto& H=q.house; return H.wide>1.5*H.deep ? std::max(H.deep,H.wide*std::min(1.,heads/H.heads)) : H.wide; }
    /// The same house up on trunks or posts, if that costs less than the best on the ground: any spot, any height, also over or under one that hangs there. What a trunk bears it bears once.
    void aloft(int sector, int step, double heads, double gap, const Site* old, double& best, Site& take, Costs& won) const {
        const auto& H=q.light; const double part=heads/H.heads; struct At { double v; Spot at; int living; std::size_t r; }; std::vector<At> all;
        for (int y=4;y<n-4;y+=2) for (int x=4+(y>>1&1);x<n-4;x+=2) { const int i=l.at(x,y); const auto I=std::size_t(i); if (l.wet[I]>0 || wall[I] || bridge[I]) continue; const auto c=costs(i,heads,sector,step); At b{1e18,{l.m(x),l.m(y),i},0,0}; for (std::size_t r=0;r<rungs[0].size();++r) if (const double v=lifted(c,i,heads,rungs[0][r]).all(); v<b.v) { b.v=v; b.r=r; } if (b.v<best) all.push_back(b); }
        if (!rungs[1].empty()) for (const auto& at:spots) { const auto I=std::size_t(at.i); const int x=at.i%n, y=at.i/n; if (x<4 || y<4 || x>=n-4 || y>=n-4 || l.wet[I]>0 || wall[I] || bridge[I]) continue; const auto c=costs(at.i,heads,sector,step); At b{1e18,at,1,0}; for (std::size_t r=0;r<rungs[1].size();++r) if (holds(at,rungs[1][r].on)) if (const double v=lifted(c,at.i,heads,rungs[1][r]).all(); v<b.v) { b.v=v; b.r=r; } if (b.v<best) all.push_back(b); }
        std::sort(all.begin(),all.end(),[](const At& a, const At& b) { return a.v!=b.v ? a.v<b.v : a.at.i!=b.at.i ? a.at.i<b.at.i : a.living<b.living; }); Site s; s.id=-1; s.wide=H.wide*std::sqrt(part); s.deep=H.deep*std::sqrt(part); s.high=H.high; s.storeys=H.storeys; s.users=int(std::lround(heads)); s.shell=Shell::Shut; s.from=s.renewed=year;
        const auto attempt=[&](int i, int living, std::size_t r) { const auto& e=rungs[living][r]; auto c=lifted(costs(i,heads,sector,step),i,heads,e); if (old && old->floor>0 && old->floor==e.h && std::fabs(old->x-s.x)+std::fabs(old->y-s.y)<l.c) c.v[int(Why::Shared)]-=pay(e.once*part*.55,H.lasts*1.5); c.v[int(Why::Quiet)]-=heads*apart(i,e.h); const double v=c.all(); if (v>=best) return false; s.floor=e.h; s.on=e.on; s.posts=e.posts; s.kg=(H.kg+e.kg)*part; if (!fits(s,gap*.6)) return false;
            if (living) { double kg=s.kg; for (const auto& t:o.sites) if (t.to>year && t.on>0 && std::fabs(t.x-s.x)<p.stand.apartM*.6 && std::fabs(t.y-s.y)<p.stand.apartM*.6) kg+=t.kg; if (grove::bears(p.stand,p.place,e.h,s.wide*s.high,s.wide*.15)*std::max(1,e.on)<kg*1.2) return false; } best=v; take=s; won=c; return true; };
        const auto near_=[&](int i) { double d=900, a=0; for (const auto& h:homes) if (!h.gone) { const auto& t=o.sites[std::size_t(h.site)]; const double dx=t.x-l.m(i%n), dy=t.y-l.m(i/n); if (dx*dx+dy*dy<d) { d=dx*dx+dy*dy; a=t.turn; } } return a; }; int found=0; for (const auto& a:all) { if (a.v>=best || found>=6) break; s.x=a.at.x; s.y=a.at.y; s.turn=near_(a.at.i); if (attempt(a.at.i,a.living,a.r)) ++found; }
        // Where one hangs already: over it and under it.
        for (const auto& h:homes) if (!h.gone) { const Site t=o.sites[std::size_t(h.site)]; if (t.floor<=0 || t.on<=0) continue; const int i=l.at(l.cell(t.x),l.cell(t.y)); if (!grown(i)) continue; s.x=t.x; s.y=t.y; s.turn=t.turn; for (std::size_t r=0;r<rungs[1].size();++r) if (rungs[1][r].on==t.on) attempt(i,1,r); } }
    double settle(Home& h, const Site* old, double most=1e18) {
        const auto [sector,step]=old ? std::pair<int,int>{h.sector,h.step} : pick(middle(),h.heads); if (sector<0) return 1e9; const auto& H=q.house; const double heads=h.heads, gap=std::max(1.,p.body.heightM*(p.mores.oneMind ? .8 : 1.1)); struct At { double v; int i; }; std::vector<At> all; double mean=0; int many=0; Costs sum;
        const auto free=[&](int i) { const auto I=std::size_t(i); return l.wet[I]<=0 && l.steep(i)<=.7 && stood[I]<0 && !wall[I] && !paved[I]; }; const auto first=[](const At& a, const At& b) { return a.v!=b.v ? a.v<b.v : a.i<b.i; };
        // On their own spot the feet that pass are their own. Every second cell each way, then the cells about the best of them.
        for (int y=4;y<n-4;y+=2) for (int x=4+(y>>1&1);x<n-4;x+=2) { const int i=l.at(x,y); if (!free(i)) continue; const auto c=costs(i,heads,sector,step); const double v=c.all(); all.push_back({v,i}); mean+=v; ++many; for (int k=0;k<kWhys;++k) sum.v[std::size_t(k)]+=c.v[std::size_t(k)]; }
        if (all.empty()) return 1e9; mean/=many; std::size_t top=std::min<std::size_t>(all.size(),90); std::partial_sort(all.begin(),all.begin()+std::ptrdiff_t(top),all.end(),first); all.resize(top); for (std::size_t k=0;k<std::min<std::size_t>(top,40);++k) for (int e:{-n-1,-n,-n+1,-1,1,n-1,n,n+1}) if (const int i=all[k].i+e; free(i)) all.push_back({costs(i,heads,sector,step).all(),i}); std::sort(all.begin(),all.end(),first); all.erase(std::unique(all.begin(),all.end(),[](const At& a, const At& b) { return a.i==b.i; }),all.end()); top=all.size();
        double best=1e18; Site take; Costs won; bool stays=false; const auto attempt=[&](Site s, double less) { const int i=l.at(l.cell(s.x),l.cell(s.y)); if (l.wet[std::size_t(i)]>0) return; auto c=costs(i,heads,sector,step); const double a=std::fabs(l.east[std::size_t(i)]*dmath::cos(s.turn)+l.north[std::size_t(i)]*dmath::sin(s.turn)); c.v[int(Why::Level)]*=.6+.8*a/std::max(l.steep(i),.02); c.v[int(Why::Shared)]=-less; if (old) { const double dx=s.x-old->x, dy=s.y-old->y; if (dx*dx+dy*dy<4) { c.v[int(Why::Level)]*=.15; c.v[int(Why::Way)]=0;
                // The ways were reckoned round the house that stood here: from its door it is as far as from beside it.
                const int X=i%n, Y=i/n; for (int b=-2;b<=2;++b) for (int e=-2;e<=2;++e) if (l.in(X+e,Y+b) && stood[std::size_t(l.at(X+e,Y+b))]<0) { const auto q=costs(l.at(X+e,Y+b),heads,sector,step); for (auto w:{Why::Water,Why::Field}) c.v[int(w)]=std::min(c.v[int(w)],q.v[int(w)]); }
                 c.v[int(Why::Shared)]-=pay(H.hours*.55,H.lasts); } }
            const double v=c.all(); if (v<best && ((old && s.id==old->id) || fits(s,gap))) { best=v; take=s; won=c; stays=old && s.x==old->x && s.y==old->y; } };
        // Turned along the slope, like the nearest house that stands, or with its long side to the sun: what is cheapest to stand on.
        const auto turns=[&](int i) { std::array<double,3> t{0,kPi/2,0}; if (l.steep(i)>.015) t[0]=dmath::atan2(l.east[std::size_t(i)],-l.north[std::size_t(i)]); double d=900; for (const auto& h2:homes) if (!h2.gone) { const auto& s=o.sites[std::size_t(h2.site)]; const double dx=s.x-l.m(i%n), dy=s.y-l.m(i/n); if (dx*dx+dy*dy<d) { d=dx*dx+dy*dy; t[1]=s.turn; } } return t; };
        Site s; s.id=-1; s.wide=broad(heads); s.deep=H.deep; s.high=H.high; s.storeys=H.storeys; s.mass=H.mass; s.users=int(std::lround(heads)); s.shell=H.roof ? Shell::Shut : Shell::Open; s.from=s.renewed=year; if (old) { Site r=s; r.x=old->x; r.y=old->y; r.turn=old->turn; r.id=old->id; attempt(r,0); }
        int found=0; double lead=1e18; for (std::size_t k=0;k<top && found<24;++k) { if (all[k].v>lead+60*heads) break; const double was=best; for (double t:turns(all[k].i)) { s.x=l.m(all[k].i%n); s.y=l.m(all[k].i/n); s.turn=t; attempt(s,0); } if (best<was) { ++found; lead=std::min(lead,best); } }
        // Against the wall of a neighbour: a wall less to build and to warm, and his noise.
        if (H.roof && q.time.stay>5) { const double saved=pay(H.deep*H.high*H.wallHours,H.lasts)+heads*6*nation::Ground::ramp(14,-6,p.place.warmC-.6*p.place.seasonC), loud=heads*kGuess.disturb*(p.mores.oneMind ? .1 : 1.3-.8*p.mores.bond)*std::min(q.time.hand,4.)*.9; for (const auto& h2:homes) if (!h2.gone && &h2!=&h) { const auto& t=o.sites[std::size_t(h2.site)]; if (t.shell!=Shell::Shut || std::fabs(t.deep-H.deep)>H.deep*.35) continue; for (int side=-1;side<=1;side+=2) { s.turn=t.turn; const double d=side*(t.wide+s.wide)*.5; s.x=t.x+d*dmath::cos(t.turn); s.y=t.y+d*dmath::sin(t.turn); s.with=t.id; attempt(s,saved-loud); } } s.with=-1; }
        if (!rungs[0].empty() || !rungs[1].empty()) aloft(sector,step,heads,gap,old,best,take,won);
        if (best>=1e17) return 1e9; if (best/heads>most) return best/heads;
        // The old spot and the same house: it is mended, not left, and goes on under its name. What was levelled and what has not rotted stays theirs.
        if (stays && take.floor==0 && old->floor==0 && take.mass==old->mass && take.storeys==old->storeys && std::fabs(take.wide-old->wide)<.12*old->wide && std::fabs(take.deep-old->deep)<.12*old->deep) { auto& s2=o.sites[std::size_t(old->id)]; s2.to=1e9; s2.renewed=year; s2.users=take.users; h.site=old->id; h.sector=sector; h.step=step; mark(old->id,1); return best/heads; }
        take.id=int(o.sites.size()); for (int k=0;k<kWhys;++k) take.why[std::size_t(k)]=float(sum.v[std::size_t(k)]/many-won.v[std::size_t(k)]); for (int r=0;r<2;++r) { int at=-1; for (int k=0;k<kWhys;++k) if (k!=take.led[0] && take.why[std::size_t(k)]>0 && (at<0 || take.why[std::size_t(k)]>take.why[std::size_t(at)])) at=k; take.led[std::size_t(r)]=at; }
        // The door looks where they go most: to the way with the most feet near it, else downhill.
        { double back[2]{}; for (int e=0;e<2;++e) for (int a=-2;a<=2;++a) for (int r=1;r<5;++r) { const double t=take.turn+e*kPi, u=a*l.c, v=take.deep*.5+r*l.c; const int i=l.at(l.cell(take.x+u*dmath::cos(t)+v*dmath::sin(t)),l.cell(take.y+u*dmath::sin(t)-v*dmath::cos(t))); back[e]+=passes[std::size_t(i)]/r-l.high[std::size_t(i)]*.01; } if (back[1]>back[0]) take.turn+=kPi; }
        h.site=take.id; h.sector=sector; h.step=step; o.sites.push_back(take); mark(take.id,1); return best/heads;
    }

    // ----- what is done together
    void say(const std::string& ru, const std::string& en, int site=-1) { o.events.push_back({year,ru,en,site}); }
    /// Hours a year of a common place for so many heads, and what each of them loses there: the best shell.
    struct Plan { double cost=1e18, loses=0, wide=0, deep=0, high=0, below=0, glory=0, joy=0, holds=0, once=0; Shell shell=Shell::Open; };
    Plan plan(Need w, double heads, int cell) const {
        const auto& d=need[std::size_t(w)]; Plan best; double bestAll=1e18; const double tall=p.body.heightM*1.25, G=p.place.gravity/9.81, digging=dig::hours(dig::soil(dig::Kind::Loam),{p.body.kg,p.body.heightM,p.body.loadKg,p.body.walkMps},q.time.hand>6 ? dig::Tool::Metal : dig::Tool::Stick,{2,25,0},G).all()*q.time.byHand(.8);
        if (w==Need::Water) { Plan a; const double deep=std::max(1.5,(l.high[std::size_t(cell)]-l.table)*.8+1.5), wide=1.1*p.body.heightM, soil=std::min(deep,p.place.soilM), rock=deep-soil; if (deep>45) return best; a.once=kPi/4*wide*wide*(soil*digging*(1+deep*.12)+rock*digging*8)+kPi*wide*deep*.35*q.time.byHand(.7); a.below=deep; a.wide=a.deep=wide; a.cost=pay(a.once,80)+heads*need[0].trips*p.body.loadKg*p.place.gravity*deep/(75*.3*3600)*q.time.hand; a.shell=Shell::Dug; return a; }
        for (int s=0;s<kShells;++s) { const auto sh=Shell(s); if ((w==Need::Dead && sh!=Shell::Open) || (!q.house.roof && (sh==Shell::Roof || sh==Shell::Shut))) continue; Plan a; a.shell=sh; double area=std::max(2.,d.m2*heads), high=tall; if (d.m3>0) { const double m3=d.m3*heads; high=std::min(tall*1.4,std::max(.7,pow(m3,1/3.)*.9)); area=m3/high/.7; a.holds=m3; } if (w==Need::Make) area=std::max(area,2.2*tall*tall); if (w==Need::Dead) area=std::max(area,30.);
            if (sh==Shell::Dug && l.high[std::size_t(cell)]-l.table<high+1) continue; a.deep=std::sqrt(area/1.35); if (sh!=Shell::Open) a.deep=std::min(a.deep,q.house.deep*2.2); a.wide=area/a.deep; a.high=sh==Shell::Open ? 0 : sh==Shell::Dug ? .6 : high+a.deep*.2; a.below=sh==Shell::Dug ? high : 0; const double cover=area*1.2*q.house.wallHours*(1+a.deep/std::max(q.house.deep,1.)*.35), walls=2*(a.wide+a.deep)*high*q.house.wallHours;
            a.once=d.tool+area*l.steep(cell)*a.deep*.12*digging+(sh==Shell::Open ? area*.05 : sh==Shell::Roof ? cover*1.15 : sh==Shell::Shut ? cover+walls : cover*.8+area*high*digging);
            a.loses=d.loses[std::size_t(s)]; a.cost=pay(a.once,sh==Shell::Open ? 30 : q.house.lasts*1.4)+heads*kGuess.agree*std::max(0.,dmath::log(heads/q.house.heads)/dmath::log(10.))*std::min(q.time.hand,4.)*(w==Need::Meet || w==Need::Dead ? 0 : p.mores.oneMind ? .1 : 1.3-.8*p.mores.bond);
            // What is put up only to be looked at: every head enjoys it, all of them pay.
            if (w==Need::Meet && !p.mores.oneMind) { const double joy=heads*q.time.charm*q.time.spare*kHours*.5, each=pay(digging+q.house.wallHours*.8,90), size=25*G, m=joy/size>each ? size*dmath::log(joy/size/each) : 0; if (m>3) { a.glory=m; a.joy=joy/heads*soft(m/size); a.cost+=m*each; a.loses-=a.joy; a.once+=m*(digging+q.house.wallHours*.8); } }
            const double all=a.cost+a.loses*heads; if (all<bestAll) { bestAll=all; best=a; } }
        return best;
    }
    double trip(const Home& h, double x, double y, Need w) const { const auto& s=o.sites[std::size_t(h.site)]; const double dx=s.x-x, dy=s.y-y; return value(need[std::size_t(w)].trips*2*(1.25*std::sqrt(dx*dx+dy*dy)+4)/walk/3600); }
    /// What a head of a household pays now for a need.
    double now(const Home& h, Need w) const { const auto& d=need[std::size_t(w)]; const auto& home=o.sites[std::size_t(h.site)]; const int a=h.at[std::size_t(w)]; if (a>=0) { const auto& s=o.sites[std::size_t(a)]; return trip(h,s.x,s.y,w)+(w==Need::Water ? 0 : d.loses[std::size_t(s.shell)])-s.joy; } if (w==Need::Water) return value(d.trips*2*toWater[std::size_t(door(home))]*1.15/3600);
        return d.home+(w==Need::Make ? pay(d.tool,20)/h.heads+d.value*.10*soft(crowd[std::size_t(l.at(l.cell(home.x),l.cell(home.y)))]/18) : 0); }
    /// The place for one need that would save them most, if any does.
    bool together(Need w) {
        const auto& d=need[std::size_t(w)]; if (homes.size()<2 || (d.value<=0 && w!=Need::Water)) return false; double best=0; int bestCell=-1, join=-1; Plan bestPlan; std::vector<int> bestUsers, tries; int live=0; for (const auto& h:homes) live+=!h.gone; const int every=std::max(1,live/70); int c=0;
        for (const auto& h:homes) if (!h.gone && c++%every==0) { const auto& s=o.sites[std::size_t(h.site)]; for (int k=0;k<8;++k) { const double r=(k&1 ? 14 : 34)*(d.far>0 ? 3.5 : 1), a=k*kPi/4+.3; tries.push_back(l.at(l.cell(s.x+r*dmath::cos(a)),l.cell(s.y+r*dmath::sin(a)))); } } tries.push_back(middle()); std::sort(tries.begin(),tries.end()); tries.erase(std::unique(tries.begin(),tries.end()),tries.end());
        const auto judge=[&](int cell, double x, double y, int with) {
            std::vector<std::pair<double,int>> gain; for (std::size_t k=0;k<homes.size();++k) { const auto& h=homes[k]; if (h.gone) continue; const double g=now(h,w)-trip(h,x,y,w); if (g>0) gain.push_back({g,int(k)}); } if (gain.size()<2) return; std::sort(gain.begin(),gain.end(),[](const auto& a, const auto& b) { return a.first!=b.first ? a.first>b.first : a.second<b.second; });
            const auto I=std::size_t(cell); double heads=0, sum=0; for (std::size_t k=0;k<gain.size();++k) { const auto& h=homes[std::size_t(gain[k].second)]; heads+=h.heads; sum+=gain[k].first*h.heads; if (k<1 || (k+1<gain.size() && k%std::max<std::size_t>(1,gain.size()/14))) continue;
                const auto a=plan(w,heads,cell); if (a.cost>1e17) continue; double net=sum-a.cost-a.loses*heads-heads*d.hates*soft(noise[I]/30); if (w==Need::Make) net-=.3*crowd[I]*d.value; if (d.far>0) net-=crowd[I]*d.value*3+(toWater[I]<60/walk ? heads*20 : 0); if (a.shell!=Shell::Open) net-=value(passes[I]*a.wide*.5/walk/3600); if (w!=Need::Water && l.high[I]-l.table<1) net-=heads*2;
                // Under a roof that stands already, at hours when it is empty: only what is lacking is built.
                if (with>=0) { const auto& s=o.sites[std::size_t(with)]; if (s.does(Need::Dead) || (s.shell!=a.shell && !(s.shell==Shell::Shut && a.shell==Shell::Roof))) continue; net+=pay(a.once-d.tool,60)*std::min(1.,s.wide*s.deep/(a.wide*a.deep))*.75-heads*(s.does(Need::Make) || w==Need::Make ? .3*d.value : 0); }
                if (net>best+1e-6) { best=net; bestCell=cell; bestPlan=a; join=with; bestUsers.clear(); for (std::size_t j=0;j<=k;++j) bestUsers.push_back(gain[j].second); } } };
        for (int i:tries) if (l.wet[std::size_t(i)]<=0 && l.steep(i)<.6 && stood[std::size_t(i)]<0 && !wall[std::size_t(i)]) judge(i,l.m(i%n),l.m(i/n),-1); if (w!=Need::Water && w!=Need::Dead) for (int s:shared) { const auto& t=o.sites[std::size_t(s)]; if (!t.does(w) && !t.does(Need::Water)) judge(l.at(l.cell(t.x),l.cell(t.y)),t.x,t.y,s); }
        double heads=0; for (int k:bestUsers) heads+=homes[std::size_t(k)].heads; if (bestCell<0 || best<20+1.5*heads) return false; int id=join;
        if (join<0) { Site s; s.wide=bestPlan.wide; s.deep=bestPlan.deep; s.high=bestPlan.high; s.below=bestPlan.below; s.shell=bestPlan.shell; s.glory=bestPlan.glory; s.joy=bestPlan.joy; s.from=year; s.needs=std::uint8_t(1<<int(w)); s.x=l.m(bestCell%n); s.y=l.m(bestCell/n); s.id=-1; if (l.steep(bestCell)>.015) s.turn=dmath::atan2(l.east[std::size_t(bestCell)],-l.north[std::size_t(bestCell)]); else { double d2=1e18; for (const auto& h:homes) if (!h.gone) { const auto& t=o.sites[std::size_t(h.site)]; const double dx=t.x-s.x, dy=t.y-s.y; if (dx*dx+dy*dy<d2) { d2=dx*dx+dy*dy; s.turn=t.turn; } } }
            bool ok=false; const double x0=s.x, y0=s.y; for (int k=0;k<60 && !ok;++k) { const double r=k*.55, a=k*2.399963; s.x=x0+r*dmath::cos(a); s.y=y0+r*dmath::sin(a); ok=fits(s,1.2); } if (!ok) return false; id=s.id=int(o.sites.size()); o.sites.push_back(s); shared.push_back(id); }
        else mark(id,-1);
        auto& s=o.sites[std::size_t(id)]; s.needs=std::uint8_t(s.needs|1<<int(w)); s.holds+=bestPlan.holds; s.users=std::max(s.users,int(std::lround(heads))); s.saves+=best+bestPlan.cost; s.cost+=bestPlan.cost; mark(id,1); for (int k:bestUsers) homes[std::size_t(k)].at[std::size_t(w)]=id;
        if (auto& most=told_[std::size_t(w)][std::size_t(int(s.shell)*2+(join>=0))]; heads>most*1.6) most=heads; else return true;
        const auto nm=name(s); const auto who=std::to_string(int(std::lround(heads))), won=std::to_string(int(best/heads)); say(std::string(nm.ru)+" на "+who+" жителей: "+kNeedSaid[std::size_t(w)].ru+", "+kShellSaid[std::size_t(s.shell)].ru+", бережёт "+won+" ч в год на жителя",std::string(nm.en)+" for "+who+": "+kNeedSaid[std::size_t(w)].en+", "+kShellSaid[std::size_t(s.shell)].en+", saves "+won+" h a year for each",id); return true;
    }
    void drop(int id) { mark(id,-1); o.sites[std::size_t(id)].to=year; for (auto& h:homes) for (int& a:h.at) if (a==id) a=-1; shared.erase(std::remove(shared.begin(),shared.end(),id),shared.end()); }

    // ----- a ring about them
    // GIVEN(ring): that a closed wall helps, its height, and that it saves three quarters; to be replaced by matter put in the way, that closes by itself since they come in through the gap.
    /// The cheapest closed line round the houses: over crests and along water, which cost nothing; built only if it saves more than it takes.
    void enclose(double dt) {
        bool lofty=airy; for (const auto& h:homes) lofty=lofty || (!h.gone && o.sites[std::size_t(h.site)].floor>0);       // who lives high needs it less, and whoever comes flying it does not stop
        const auto guarded=[&](const std::vector<int>& who) { if (!lofty) return robbed()*people; double v=0; for (int k:who) { const auto& h=homes[std::size_t(k)]; const double at=o.sites[std::size_t(h.site)].floor; v+=h.heads*((airy ? 0 : feared*grove::robbed(p.mover,at))+(robbed()-feared)*(at>0 ? wild(at) : 1)); } return v; };
        double cx=0, cy=0, foot=0; std::vector<int> live; for (std::size_t k=0;k<homes.size();++k) if (!homes[k].gone) { const auto& s=o.sites[std::size_t(homes[k].site)]; cx+=s.x; cy+=s.y; foot+=s.wide*s.deep*2; live.push_back(int(k)); } if (live.size()<6) return; cx/=double(live.size()); cy/=double(live.size());
        const double G=p.place.gravity/9.81, high=p.body.heightM*(1.2+.6/std::sqrt(std::max(G,.15))), metre=high*std::max(1.,high*.35)*std::min(q.house.wallHours*1.3,1.1*dig::hours(dig::soil(dig::Kind::Loam),{p.body.kg,p.body.heightM,p.body.loadKg,p.body.walkMps},dig::Tool::Stick,{1.5,6,high*.5},G).all()*q.time.byHand(.8)+2);
        // The bound first: no ring is shorter than a circle about all they have.
        if (guarded(live)*.75<pay(2*std::sqrt(kPi*foot)*metre*.35,60)) return; const auto off=[&](int k) { const auto& s=o.sites[std::size_t(homes[std::size_t(k)].site)]; return (s.x-cx)*(s.x-cx)+(s.y-cy)*(s.y-cy); }; std::stable_sort(live.begin(),live.end(),[&](int a, int b) { return off(a)<off(b); });
        const double room=dmath::exp(std::max(0.,p.births)*kGuess.ahead*.5);      // they know how fast they grow and leave room for those to come
        Ring got; double bestNet=0, whole=0; std::vector<std::uint8_t> bestIn; const int m=n/2, M=m*m; const auto id=[&](int x, int y) { return y*m+x; }; const auto fine=[&](int a) { return l.at(2*(a%m),2*(a/m)); };
        for (double part:{.6,.8,.93,1.}) {
            std::vector<std::uint8_t> shut(std::size_t(M),0); const std::size_t upto=std::min(live.size(),std::max<std::size_t>(4,std::size_t(part*double(live.size())))); double heads=0; const auto block=[&](double x, double y, double r) { const int a=int(r/(2*l.c))+1, X=l.cell(x)/2, Y=l.cell(y)/2; for (int j=-a;j<=a;++j) for (int i=-a;i<=a;++i) if (X+i>=0 && Y+j>=0 && X+i<m && Y+j<m && std::sqrt(double(i*i+j*j))*2*l.c<=r) shut[std::size_t(id(X+i,Y+j))]=1; };
            for (std::size_t k=0;k<upto;++k) { const auto& h=homes[std::size_t(live[k])]; const auto& s=o.sites[std::size_t(h.site)]; heads+=h.heads; for (int t=0;t<=25;++t) block(cx+(s.x-cx)*room*t/25,cy+(s.y-cy)*room*t/25,2*l.c); block(cx+(s.x-cx)*room,cy+(s.y-cy)*room,s.wide*.6+9); }
            const int X=std::clamp(l.cell(cx)/2,1,m-2), Y=std::clamp(l.cell(cy)/2,1,m-2); std::vector<float> price(static_cast<std::size_t>(M)); for (int a=0;a<M;++a) { const int i=fine(a); const auto I=std::size_t(i); price[std::size_t(a)]=float((l.wet[I]>1 ? .06 : l.steep(i)>.9 ? .2 : l.steep(i)>.5 ? .6 : 1.)+(passes[I]>kGuess.tread ? .4 : 0)-std::clamp(l.stands[I]*.03,0.,.04)); }
            // Once round: a way from a cell on the ray to the east back to itself that crosses the ray an odd number of times.
            double shortest=1e18; std::vector<int> line, back; std::vector<float> d; using Q=std::pair<float,int>;
            for (int sx=X+1;sx<m-1;++sx) { const int from=id(sx,Y); if (shut[std::size_t(from)]) continue; d.assign(std::size_t(2*M),1e9f); back.assign(std::size_t(2*M),-1); std::priority_queue<Q,std::vector<Q>,std::greater<Q>> open; d[std::size_t(from)]=0; open.push({0.f,from}); while (!open.empty()) { const auto [v,a]=open.top(); open.pop(); if (v>d[std::size_t(a)]) continue; if (a==from+M || v>=shortest) break; const int side=a/M, at=a%M, x=at%m, y=at/m; for (int k=0;k<8;++k) { const int x2=x+kStep[k][0], y2=y+kStep[k][1]; if (x2<0 || y2<0 || x2>=m || y2>=m) continue; const int to=id(x2,y2); if (shut[std::size_t(to)]) continue; const bool cross=x>X && x2>X && ((y<Y)!=(y2<Y)); const int b=(cross ? 1-side : side)*M+to; const float w=float(v+(k<4 ? 1 : 1.41421356)*l.c*(price[std::size_t(at)]+price[std::size_t(to)])); if (w<d[std::size_t(b)]) { d[std::size_t(b)]=w; back[std::size_t(b)]=a; open.push({w,b}); } } }
                if (d[std::size_t(from+M)]<shortest) { shortest=d[std::size_t(from+M)]; line.clear(); for (int a=from+M;a>=0;a=back[std::size_t(a)]) line.push_back(a%M); } }
            if (line.size()<8) continue; const double cost=pay(shortest*metre,70)+shortest*metre*.006, saves=(lofty ? guarded({live.begin(),live.begin()+std::ptrdiff_t(upto)}) : robbed()*heads)*.75; if (saves-cost<=bestNet) continue; bestNet=saves-cost; whole=shortest*metre; got=Ring{}; got.high=high; got.from=year; got.inside=int(heads); got.saves=saves; got.cost=cost; double freeM=0; for (int a:line) { const int i=fine(a); got.line.push_back({float(l.m(i%n)),float(l.m(i/n))}); freeM+=l.wet[std::size_t(i)]>1 || l.steep(i)>.9; } got.free=freeM/double(line.size());
            // What lies inside: whatever cannot be reached from the edge.
            std::vector<std::uint8_t> w2(std::size_t(M),0); for (int a:line) w2[std::size_t(a)]=1; std::vector<int> go; const auto enter=[&](int a) { if (!w2[std::size_t(a)]) { w2[std::size_t(a)]=2; go.push_back(a); } }; for (int k=0;k<m;++k) for (int a:{id(k,0),id(k,m-1),id(0,k),id(m-1,k)}) enter(a); for (std::size_t k=0;k<go.size();++k) for (int e=0;e<4;++e) { const int x=go[k]%m+kStep[e][0], y=go[k]/m+kStep[e][1]; if (x>=0 && y>=0 && x<m && y<m) enter(id(x,y)); } bestIn.assign(std::size_t(n*n),0); for (int y=0;y<n;++y) for (int x=0;x<n;++x) bestIn[std::size_t(l.at(x,y))]=w2[std::size_t(id(std::min(x/2,m-1),std::min(y/2,m-1)))]==0; }
        if (got.line.empty()) return; for (int go=0;go<4;++go) { const auto a=got.line; const std::size_t N=a.size(); for (std::size_t k=0;k<N;++k) for (std::size_t e=0;e<2;++e) got.line[k][e]=.25f*a[(k+N-1)%N][e]+.5f*a[k][e]+.25f*a[(k+1)%N][e]; }      // the corners are those of the cells, not theirs
        const bool second=ring>=0; if (second) { double out=0; for (int k:live) { const auto& h=homes[std::size_t(k)]; const auto& s=o.sites[std::size_t(h.site)]; if (!inside(l.at(l.cell(s.x),l.cell(s.y)))) out+=lofty ? guarded({k})/std::max(robbed(),1e-9) : h.heads; } auto& was=o.rings[std::size_t(ring)]; missed+=robbed()*.75*out*dt; if (missed<whole) return; was.to=year; } missed=0;      // nobody knows how much more they will grow: a new ring once those outside the old one have lost as much as it takes to build
        std::fill(wall.begin(),wall.end(),std::uint8_t(0)); std::fill(gate.begin(),gate.end(),std::uint8_t(0)); within=bestIn; const std::size_t N=got.line.size(); { const auto deep=[&](std::size_t k) { return l.wet[std::size_t(l.at(l.cell(got.line[k%N][0]),l.cell(got.line[k%N][1])))]>1; }; std::size_t start=0; while (start<N && !deep(start)) ++start; if (start==N) { got.dry.push_back(got.line); got.dry.back().push_back(got.line[0]); } else { bool on=false; for (std::size_t k=start;k<start+N;++k) { if (deep(k)) { on=false; continue; } if (!on) got.dry.push_back({got.line[(k+N-1)%N]}); on=true; got.dry.back().push_back(got.line[k%N]); } } }
        double lastX=1e9, lastY=1e9; for (std::size_t k=0;k<N;++k) { const auto a=got.line[k], b=got.line[(k+1)%N]; for (int t=0;t<4;++t) { const double x=a[0]+(b[0]-a[0])*t/4., y=a[1]+(b[1]-a[1])*t/4.; const int i=l.at(l.cell(x),l.cell(y)); const auto I=std::size_t(i); if (l.wet[I]>1) continue; wall[I]=1; if (passes[I]>kGuess.tread*.6 || paved[I]) { gate[I]=1; if ((x-lastX)*(x-lastX)+(y-lastY)*(y-lastY)>300) { got.gates.push_back({float(x),float(y)}); lastX=x; lastY=y; } } } }
        for (int k:live) under(o.sites[std::size_t(homes[std::size_t(k)].site)],0,[&](int i) { wall[std::size_t(i)]=0; }); ring=int(o.rings.size()); o.rings.push_back(got); const auto in=std::to_string(got.inside), gates=std::to_string(got.gates.size()), given=std::to_string(int(got.free*100));
        say(std::string(second ? "новая" : "первая")+" ограда вокруг "+in+" жителей, ворот "+gates+", вода и обрывы закрывают "+given+"%",std::string(second ? "a new" : "the first")+" ring about "+in+", gates "+gates+", water and cliffs shut "+given+"%");
    }

    // ----- a year of walking
    double walked=0; int steps=0;
    void feet(double dt) {
        ++steps; ground(); std::fill(passes.begin(),passes.end(),0.f); std::vector<int> from; walked=0; double heads=0; std::vector<float> far; std::vector<int> back; const auto go=[&](const std::vector<int>& to, const auto& who) { reach(to,far,&back); for (const auto& h:homes) if (!h.gone) if (const double times=who(h)*h.heads; times>0) { const int i=door(o.sites[std::size_t(h.site)]); if (far[std::size_t(i)]<1e8f) { if (!airy) tread(i,back,times*2); walked+=times*2*far[std::size_t(i)]/3600; } } };
        for (int i=0;i<n*n;++i) if (l.wet[std::size_t(i)]>.05) from.push_back(i); for (const auto& h:homes) if (!h.gone) heads+=h.heads; if (!from.empty()) { go(from,[&](const Home& h) { return h.at[0]<0 ? need[0].trips : 0.; }); toWater=far; } else toWater.assign(std::size_t(n*n),4000.f);
        const auto& used=taken; double all=1e-9; for (double v:taken) all+=v; for (int s=0;s<kSectors;++s) { if (used[std::size_t(s)]>0) { const double part=kCommon*taken[std::size_t(s)]/all; go({work(s,half[std::size_t(s)])},[&](const Home& h) { return workdays()*.55*(part+(h.sector==s ? 1-kCommon : 0)); }); } if (work(s,half[std::size_t(s)])==out[std::size_t(s)] && used[std::size_t(s)]>0) toField[std::size_t(s)]=far; else if (toField[std::size_t(s)].empty() || (steps+s)%8==0) { reach({out[std::size_t(s)]},far); toField[std::size_t(s)]=far; } }
        for (int id:shared) go({door(o.sites[std::size_t(id)])},[&](const Home& h) { double t=0; for (int k=0;k<kNeeds;++k) if (h.at[std::size_t(k)]==id) t+=need[std::size_t(k)].trips; return t; });
        // One to another: every house is called on, by those near it more.
        const int live=int(std::count_if(homes.begin(),homes.end(),[](const Home& h) { return !h.gone; })), every=std::max(1,live/16); int k=std::abs(int(std::lround(year/dt)))%every; for (const auto& t:homes) if (!t.gone && k++%every==0) { const auto& a=o.sites[std::size_t(t.site)]; double sum=1e-9; const auto pull=[&](const Home& h) { const auto& b=o.sites[std::size_t(h.site)]; const double d=std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)); return h.site==t.site ? 0 : 1/(1+d/40); }; for (const auto& h:homes) if (!h.gone) sum+=pull(h); go({door(a)},[&](const Home& h) { return 200*every*t.heads*pull(h)/sum/h.heads; }); }
        walked/=std::max(heads,1.); double laid=0, spans=0; const double wetDays=nation::Ground::ramp(200,1600,p.place.rainMm), regrows=std::max(.05,p.place.grow);
        for (int i=0;i<n*n;++i) { const auto I=std::size_t(i); const double f=passes[I]/std::max(1.,l.c/2.5), wants=f/(f+kGuess.tread*(.3+regrows)); trail[I]+=float((wants-trail[I])*(1-dmath::exp(-dt*(wants>trail[I] ? .8 : .08+.25*regrows))));
            // Stones under the feet and a span over water are laid when those who pass get the work back.
            const double m2=l.c*std::min(l.c,1.2+f*4/2e5); if (!paved[I] && stood[I]<0 && l.wet[I]<=0 && q.time.stay>5 && value(passes[I]*l.c/walk/3600*(.03+.20*wetDays)/std::sqrt(std::max(1.,q.time.speed)))>pay(m2*12*q.time.byHand(.75)*(p.place.rock>.02 ? 1 : 2.5),60)) { paved[I]=1; laid+=l.c; }
            if (!bridge[I] && l.wet[I]>.02) { const double saved=airy ? 0 : value(passes[I]*l.c*(l.wet[I]>1 ? 8. : 1.2+3*l.wet[I])/walk/3600); if (saved>pay(l.c*1.5*(8+14*l.wet[I])*q.time.byHand(.7)*(p.place.gravity/9.81*.5+.5),35)) { bridge[I]=1; spans+=l.c; } } }
        if (laid>40 && !said[0]) { said[0]=true; say("первые мощёные улицы: по ним ходят столько, что камень возвращает труд","the first paved streets: so many walk there that the stones give their work back"); } if (spans>0 && !said[1]) { said[1]=true; say("первый мост или настил через воду","the first bridge or causeway over water"); }
    }
    /// The trodden cells as lines: from every end and meeting to the next.
    void lines(std::vector<Way>& to) const {
        std::vector<std::uint8_t> thin(std::size_t(n*n),0), seen(std::size_t(n*n),0); for (std::size_t I=0;I<thin.size();++I) thin[I]=(paved[I] || bridge[I] || trail[I]>.42) && stood[I]<0 && passes[I]>0;
        // Wide beds are worn down to their middle (Zhang and Suen).
        static constexpr int r[8][2]{{0,1},{1,1},{1,0},{1,-1},{0,-1},{-1,-1},{-1,0},{-1,1}}; for (bool more=true;more;) { more=false; for (int pass=0;pass<2;++pass) { std::vector<int> off; for (int y=1;y<n-1;++y) for (int x=1;x<n-1;++x) { const int i=l.at(x,y); if (!thin[std::size_t(i)]) continue; int b=0, a=0; bool v[8]; for (int k=0;k<8;++k) { v[k]=thin[std::size_t(l.at(x+r[k][0],y+r[k][1]))]; b+=v[k]; } for (int k=0;k<8;++k) a+=!v[k] && v[(k+1)&7]; if (b<2 || b>6 || a!=1) continue; if (pass ? (v[0]&&v[2]&&v[6]) || (v[0]&&v[4]&&v[6]) : (v[0]&&v[2]&&v[4]) || (v[2]&&v[4]&&v[6])) continue; off.push_back(i); } for (int i:off) thin[std::size_t(i)]=0; more=more || !off.empty(); } }
        const auto next=[&](int i, std::array<int,8>& to_) { int c=0; const int x=i%n, y=i/n; for (int k=0;k<8;++k) { const int X=x+r[k][0], Y=y+r[k][1]; if (!l.in(X,Y) || !thin[std::size_t(l.at(X,Y))]) continue; if ((k&1) && (thin[std::size_t(l.at(X,y))] || thin[std::size_t(l.at(x,Y))])) continue; to_[std::size_t(c++)]=l.at(X,Y); } return c; };
        const auto lay=[&](const std::vector<int>& c, const std::vector<std::array<float,2>>& at, std::size_t from, std::size_t upto) { Way w; std::vector<double> f; for (std::size_t k=from;k<=upto;++k) { f.push_back(passes[std::size_t(c[k])]); w.line.push_back(at[k]); } const auto mid=std::size_t(c[(from+upto+1)/2]); std::nth_element(f.begin(),f.begin()+std::ptrdiff_t(f.size()/2),f.end()); w.passes=f[f.size()/2]; w.bridge=bridge[mid]; w.paved=paved[mid] && !w.bridge; w.width=std::clamp(p.body.wideM*1.6*(1+w.passes/6e4)*(q.carry>2 ? 1.8 : 1),p.body.wideM*1.6,14.); w.from=year; to.push_back(std::move(w)); };
        const auto trace=[&](int i, int j) { std::vector<int> c{i}; int was=i; std::array<int,8> a{}; for (;;) { c.push_back(j); if (next(j,a)!=2 || seen[std::size_t(j)]) break; seen[std::size_t(j)]=1; const int t=a[0]==was ? a[1] : a[0]; was=j; j=t; if (j==i) { c.push_back(j); break; } } if (c.size()<3) return; std::vector<std::array<float,2>> at; for (int e:c) at.push_back({float(l.m(e%n)),float(l.m(e/n))}); for (int go=0;go<4;++go) { auto s=at; for (std::size_t k=1;k+1<s.size();++k) for (std::size_t e=0;e<2;++e) s[k][e]=.25f*at[k-1][e]+.5f*at[k][e]+.25f*at[k+1][e]; at=s; }
            // Cut where the ground under the feet becomes another: earth, stones, a span over water.
            const auto kind=[&](std::size_t k) { return bridge[std::size_t(c[k])] ? 2 : paved[std::size_t(c[k])] ? 1 : 0; }; std::size_t from=0; for (std::size_t k=1;k<c.size();++k) if (k+1==c.size() || kind(k)!=kind(k-1)) { if (k>from) lay(c,at,from,k); from=k; } };
        for (int i=0;i<n*n;++i) if (thin[std::size_t(i)]) { std::array<int,8> a{}, b{}; const int k=next(i,a); if (k==2 || k==0) continue; seen[std::size_t(i)]=1; for (int e=0;e<k;++e) { const int j=a[std::size_t(e)]; const bool passage=next(j,b)==2; if (passage ? bool(seen[std::size_t(j)]) : j<i) continue; trace(i,j); } }
        for (int i=0;i<n*n;++i) if (thin[std::size_t(i)] && !seen[std::size_t(i)]) { std::array<int,8> a{}; if (next(i,a)==2) { seen[std::size_t(i)]=1; trace(i,a[0]); } }
    }
    /// What a year costs a head of a band that begins anew on ground like this: the nearest field, no ways, few in call.
    double anew() const {
        Told none; Town t(l,p,none,false); t.q=q; t.need=need; t.year=year;  t.walk=walk; t.people=p.body.band; t.toWater=toWater; t.toField=toField; t.fields(); t.wood=l.wood; t.rungs[0]=rungs[0]; t.rungs[1]=rungs[1]; auto f=t.pick(l.at(n/2,n/2),q.house.heads); if (f.first<0) f={0,kFar-1}; const float band=float(p.body.band); std::fill(t.call.begin(),t.call.end(),band*.5f); std::fill(t.near.begin(),t.near.end(),band*.5f); std::fill(t.crowd.begin(),t.crowd.end(),float(q.house.heads*.5));
        double low=1e18; for (int y=4;y<n-4;y+=3) for (int x=4;x<n-4;x+=3) { const int i=l.at(x,y); if (l.wet[std::size_t(i)]<=0 && l.steep(i)<.5) { const auto c=t.costs(i,1,f.first,f.second); low=std::min(low,c.all()); for (int living=0;living<2;++living) if (!living || (trees && t.grown(i))) for (const auto& r:t.rungs[living]) low=std::min(low,t.lifted(c,i,1,r).all()); } }
        return low+pay(150*std::min(q.time.hand,4.),60)+need[int(Need::Meet)].value*.7;        // the move, clearing the ground, fewer to meet
    }
};
} // namespace detail

/// The history of a place in portions, for a page that must not stand still: step() is `dt` years and takes some tenths of a second; `told` can be read between them.
/// The first who stop here come as one band; the young stay as long as a year here is not dearer than beginning anew elsewhere, else they go. land and people have to outlive it.
struct Living {
    Told told;
    Living(const Land& land, const People& people, Lives lives, double from, double to, double step=10, int band=0) : l(land), p(people), life(std::move(lives)), year(from), last(to), dt(step), first(band), t(l,p,told) { t.walk=p.body.walkMps; }
    Living(const Living&)=delete; Living& operator=(const Living&)=delete;
    bool done() const { return over || year>last; }
    /// False: there is no more to tell.
    bool step() { if (done()) return false; over=!on(); year+=dt; return !done(); }
private:
    const Land& l; const People& p; Lives life; double year, last, dt; int first; detail::Town t; double born=0, keepsNet=0; bool begun=false, over=false;
    void count() { t.people=0; for (const auto& h:t.homes) if (!h.gone) t.people+=h.heads; }
    bool on() {
        using detail::Home; Told& o=told;
        t.year=year; count(); t.q=life(year,t.landHours); t.raise(); if (begun) t.fell(dt); told.wood=t.wood; t.felled(); const bool roams=t.q.time.stay<2; if (!begun) t.people=first>0 ? first : p.body.band; t.need=demands(p,t.q,t.people); int left=0; if (!begun) t.feet(dt); t.retake(); t.fields();
        if (!begun) { begun=true; const double band=t.people; const int n=std::max(1,int(std::lround(band/t.q.house.heads))); for (int k=0;k<n;++k) { Home h; h.heads=band/n; if (t.settle(h,nullptr)>=1e8) break; t.homes.push_back(h); t.take(h); } if (t.homes.empty()) return false; t.fields(); t.say(roams ? "стоянка: здесь остаются, пока есть еда" : "первые дома",roams ? "a camp: they stay while there is food" : "the first houses"); count(); t.feet(dt); }
        // Fields grow smaller as they learn: all is counted anew.
        t.awayNet=t.anew();
        // Houses that have had their day are built again, here or where it is better now.
        double sumNet=0; int counted=0; for (auto& home:t.homes) { if (home.gone) continue; const Site old=o.sites[std::size_t(home.site)]; const double age=year-std::max(old.from,old.renewed), lasts=std::max(t.q.house.lasts,dt)*(.7+.6*taste::detail::chance(std::uint64_t(old.id)+77,p.seed)); if (age<lasts && !(t.q.house.storeys>old.storeys && age>dt*2)) continue;
            t.mark(old.id,-1); o.sites[std::size_t(old.id)].to=year; home.gone=true; Home h=home; h.gone=false;
            // Where larger houses have become better, those whose houses are just as old move in together.
            for (auto& other:t.homes) { if (h.heads>=t.q.house.heads*.75) break; if (&other==&home || other.gone || h.heads+other.heads>t.q.house.heads*1.1) continue; const Site& s=o.sites[std::size_t(other.site)]; if (year-std::max(s.from,s.renewed)<lasts*.8) continue; t.mark(s.id,-1); o.sites[std::size_t(s.id)].to=year; other.gone=true; h.heads+=other.heads; }
            t.retake(); const auto f=t.pick(l.at(l.cell(old.x),l.cell(old.y)),h.heads); h.sector=f.first; h.step=f.second; if (const double c=t.settle(h,&old,1.15*t.awayNet);c<=1.15*t.awayNet) { home=h; t.take(h); sumNet+=c; ++counted; } else left+=int(h.heads); }
        // The young. Growth is what the ground and what they know allow; those who find no spot worth it leave.
        if (!roams) { born+=t.people*(dmath::exp(p.births*dt)-1); while (born>=t.q.house.heads) { born-=t.q.house.heads; Home h; h.heads=t.q.house.heads; if (t.people+h.heads>p.most) { left+=int(h.heads); continue; } const double c=t.settle(h,nullptr,t.awayNet); if (c>t.awayNet) { left+=int(h.heads); keepsNet=c; continue; } t.homes.push_back(h); t.take(h); t.people+=h.heads; sumNet+=c; ++counted; } }
        t.homes.erase(std::remove_if(t.homes.begin(),t.homes.end(),[](const Home& h) { return h.gone; }),t.homes.end()); count(); t.need=demands(p,t.q,t.people);
        // Common places wear out too, and are left when they no longer pay.
        for (const int id:std::vector<int>(t.shared)) { const auto& s=o.sites[std::size_t(id)]; double users=0; for (const auto& h:t.homes) if (std::find(h.at.begin(),h.at.end(),id)!=h.at.end()) users+=h.heads; const double lasts=s.does(Need::Water) ? 150 : s.shell==Shell::Open ? 60 : std::max(20.,t.q.house.lasts*1.4); if (users<s.users*.35 || (year-s.from>=lasts && !s.does(Need::Dead))) t.drop(id); }
        for (auto& h:t.homes) for (int w=0;w<kNeeds;++w) if (h.at[std::size_t(w)]<0) for (int id:t.shared) { const auto& s=o.sites[std::size_t(id)]; if (s.does(Need(w)) && t.trip(h,s.x,s.y,Need(w))+(w ? t.need[std::size_t(w)].loses[std::size_t(s.shell)] : 0)-s.joy<t.now(h,Need(w))) h.at[std::size_t(w)]=id; }
        for (int w=0;w<kNeeds;++w) for (int k=0;k<3 && t.together(Need(w));++k) {} if (!roams) { t.raided(dt); t.enclose(dt); } t.feet(dt);
        // What a square metre in the middle is worth: what the best spot saves against one further out.
        double worth=0; if (t.homes.size()>8) { std::vector<double> v; auto f=t.pick(t.middle(),t.q.house.heads); if (f.first<0) f={0,kFar-1}; for (int y=4;y<l.n-4;y+=2) for (int x=4;x<l.n-4;x+=2) { const int i=l.at(x,y); if (l.wet[std::size_t(i)]<=0 && l.steep(i)<.5 && t.near[std::size_t(i)]>1) v.push_back(t.costs(i,1,f.first,f.second).all()); } if (v.size()>50) { std::sort(v.begin(),v.end()); worth=std::max(0.,(v[std::min(v.size()-1,t.homes.size()*2)]-v[0])*t.q.house.heads/(t.q.house.wide*t.q.house.deep*2.2)); } } t.landHours+=(worth-t.landHours)*std::min(1.,dt/40);      // what is dear today they believe only after a generation
        // The ground they tend: every sector is taken from near to far.
        t.retake(); for (int s=0;s<kSectors;++s) { double left=t.taken[std::size_t(s)]; for (int k=0;k<kFar;++k) { const double have=t.bears(s,k)-(k ? t.bears(s,k-1) : 0), m2=std::min(left,have); left-=m2; Field* f=nullptr; for (auto& e:o.fields) if (e.sector==s && e.step==k && e.to>=1e9) f=&e; if (m2<1) { if (f) f->to=year; continue; } if (!f) { const double a=2*kPi*(s+.5)/kSectors, d=(k+.5)*kFarStep; o.fields.push_back({d*dmath::cos(a),d*dmath::sin(a),k*kFarStep,(k+1)*kFarStep,a,2*kPi/kSectors,m2,year,1e9,s,k}); } else f->m2=std::max(f->m2,m2); } }
        std::vector<Way> ways; t.lines(ways); Year y; y.year=year; y.people=int(std::lround(t.people)); y.houses=int(t.homes.size()); y.shared=int(t.shared.size()); y.left=left; y.hereNet=counted ? sumNet/counted : keepsNet; y.awayNet=t.awayNet; y.landHours=t.landHours; y.walk=t.walked; for (const auto& w:ways) { double m=0; for (std::size_t k=1;k<w.line.size();++k) { const double dx=w.line[k][0]-w.line[k-1][0], dy=w.line[k][1]-w.line[k-1][1]; m+=std::sqrt(dx*dx+dy*dy); } y.wayM+=m; if (w.paved) y.pavedM+=m; } o.years.push_back(y);
        // A way that is where it was goes on; others end.
        for (auto& old:o.ways) if (old.to>=1e9) { bool same=false; for (auto& w:ways) if (!w.line.empty() && w.line==old.line && w.paved==old.paved && w.bridge==old.bridge) { same=true; old.passes=w.passes; old.width=std::max(old.width,w.width); w.line.clear(); break; } if (!same) old.to=year; } for (auto& w:ways) if (!w.line.empty()) o.ways.push_back(std::move(w));
        if (roams) { const double gone=year+std::max(t.q.time.stay,.02); for (auto& s:o.sites) s.to=std::min(s.to,gone); for (auto& w:o.ways) w.to=std::min(w.to,gone); t.say("ушли: еда рядом кончилась","they left: the food near by is eaten"); return false; }
        return true;
    }
};
/// All at once: seconds on a computer.
inline Told live(const Land& l, const People& p, const Lives& life, double from, double to, double dt=10, int first=0) { Living a(l,p,life,from,to,dt,first); while (a.step()) {} return std::move(a.told); }
/// Why a house stands where it does, in words.
inline Said because(const Site& s, int place=0) { const int k=s.led[std::size_t(place)]; return k<0 ? Said{"",""} : kWhySaid[std::size_t(k)]; }
} // namespace aiverse::genesis::dwell
