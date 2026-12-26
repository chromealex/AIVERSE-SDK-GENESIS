#pragma once
// GENESIS, building without buildings: a people has stuffs and hands, and puts matter where life gets easier for it. Nothing here knows a wall, a vault, a post,
// a door or a window. There is a block of ground with the air over it, cut into cells; in a cell is air or one of the stuffs of the place. Every trial takes some
// matter away or puts some down. Physics says whether it stands and what it is like in there; the trial stays if a year of life costs less labour with it.
//
//   const auto have=cells::stuffs(place,hands);              // what can be put down, and how it is worked
//   Site site{place,body,time,have};                          // shelter::place, body and time: weather, bodies, what an hour is worth
//   const auto m=cells::live(site,cells::ground(site),seed);  // the search; minutes on a computer, so it is done ahead and kept (Plan)
//   const auto v=cells::judge(site,m.block);                  // who can lie there, how warm, light, dry and safe; what it cost
//
// What is counted, cell by cell:
//   stands   weight, storm and shaking on an elastic body of the cells (eight-node bricks, conjugate gradients); each stuff has its own pull and pressure
//   way in   a body of their size must get in from outside; whoever cannot be reached does not count
//   heat     the mean of the seasons, the swing of the day and the warmth of the sleepers go through stuff, ground and air; warm air under a hollow stays there
//   light    what comes from the sky along straight lines, through openings and clear stuffs, against what their eyes need to work
//   rain, wind, sun, beasts, rays: along straight lines too. smoke: rises, and stays in every hollow it would have to go down to leave
// Labour: winning, carrying, lifting and laying each cell; digging it out; what has nothing under it must be held up until it is done.
//
// What is narrower than a cell, or is put aside by day and back at night, is a stuff of its own (pierced()); opened() looks for where it pays.
//
// Rough: cells a fifth of a body across; no cracks, no creep, no joints between stuffs; what weather and beasts cost in hours are the estimates of Shelter.h.
// The same numbers give the same thing on every machine that rounds alike. No engine, no files.
#include "Breath.h"
#include "Dig.h"
#include "Elastic.h"
#include "Through.h"
#include "Fabric.h"
#include "Mass.h"
#include "Seek.h"
#include "Shelter.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace aiverse::genesis::cells {
using fabric::Kind; using shelter::Body; using shelter::Time; using shelter::kPi;

// ---- What there is ------------------------------------------------------------------------------------------------------------------------------------

/// A stuff as it lies in a cell. fill: share of the cell that is matter; tight: closed to air, rain and sight, or open like a bundle of sticks tied here and there.
struct Stuff { Kind kind=Kind::Cob; double fill=1; bool tight=true; double dense=0, press=0, pull=0, stiff=0, leads=0, hours=0, lasts=10; bool clear=false, own=false; double thick=0, leaks=0, wide=0, cracks=0; bool brittle=false; double shows=0, airs=0, enters=0, gap=0; int from=0, in=0; bool moves=false; std::array<float,5> piece{}; std::array<float,4> shaped{}; double leans=.8; double sets=0, ahead=0; bool paid=false; };      // dense: kg in a m3 of cell; press, pull: Pa, stiff: GPa, all of the cell; hours: a kg; own: the ground itself; thick: m of matter across the cell; leaks: share of wind and rain it lets by; brittle: breaks from the worst scratch, without a warning; cracks: Pa of pull in it for each degree between its middle and its rim; wide: m of the widest piece, 0: as wide as one likes. Matter with a gap in it, see pierced(): shows: share of light it lets by; airs: of wind by day, leaks by night; enters: of beasts; gap: m from side to side; from: the stuff without the gap, 1 the first, 0 it is that itself; in: what is in the gap; moves: hands put it aside by day; paid: its labour is in Site::worked. piece: along the wall, across, high, its joint and how untrue it is, m (src/Pieces.h), 0: not of pieces; shaped: its form as in mass::Pieces, shape, slant, bulge, taper; leans: how steep its bed may lie, radians, before a piece just laid has to be propped; sets: years a layer one cell high dries before it bears the next; ahead: years before the first can be laid
/// How much of its weight grew: all of a bundle, a third of wattle smeared with clay.
inline double stalk(const Stuff& m) { return m.kind==Kind::Woven || m.kind==Kind::Timber || m.kind==Kind::Thatch ? std::min(1.,fabric::kPhysics[std::size_t(m.kind)].dense*m.fill/m.dense) : 0; }
/// What hands know, and nothing about ages: 0 is what every people can that grips a thing.
struct Hands { lithos::Walls walls{}; double heat=0, spin=0, living=0, fine=0; bool fire=false, trees=false, plants=false, ice=false, stone=true; double hotK=-1, sheetM=-1, hotHours=-1; bool wool=false; double liftKg=0, fineM=3e-3, rock=1, stemM=2; bool sod=true; double growsM=.01; int limbs=2, tips=5; std::uint8_t hold=0; double armM=0; bool frames=true; double charm=0, curvy=.5; };      // hotK: the heat their ovens hold; sheetM: the widest clear sheet they can make. hotHours: work for a megajoule of it; -1: nobody has said, 0: they have none; wool: beasts that give it; liftKg: the heaviest they raise by machine; fineM: how truly they repeat a shape; rock: how many times faster than bare hands they cut it; stemM: how long the straight stems are that grow there (woods::stem()); sod: grass so close that it holds the soil in one piece (woods::sod()); growsM: how much thicker a stem gets there in a year (woods::thickens()); limbs: how many hands at once, tips: of each; hold: goods::Hold, 0 fingers, 1 an arm that winds round, 2 a pincer, 3 many weak twigs; armM: how long an arm is, 0: as ours for their height; frames: something straight can be cut and joined to press clay into; charm: share of its labour they give for what is lovely, curvy: how much they like what is round, 0..1 (Taste.h)

namespace detail { inline double ramp(double a, double b, double v) { return nation::Ground::ramp(a,b,v); } }
using detail::ramp;
/// How many stuffs there are without gaps; those with come after them.
inline int plain(const std::vector<Stuff>& have) { int n=0; while (n<int(have.size()) && !have[std::size_t(n)].from) ++n; return n; }
/// What is narrower than a cell. Matter can be left out in the middle of a cell, and in the gap may be nothing, something clear, or a piece that hands put aside by day and back
/// for the night and the rain. A whole cell may be such a piece too: it carries nothing, whoever wants to get in moves it, and it is moved every day. Nothing says what a
/// gap is for or where one belongs: light, wind, rain, beasts, eyes, warmth, strength and labour are reckoned of it like of everything else.
// GIVEN(gaps): square gaps of a quarter, half and three quarters of a cell, one stuff for the piece that moves in them; by a finer grid where it matters.
// GIVEN(crack): five millimetres round a piece that moves, half an hour for a square metre of rim, one hour to lay out an opening and one and a half for every metre of its edge if something is fitted in, half an hour a metre each year to mend that edge; by joints out of their own tools.
inline void pierced(std::vector<Stuff>& o, double c) {
    const int n=int(o.size()); const auto holds=[&](const Stuff& m) { return m.tight && !m.own; }; const auto kelvin=[&](const Stuff& m) { return c*m.leads/m.thick; }; const double m3=c*c*c; int leaf=-1; double least=1e18;      // the lightest work that keeps most warmth: hours a year of both
    for (int i=0;i<n;++i) { const auto& m=o[std::size_t(i)]; if (!holds(m) || m.brittle || m.clear || m.thick>c*.5) continue; const double v=m.dense*m.hours/std::max(m.lasts,1.)+.05*m.leads/m.thick; if (v<least) { least=v; leaf=i; } }
    const auto put=[&](Stuff m) { if (o.size()<250) o.push_back(m); };       // a cell of Block is a byte
    for (int i=0;i<n;++i) { const auto m=o[std::size_t(i)]; if (!holds(m) || m.clear) continue; auto q=m; q.from=i+1; q.moves=true; q.gap=c; q.leaks=std::min(1.,m.leaks+.02/c); q.airs=1; q.shows=1; q.enters=m.leaks; q.hours=m.hours*1.5; put(q); }
    for (int i=0;i<n;++i) { const auto m=o[std::size_t(i)]; const bool skin=m.kind==Kind::Hide || m.kind==Kind::Felt || m.kind==Kind::Film; if (!holds(m) || m.clear || skin) continue;
        for (int size=1;size<=3;++size) for (int in=-2;in<n;++in) { const bool leaf_=in==-1, open=in==-2; if (leaf_ && leaf<0) continue; if (in>=0 && (!o[std::size_t(in)].clear || !holds(o[std::size_t(in)]) || o[std::size_t(in)].thick>m.thick)) continue; const Stuff* fill=open ? nullptr : &o[std::size_t(leaf_ ? leaf : in)];
            auto q=m; const double g=.25*size, G=g*c, share=g*g, tube=(1+m.thick/c)/(1+m.thick/G), left=1-share; q.from=i+1; q.gap=G; q.in=open ? 0 : int(fill-o.data())+1; q.moves=leaf_;
            q.shows=share*tube*(fill && !leaf_ ? fill->shows : 1); q.airs=m.leaks*left+(fill && !leaf_ ? 0 : share); q.leaks=m.leaks*left+(open ? share : leaf_ ? share*std::min(1.,.02/G) : 0); q.enters=m.leaks*left+(open ? share*(G<.15 ? .2 : 1) : 0);
            const double each=fill ? fill->dense*share : 0, work=m.dense*left*m.hours*m3+4*G*m.thick*.5+(fill ? each*fill->hours*m3*(leaf_ ? 1.5 : 1) : 0); q.dense=m.dense*left+each; q.hours=work/(q.dense*m3); if (fill) q.lasts=1/(left/m.lasts+share/fill->lasts); q.leads=(kelvin(m)*left+(fill ? kelvin(*fill) : 5)*share)*m.thick/c;
            // What is left beside the gap carries it all, and at its corners the pull is greater: thrice where nothing yields.
            q.pull=m.pull*(1-g)/(m.brittle ? 3 : 1.5); q.press=m.press*(1-g); q.stiff=m.stiff*left*(1-.5*g); q.cracks=m.cracks*left; put(q); } }
}
/// The ways a stuff can be put down with those hands, in cells of c metres. First the ground as it lies: soil, then rock.
/// fuel: hours for a megajoule, for what comes out of a fire.
inline std::vector<Stuff> stuffs(const Hands& h, double c, double fuel=.1, dig::Kind soil=dig::Kind::Loam, double rainMm=0) {
    std::vector<Stuff> o; const auto add=[&](Kind k, double thick, bool tight, double lasts, double work=1) { const auto p=lithos::of(h.walls,k); Stuff s; s.kind=k; s.thick=std::min(thick,c); s.tight=tight; s.fill=tight ? s.thick/c : .25*s.thick/c; const double thin=s.fill<.6 ? .5 : 1;       // a thin skin buckles where a block does not
        s.dense=p.dense*s.fill; s.press=p.press*1e6*s.fill*thin; s.pull=p.pull*1e6*s.fill*thin; s.stiff=std::clamp(p.stiff,.05,10.)*std::max(s.fill,.02); s.leads=p.leads; s.hours=p.hours*work; s.lasts=lasts; s.clear=p.clear; s.shows=tight && s.clear ? .8 : 0;
        // Stiffness times how much heat widens it, as far as it is held: glass whole, what has seams or creeps a small part.
        s.brittle=k==Kind::Glass || k==Kind::Ice || k==Kind::Fired || k==Kind::Concrete || k==Kind::Hewn; s.cracks=(k==Kind::Glass ? 3e5 : k==Kind::Concrete ? 3e4 : k==Kind::Ice || k==Kind::Hewn ? 2e4 : 0)*s.fill; if (k==Kind::Glass) s.wide=h.sheetM>0 ? h.sheetM : .6; o.push_back(s); };
    add(Kind::Cob,c,true,1e4); o.back().own=true; { auto e=dig::soil(soil); const double wet=.6*ramp(500,2200,rainMm); const auto full=dig::soaked(e); e.cohesion+=(full.cohesion-e.cohesion)*wet; e.friction+=(full.friction-e.friction)*wet; e.density+=(full.density-e.density)*wet; auto& m=o.back(); m.dense=e.density; m.leads=e.holds; m.pull=.5*e.cohesion; m.press=2*e.cohesion*(e.friction+std::sqrt(1+e.friction*e.friction)); m.stiff=.1; }        // Dig.h: as it holds when nobody has kneaded it, half of its cohesion where it is pulled: a quarter as in lintel() would bring down the caves people do live in
     add(Kind::Hewn,c,true,1e4); o.back().own=true; add(Kind::Cob,c,true,60); if (h.stone) { add(Kind::Rubble,c,true,300); o.back().pull*=.1; }
    if (h.plants) { if (h.sod) add(Kind::Turf,c,true,20); add(Kind::Thatch,c,true,12); o.back().pull*=.04; /* stalks are strong, a heap of them is not: it lies on something */ add(Kind::Woven,.03,true,10); o.back().leaks=o.back().airs=o.back().enters=.3; add(Kind::Woven,.05,true,15); { auto& m=o.back(); m.dense+=1600*.03/c; m.hours=(m.hours*(m.dense-1600*.03/c)+.006*1600*.03/c)/m.dense; }      /* bare, and smeared with clay */ add(Kind::Woven,c,false,12); add(Kind::Woven,.06,false,12); } add(Kind::Hide,.004,true,6); if (h.wool) add(Kind::Felt,.02,true,8); if (h.trees) { add(Kind::Timber,.08,true,40); add(Kind::Timber,c,false,40); }
    if (h.ice) { add(Kind::Ice,c,true,1); add(Kind::Ice,c,true,.5); auto& m=o.back(); m.dense=330; m.press=5e4; m.pull=2e4; m.stiff=.05; m.leads=.25; m.hours=.002; m.cracks=110; }      // the second is snow cut in blocks: soft, so that a cold rim hardly pulls at it
    // Wattle wants rods of a metre and a half, once round three stakes. Out of shorter ones the same wall has more joints: so much more tying, and at each joint it gives.
    if (const double few=std::clamp(1.5/std::max(h.stemM,.05),1.,10.);few>1) for (auto& m:o) if (m.kind==Kind::Woven) { m.hours*=1+(few-1)*stalk(m); m.pull/=few; }
    // What burns is wanted for the fire too: a kilogram gives some 2.25 MJ over an open one, and whoever builds with it has to find that much again. Where fuel is dear, so are sticks and straw.
    if (fuel<1e3) for (auto& m:o) m.hours+=2.25*fuel*stalk(m);
    // What a fire makes needs that fire: clay hardens at 1000 K, glass runs at 1450, cement at 1700. Where nobody has said how hot their ovens are, what they know stands for it.
    const auto hot=[&](double K, double level) { return h.hotK>=0 ? h.hotK>=K : h.heat>=level; };
    if ((h.fire || h.hotK>0) && hot(1000,1)) add(Kind::Fired,c,true,200); if (hot(1450,4) && h.sheetM!=0) add(Kind::Glass,.006,true,100,8); if (h.spin>=5) add(Kind::Film,.0004,true,8); if (hot(1700,5)) add(Kind::Concrete,c*.5,true,200); // A wall that grows is as thick as the years let it be, and all those years somebody bends, ties and cuts it: a fifth of an hour a square metre, an estimate.
    if (h.living>=3) { add(Kind::Living,.12,true,90); auto& m=o.back(); m.ahead=m.thick/std::max(h.growsM,1e-4); m.hours+=.2*m.ahead/(m.dense*c); } 
    if (h.hotHours>=0) fuel=h.hotHours; std::erase_if(o,[&](Stuff& s) { const bool hot=s.kind==Kind::Fired || s.kind==Kind::Glass || s.kind==Kind::Film || s.kind==Kind::Concrete; if (hot && fuel>1e3) return true; if (hot) s.hours+=lithos::of(h.walls,s.kind).making*fuel; return false; });
    // What its ground does not give is not there: no brick without clay, no concrete without limestone; a pane as dark as its iron lets no light in. Soil that nobody has touched stays as it lies.
    std::erase_if(o,[&](const Stuff& s) { return !s.own && (!h.walls[std::size_t(s.kind)].there || (s.kind==Kind::Glass && !s.clear)); }); pierced(o,c); return o;
}

/// The block. 0 air, else a stuff + 1. ground: layers that lie under the level of the ground; soil: layers of them that can be dug by hand. fine: how many of its cells lie along a plain one, which goes 4.5 times into the height of who builds; what is asked of bodies and walls is the same in metres whatever it is.
struct Block { int nx=0, ny=0, nz=0, ground=0, soil=0; double c=.4, fine=1; std::vector<std::uint8_t> s; int at(int x, int y, int z) const { return (z*ny+y)*nx+x; } int size() const { return nx*ny*nz; }
    int born(int z) const { return z>=ground ? 0 : z>=ground-soil ? 1 : 2; }
    /// The same length in cells of this block that so many plain ones make.
    int cells(double plain) const { return int(plain*fine+.5); } };
/// Things that must last: m3 of them; hours: of work in them a year that is all lost if they lie in the open. Nothing says what they lie in.
struct Store { double m3=0, hours=0; };
struct Site { shelter::Place place; Body body; Time time; std::vector<Stuff> have; int people=30; double eyes=1; double light=1; int sleeps=-1; Store store{}; dig::Kind soil=dig::Kind::Loam; double landHours=0; double plotWide=0, plotDeep=0; double worked=0, worn=0; bool slips=true, airs=true; };       // slips: wind slides off what is round, as it does; else every face takes the push of a flat wall; airs: what weathered() says is counted. worked, worn: hours that went into what cells cannot tell (long thin things, src/Frames.h), once and a year; plotWide, plotDeep: metres of ground given to them along x and y, about the middle of the block; nothing is laid or dug beyond, 0: no end to it. landHours: what a square metre taken up costs the others a year      // people: how many of them there are to build it; sleeps: how many of them to live in it, -1 all, 0 only goods; eyes: size against ours, night eyes more; light: of the star, the Earth's 1
/// A piece of ground nobody has touched. wide, high, deep: in plain cells; its own are `fine` times smaller, and the stuffs of the site have to be made for them: stuffs(hands,b.c).
inline Block ground(const Site& s, int wide=20, int high=12, int deep=6, double fine=1) { Block b; b.fine=fine; b.nx=b.ny=b.cells(wide); b.nz=b.cells(high)+b.cells(deep); b.ground=b.cells(deep); b.c=s.body.heightM/4.5/fine; b.soil=std::min(b.ground,int(s.place.soilM/b.c+.5)); b.s.resize(std::size_t(b.size())); for (int z=0;z<b.nz;++z) for (int i=0;i<b.nx*b.ny;++i) b.s[std::size_t(z*b.nx*b.ny+i)]=std::uint8_t(b.born(z)); return b; }

// GIVEN(aloft): weather is told for two metres over the ground, storms for ten. Higher up the day swings less, a quarter of it for every ten times the height, for it is the ground that heats and cools; a storm pushes harder by the height to the power .28 (open land, a seventh for its speed). By masts on the Earth; by the air of the planet.
inline double swings(double z) { return z<=2 ? 1 : std::max(.2,1-.25*std::log10(z/2)); }
inline double gusts(double z) { return z<=10 ? 1 : dmath::pow(z/10,.28); }
/// How high a step may be, in plain cells: to lift the body costs the same work on every planet, so where it is light they step higher, up to the chest; two cells, four ninths of a body, where it weighs as on the Earth or more.
inline double strides(double G) { return std::clamp(2/std::max(G,.02),2.,3.5); }
enum class Need : std::uint8_t { Warm, Cool, Rain, Beasts, Rays, Light, Ease, Smoke, Keep, Seen }; inline constexpr int kNeeds=10;
/// Of all together, hours a year. gives: against the open sky; cost: a year, build: once.
struct Verdict { double net=0, gives=0, cost=0, build=0, dug=0, laid=0, kg=0, over=0, sleepers=0, loose=0, waits=0; std::array<double,kNeeds> need{}; double nightC=0, noonC=0, lux=0, headM=0, doorM=0, worst=0, airM3s=0, mouthM=0, ladderM=0; };      // waits: years until it is done; over: how far beyond its strength, summed over cells; loose: cells that hang on nothing; worst: the highest load against strength
/// Fields kept between trials: a small change needs little new reckoning.
struct Fields { std::vector<float> mean, warm, sun, re, im, out; elastic::Field u, w; std::vector<float> load, open, lit, tempNight; std::vector<std::uint8_t> floor; };

namespace detail {
using shelter::detail::soft;

// ----- does it stand -------------------------------------------------------------------------------------------------------------------------------------------------
/// Largest and smallest principal stress.
inline std::array<double,2> principal(const double (&t)[6]) {
    const double m=(t[0]+t[1]+t[2])/3, a=t[0]-m, b=t[1]-m, c=t[2]-m, p=(a*a+b*b+c*c)/6+(t[3]*t[3]+t[4]*t[4]+t[5]*t[5])/3; if (p<=1e-18) return {m,m}; const double r=std::sqrt(p), det=(a*(b*c-t[4]*t[4])-t[3]*(t[3]*c-t[4]*t[5])+t[5]*(t[3]*t[4]-b*t[5]))/(2*p*r), q=std::clamp(det,-1.,1.);
    const double f=(kPi/2-dmath::atan2(q,std::sqrt(std::max(0.,1-q*q))))/3; return {m+2*r*dmath::cos(f),m+2*r*dmath::cos(f+2*kPi/3)};
}
/// Weight, and weight with a push from the side (src/Elastic.h). Ground that nobody has touched near by does not move. Returns how far beyond strength all cells together are.
/// Begins from the shifts in `f`. allowed: more than that and it is given up when the weight alone is too much.
inline constexpr int kFirst=12; inline constexpr double kFar=1.5;
inline double stands(const Site& s, const Block& b, Fields& f, int turns, double& worst, double allowed=1e18) {
    static thread_local elastic::Solid body; static thread_local elastic::Field F; static thread_local std::vector<int> el; body.shape(b.nx,b.ny,b.nz); if (f.u.size()!=body.nodes*3) { f.u=body.field(); f.w=body.field(); } f.load.assign(std::size_t(b.size()),0); worst=0; el.clear();
    const auto lies=[&](const Stuff& m) { return m.moves && !m.in; }; const int sheet=b.nx*b.ny; const auto stuff=[&](int i) -> const Stuff& { return s.have[std::size_t(b.s[std::size_t(i)]-1)]; }; const auto moved=[&](int x, int y, int z) { return x>=0 && y>=0 && z>=0 && x<b.nx && y<b.ny && z<b.ground && b.s[std::size_t(b.at(x,y,z))]!=b.born(z); };
    for (int y=0;y<b.ny;++y) for (int x=0;x<b.nx;++x) { bool hollow=false; for (int z=0;z<b.nz;++z) { const int i=b.at(x,y,z); if (!b.s[std::size_t(i)]) { hollow=true; continue; } const auto& m=stuff(i); if (!m.own || hollow || moved(x,y,z) || moved(x-1,y,z) || moved(x+1,y,z) || moved(x,y-1,z) || moved(x,y+1,z) || moved(x,y,z-1) || moved(x,y,z+1)) body.stiff[body.cell(x,y,z)]=float(lies(m) ? 1e5*b.c : m.stiff*1e9*b.c); } }      // what is put aside every day carries nothing, but hangs on what is round it
    // Untouched ground holds what lies on it, and the edge of the block holds all.
    for (int z=0;z<b.nz;++z) for (int y=0;y<b.ny;++y) for (int x=0;x<b.nx;++x) { const int i=b.at(x,y,z); if (!b.s[std::size_t(i)]) continue; if (body.stiff[body.cell(x,y,z)]>0) el.push_back(i); else if (z<b.ground) for (int n=0;n<8;++n) body.held[body.node(x+(n&1),y+(n>>1&1),z+(n>>2))]=1; }
    for (int z=0;z<b.ground;++z) for (int y=0;y<=b.ny;++y) for (int x=0;x<=b.nx;++x) if (!z || !x || !y || x==b.nx || y==b.ny) body.held[body.node(x,y,z)]=1;
    body.ready(); const double c=b.c, g=s.place.gravity, storm=.5*s.place.airDense*s.place.stormMps*s.place.stormMps*1.2; double over=0;
    const auto skin=[](Kind k) { return k==Kind::Hide || k==Kind::Film || k==Kind::Felt; };
    // How many cells from what frames it each clear cell lies, 0: nothing does.
    static thread_local std::vector<int> pane, row; pane.assign(std::size_t(b.size()),0); row.clear(); const auto next=[&](int i, auto&& call) { const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; if (x) call(i-1); if (x+1<b.nx) call(i+1); if (y) call(i-b.nx); if (y+1<b.ny) call(i+b.nx); if (z) call(i-sheet); if (z+1<b.nz) call(i+sheet); };
    for (int i:el) if (stuff(i).clear) next(i,[&](int j) { if (!pane[std::size_t(i)] && b.s[std::size_t(j)] && !stuff(j).clear && !lies(stuff(j)) && !skin(stuff(j).kind)) { pane[std::size_t(i)]=1; row.push_back(i); } }); for (std::size_t q=0;q<row.size();++q) next(row[q],[&](int j) { if (b.s[std::size_t(j)] && stuff(j).clear && !pane[std::size_t(j)]) { pane[std::size_t(j)]=pane[std::size_t(row[q])]+1; row.push_back(j); } });
    // What each cell bears, over its stiffness, and how much harder its bending pulls; once for all looks at the strains below.
    static thread_local std::vector<float> bears; const std::size_t all=body.nodes; bears.resize(all*5+4);
    for (int i:el) { const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; const auto& m=stuff(i); if (lies(m)) { const std::size_t at=body.cell(x,y,z); bears[at]=bears[at+all]=1e18f; for (int k=2;k<5;++k) bears[at+std::size_t(k)*all]=1; continue; } const double e=m.stiff*1e9/c; const bool soft_=skin(m.kind), sheet_=m.tight && !m.own && !soft_ && m.thick<c*.95; double pull=m.pull/e, press=m.press/e;
        // A skin wrinkles where it is pressed; that harms nothing while something stiffer beside it carries the weight. Alone it is no vault.
        const auto beside=[&](auto&& call) { for (int q=0;q<6;++q) { const int X=x+(q==0)-(q==1), Y=y+(q==2)-(q==3), Z=z+(q==4)-(q==5); if (X>=0 && Y>=0 && Z>=0 && X<b.nx && Y<b.ny && Z<b.nz && b.s[std::size_t(b.at(X,Y,Z))]) call(q/2,b.at(X,Y,Z)); } }; if (soft_) beside([&](int, int j) { if (!stuff(j).own && !lies(stuff(j)) && !skin(stuff(j).kind)) press=1e18; });
        // What is brittle gets twice the margin, less what the warmth of the day already pulls.
        if (m.brittle) pull=std::max(.1*m.pull,m.pull-m.cracks*(s.place.dayC*.5+(m.clear ? 6 : 0)))/(2*e);
        // A pane is held at its rim. Farther from a frame than half a pane there are only seams, and a thin one that is free over a long way buckles.
        if (m.clear && m.wide>0) { const int far=pane[std::size_t(i)]; if (!far || far>std::max(1,int(std::ceil(m.wide/(2*c))))) pull*=.05; const double q=m.thick/(2*c*(far ? far : 9)); press=std::min(press,.9*fabric::kPhysics[std::size_t(m.kind)].stiff*1e9*q*q*m.fill/e); }
        // A sheet bends as a sheet, not as a slab a cell thick: the same bending pulls c/thick times harder in it. It lies across the way in which least of the same goes on.
        int flat=-1; if (sheet_) { int on[3]{}; beside([&](int axis, int j) { on[axis]+=b.s[std::size_t(j)]==b.s[std::size_t(i)]; }); flat=on[2]<=on[0] && on[2]<=on[1] ? 2 : on[1]<=on[0] ? 1 : 0; }
        const std::size_t at=body.cell(x,y,z); bears[at]=float(pull/1.5); bears[at+all]=float(press/1.5); for (int k=0;k<3;++k) bears[at+std::size_t(2+k)*all]=k==flat ? float(c/m.thick) : 1.f; }
    // Load of every cell against that, in its middle and in the middles of its six sides. In a trial only those that bear too much are looked at closely: mean and spread
    // bound a stress from outside, and four cells at once are quickly found to be safe. What flies apart (no number any more) is broken, not safe.
    const auto strain=[&](bool push) { using elastic::Four; using elastic::four; const bool rough=allowed<1e17; const Four third=four(1.f/3), sixth=four(1.f/6); over=0; worst=0;
        body.strains(f.u,push ? f.w : f.u,[&](std::size_t at, const elastic::Strains& a, const elastic::Strains& d) {
            Four t0[7][6], t1[7][6], out[7], in[7]; const auto spread=[&](const Four (&t)[6], Four& m) { m=(t[0]+t[1]+t[2])*third; const Four x=t[0]-m, y=t[1]-m, z=t[2]-m; return elastic::root((x*x+y*y+z*z)*sixth+(t[3]*t[3]+t[4]*t[4]+t[5]*t[5])*third); };
            for (int p=0;p<7;++p) { const int k=p ? (p-1)/2 : 0; const Four end=p ? four(p&1 ? -1.f : 1.f)*elastic::load(&bears[at+std::size_t(2+k)*all]) : four(0); a.stress(k,end,t0[p]); Four m, m1=four(0), r=spread(t0[p],m); if (push) { d.stress(k,end,t1[p]); r=r+spread(t1[p],m1); } const Four far=r+r+elastic::root(m1*m1); out[p]=far+m; in[p]=far-m; }
            const int z=int(at/std::size_t(body.wide*(b.ny+1))), y=int(at/std::size_t(body.wide))%(b.ny+1), x=int(at%std::size_t(body.wide));
            for (int l=0;l<4;++l) { const std::size_t here=at+std::size_t(l); if (!(body.stiff[here]>0)) continue; const double pull=bears[here], press=bears[here+all]; double most=0;
                for (int p=0;p<7;++p) { const double least=rough ? std::max(most,.999) : most; if (out[p][l]<=least*pull && in[p][l]<=least*press) continue; for (int sign=push ? -1 : 0;sign<=(push ? 1 : 0);++sign) { double t[6]; for (int j=0;j<6;++j) t[j]=double(t0[p][j][l])+(sign ? double(sign)*t1[p][j][l] : 0); const auto v=principal(t); most=std::isfinite(v[0]) && std::isfinite(v[1]) ? std::max({most,v[0]/pull,-v[1]/press}) : 1e9; } }
                f.load[std::size_t(b.at(x+l,y,z))]=float(most); worst=std::max(worst,most); if (most>1) over+=.3+std::min(most-1,4.); } }); };
    for (int side=0;side<2;++side) {
        if (side && allowed<1e17) { strain(false); if (over>allowed) return over; } F.assign(body.nodes*3,0.f);
        for (int i:el) { const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; const auto& m=stuff(i); const auto none=[&](int X, int Y, int Z) { return X<0 || Y<0 || Z>=b.nz || X>=b.nx || Y>=b.ny || !b.s[std::size_t(b.at(X,Y,Z))]; }; double fx=0, fy=0, fz=0;
            if (!side) { fz=-m.dense*c*c*c*g-(z>=b.ground && none(x,y,z+1) ? 600*g/9.81*c*c : 0); } else if (z>=b.ground) { const double w=m.dense*c*c*c*g*s.place.quake, face=storm*gusts((z-b.ground+.5)*c)*c*c*(m.tight ? 1 : .3); double ax=1, ay=1; if (s.slips && (none(x-1,y,z) || none(x+1,y,z) || none(x,y-1,z) || none(x,y+1,z))) { double n[3]{}; for (int dz=-2;dz<=2;++dz) for (int dy=-2;dy<=2;++dy) for (int dx=-2;dx<=2;++dx) if (none(x+dx,y+dy,z+dz)) { n[0]+=dx; n[1]+=dy; n[2]+=dz; } const double all=n[0]*n[0]+n[1]*n[1]+n[2]*n[2]; if (all>0) { ax=std::max(.15,n[0]*n[0]/all); ay=std::max(.15,n[1]*n[1]/all); } }      // the push goes with the square of how squarely the wind meets a face: a cylinder takes two thirds of a wall, a ball half
                fx=.8*w+ax*((none(x-1,y,z) ? .5*face : 0)+(none(x+1,y,z) ? .3*face : 0)); fy=.4*w+ay*((none(x,y-1,z) ? .25*face : 0)+(none(x,y+1,z) ? .15*face : 0)); fz=none(x,y,z+1) ? .4*face : 0; }
            for (int n=0;n<8;++n) { const std::size_t k=body.node(x+(n&1),y+(n>>1&1),z+(n>>2)); F[k]+=float(fx/8); F[k+body.nodes]+=float(fy/8); F[k+2*body.nodes]+=float(fz/8); } }
        bool hopeless=false; body.solve(F,side ? f.w : f.u,turns,.00316,[&](int t) { if (allowed>1e17 || t!=kFirst || turns<2*kFirst) return false; strain(side); return hopeless=over>kFar*allowed+3; }); if (hopeless) return over; }      // a third of the way it is plain enough what will never do
    strain(true); return over;
}

using through::ways;
/// From a cell along a line to the sky: how much light, air and mass there is on the way.
struct Look { double light=1, air=1, kg=0, day=1, way=1; };      // air: by night and in the rain, day: when what can be put aside is; way: for beasts
/// How the kinds that lie in a block let things by, side by side, for all the questions of one trial. in: where anything was changed; past it over the ground is only air.
struct Pass { int nx=0, ny=0, nz=0, ground=0; through::Box in; const std::uint8_t* s=nullptr; bool has[256]{}; double by[256][4], kg[256]; };      // by: light, air, day, way as in Look
inline Look look(const Pass& a, int x, int y, int z, int w) {
    const auto& W=ways(); const int dx=W.d[w][0], dy=W.d[w][1], dz=W.d[w][2]; double q[4]{1,1,1,1}, kg=0; const auto& in=a.in; const auto end=[&] { Look o; o.light=q[0]; o.air=q[1]; o.day=q[2]; o.way=q[3]; o.kg=kg; return o; };
    const std::ptrdiff_t next=(dz*a.ny+dy)*a.nx+dx; const std::uint8_t* k=a.s+(z*a.ny+y)*a.nx+x; for (int n=0;n<256;++n) { x+=dx; y+=dy; z+=dz; k+=next; if (x<0 || y<0 || z<0 || x>=a.nx || y>=a.ny || z>=a.nz) { if (z<a.ground) q[0]=q[1]=q[2]=q[3]=0; return end(); }
        if (z>=a.ground && (z>in.z1 || x<in.x0 || x>in.x1 || y<in.y0 || y>in.y1)) return end(); if (!*k) continue; kg+=a.kg[*k]*W.len[w]; const double* by=a.by[*k]; for (int j=0;j<4;++j) q[j]*=by[j]; if (q[0]<=0 && kg>3000) break; } return end();
}
/// Where in a block its cells are.
struct Spot { short x, y, z; };
inline const Spot* spots(const Block& b) { static thread_local std::vector<Spot> all; static thread_local int nx=0, ny=0, nz=0; if (nx!=b.nx || ny!=b.ny || nz!=b.nz) { nx=b.nx; ny=b.ny; nz=b.nz; all.resize(std::size_t(b.size())); for (int i=0;i<b.size();++i) all[std::size_t(i)]={short(i%nx),short(i/nx%ny),short(i/(nx*ny))}; } return all.data(); }
} // namespace detail

/// Who digs under a roof of earth works bent, at one narrow face, and drags all of it out by the way they came: so many times the hours of an open pit. An estimate.
inline constexpr double kUnder=2.5;
/// Hours for a square metre of a wall that was made before and is only put up: two put up a round tent of 47 m2, lattice and felt, in three hours (doi.org/10.3390/su11030687).
inline constexpr double kSpread=.065;
/// Weather that light, warmth and strength do not tell. Slanting rain takes earth from what nothing shelters, and it is smeared on again; air that goes through takes smoke, breath and heat along (Breath.h); beasts do not come up to a high floor.
// GIVEN(wash): a metre of rain takes a third of a millimetre of bare earth: 6.4 mm in twenty years where some twenty metres fell (eprints.iisc.ac.in/19580; the rain is a guess); by the stuff and its clay.
// GIVEN(airing): smoke of open fires takes 95 million years of life from 2.1 thousand million heads in a year (WHO), 135 hours of a head's 3000, in kitchens where 17 changes an hour go through some 30 m3 (doi PMC7615186; the size is a guess): 0.14 m3 a second; twice that where no air goes. Close air up to 30 hours as in Rooms.h, half of it gone at the ten litres a second for each that the WHO asks for.
// GIVEN(above): of what beasts cost about a house six tenths go where the floor lies high, a quarter if they can walk up, by e for every metre and a half; damp ground costs 26 hours of fever a year (Grove.h), by e for every 0.8 m; by the beasts themselves.
// Where more than two metres of rain fall, water stands over flat ground some weeks a year (Hollows.h, GIVEN(flood)): what lies under it is of no use as long, and bare earth in it is laid again four times.
inline double floods(const shelter::Place& p) { return ramp(1500,3400,p.rainMm)*.12; }
inline double floodM(const shelter::Place& p) { return .25+.5*ramp(1500,3400,p.rainMm); }
struct Weathered { double wash=0, smoke=0, close=0, cool=0, beasts=0, damp=0, airM3s=0, mouthM=0, drowned=0; };      // drowned: share of the year it stands in water; hours a year for the whole house; wash, smoke, close: lost, the others won; fire: what a fire within is worth to them, and more than that nobody bears of its smoke; mouthM: how high its highest opening is
inline Weathered weathered(const Site& s, const Block& b, const Verdict& v, const Fields& f, int top, double fire) {
    Weathered o; const auto& p=s.place; const double c=b.c, face=c*c; const auto in=[&](int x, int y, int z) { return x>=0 && y>=0 && z>=0 && x<b.nx && y<b.ny && z<b.nz; }; const auto air=[&](int x, int y, int z) { return !in(x,y,z) || !b.s[std::size_t(b.at(x,y,z))]; };
    static thread_local std::vector<int> roof; roof.assign(std::size_t(b.nx*b.ny),-1); for (int y=0;y<b.ny;++y) for (int x=0;x<b.nx;++x) for (int z=top;z>=b.ground;--z) if (!air(x,y,z)) { roof[std::size_t(y*b.nx+x)]=z; break; }
    // Rain comes with the wind: so far sideways for each metre down.
    const double fall=6.5*std::sqrt(p.gravity/9.81*1.22/std::max(.05,p.airDense)), lean=std::clamp(p.windMps*1.6/std::max(.5,fall),.05,3.), often=floods(p), deep=floodM(p); double hours=0, soaked=0;
    for (int z=b.ground;z<=top;++z) for (int y=0;y<b.ny;++y) for (int x=0;x<b.nx;++x) { const int k=b.s[std::size_t(b.at(x,y,z))]; if (!k) continue; const auto& m=s.have[std::size_t(k-1)]; if ((m.kind!=Kind::Cob && m.kind!=Kind::Turf) || m.piece[0]>0) continue; double wet=roof[std::size_t(y*b.nx+x)]==z; for (int d=0;d<4;++d) { const int X=(d==0)-(d==1), Y=(d==2)-(d==3); if (!air(x+X,y+Y,z)) continue; bool open=true; for (int n=0;z+n<=top && open;++n) open=air(x+X*(1+int(n*lean)),y+Y*(1+int(n*lean)),z+n); if (often>0 && (z-b.ground+.5)*c<deep) soaked+=face*c*m.dense*m.hours; if (open) wet+=.25*std::min(lean,1.5); } hours+=wet*face*m.dense/m.fill*m.hours; }
    o.wash=p.rainMm/1000*hours*.00032+4*often*soaked; if (f.floor.empty() || f.open.empty() || v.sleepers<=0) return o;
    // From the floor through all that is hollow; where it ends in the open there is a hole. What hands put aside by day is one too.
    static thread_local std::vector<std::uint8_t> seen; static thread_local std::vector<int> row; seen.assign(std::size_t(b.size()),0); row.clear(); std::vector<breath::Hole> holes; double low=1e9; int floor=0; const auto goes=[&](int i) { const int k=b.s[std::size_t(i)]; return !k ? 1. : s.have[std::size_t(k-1)].tight ? s.have[std::size_t(k-1)].airs : .7; };
    for (int z=1;z<=top;++z) for (int y=1;y<b.ny-1;++y) for (int x=1;x<b.nx-1;++x) { const int i=b.at(x,y,z); if (f.floor[std::size_t(i)] && !b.s[std::size_t(i)] && f.open[std::size_t(i)]<.5) { low=std::min(low,(z-b.ground)*c); ++floor; if (!seen[std::size_t(i)]) { seen[std::size_t(i)]=1; row.push_back(i); } } }
    if (!floor) return o; const int sheet=b.nx*b.ny; std::vector<double> let; let.assign(std::size_t(5*(b.nz+1)),0); for (std::size_t q=0;q<row.size();++q) { const int i=row[q], x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; for (int d=0;d<6;++d) { const int X=x+(d==0)-(d==1), Y=y+(d==2)-(d==3), Z=z+(d==4)-(d==5); if (!in(X,Y,Z)) continue; const int j=b.at(X,Y,Z); if (seen[std::size_t(j)]) continue; const double by=goes(j); if (by<=.01) continue; if (b.s[std::size_t(j)] ? by>.5 : f.open[std::size_t(j)]<.6) { seen[std::size_t(j)]=1; row.push_back(j); } else if (d<5) let[std::size_t(5*Z+d)]+=by*face; } }
    for (int z=0;z<b.nz;++z) for (int d=0;d<5;++d) if (const double m2=let[std::size_t(5*z+d)];m2>0) { holes.push_back({(z-b.ground+.5)*c,m2,d}); o.mouthM=std::max(o.mouthM,holes.back().z); }
    const double hand=std::min(s.time.hand,3.), hot=.5*ramp(24,40,p.warmC+.7*p.seasonC+.5*p.dayC); o.airM3s=breath::through(p,holes,4); const double a=o.airM3s, each=a/std::max(1.,v.sleepers), blows=std::min(1.5,a/std::max(face,std::sqrt(floor*face)*s.body.heightM)); o.smoke=std::min(fire,v.sleepers*hand*270*.14/(a+.14)); o.close=v.sleepers*hand*30*.01/(each+.01); if (s.time.cools>=shelter::kNone) o.cool=v.sleepers*hand*900./17*.7*blows*hot;
    { const double high=std::max(0.,low); o.beasts=v.sleepers*p.beasts*(s.body.fire ? .6 : 1)*.004*s.body.lifeYears*.5*shelter::kHours*.35*(s.time.people>400 ? .35 : 1)*(s.body.flies ? .6 : .25)*(1-dmath::exp(-high/1.5)); o.damp=v.sleepers*26*ramp(300,1800,p.rainMm)*std::min(s.time.hand,4.)*(1-dmath::exp(-high/.8)); o.drowned=often*ramp(deep,0,high); }
    return o; }

/// Everything about a block of cells. turns: how long the fields are worked at; few are enough when little changed since `f`. bears: ask also whether it stands, which takes longest.
inline Verdict judge(const Site& s, const Block& b, Fields& f, int turns=60, bool bears=true) {
    using namespace detail; Verdict v; const auto& p=s.place; const auto& B=s.body; const auto& t=s.time; const int n=b.size(), sheet=b.nx*b.ny; const double c=b.c, h=B.heightM, G=p.gravity/9.81; const auto& W=ways(); const Spot* const spot=spots(b); const double fine=b.fine; const int edge_=b.cells(2);      // edge_: two plain cells
    const auto solid=[&](int i) { return b.s[std::size_t(i)]!=0; }; const auto what=[&](int i) -> const Stuff& { return s.have[std::size_t(b.s[std::size_t(i)]-1)]; };
    const auto lies=[&](int i) { return solid(i) && what(i).moves && !what(i).in; }; const auto bars=[&](int i) { return solid(i) && !lies(i); };       // lies: put aside by whoever comes; bars: stops a body
    int low=b.nz, high=0, x0=b.nx, x1=-1, y0=b.ny, y1=-1; for (int z=0;z<b.nz;++z) for (int y=0, was=b.born(z);y<b.ny;++y) for (int x=0, i=b.at(0,y,z);x<b.nx;++x, ++i) if (b.s[std::size_t(i)]!=was) { low=std::min(low,z); high=std::max(high,z); x0=std::min(x0,x); x1=std::max(x1,x); y0=std::min(y0,y); y1=std::max(y1,y); }
    if (x1<0) return v; if (bears) v.over=stands(s,b,f,turns,v.worst); double bail=0; const int X0=std::max(0,x0-edge_), X1=std::min(b.nx-1,x1+edge_), Y0=std::max(0,y0-edge_), Y1=std::min(b.ny-1,y1+edge_), Z0=std::max(0,std::min(low,b.ground)-edge_), Z1=std::min(b.nz-1,std::max(high,b.ground)+edge_);      // nothing changes farther off
    // Only the kinds that lie there: what they let by, and what is asked of them again and again.
    static thread_local Pass pass; pass.nx=b.nx; pass.ny=b.ny; pass.nz=b.nz; pass.ground=b.ground; pass.in={x0,x1,y0,y1,low,high}; pass.s=b.s.data(); std::fill(pass.has,pass.has+256,false); { const int from=std::min(Z0,low)*sheet, to=(Z1+1)*sheet; for (int i=from;i<to;++i) pass.has[b.s[std::size_t(i)]]=true; pass.has[0]=pass.has[1]=pass.has[2]=true; }
    static thread_local float leaks_[256], shows_[256]; std::uint8_t marks[256]{}; enum : std::uint8_t { Lies=1, Bars=2, Smokes=4, Cut=8 };      // Smokes: keeps smoke in; Cut: has a gap or a rim, or moves
        leaks_[0]=shows_[0]=1; for (int k=1;k<=std::min(255,int(s.have.size()));++k) if (pass.has[k]) { const auto& m=s.have[std::size_t(k-1)]; const auto K=std::size_t(k); pass.kg[K]=m.dense*b.c; double* by=pass.by[K]; by[0]=m.tight ? m.shows : .7; by[1]=m.tight ? m.leaks : .7; by[2]=m.tight ? m.airs : .7; by[3]=m.tight ? m.enters : .7; shows_[K]=float(by[0]); leaks_[K]=float(by[1]);
        const bool lies_=m.moves && !m.in; marks[K]=std::uint8_t((lies_ ? Lies : Bars)|(!m.moves && !(m.from && !m.in) ? Smokes : 0)|(m.from>0 || (m.clear && m.tight) ? Cut : 0)); }
    constexpr int kFar=300; const auto bars_=[&](int i) { return (marks[b.s[std::size_t(i)]]&Bars)!=0; };
    // ----- labour
    const dig::Folk digger{B.kg,h,B.loadKg,B.walkMps}; double work[2][64]{}; for (int z=low;z<std::min(b.ground,64);++z) for (int k=0;k<2;++k) work[k][z]=dig::hours(dig::soil(k ? dig::Kind::Rock : s.soil),digger,dig::bare(dig::soil(k ? dig::Kind::Rock : s.soil)),{(b.ground-z-.5)*c,3*h,0},G).all();
    if (t.stay<1) {      // who comes in winter finds the ground frozen, as deep as the cold of the year reaches (Stefan); who stays for years digs in summer
        double cold=0, days=0; for (int m=0;m<12;++m) { const double T=p.warmC-p.seasonC*dmath::cos(kPi*m/6); if (T<0) { cold-=T*30.4; days+=1/12.; } } const double deep=.035*std::sqrt(cold); if (days>0) for (int z=low;z<std::min(b.ground,64);++z) if ((b.ground-z-.5)*c<deep) { const double hard=dig::hours(dig::soil(dig::Kind::Frozen),digger,dig::Means{},{(b.ground-z-.5)*c,3*h,0},G).all(); work[0][z]+=days*std::max(0.,hard-work[0][z]); } }
    const double spade=t.digs>0 ? t.hand/t.digs : t.byHand(.8);
    const double lay_=t.byHand(.7), make_=t.byHand(.6); double price=s.worked, spoil=0, wear=s.worn, heaved=0, stalks=0, straw=0, along=0, saved=0; for (int z=low;z<=high;++z) for (int k=y0*b.nx;k<(y1+1)*b.nx;++k) { const int i=z*sheet+k, was=b.born(z), is=b.s[std::size_t(i)]; if (is==was) continue; const double m3=c*c*c;
        if (was) { bool roofed=false; for (int q=i+sheet;q<b.ground*sheet && !roofed;q+=sheet) roofed=solid(q) && b.s[std::size_t(q)]==b.born(q/sheet); v.dug+=m3; price+=m3*work[was-1][z]*spade*(roofed ? kUnder : 1); spoil+=m3*1700; }
        if (is) { const auto& m=s.have[std::size_t(is-1)]; const double kg=m.dense*m3, up=std::max(0.,(z-b.ground+.5)*c); v.kg+=kg; v.laid+=m3; if (m.paid) continue; const bool made=m.piece[0]>0, earth=m.kind==Kind::Cob || m.kind==Kind::Turf || m.kind==Kind::Adobe || (made && m.kind==Kind::Fired); const double grew=stalk(m), fetch=earth || grew>0 ? 0 : t.carryHours>0 ? t.haulKm/1000*t.carryHours*t.hand : 2*t.haulKm*1000/(B.walkMps*3600*B.loadKg)*(m.kind==Kind::Rubble ? .4 : .7);
            // Who moves on takes along what is lighter to carry for a day than to make again. It comes made: cut, sewn and tied once in its life, and only spread out and lashed at every camp.
            const double load=t.carryHours>0 ? 20*t.carryHours/1000*t.hand : 2e4/(B.walkMps*3600*B.loadKg), anew=m.hours*make_+fetch, again=load+anew*std::max(t.stay,.003)/std::max(m.lasts,.1); const bool takes=t.stay<2 && !earth && again<anew; if (earth) heaved+=kg; { const double cut=kg*grew*(takes ? std::max(t.stay,.003)/std::max(m.lasts,.1) : 1); stalks+=cut; if (m.kind==Kind::Thatch) straw+=cut; }
            double each=kg*(takes ? again : anew)+kg*p.gravity*up/(75*.25*3600)+c*c*(takes ? kSpread : .35)*lay_; if (up>h*1.2) each*=1.35; if (!takes && z && !solid(i-sheet)) { bool beside=false; const int x=k%b.nx, y=k/b.nx; for (int q=0;q<4;++q) { const int X=x+(q==0)-(q==1), Y=y+(q==2)-(q==3); if (X>=0 && Y>=0 && X<b.nx && Y<b.ny && solid(b.at(X,Y,z-1))) beside=true; } /* a dry piece is held till the mud on it grips: beside what stands its bed lies at some 45 degrees, further in ever flatter (src/Pieces.h); wet earth is held till it has dried */ const double props=made ? 1-(beside ? ramp(.6,.9,m.leans) : ramp(.8,1.5,m.leans)) : 0; each+=c*c*(made ? .1+1.5*props : !beside ? 1.6 : m.sets>0 ? 1. : .5)*lay_+(made ? each*props : earth || m.kind==Kind::Rubble ? each*(!beside ? 1 : .3) : 0); }
            if (takes) { price+=each; along+=kg; saved+=kg*(anew-again)+c*c*(.35-kSpread)*lay_; continue; }
            price+=each; wear+=each/std::max(1.,m.lasts*(p.rainMm<350 ? 2 : 1)); } }
    // What does not go along at the first time is fetched: there and back again, and half of the household waits with the goods and the young till it is all there. Past some weight they rather leave it and build anew.
    if (along>0) { const double once=std::max(1.,.6*s.people*(t.carryKg>0 ? t.carryKg : B.loadKg)), again=std::max(0.,along/once-1); price+=std::min(saved,again*2*2e4/(B.walkMps*3600)*std::max(1.,.5*s.people)*t.byHand(.6)); }      // GIVEN(household): six of ten are grown
    double pool=0; for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { int z=b.nz-1; while (z>=0 && !solid(b.at(x,y,z))) --z; if (z<b.ground-1) pool+=c*c*p.rainMm/1000*dig::bail(digger,dig::Means{},1,(b.ground-z)*c+1,G)*6; }       // rain that runs into what is open has to be carried out again
    // Stalks and wood grow thin: what all houses of the place take in a year comes from a circle about it, the wider the less grows there. A guess: half a kilogram fit to build with on a square metre where all grows well.
    // Somebody has looked how far the next of it stands (Woods.h): there it comes from, and from farther if every house of the place takes as much, which lasts some twelve years.
    if (stalks>0 && t.woodKm>=0) { const auto bring=[&](double kg, double km, double more) { const double far=std::max(t.haulKm,km+more*kg/std::max(s.people,1)/std::clamp(t.stay,1.,12.)); return kg*(t.carryHours>0 ? far/1000*t.carryHours*t.hand : 2*far*1000/(B.walkMps*3600*B.loadKg)*.7); }; const double each=bring(stalks-straw,t.woodKm,t.woodMore)+bring(straw,t.stalkKm,t.stalkMore); price+=each; wear+=each/12; }
    else if (stalks>0) { const double far=std::max(t.haulKm,std::sqrt(stalks*std::max(1.,double(t.people)/std::max(s.people,1))/(.5*std::max(p.grow,.002)*kPi))*2/3000), each=stalks*(t.carryHours>0 ? far/1000*t.carryHours*t.hand : 2*far*1000/(B.walkMps*3600*B.loadKg)*.7); price+=each; wear+=each/12; }
    // Water in the ground: what stands above the floor of a pit runs into it, and of the rain about it a third comes through its walls. How deep it stands is a guess from the rain: a man's height and less in the tropics, twenty metres in a desert.
    { const double stands_=p.waterM>=0 ? p.waterM : 1.5+25*dmath::exp(-p.rainMm/600); double area=0, deep=0, rim=0; for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const auto open_=[&](int X, int Y, int z) { return X>=0 && Y>=0 && X<b.nx && Y<b.ny && !solid(b.at(X,Y,z)); }; int z=0; while (z<b.ground && solid(b.at(x,y,z))) ++z; if (z>=b.ground) continue; const double down=(b.ground-z)*c; area+=c*c; deep=std::max(deep,down); for (int d=0;d<4;++d) if (!open_(x+(d==0)-(d==1),y+(d==2)-(d==3),z)) rim+=c*down; }
      const double m3=.3*p.rainMm/1000*rim+(deep>stands_ ? dig::seep(dig::soil(s.soil),std::sqrt(area/kPi),deep-stands_)*8766*std::min(1.,t.stay) : 0); if (m3>0) pool+=m3*dig::bail(digger,dig::Means{},1,deep+1,G); }
    price+=std::max(0.,heaved-spoil)/1700*dig::hours(dig::soil(dig::Kind::Loam),digger,dig::Means{},{.5,8*h,0},G).all()*spade; // What is narrower than a cell, or moves: cells side by side are one opening, laid out, fitted and gone to as one. Aside in the morning, back in the evening; what is too heavy for one takes many.
    double daily=0; { static thread_local std::vector<int> row; static thread_local std::vector<std::uint8_t> had; had.assign(std::size_t(n),0); const auto cut=[&](int i) { return solid(i) && (what(i).from>0 || (what(i).clear && what(i).tight)); };
      if (std::any_of(marks,marks+256,[](std::uint8_t q) { return (q&Cut)!=0; })) for (int z=low;z<=high;++z) for (int k=y0*b.nx;k<(y1+1)*b.nx;++k) { const int i=z*sheet+k; if (had[std::size_t(i)] || !cut(i)) continue; bool fitted=false; double kg=0, edge=0; row.assign(1,i); had[std::size_t(i)]=1;
        for (std::size_t q=0;q<row.size();++q) { const int j=row[q], x=j%b.nx, y=j/b.nx%b.ny, h_=j/sheet; const auto& m=what(j); fitted=fitted || m.in || m.moves || m.clear; if (m.from && (m.in || !m.moves)) edge+=4*m.gap; else for (int e=0;e<6;++e) { const int X=x+(e==0)-(e==1), Y=y+(e==2)-(e==3), Z=h_+(e==4)-(e==5); if (X>=0 && Y>=0 && Z>=0 && X<b.nx && Y<b.ny && Z<b.nz && solid(b.at(X,Y,Z)) && !(cut(b.at(X,Y,Z)))) edge+=c; } if (m.moves) kg+=(m.in ? s.have[std::size_t(m.in-1)].dense*m.gap*m.gap*c : m.dense*c*c*c)*G; const auto go=[&](bool in, int e) { if (in && !had[std::size_t(e)] && cut(e)) { had[std::size_t(e)]=1; row.push_back(e); } }; go(x>0,j-1); go(x+1<b.nx,j+1); go(y>0,j-b.nx); go(y+1<b.ny,j+b.nx); go(h_>0,j-sheet); go(h_+1<b.nz,j+sheet); }
        price+=(1+(fitted ? 1.5*edge : 0))*t.byHand(.7); daily+=.5*edge*t.byHand(.7); if (kg>0) daily+=730./3600*(5+6*kg/B.loadKg+(kg>B.loadKg ? 60*(kg/B.loadKg-1) : 0))*t.hand; } }
    v.build=price; bail=pool*t.byHand(.8)+daily;
    // ----- what hangs on nothing falls
    static thread_local std::vector<std::uint8_t> seen; static thread_local std::vector<int> line; line.clear();
    const auto near=[&](int i, auto&& call) { const auto [x,y,z]=spot[i]; if (x) call(i-1); if (x+1<b.nx) call(i+1); if (y) call(i-b.nx); if (y+1<b.ny) call(i+b.nx); if (z) call(i-sheet); if (z+1<b.nz) call(i+sheet); };
    { // Column by column first: nearly all of it stands on what is under it. Beside the box the ground lies as it always did. Then what is left hangs on its neighbours, or on nothing.
      static thread_local std::vector<int> left; left.clear(); seen.assign(std::size_t(n),1); const auto holds=[&](int from, int to) { return seen[std::size_t(from)] && solid(from) && (!(marks[b.s[std::size_t(from)]]&Lies) || (marks[b.s[std::size_t(to)]]&Lies)); };
      for (int z=low;z<=high;++z) for (int y=y0;y<=y1;++y) for (int x=x0, i=b.at(x0,y,z);x<=x1;++x, ++i) if (solid(i) && z && !holds(i-sheet,i)) { seen[std::size_t(i)]=0; left.push_back(i); }
      for (int i:left) if (!seen[std::size_t(i)]) near(i,[&](int j) { if (!seen[std::size_t(i)] && holds(j,i)) { seen[std::size_t(i)]=1; line.push_back(i); } });
      for (std::size_t q=0;q<line.size();++q) near(line[q],[&](int j) { if (!seen[std::size_t(j)] && holds(line[q],j)) { seen[std::size_t(j)]=1; line.push_back(j); } }); for (int i:left) v.loose+=!seen[std::size_t(i)]; }
    // ----- who gets in: from the edge of the block over the ground, the higher the better. How high it is free is told in plain cells: two for who creeps, five for who stands and has a little over
    f.floor.assign(std::size_t(n),0); static thread_local std::vector<std::uint8_t> room, clear; clear.assign(std::size_t(n),0); room.assign(std::size_t(n),0); int need[7]; for (int k=0;k<7;++k) need[k]=fine==1 ? k : int(std::ceil(k*fine-.25)); const int all_=need[6]; const auto level=[&](std::size_t i) { return fine==1 ? double(room[i]) : std::min(6.,room[i]/fine); };
    for (int k=Y0*b.nx;k<(Y1+1)*b.nx;++k) { int up=all_; for (int z=b.nz;z-->Z0;) { const int i=z*sheet+k; if (bars_(i)) { up=0; continue; } clear[std::size_t(i)]=std::uint8_t(up=std::min(all_,up+1)); if (z && bars_(i-sheet)) room[std::size_t(i)]=std::uint8_t(up); } }      // clear: cells free from here up, no more than it matters; over the block all is. room: the same where there is something to stand on
    // By rungs goes up whoever's arms lift the body: a small one easily, and a big one where little pulls it down (Ease.h, What::Ladder). They are tied of the cheapest that bears a pull, and hold some eight years.
    // GIVEN(ladder): two kilograms a metre for our weight, .4 hours to tie it, twelve metres at a stretch for our arms; by ladders of rope and pole on the Earth.
    double rung=0, ladders=0; const double arms=dmath::pow(66/std::max(1.,B.kg),1/3.)/std::max(G,.02); const int longest=int(std::min(60.,12*arms)/c); constexpr int kLadders=6; if (!B.flies && arms>=.5) { double least=1e18; for (const auto& m:s.have) if (!m.from && !m.own && !m.brittle && (m.kind==Kind::Thread || m.kind==Kind::Timber || m.kind==Kind::Woven || m.kind==Kind::Hide || m.kind==Kind::Reed || m.kind==Kind::Living || m.kind==Kind::Metal || m.kind==Kind::Film)) least=std::min(least,m.hours); if (least<1e17) rung=2*std::max(.3,B.kg*G/65)*least*t.byHand(.6)+.4*t.byHand(.7); }
    { // In cells smaller than a body somebody stands on several at once: `foot` cells along x and y, the first of them says where, and the highest floor among them carries.
      const int foot=std::max(1,int(std::ceil(fine-.25))), step=B.flies ? b.nz : std::max(2,b.cells(strides(G))); static thread_local std::vector<std::uint8_t> fits, stand; if (foot>1) { fits.assign(std::size_t(n),0); stand.assign(std::size_t(n),0); for (int z=Z0;z<b.nz;++z) for (int y=Y0;y+foot-1<=Y1;++y) for (int x=X0;x+foot-1<=X1;++x) { int least=all_; bool on=false; for (int v_=0;v_<foot && least;++v_) for (int u=0;u<foot;++u) { const auto j=std::size_t(b.at(x+u,y+v_,z)); least=std::min<int>(least,clear[j]); on=on || room[j]; } const auto i=std::size_t(b.at(x,y,z)); fits[i]=std::uint8_t(least); stand[i]=on ? std::uint8_t(least) : 0; } }
      const auto& free_=foot>1 ? fits : clear; const auto& rests=foot>1 ? stand : room; const int XE=X1-foot+1, YE=Y1-foot+1;
      std::vector<std::array<int,2>> led; static thread_local std::vector<int> top; top.assign(std::size_t(sheet),-1); for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) for (int z=high;z>=b.ground;--z) if (bars_(b.at(x,y,z))) { top[std::size_t(y*b.nx+x)]=z; break; }
      for (int tall=5;tall>=2;--tall) { const int high_=need[tall]; line.clear(); seen.assign(std::size_t(n),0); for (int y=Y0;y<=YE;++y) for (int x=X0;x<=XE;++x) { const int i=b.at(x,y,b.ground); if ((x==X0 || y==Y0 || x==XE || y==YE) && rests[std::size_t(i)]>=high_) { seen[std::size_t(i)]=1; line.push_back(i); } }
        for (std::size_t q=0;;) { for (;q<line.size();++q) { const int i=line[q]; const auto [x,y,z]=spot[i]; if (foot==1) f.floor[std::size_t(i)]=std::max(f.floor[std::size_t(i)],std::uint8_t(tall)); else for (int v_=0;v_<foot;++v_) for (int u=0;u<foot;++u) if (const auto j=std::size_t(i+v_*b.nx+u);room[j]) f.floor[j]=std::max(f.floor[j],std::uint8_t(tall));
            for (int d=0;d<4;++d) { const int X=x+(d==0)-(d==1), Y=y+(d==2)-(d==3); if (X<X0 || Y<Y0 || X>XE || Y>YE) continue; for (int up=-step;up<=step;++up) { const int Z=z+up; if (Z<0 || Z>=b.nz) continue; const int j=b.at(X,Y,Z); if (seen[std::size_t(j)] || rests[std::size_t(j)]<high_) continue; const int over=std::max<int>(z,Z)*sheet; if (free_[std::size_t(over+y*b.nx+x)]>=high_ && free_[std::size_t(over+Y*b.nx+X)]>=high_) { seen[std::size_t(j)]=1; line.push_back(j); } } } }
            // What nobody has come to yet and has a cover over it: something to climb by is let down from its rim to where they are, the shortest first.
            if (rung<=0) break; bool again=false; for (const auto& w:led) if (seen[std::size_t(w[0])] && !seen[std::size_t(w[1])] && rests[std::size_t(w[1])]>=high_) { seen[std::size_t(w[1])]=1; line.push_back(w[1]); again=true; } if (again) continue; if (int(led.size())>=kLadders) break; int from=-1, to=-1, least=longest+1; for (int z=std::max(low,1);z<=high && least>step;++z) for (int y=std::max(Y0,y0-1);y<=std::min(YE,y1+1);++y) for (int x=std::max(X0,x0-1);x<=std::min(XE,x1+1);++x) { const int i=b.at(x,y,z); if (seen[std::size_t(i)] || rests[std::size_t(i)]<high_ || top[std::size_t(y*b.nx+x)]<z) continue;
                for (int d=0;d<4;++d) { const int X=x+(d==0)-(d==1), Y=y+(d==2)-(d==3); if (X<X0 || Y<Y0 || X>XE || Y>YE) continue; int j=b.at(X,Y,z); if (free_[std::size_t(j)]<high_) continue; for (int k=1;k<least && z-k>=0;++k) { j-=sheet; if (free_[std::size_t(j)]<high_) break; if (seen[std::size_t(j)]) { least=k; from=j; to=i; break; } } } }
            if (to<0) break; const std::array<int,2> way{from,to}; led.push_back(way); ladders+=least*c; seen[std::size_t(to)]=1; line.push_back(to); } } }
    v.ladderM=ladders; if (ladders>0) { const double once=ladders*rung; v.build+=once; wear+=once/8; }
    // ----- how open every hollow is, and where what rises stays
    f.open.assign(std::size_t(n),1); static thread_local std::vector<float> glow, falls, sky; glow.assign(std::size_t(n),1);      // glow: share of the light of the open sky that comes to a cell
    static thread_local std::vector<std::uint8_t> kept; kept.assign(std::size_t(n),0);
    { // Layer by layer from above: what is open upwards or to the side is out; from there it spreads along the layer and up, and where it had to go up smoke stays. 3: nothing gets in there.
      const int w=X1-X0+3, up=w*(Y1-Y0+3); const auto at=[&](int x, int y, int z) { return (z-Z0+1)*up+(y-Y0+1)*w+x-X0+1; }; seen.assign(std::size_t(up)*std::size_t(Z1-Z0+3),3); static thread_local std::vector<std::uint8_t> rose; rose.assign(seen.size(),0); for (int z=Z0;z<=Z1;++z) for (int y=Y0;y<=Y1;++y) { const std::uint8_t* k=&b.s[std::size_t(b.at(X0,y,z))]; std::uint8_t* q=&seen[std::size_t(at(X0,y,z))]; for (int x=0;x<=X1-X0;++x) q[x]=marks[k[x]]&Smokes ? 3 : 0; }
      for (int z=Z1;z>=Z0;--z) { line.clear(); for (int y=Y0;y<=Y1;++y) { const bool rim=z==Z1 || y==Y0 || y==Y1; for (int x=X0, i=at(X0,y,z);x<=X1;++x, ++i) if (!seen[std::size_t(i)] && (rim || x==X0 || x==X1 || seen[std::size_t(i+up)]==1)) { seen[std::size_t(i)]=1; line.push_back(i); } }
        const int floor=at(X0,Y0,z)-w-1, next=floor+up; for (std::size_t q=0;q<line.size();++q) { const int i=line[q]; for (int j:{i-1,i+1,i-w,i+w,i-up,i+up}) if (!seen[std::size_t(j)] && j>=floor) { seen[std::size_t(j)]=1; if (j>=next) rose[std::size_t(j)]=std::uint8_t(j/up-(z-Z0+1)); line.push_back(j); } } }
      for (int z=Z0;z<=Z1;++z) for (int y=Y0;y<=Y1;++y) for (int x=X0, i=at(X0,y,z), to=b.at(X0,y,z);x<=X1;++x, ++i, ++to) kept[std::size_t(to)]=seen[std::size_t(i)] ? rose[std::size_t(i)] : x>=x0 && x<=x1 && y>=y0 && y<=y1 ? 99 : 0; }
    through::open(b.s.data(),b.nx,b.ny,b.ground,{X0,X1,Y0,Y1,low,std::max(high,b.ground-1)},leaks_,shows_,f.open.data(),glow.data()); for (int z=low;z<=high;++z) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const int i=b.at(x,y,z); if (solid(i)) f.open[std::size_t(i)]=0; }
    // Air at one level is changed through an opening by its own weight, warm out over cold in: a fifth of sqrt(g dT/T H) each second, here for eight degrees and an opening as high as they are, over one and a half times that. What is warm and caught over the top of every opening stays: there it only mixes.
    // ----- heat. mean: share of the season outside that is felt; re, im: of the swing of the day; warm: degrees for each watt a sleeper gives off
    const double still=4*dmath::pow(p.airDense/1.22,.6)+4.7, windy=still+6*dmath::pow(p.airDense/1.22,.6)*dmath::pow(p.windMps,.6), unit=std::max(p.dayC,1.), noon=700*s.light*(.25+.75*p.clear), clear_=70*p.clear, calm=30*p.airDense/1.22, mix=std::max(calm,p.airDense*1005*.2*std::sqrt(p.gravity*8/(273+p.warmC)*h)*1.5*h), blow=p.airDense*1005*p.windMps*.12*c*c, plain_=c*fine, turn=2*kPi/(p.dayHours*3600);
    const std::size_t N=std::size_t(n); static thread_local std::vector<float> Gn; static thread_local std::vector<std::uint16_t> type; Gn.assign(N,0); type.assign(N+std::size_t(sheet),kFar);      // type: 1 more: open air, 2 more: it is caught over all openings; from 4 the kinds that lie here, the last is beyond the box; Gn: W/K from a cell of air straight to that outside
    double typeK[kFar+1], typeCap[kFar+1]; int types=4; std::uint16_t typeOf[256]{}; typeK[0]=typeK[1]=float(mix*plain_); typeK[2]=typeK[3]=float(calm*plain_); typeCap[0]=typeCap[1]=typeCap[2]=typeCap[3]=p.airDense*1005*c*c*c; for (int k=1;k<=std::min(255,int(s.have.size()));++k) if (pass.has[k]) { const auto& m=s.have[std::size_t(k-1)]; typeK[types]=float(m.tight ? c/(m.thick/m.leads) : 5.); typeCap[types]=m.dense*900*c*c*c; typeOf[k]=std::uint16_t(types++); }
    for (int z=Z0;z<=Z1;++z) for (int y=Y0;y<=Y1;++y) for (int x=X0;x<=X1;++x) { const std::size_t i=std::size_t(b.at(x,y,z)); const int k=b.s[i]; if (k) { type[i]=typeOf[k]; continue; } const double o=f.open[i]; Gn[i]=float(o>.93 ? 1e9 : blow*o*o*(kept[i] ? .15 : 1)/fine); type[i]=std::uint16_t((Gn[i]>1e8f)+(kept[i] ? 2 : 0)); }
    // Sleepers: the best of the floor. Nobody lies where shoulders do not fit between what stands on both sides. First the floor under a roof of any kind, by how open it is.
    static thread_local std::vector<int> beds; beds.clear(); for (int z=std::max(low-1,1);z<=std::min(high,b.nz-1);++z) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const int i=b.at(x,y,z); if (!f.floor[std::size_t(i)] || solid(i) || room[std::size_t(i)]<need[3]) continue; const auto narrow=[&](int at, int most, int way) { int a=0, e=0; while ((a+e+1)*c<B.wideM) { if (at-a>0 && !bars(i-(a+1)*way)) ++a; else if (at+e+1<most && !bars(i+(e+1)*way)) ++e; else return at-a>0 && at+e+1<most; } return false; }; if (!narrow(x,b.nx,1) && !narrow(y,b.ny,b.nx)) beds.push_back(i); }
    std::stable_sort(beds.begin(),beds.end(),[&](int i, int j) { return f.open[std::size_t(i)]<f.open[std::size_t(j)]; }); const double each=B.lie()/(c*c); const std::size_t most=std::size_t((s.sleeps<0 ? s.people : s.sleeps)*each); if (beds.size()>most) beds.resize(most);
    // Goods lie on the floor that is left, as high as one reaches; a quarter of the room is for the way to them.
    static thread_local std::vector<int> goods; goods.clear(); double held=0; if (s.store.m3>0) { for (int z=std::max(low-1,1);z<=std::min(high,b.nz-1);++z) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const int i=b.at(x,y,z); if (f.floor[std::size_t(i)] && !solid(i) && std::find(beds.begin(),beds.end(),i)==beds.end()) goods.push_back(i); }
        std::stable_sort(goods.begin(),goods.end(),[&](int i, int j) { return f.open[std::size_t(i)]<f.open[std::size_t(j)]; }); std::size_t k=0; for (;k<goods.size() && held<s.store.m3;++k) held+=.75*std::min(level(std::size_t(goods[k])),4.)*plain_*c*c; goods.resize(k); }
    v.sleepers=beds.size()/each; if (beds.empty() && goods.empty()) { v.cost=v.build*(1/std::max(.05,std::min(t.stay,30.))+1/std::max(t.patience,.1))+bail; v.net=-v.cost; return v; }
    { // Far off it is as in open ground, whatever was reckoned there before.
        const std::size_t pad=std::size_t(n)+4; const bool first=f.mean.size()!=pad; if (first) for (auto* a:{&f.mean,&f.warm,&f.sun,&f.re,&f.im}) a->assign(pad,0); const double day=.12*std::sqrt(p.dayHours/24); for (int z=0;z<b.nz;++z) { const double under=(b.ground-z-.5)*c; const float mean=float(under<0 ? 1 : dmath::exp(-under/2.6)), re=float((under<0 ? swings(-under) : dmath::exp(-under/day))*p.dayC/unit); for (int k=0;k<sheet;++k) { const int x=k%b.nx, y=k/b.nx; const auto I=std::size_t(z*sheet+k); if (first || x<=X0 || y<=Y0 || z<=Z0 || x>=X1 || y>=Y1 || z>=Z1) { f.mean[I]=mean; f.re[I]=re; f.warm[I]=f.sun[I]=f.im[I]=0; } } } }
    static thread_local std::vector<float> q; q.assign(std::size_t(n),0); for (int i:beds) q[std::size_t(i)]=float(B.watts*.8/each);
    static thread_local std::vector<float> links; links.resize(std::size_t(types*types)); { const auto film=[&](int q) { return q&1 ? windy : still; }; for (int i=0;i<types;++i) for (int j=0;j<types;++j) { const double a=typeK[i], d=typeK[j]; const bool A=i<4, D=j<4; links[std::size_t(i*types+j)]=float(A&&D ? std::min(a,d)*c : A ? c*c/(1/film(i)+c/(2*d)) : D ? c*c/(1/film(j)+c/(2*a)) : c*2*a*d/(a+d)); } }      // W/K from a cell of one type to the next one of another
    const auto link=[&](std::size_t i, std::size_t j) { return links[std::size_t(type[i]*types+type[j])]; };
    // Light that comes in and falls on what is not clear turns to heat there: some goes into it, the rest to the air before it, and glass lets no glow of that heat out again. What sees the sky glows its own heat away.
    falls.assign(N,0); sky.assign(N,0); { bool lets[kFar+1]{}; double in_[kFar+1][2]{}; for (int k=1;k<256;++k) if (typeOf[k]) { const int q=typeOf[k]; lets[q]=s.have[std::size_t(k-1)].clear; const double into=2*typeK[q]/c; in_[q][0]=into/(still+into); in_[q][1]=into/(windy+into); }
      for (int z=Z0;z<=Z1;++z) for (int y=Y0;y<=Y1;++y) for (int x=X0;x<=X1;++x) { const int i=b.at(x,y,z); const auto I=std::size_t(i); const int own=type[I]; if (own<4) continue; const auto face=[&](int j, double part) { const auto J=std::size_t(j); const int to=type[J]; const bool air_=to<4; if (!air_ && !lets[to]) return; const double go=in_[own][air_ && (to&1)], w=lets[own] ? 0 : .7*part*glow[J]*c*c, cold=air_ ? .9*part*f.open[J]*c*c : 0; falls[I]+=float(w*go); falls[J]+=float(w*(1-go)); sky[I]+=float(cold*go); sky[J]+=float(cold*(1-go)); };
        face(i+sheet,1); if (x) face(i-1,.3); if (x+1<b.nx) face(i+1,.3); if (y) face(i-b.nx,.3); if (y+1<b.ny) face(i+b.nx,.3); } }
    { static thread_local through::Warmth heat; const std::size_t nx=std::size_t(b.nx), up=std::size_t(sheet); heat.begin(b.nx,sheet,{X0,X1,Y0,Y1,Z0,Z1});
      double airs_[512]; for (int z=0;z<std::min(b.nz,512);++z) airs_[z]=swings((z-b.ground+.5)*c);
      for (int z=Z0+1;z<Z1;++z) for (int y=Y0+1;y<Y1;++y) for (int x=X0+1;x<X1;++x) { const auto I=std::size_t(b.at(x,y,z)); if (type[I]<4 && (type[I]&1)) { f.mean[I]=1; f.re[I]=float(airs_[z]*p.dayC/unit); f.im[I]=f.warm[I]=f.sun[I]=0; continue; } through::Warmth::Cell e; float (&o)[6]=e.to; o[0]=link(I-1,I); o[1]=link(I,I+1); o[2]=link(I-nx,I); o[3]=link(I,I+nx); o[4]=link(I-up,I); o[5]=link(I,I+up);
            const double g=double(Gn[I])+o[0]+o[1]+o[2]+o[3]+o[4]+o[5], i_=typeCap[type[I]]*turn; e.out=Gn[I]; e.whole=float(1/g); e.lag=float(i_/g); e.over=float(1/(g*(1+i_/g*(i_/g)))); e.day=float(Gn[I]*airs_[z]*p.dayC/unit+falls[I]*noon*.5/unit); e.rest=float(falls[I]*noon/kPi-sky[I]*clear_); e.gives=q[I]; e.stores=i_; e.hollow=type[I]<4 && f.open[I]<.6 ? 1+(type[I]>>1) : 0; heat.cell(x,y,z,e); }
      heat.settle(std::max(4,int(turns*fine/3)),{f.mean.data(),f.warm.data(),f.sun.data(),f.re.data(),f.im.data()}); }
    // ----- what it is worth to lie, sit and work there
    const double air=dmath::pow(p.airDense/1.22,.6), R0=.155*(1.1+2.2*B.fur), skinC=33.5, rest=.75*B.watts/B.skinM2; double blown=-1, R=0; const auto lack=[&](double T, double wind) { if (wind!=blown) { blown=wind; R=R0+1/(4.5+7*air*dmath::pow(std::max(wind,.05),.6)); } return std::max(0.,(skinC-T)/R-rest)*B.skinM2*.75; };
    const double nights=8*365., MJ=nights/2*3600/1e6;
    // What a megajoule costs who sleeps by a fire. fuelHours counts what gets into a pot; one sleeper catches a tenth of that, five lie round one fire. It warms them so by 150 W each: nearer they burn before and freeze behind, and what they still lack takes a far bigger fire, or food.
    // GIVEN(camp fire): a tenth, five and 150 W; by the glow of 1 kg of wood an hour, a quarter of its 4 kW, on a side of 0.7 m2 a metre away.
    const double beside=std::min(t.foodHours,t.fuelHours*10/std::clamp(s.people,1,5)), beyond=std::min(t.foodHours,t.fuelHours*20); const auto warms=[&](double lacks, bool within) { const double some=within ? lacks : std::min(lacks,150.); return some*beside+(lacks-some)*beyond; };
    // Damp air takes no sweat, wind takes more: felt heat after Steadman, against half damp air that hardly moves. How damp it is, the rain tells.
    const double damp=.3+.5*ramp(200,1800,p.rainMm), dose=(1.2+350*dmath::exp(-p.column/150))*(p.magnet ? 1 : 1.6)*1e-3; const auto idle=[&](double T, double wind, double moist=0) { const double x=T+.33*(damp+(.95-damp)*moist-.5)*6.105*dmath::exp(17.27*T/(237.7+T))-.7*(std::min(wind,4.)-.5); return 900*ramp(29,46,x)*t.hand; }; const double lux0=11000*s.light*(.25+.75*p.clear), wants=120/(s.eyes*s.eyes);
    // Lamps light four square metres before each and cost their force; by them one works three quarters as well as by day. Cold can be made too, for what leaks into the room.
    const double lumen=t.lumen>0 ? t.lumen : t.lamps ? 20 : B.fire ? .3 : 0, lamp=lumen>0 && t.fuelHours<shelter::kNone ? wants*4/lumen*t.indoor*1700*3600/1e6*t.fuelHours : shelter::kNone;
    // Who freezes at night sleeps badly, and the day after is worth less, work and leisure alike: up to a quarter of it. Bedding is good for eight degrees. Both are estimates.
    const double awake=1700*t.hand+t.ease*t.spare*shelter::kHours; const auto tired=[&](double T, double wind) { return .25*awake*.5*ramp(0,1,lack(T+8,wind)/B.watts); }; double worn0=0;
    const double camp=B.fire && t.fuelHours<shelter::kNone ? .6 : 1;      // GIVEN(camp fire): the bad sleep that is left beside a fire in the open, .45 beside one within: estimates
    double cold0=0, hot0=0; for (int e=-1;e<=1;e+=2) { const double T=p.warmC+e*.7*p.seasonC; cold0+=warms(lack(T-p.dayC,p.windMps),false)*MJ; worn0+=tired(T-p.dayC,p.windMps)*camp; hot0+=idle(T+p.dayC+p.sunK,p.windMps); }
    // Light that fell on a wall comes back from it, less than half of it each time, and is the same all over a room: two thirds of what the hollow gets in the mean.
    static thread_local std::vector<float> back; back.assign(std::size_t(n),0); { const auto within=[&](int i) { const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; return x>=X0 && x<=X1 && y>=Y0 && y<=Y1 && z>=Z0 && z<=Z1 && (lies(i) || (!solid(i) && f.open[std::size_t(i)]<.6)); }; seen.assign(std::size_t(n),0);
      for (int i:beds) { if (seen[std::size_t(i)] || !within(i)) continue; line.assign(1,i); seen[std::size_t(i)]=1; double all=0; for (std::size_t q=0;q<line.size();++q) { all+=glow[std::size_t(line[q])]; near(line[q],[&](int j) { if (!seen[std::size_t(j)] && within(j)) { seen[std::size_t(j)]=1; line.push_back(j); } }); } for (int j:line) back[std::size_t(j)]=float(.67*all/double(line.size())); } }
    const double lost=.12+.35*ramp(200,1500,p.rainMm)+.3*ramp(12,-8,p.warmC); const auto sits=[&](double lux, double sheltered) { const double seen_=soft(lux/wants), gain=t.indoor*1700*std::min(.75,lost)*t.hand*sheltered*(1-.3*ramp(20,80,lux/wants)); return std::max(gain*seen_,gain*(.75+.25*seen_)-lamp*(1-seen_)); };      // too much of it dazzles: an estimate
    static thread_local std::vector<double> worth; worth.clear(); double within=0; f.lit.assign(std::size_t(n),0); double doors=0; for (int i:beds) { const auto I=std::size_t(i); const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet, eye=std::min(z+edge_,b.nz-1), E=b.at(x,y,eye); const double share=1/each, tall=level(I); double wet=0, lit=0, side=0, view=0, sun=0, sunAll=0, kg=0, kgAll=0, gone=0, way=0; int sides=0, all=0;
        for (int w=0;w<26;++w) { const int dz=W.d[w][2]; if (dz<0) continue; const auto l=look(pass,x,y,eye,w); const double up=dz/W.len[w]; lit+=l.light*(.35+.65*up)/9.6; gone+=l.day-l.air; ++all; if (dz==0) { side+=l.air; way+=l.way; view+=l.light; ++sides; } else { const double a=W.len[w]<1.1 ? .5 : .0625; wet+=a*l.air; sun+=a*l.light; sunAll+=a; kg+=l.kg>0 ? a*dmath::exp(-l.kg/900) : a; kgAll+=a; } }
        side/=sides; way/=sides; view/=sides; sun/=sunAll; const double open=f.open[I], T0=p.groundC>-900 ? p.groundC+(p.warmC-p.groundC)*f.mean[I] : p.warmC, still_=.05+p.windMps*side*side, warm=f.warm[I]; double cold=0, hot=0, worn=0; const bool closed=open<.35; const double moist=z<b.ground ? (1-open)*ramp(300,1500,p.rainMm) : 0;      // earth about them breathes out what the rain gave it
        const double wide=open+gone/all, airs=gone>0 ? blow*(wide*wide-open*open)*warm/(B.watts*.8/each) : 0;      // wind through what was put aside carries heat out by day, against what holds it; where it is hotter outside they leave it shut
        for (int e=-1;e<=1;e+=2) { const double T=T0+e*.7*p.seasonC*f.mean[I], swing=unit*std::sqrt(double(f.re[I]*f.re[I]+f.im[I]*f.im[I])), tn=T-swing+warm+f.sun[I], out=p.warmC+e*.7*p.seasonC+p.dayC, shut_=T+swing+warm*.4+f.sun[I]+p.sunK*sun, td=shut_>out ? out+(shut_-out)/(1+airs) : shut_; cold+=warms(lack(tn,still_),closed)*MJ; worn+=tired(tn,still_); hot+=closed && t.cools<shelter::kNone ? std::min(idle(td,still_,moist),.75*B.watts/std::max(warm,.2)*std::max(0.,td-29)*4*365*3600/1e6*t.cools) : idle(td,still_,moist); if (e<0) v.nightC+=tn/beds.size(); else v.noonC+=td/beds.size(); }
        // A fire within warms at a third of the wood of one outside, if its smoke gets out over their heads.
        const double kept_=std::min(kept[std::size_t(E)]/fine,4.), saved=B.fire && t.fuelHours<shelter::kNone && closed && f.floor[I] ? cold*.55 : 0; v.need[int(Need::Warm)]+=(cold0-cold+saved+worn0-worn*(saved>0 ? .45 : closed ? 1 : camp))*share; within+=saved*share; if (saved>0) v.need[int(Need::Smoke)]-=share*std::min(saved,60.)*std::min(1.,kept_/2);
        v.need[int(Need::Cool)]+=(hot0-hot)*share; v.need[int(Need::Rain)]+=std::min(2500.,p.rainMm/2.2)*.3*(1-std::min(1.,wet))*(1-.5*moist)*std::min(t.hand,3.)*share;
        const double beasts=p.beasts*(B.fire ? .6 : 1)*(nights/std::max(6,std::min(B.band,60))+.004*B.lifeYears*.5*shelter::kHours*.35)*(t.people>400 ? .35 : 1); const double spared=s.airs ? (B.flies ? .6 : .25)*(1-dmath::exp(-std::max(0,z-b.ground)*c/1.5)) : 0;       // GIVEN(above): a bed they do not come up to is safe without a wall
        v.need[int(Need::Beasts)]+=beasts*(1-(1-dmath::exp(-7*way))*(1-spared))*share; doors+=side/beds.size();
        v.need[int(Need::Rays)]+=dose*.05*B.lifeYears*.4*shelter::kHours*.6*(1-kg/kgAll)*t.hand*share;
        const double lux=lux0*std::min(1.,lit+back[I]), sheltered=1-std::min(1.,wet); f.lit[I]=float(lux); v.lux+=lux/beds.size(); worth.push_back(sits(lux,sheltered));
        // Everybody goes out and in eight times a day, an estimate, and lifts their own weight by what lies between bed and ground. Who breathes damp earth is ill oftener: damp homes give a third to a half more coughs and fevers, about a thirtieth of all they could do in a year.
        v.need[int(Need::Ease)]-=(B.flies ? .15 : 1)*8*365*1.3*B.kg*p.gravity*std::fabs(z-b.ground)*c/(75*3600)*t.hand*share; v.need[int(Need::Rain)]-=.03*awake*moist*share;
        v.need[int(Need::Seen)]+=.03*shelter::kHours*(t.people>B.band)*t.hand*(1-view)*share;      // who is looked at from all sides has no rest: an estimate, a thirtieth of the year among strangers
        const double spare=t.ease*t.spare*shelter::kHours; v.need[int(Need::Ease)]+=spare*sheltered*(.4*ramp(2,5,tall)+.4*ramp(2,5,f.floor[I]))*share; v.headM+=tall*plain_/beds.size(); v.doorM+=f.floor[I]*plain_/beds.size(); }
    // Who works sits, and takes a third of the room of one who lies: they go where it is lightest.
    // GIVEN(sits): a third; by the room their work takes.
    for (int z=std::max(low,1);z<=std::min(high,b.nz-1) && !beds.empty();++z) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const int i=b.at(x,y,z); if (!lies(i) || !f.floor[std::size_t(i)] || room[std::size_t(i)]<need[3]) continue; double lit=0, wet=0; for (int w=0;w<26;++w) { const int dz=W.d[w][2]; if (dz<0) continue; const auto l=look(pass,x,y,std::min(z+edge_,b.nz-1),w); lit+=l.light*(.35+.65*dz/W.len[w])/9.6; if (dz) wet+=(W.len[w]<1.1 ? .5 : .0625)*l.air; } worth.push_back(sits(lux0*std::min(1.,lit+back[std::size_t(i)]),1-std::min(1.,wet))); }      // by day one sits where the piece that moves hangs at night
    if (!worth.empty()) { std::sort(worth.begin(),worth.end(),[](double a, double d) { return a>d; }); worth.resize((beds.size()+2)/3); double all=0; for (double q:worth) all+=q; v.need[int(Need::Light)]+=all/double(worth.size())*v.sleepers; }
    // Rain spoils them all, vermin most of what they get at, and ten degrees more spoil them twice as fast.
    for (int i:goods) { const auto I=std::size_t(i); const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; double wet=0, side=0; int sides=0; for (int w=0;w<26;++w) { const int dz=W.d[w][2]; if (dz<0) continue; const auto l=look(pass,x,y,z,w); if (dz==0) { side+=l.way; ++sides; } else wet+=(W.len[w]<1.1 ? .5 : .0625)*l.air; }
        const double T=p.warmC+.35*p.seasonC*f.mean[I]+.5*unit*std::sqrt(double(f.re[I]*f.re[I]+f.im[I]*f.im[I]))+f.warm[I]+f.sun[I], share=.75*std::min(level(I),4.)*plain_*c*c/std::max(held,s.store.m3); v.need[int(Need::Keep)]+=s.store.hours*share*(1-std::min(1.,wet))*(.3+.7*dmath::exp(-7*side/sides))*std::min(1.,dmath::pow(2.,(8-T)/10)); }
    if (s.airs) { const auto q=weathered(s,b,v,f,std::max(high,b.ground),within); wear+=q.wash; v.need[int(Need::Smoke)]-=q.smoke+q.close; v.need[int(Need::Cool)]+=q.cool; v.need[int(Need::Beasts)]+=q.beasts; v.need[int(Need::Rain)]+=q.damp; v.airM3s=q.airM3s; v.mouthM=q.mouthM; if (q.drowned>0) for (double& g:v.need) if (g>0) g*=1-q.drowned; }
    for (double g:v.need) v.gives+=g; const double stay=std::max(t.stay,.003), lasts=std::min(stay,60.);
    // It is built in the hours left over from food, by all of them, and does nothing until it is done: who moves on in a week builds what an evening builds.
    v.waits=v.build/(std::max(s.people,1)*std::max(t.spare,.05)*shelter::kHours);
    { double first=0; for (int z=std::max(low,b.ground);z<=high;++z) { double sets=0; for (int k=0;k<sheet;++k) if (const int is=b.s[std::size_t(z*sheet+k)]) { const auto& m=s.have[std::size_t(is-1)]; sets=std::max(sets,m.sets); first=std::max(first,m.ahead); } v.waits+=sets; } v.waits+=first; }       // what is laid wet dries layer by layer; pieces have dried all at once
    v.gives*=std::max(0.,1-v.waits/stay); double taken=0; if (s.landHours>0) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { bool used=false; for (int z=std::max(low,b.ground-b.cells(1));z<=high && !used;++z) used=int(b.s[std::size_t(b.at(x,y,z))])!=b.born(z); taken+=used*c*c; }
    v.cost=taken*s.landHours+v.build*(1/lasts+1/std::max(t.patience,.1))+wear+bail; v.net=v.gives-v.cost; return v;
}
inline Verdict judge(const Site& s, const Block& b) { Fields f; return judge(s,b,f,400); }

// ---- The search ---------------------------------------------------------------------------------------------------------------------------------------

/// One act of hands: a lump of a stuff put down, or taken away (stuff 0), about a place. Lengths in plain cells, whatever the block has (Block::fine), from the middle of the first: the same acts can be laid out rough and then fine. square: 2 round, more: with flat sides. Later acts go over earlier ones. gap: nothing is put down, but what lies there gets the gap-th of the gaps its stuff can have; -1: `stuff` is hung where matter stands on two sides within reach. skin: 0 a lump; else it is laid about an empty place, so many cells thick, and the ground is its floor; over: as thick on top, 0: like the sides; lid: another stuff on top, 0: the same; slope: how much lower the top gets with each cell from the middle along x.
struct Act { int stuff=0; double x=0, y=0, z=0, rx=2, ry=2, rz=2, turn=0, square=2; int gap=0; double skin=0, over=0, slope=0; int lid=0, way=0, side=0; };
using Recipe=std::vector<Act>;
/// Is that column of the block on their own ground?
inline bool owns(const Site& s, const Block& b, int x, int y) { return (s.plotWide<=0 || std::fabs(x+.5-b.nx/2.)*b.c+b.c/2<=s.plotWide/2+1e-9) && (s.plotDeep<=0 || std::fabs(y+.5-b.ny/2.)*b.c+b.c/2<=s.plotDeep/2+1e-9); }
/// The gap-th way a gap can be in this stuff, or the stuff as it is if it can have none.
inline int gapped(const std::vector<Stuff>& have, int stuff, int gap) { const int base=have[std::size_t(stuff-1)].from ? have[std::size_t(stuff-1)].from : stuff; int first=-1, n=0; for (int i=0;i<int(have.size());++i) if (have[std::size_t(i)].from==base && !(have[std::size_t(i)].moves && !have[std::size_t(i)].in)) { if (first<0) first=i; ++n; } return n && gap>0 ? first+(gap-1)%n+1 : base; }
/// A gap goes on through all the matter behind it; what is in it is needed only at one end.
inline int through(const Site& s, const Block& b, int x, int y, int z, int stuff) { const auto& m=s.have[std::size_t(stuff-1)]; if (!m.in || !x || !y || !z || !b.s[std::size_t(b.at(x-1,y,z))] || !b.s[std::size_t(b.at(x,y-1,z))] || !b.s[std::size_t(b.at(x,y,z-1))]) return stuff; for (int i=0;i<int(s.have.size());++i) { const auto& q=s.have[std::size_t(i)]; if (q.from==m.from && !q.in && !q.moves && std::fabs(q.gap-m.gap)<1e-6) return i+1; } return stuff; }
/// Whether something that moves could hang there: matter that stays, on both sides, no more than three cells apart.
inline bool framed(const Site& s, const Block& b, int x, int y, int z) { const auto far=[&](int dx, int dy) { for (int k=1;k<=b.cells(3);++k) { const int X=x+dx*k, Y=y+dy*k; if (X<0 || Y<0 || X>=b.nx || Y>=b.ny) return 99; const int q=b.s[std::size_t(b.at(X,Y,z))]; if (q && !(s.have[std::size_t(q-1)].moves && !s.have[std::size_t(q-1)].in)) return k; } return 99; }; const int most=b.cells(3)+1; return far(1,0)+far(-1,0)<=most || far(0,1)+far(0,-1)<=most; }
/// way>0: a whole room at one go. rx, ry, 2 rz are the empty place itself, down in the ground too; round it a layer (skin), over it another (over, lid), higher by slope for each cell inwards; on one
/// side (0 to 3) a way in, so many cells wide, that comes up to the open by steps if it lies deep.
inline void room(const Site& s, Block& b, const Act& a) {
    const double fine=b.fine, c=dmath::cos(a.turn), w=dmath::sin(a.turn), X=a.rx+a.skin, Y=a.ry+a.skin; const auto to_=[&](double v) { return int(std::floor((v+.5)*fine)); }; const auto from_=[&](int i) { return fine==1 ? double(i) : (i+.5)/fine-.5; };
    int low=std::max(1,to_(a.z-a.rz)); if (low>b.ground && low<b.ground+fine) low=b.ground;      // by less than a plain cell nothing hovers: it stands
    const int eave=low+std::max(1,b.cells(2*a.rz)), tall=b.cells(5); const auto put=[&](int x, int y, int z, int k) { b.s[std::size_t(b.at(x,y,z))]=std::uint8_t(k && z<b.ground ? b.born(z) : k); };
    const auto far=[&](double u, double v) { u=std::fabs(u); v=std::fabs(v); return a.square<2.5 ? std::sqrt(u*u+v*v) : a.square<6 ? std::sqrt(std::sqrt(u*u*u*u+v*v*v*v)) : std::max(u,v); };
    // How high it is free over each column, 0 outside. Cells hold on to one another by their sides, not by an edge: a wall has no gaps where it goes askew, and a lid reaches down to the step below.
    static thread_local std::vector<int> free; free.assign(std::size_t(b.nx*b.ny),0); const int thick=std::max(1,b.cells(a.over)); const auto at=[&](int x, int y) -> int& { return free[std::size_t(y*b.nx+x)]; }; const auto across=[&](int x, int y, double p, double q) { const double px=from_(x), py=from_(y); return far(((px-a.x)*c+(py-a.y)*w)/p,((py-a.y)*c-(px-a.x)*w)/q); };
    for (int y=1;y<b.ny-1;++y) for (int x=1;x<b.nx-1;++x) if (const double r=across(x,y,X,Y);r<=1 && owns(s,b,x,y)) at(x,y)=eave+int(a.slope*(1-r)*std::min(X,Y)*fine);
    for (int y=1;y<b.ny-1;++y) for (int x=1;x<b.nx-1;++x) { if (!at(x,y)) continue; bool in=across(x,y,a.rx,a.ry)<=1; int under=at(x,y); const int top=std::min(b.nz-1,under+thick); for (int k=0;k<9;++k) { const int next=at(x+k%3-1,y+k/3-1); if (!next) in=false; else if (k&1) under=std::min(under,next+thick-1); } for (int z=low;z<top;++z) put(x,y,z,z>=under ? (a.lid ? a.lid : a.stuff) : in ? 0 : a.stuff); }
    // The way in, cell by cell outwards; where they are small, twice as close, so that one that runs askew has no holes.
    const bool along=a.side<2; const int to=a.side&1 ? -1 : 1, twice=fine==1 ? 1 : 2; const double reach=along ? a.rx : a.ry, part=fine*twice; const int wall=int(reach+a.skin+1), past=int((wall+1)*part+.5)-1, wide=std::max(1,int(a.way*part+.5));
    for (int k=int(std::max(0,int(reach)-1)*part);k<=past+std::max(0,b.ground-low)*twice;++k) for (int q=0;q<wide;++q) { const double e=(q+.5)/part-a.way/2., out=(k+.5)/part-.5, u=along ? to*out : e, v=along ? e : to*out; const int x=to_(a.x+u*c-v*w), y=to_(a.y+v*c+u*w), up=low+std::max(0,k-past+twice-1)/twice; if (x<1 || y<1 || x>b.nx-2 || y>b.ny-2 || !owns(s,b,x,y)) continue; for (int z=up;z<std::min(b.nz-1,up+tall);++z) put(x,y,z,0); }
}
/// Or from above: something that stays, over a height that is free, at most eight cells up.
inline bool hangs(const Site& s, const Block& b, int x, int y, int z) { for (int k=1;k<=b.cells(8) && z+k<b.nz;++k) { const int q=b.s[std::size_t(b.at(x,y,z+k))]; if (q && !(s.have[std::size_t(q-1)].moves && !s.have[std::size_t(q-1)].in)) return true; } return false; }
/// The block after all acts. What is put into the ground is the ground again.
inline Block done(const Site& s, const Block& from, const Recipe& all) {
    Block b=from; const double fine=b.fine; const auto to=[&](double v) { return fine==1 ? v : (v+.5)*fine-.5; }; const auto from_=[&](int i) { return fine==1 ? double(i) : (i+.5)/fine-.5; }; for (const auto& a:all) { if (a.way>0) { room(s,b,a); continue; } const double c=dmath::cos(a.turn), w=dmath::sin(a.turn), most=std::max(a.rx,a.ry)*1.42; for (int z=std::max(1,int(std::floor(to(a.z-a.rz))));z<=std::min(b.nz-2,int(to(a.z+a.rz)+1));++z) for (int y=std::max(1,int(std::floor(to(a.y-most))));y<=std::min(b.ny-2,int(to(a.y+most)+1));++y) for (int x=std::max(1,int(std::floor(to(a.x-most))));x<=std::min(b.nx-2,int(to(a.x+most)+1));++x) {
            if (!owns(s,b,x,y)) continue; const double px=from_(x), py=from_(y), X=std::fabs((px-a.x)*c+(py-a.y)*w), Y=std::fabs((py-a.y)*c-(px-a.x)*w), Z=std::fabs(from_(z)-a.z); const double top=a.skin>0 ? (a.over>0 ? a.over : a.skin)*(1+a.slope) : 0, high=Z+(a.skin>0 ? a.slope*X : 0); const auto in=[&](double side, double less) { const double p=a.rx-side, q=a.ry-side, s_=a.rz-less; if (p<=0 || q<=0 || s_<=0) return false; const double u=X/p, v=Y/q, t=high/s_; if (u>1 || v>1 || t>1) return false; return (a.square<2.5 ? u*u+v*v+t*t : a.square<6 ? u*u*u*u+v*v*v*v+t*t*t*t : 0)<=1; }; if (!in(0,0)) continue; auto& here=b.s[std::size_t(b.at(x,y,z))];
            if (a.gap) { if (a.gap>0 ? here!=0 : !here && framed(s,b,x,y,z)) here=std::uint8_t(a.gap>0 ? through(s,b,x,y,z,gapped(s.have,here,a.gap)) : a.stuff); continue; }
            if (a.skin>0 && a.stuff) { if (z>=b.ground) here=std::uint8_t(in(a.skin,top) ? 0 : a.lid && high>a.rz-top ? a.lid : a.stuff); continue; }      // under an empty place the ground stays as it is
            here=std::uint8_t(a.stuff && z<b.ground ? b.born(z) : a.stuff); } } return b;
}
/// For a scene: the same cells, each cut into `fine`^3; of the untouched ground only the skin round what was dug. laid: the order in which it could be put there, each on what already stands: so many cells through the matter to the ground.
inline ::genesis::world::mass::Mass mass(const Site& s, const Block& b, std::uint32_t seed, int fine=0) {
    if (!fine) { fine=2; for (int k:b.s) if (k && s.have[std::size_t(k-1)].from && !(s.have[std::size_t(k-1)].moves && !s.have[std::size_t(k-1)].in)) fine=4; }      // a gap shows only in finer cells
    using namespace ::genesis::world::mass; Mass m; m.seed=seed; const double c=b.c/fine; m.make(c,-b.nx*b.c/2,-b.ny*b.c/2,-b.ground*b.c,b.nx*fine,b.ny*fine,b.nz*fine);
    std::vector<int> turn(std::size_t(b.size()),0), row; for (int i=0;i<b.size();++i) if (b.s[std::size_t(i)] && s.have[std::size_t(b.s[std::size_t(i)]-1)].own) { turn[std::size_t(i)]=1; row.push_back(i); }
    for (std::size_t q=0;q<row.size();++q) { const int i=row[q], x=i%b.nx, y=i/b.nx%b.ny, z=i/(b.nx*b.ny); const auto go=[&](bool in, int j) { if (in && b.s[std::size_t(j)] && !turn[std::size_t(j)]) { turn[std::size_t(j)]=turn[std::size_t(i)]+1; row.push_back(j); } }; go(x>0,i-1); go(x<b.nx-1,i+1); go(y>0,i-b.nx); go(y<b.ny-1,i+b.nx); go(z>0,i-b.nx*b.ny); go(z<b.nz-1,i+b.nx*b.ny); }
    const auto dug=[&](int x, int y, int z) { return x>=0 && y>=0 && z>=0 && x<b.nx && y<b.ny && z<b.ground && !b.s[std::size_t(b.at(x,y,z))]; };
    for (int z=0;z<b.nz;++z) for (int y=0;y<b.ny;++y) for (int x=0;x<b.nx;++x) { const int k=b.s[std::size_t(b.at(x,y,z))]; Cell e; if (!k) { if (z<b.ground) { bool roof=false; for (int q=z+1;q<b.nz && !roof;++q) roof=b.s[std::size_t(b.at(x,y,q))]!=0; e.fill=std::uint8_t(roof ? Air::Room : Air::Way); } } else { const auto& q=s.have[std::size_t(k-1)]; bool shown=!q.own; for (int a=-1;a<=1 && !shown;++a) for (int d=-1;d<=1 && !shown;++d) for (int w=-1;w<=1 && !shown;++w) shown=dug(x+w,y+d,z+a); if (shown) { e.stuff=std::uint8_t(int(q.kind)+1); e.fill=std::uint8_t(std::clamp(int(q.fill*255),6,255)); e.laid=q.own ? 0 : std::uint16_t(std::max(1,turn[std::size_t(b.at(x,y,z))]-1)); } }
        for (int i=0;i<fine*fine*fine;++i) m.cells[m.at(x*fine+i%fine,y*fine+i/fine%fine,z*fine+i/(fine*fine))]=e;
        const Stuff* q=k ? &s.have[std::size_t(k-1)] : nullptr; if (!q || !q->from || (q->moves && !q->in)) continue;
        // The gap goes through where there is most air on both sides; what is in it lies in the middle.
        const auto air=[&](int X, int Y, int Z) { const int j=X<0 || Y<0 || Z<0 || X>=b.nx || Y>=b.ny || Z>=b.nz ? 0 : b.s[std::size_t(b.at(X,Y,Z))]; return !j || (s.have[std::size_t(j-1)].moves && !s.have[std::size_t(j-1)].in); }; const int on[3]{air(x-1,y,z)+air(x+1,y,z),air(x,y-1,z)+air(x,y+1,z),air(x,y,z-1)+air(x,y,z+1)}; const int axis=on[0]>=on[1] && on[0]>=on[2] ? 0 : on[1]>=on[2] ? 1 : 2;
        const int wide=std::max(1,int(q->gap/b.c*fine+.5)), from=(fine-wide)/2; for (int i=0;i<fine*fine*fine;++i) { const int at[3]{i%fine,i/fine%fine,i/(fine*fine)}; const int u=at[(axis+1)%3], w=at[(axis+2)%3]; if (u<from || u>=from+wide || w<from || w>=from+wide) continue; Cell h; h.fill=std::uint8_t(Air::Way); if (q->in && at[axis]==fine/2) { const auto& p=s.have[std::size_t(q->in-1)]; h.stuff=std::uint8_t(int(p.kind)+1); h.fill=std::uint8_t(std::clamp(int(p.fill*255),6,255)); h.laid=e.laid; } m.cells[m.at(x*fine+at[0],y*fine+at[1],z*fine+at[2])]=h; } }
    // Two walls of one stuff may be laid of two sizes: the one there is more of speaks for it.
    std::vector<int> many(s.have.size(),0); for (auto k:b.s) if (k) ++many[std::size_t(k-1)]; for (std::size_t i=0;i<many.size();++i) { const auto& q=s.have[i]; if (!many[i] || q.own || !(q.piece[0]>0)) continue; bool most=true; for (std::size_t j=0;j<many.size();++j) most=most && !(s.have[j].kind==q.kind && s.have[j].piece[0]>0 && (many[j]>many[i] || (many[j]==many[i] && j<i))); if (most) m.pieces.push_back({std::uint8_t(int(q.kind)+1),q.piece[0],q.piece[1],q.piece[2],q.piece[3],q.piece[4],std::uint8_t(q.shaped[0]),q.shaped[1],q.shaped[2],q.shaped[3]}); }
    return m;
}
/// The same stuffs in the same order for cells `fine` times smaller, their gaps made anew: what is thinner than a cell fills more of it, what is thicker goes through several.
inline std::vector<Stuff> finer(std::vector<Stuff> have, double c, double fine) {
    have.resize(std::size_t(plain(have))); const double small=c/fine; for (auto& m:have) { m.sets/=fine; if (m.own) { m.thick=small; continue; } const auto buckles=[&](double fill) { return fill<.6 && m.tight ? .5 : 1; }; const double thick=std::min(m.thick,small), fill=(m.tight ? 1 : .25)*thick/small, k=fill/m.fill, bears=k*buckles(fill)/buckles(m.fill); m.thick=thick; m.fill=fill; m.dense*=k; m.press*=bears; m.pull*=bears; m.stiff*=k; m.cracks*=k; }
    pierced(have,small); return have;
}
/// A recipe for such cells, have: the stuffs as they were. A layer of what is thinner than a small cell is one of those where it was one before, and a room stands on the level it had.
inline Recipe finer(Recipe r, const std::vector<Stuff>& have, double c, double fine) {
    for (auto& a:r) { if (a.way>0) { const double floor=std::floor(a.z-a.rz+.5); a.rz=std::max(1.,std::floor(2*a.rz+.5))/2; a.z=floor-.5+a.rz+.25/fine; }
        if (a.skin>0) { const auto thin=[&](int k) { return k>0 && have[std::size_t(k-1)].thick<=c/fine*1.001; }; const double over=a.over>0 ? a.over : a.skin; if (thin(a.lid ? a.lid : a.stuff)) a.over=over/fine; if (thin(a.stuff)) a.skin/=fine; } } return r;
}
struct Kept { Block block; Verdict verdict; Recipe recipe; int tried=0, stood=0; };
/// What both searches of a house share: the state and the trial with their fields, and how strict to be with what would not hold.
struct Trials {
    struct Shape { Block block; Recipe recipe; Fields fields; Verdict verdict; };
    const Site* site; Shape now, trial; int turns, solves; double scale=1;      // scale: labour a year that is worth a thought here, a sixtieth of the most that any trial has given yet: a house for thirty and a pit for grain are looked for with the same patience
    Trials(const Site& s, int turns_, int solves_) : site(&s), turns(turns_), solves(solves_) {}
    static bool whole(const Verdict& w) { return w.over<=0 && w.loose<=0; } double marked(const Verdict& w, double hard) const { return w.net-hard*scale*(.35*w.over+.5*w.loose); }
    /// Without the question whether it stands, which can only make it worse.
    void look() { auto& t=trial.fields; const auto& n=now.fields; t.mean=n.mean; t.warm=n.warm; t.sun=n.sun; t.re=n.re; t.im=n.im; trial.verdict=judge(*site,trial.block,t,turns,false); scale=std::max(scale,trial.verdict.gives/60); }
    double stand(double hard, double least) { auto& w=trial.verdict; trial.fields.u=now.fields.u; trial.fields.w=now.fields.w; w.over=detail::stands(*site,trial.block,trial.fields,solves,w.worst,(marked(w,hard)-least)/(hard*scale*.35)); return marked(w,hard); }
    void take() { std::swap(now,trial); } bool good(double& worth) const { worth=now.verdict.net; return whole(now.verdict); } 
    /// What is kept for later leaves out all fields but the shifts, which take longest to find; warmth and air are worked out anew when the search goes back to it.
    static void light(Shape& s) { Fields f; f.u=std::move(s.fields.u); f.w=std::move(s.fields.w); s.fields=std::move(f); }
    Shape shape() const { Shape s; s.block=now.block; s.recipe=now.recipe; s.verdict=now.verdict; s.fields.u=now.fields.u; s.fields.w=now.fields.w; return s; } void back(const Shape& s) { now=s; judge(*site,now.block,now.fields,100,false); } double slack() const { return scale*2; }
    bool prove(Shape& s, double& worth) const { s.verdict=judge(*site,s.block,s.fields,400); light(s); worth=s.verdict.net; return whole(s.verdict); }
};
/// First with lumps of stuff: an act more, one less, one done otherwise.
struct Lumps : Trials {
    static constexpr int kSome=40, kMore=40; int asked=0; double first=-1e18; bool calm=false;      // calm: no act is added, what there is only changes
    const Block* from; int kinds, hung; double mx, my, foot, plain_, thin; Lumps(const Site& s, const Block& b) : Trials(s,24,40), from(&b), kinds(plain(s.have)), hung(0), mx((b.nx/b.fine-1)/2), my((b.ny/b.fine-1)/2), foot(b.ground/b.fine), plain_(b.c*b.fine), thin(.55/b.fine) { while (kinds+hung<int(s.have.size()) && s.have[std::size_t(kinds+hung)].moves && !s.have[std::size_t(kinds+hung)].in) ++hung; now.block=b; now.verdict=judge(s,b); }      // hung: how many stuffs move as a whole; foot: where the ground is, plain_: m in a plain cell, thin: the least half of a lump
    double hard(double at) const { const double q=at*at; return .15+2.5*q+10*q*q*q; }      // at first a sketch may be far from standing; at the end nothing pays for what does not
    double heat(double at) const { return scale*(1.2*(1-at)*(1-at)+.01); } double mark(double at) const { return marked(now.verdict,hard(at)); } double hope(double at) { look(); return marked(trial.verdict,hard(at)); } double weigh(double at, double least) { return stand(hard(at),least); }
    /// Laid about an empty place, no wider than their own ground, and the gap whoever stood in it came out by: as wide and high as they are.
    void about(seek::Dice& d, Recipe& t) const { Act a; a.stuff=3+d.pick(kinds-2); a.skin=from->fine>1 && d.roll()<.7 ? 1/from->fine : 1; if (d.roll()<.5) a.lid=3+d.pick(kinds-2); if (d.roll()<.4) a.slope=d.roll(); a.square=d.roll()<.35 ? 2 : d.roll()<.25 ? 4 : 9; const auto fits=[&](double plot) { return plot>0 ? std::clamp(plot/2/plain_-.5,.55,8.) : 8.; }; const double w=fits(site->plotWide), l=fits(site->plotDeep), u=std::min(3.,w), v=std::min(3.,l); a.rx=u+d.roll()*(w-u); a.ry=d.roll()<.4 ? std::min(a.rx,l) : v+d.roll()*(l-v); a.x=mx+(w<8 ? 0 : d.bell()*2); a.y=my+(l<8 ? 0 : d.bell()*2); a.rz=a.square<2.5 ? 4+d.roll()*4 : 4+d.roll()*2.5; a.z=foot-.5; a.turn=0; t.push_back(a);
        Act o; o.square=9; const int side=d.pick(4); const bool along=side<2; const double way=side&1 ? 1 : -1; o.x=a.x+(along ? way*a.rx : 0); o.y=a.y+(along ? 0 : way*a.ry); o.z=foot+1; o.rx=along ? 2 : 1.01; o.ry=along ? 1.01 : 2; o.rz=1.6; t.push_back(o); }
    Act fresh(seek::Dice& d, const Recipe& r) const { Act a; a.stuff=d.roll()<.45 ? 0 : 3+d.pick(kinds-2); a.square=d.roll()<.5 ? 2 : d.roll()<.5 ? 4 : 9; if (!r.empty() && d.roll()<.7) { const auto& o=r[std::size_t(d.pick(int(r.size())))]; a.x=o.x+d.bell()*o.rx*.5; a.y=o.y+d.bell()*o.ry*.5; a.z=o.z+d.bell()*1.5; const double k=.45+.8*d.roll(); a.rx=o.rx*k; a.ry=o.ry*k; a.rz=o.rz*(.45+.8*d.roll()); a.turn=o.turn; if (d.roll()<.5) a.square=o.square; if (hung && d.roll()<.2) { a.rx=.6+d.roll()*1.6; a.ry=.6+d.roll()*1.6; a.rz=.6+d.roll()*2; if (d.roll()<.5) { a.gap=-1; a.stuff=kinds+1+d.pick(hung); } else a.gap=1+d.pick(12); } } else { a.x=mx+d.bell()*4; a.y=my+d.bell()*4; a.z=foot+d.bell()*3; a.rx=.6+d.roll()*7; a.ry=d.roll()<.5 ? a.rx : .6+d.roll()*7; a.rz=.6+d.roll()*5; a.turn=d.roll()<.7 ? 0 : d.roll()*kPi; } return a; }
    Act whole(seek::Dice& d) const {
        Act a; a.square=d.roll()<.35 ? 2 : d.roll()<.2 ? 4 : 9; a.x=mx+d.bell(); a.y=my+d.bell(); /* small ones as often as large: for a week nobody builds a hall */ const auto size=[&] { return dmath::exp(d.roll()*2.08); }; a.rx=size(); const double other=size(); a.ry=d.roll()<.4 ? a.rx : other; a.rz=1+d.roll()*2.5; const double deep=d.roll()<.5 ? 0 : d.roll()*5; a.z=foot-deep+a.rz; a.turn=d.roll()<.8 ? 0 : d.roll()*kPi;
        a.stuff=3+d.pick(kinds-2); a.lid=d.roll()<.4 ? a.stuff : 3+d.pick(kinds-2); a.skin=1+d.pick(3); a.over=1+d.pick(2); a.slope=d.roll()<.4 ? 0 : d.roll()*1.2; a.way=1+d.pick(3); a.side=d.pick(4); narrow(a); return a; }
    /// With its matter on their own ground: beyond it nothing would be laid, and a side would be missing.
    void narrow(Act& a) const { const auto fit=[&](double plot, double mid, double& at, double& r) { if (plot<=0) return; const double half=plot/2/plain_; r=std::clamp(half-a.skin,1.,r); const double off=std::max(0.,half-a.skin-r); at=std::clamp(at,mid-off,mid+off); }; fit(site->plotWide,mx,a.x,a.rx); fit(site->plotDeep,my,a.y,a.ry); if (site->plotWide>0 || site->plotDeep>0) a.turn=0; }
    void alter(Act& a, seek::Dice& d, double far) const {
        switch (d.pick(12)) { case 0: a.stuff=3+d.pick(kinds-2); break; case 1: a.lid=3+d.pick(kinds-2); break; case 2: a.skin=std::clamp(a.skin+d.bell()*far,.6/from->fine,4.); break; case 3: a.over=std::clamp(a.over+d.bell()*far,1/from->fine,4.); break; case 4: a.slope=std::clamp(a.slope+d.bell()*.4*far,0.,2.); break; case 5: a.way=1+d.pick(3); break; case 6: a.side=d.pick(4); break;
            case 7: { const double floor=a.z-a.rz; a.rz=std::clamp(a.rz+d.bell()*far*.7,1.,6.); a.z=floor+a.rz; break; } case 8: a.z+=d.bell()*far; break; case 9: a.rx=std::clamp(a.rx+d.bell()*far,1.,9.); break; case 10: a.ry=std::clamp(a.ry+d.bell()*far,1.,9.); break; default: a.square=d.roll()<.4 ? 2 : d.roll()<.4 ? 4 : 9; } narrow(a); }
    /// Before the first trial: of kSome whole rooms the one that promises most, changed a little kMore times wherever that helps. Out of lumps alone a room comes together seldom,
    /// for half a room is worth nothing; so the search begins with one, on the ground or in it, whichever pays. n more of them; true when all is done.
    bool begun(seek::Dice& d, int n) {
        for (;n-->0 && asked<kSome+kMore;++asked) { if (asked>=kSome && now.recipe.empty()) { asked=kSome+kMore; break; } Act a=asked<kSome ? whole(d) : now.recipe[0]; if (asked>=kSome) { alter(a,d,1); if (d.roll()<.4) alter(a,d,1); }
            trial.recipe={a}; trial.block=done(*site,*from,trial.recipe); look(); if (marked(trial.verdict,1)<=first) continue; const double m=stand(1,first); if (m>first) { first=m; now=trial; } }
        if (asked<kSome+kMore) return false; if (first<=0 && !now.recipe.empty()) { now=Shape{}; now.block=*from; now.verdict=judge(*site,*from); } return true; }
    bool change(seek::Dice& d, double at) {
        auto& t=trial.recipe; t=now.recipe; double how=d.roll(); if (calm) how=.2+.8*how; const auto one=[&]() -> Act& { return t[std::size_t(d.pick(int(t.size())))]; };
        if ((t.empty() && d.roll()<.5) || (how<.03 && t.size()<13)) about(d,t); else if (how<.06 && t.size()<14) t.push_back(whole(d)); else if (t.empty() || (how<.2 && t.size()<14)) { const auto a=fresh(d,t); if (d.roll()<.7) t.push_back(a); else t.insert(t.begin()+d.pick(int(t.size())+1),a); if (d.roll()<.3 && t.size()<14) t.push_back(fresh(d,t)); } else if (how<.32) t.erase(t.begin()+d.pick(int(t.size()))); else if (how<.38 && t.size()>1) { auto& a=one(); std::swap(a,one()); }
        else if (how<.46) { auto& a=one(); if (a.way>0) alter(a,d,.25+1.6*(1-at)); else if (a.gap) { if (a.gap<0) a.stuff=kinds+1+d.pick(hung); else a.gap=1+d.pick(12); } else if (a.skin>0 && d.roll()<.5) { if (d.roll()<.6) a.lid=d.roll()<.2 ? 0 : 3+d.pick(kinds-2); else a.slope=d.roll()<.4 ? 0 : d.roll(); } else if (d.roll()<.6 && a.stuff) a.stuff=3+d.pick(kinds-2); else a.square=d.roll()<.4 ? 2 : d.roll()<.5 ? 4 : 9; }
        else { const double far=.25+1.6*(1-at); const int n=d.roll()<.3 ? 2 : 1; for (int q=0;q<n;++q) { auto& a=one(); if (a.way>0 && d.roll()<.6) { alter(a,d,far); continue; } switch (d.pick(8)) { case 0: a.x+=d.bell()*far; break; case 1: a.y+=d.bell()*far; break; case 2: a.z+=d.bell()*far; break; case 3: a.rx+=d.bell()*far; break; case 4: a.ry+=d.bell()*far; break; case 5: a.rz+=d.bell()*far; break; case 6: { const double g=1+.25*d.bell()*far; a.rx*=g; a.ry*=g; a.rz*=g; break; } default: { const double g=1+.2*d.bell()*far, x=a.x, y=a.y; for (auto& o:t) { o.x=x+(o.x-x)*g; o.y=y+(o.y-y)*g; o.rx*=g; o.ry*=g; } } } a.rx=std::clamp(a.rx,thin,9.); a.ry=std::clamp(a.ry,thin,9.); a.rz=std::clamp(a.rz,thin,9.); } }
        for (auto& a:t) { a.x=std::clamp(a.x,0.,from->nx/from->fine-1); a.y=std::clamp(a.y,0.,from->ny/from->fine-1); a.z=std::clamp(a.z,0.,from->nz/from->fine-1); } trial.block=done(*site,*from,t); if (trial.block.s==now.block.s) return false;
        // An act that no longer shows, under later ones, is forgotten: a recipe is short, and every place in it is wanted.
        if (t.size()>1) { Recipe less=t; less.erase(less.begin()+d.pick(int(t.size()))); if (done(*site,*from,less).s==trial.block.s) t=std::move(less); } return true;
    }
};
/// Then hands go over what came out, cell by cell.
struct Touches : Trials {
    int kinds, hung=0; bool only=false; Touches(const Site& s, Shape first, double much) : Trials(s,14,16), kinds(plain(s.have)) { scale=much; now=std::move(first); trial.recipe=now.recipe; if (now.fields.mean.empty()) judge(s,now.block,now.fields,100,false); while (kinds+hung<int(s.have.size()) && s.have[std::size_t(kinds+hung)].moves && !s.have[std::size_t(kinds+hung)].in) ++hung; }
    double heat(double at) const { return scale*(.04*(1-at)+.001)*(only ? .05 : 1); /* an opening is worth little beside the house it is in */ } double mark(double) const { return marked(now.verdict,2); } double hope(double) { look(); return marked(trial.verdict,2); } double weigh(double, double least) { return stand(2,least); }
    bool change(seek::Dice& d, double) {
        trial.block=now.block; auto& b=trial.block; const int sheet=b.nx*b.ny, side[6]{1,-1,b.nx,-b.nx,sheet,-sheet}; int i=0; for (int go=0;go<400;++go) { const int x=1+d.pick(b.nx-2), y=1+d.pick(b.ny-2), z=1+d.pick(b.nz-2); i=b.at(x,y,z); const bool a=b.s[std::size_t(i)]; bool edge=false; for (int q:side) edge=edge || a!=bool(b.s[std::size_t(i+q)]); if (edge) break; }
        // A gap in what lies there, wider, narrower, with something else in it or none; or something that moves, over all the height that is free there.
        if (hung && (only || d.roll()<.35)) { const auto bars=[&](int j) { const int q=b.s[std::size_t(j)]; return q && !(site->have[std::size_t(q-1)].moves && !site->have[std::size_t(q-1)].in); };
            const auto free=[&](int j) { return !b.s[std::size_t(j)] && framed(*site,b,j%b.nx,j/b.nx%b.ny,j/sheet); }; if (only && d.roll()<.15) for (int go=0;go<400 && !free(i);++go) { const int x=1+d.pick(b.nx-2), y=1+d.pick(b.ny-2), z=1+d.pick(b.nz-2); i=b.at(x,y,z); }
            // An upright sheet of cells, all at once. Where matter stands it is cut through and filled with something else or nothing; where it is open under something, it is closed with a stuff.
            // In that may be patches of others. What stuffs, how wide, how high and where the patches lie is luck: nothing says which is to be looked through and which to be walked through.
            if (only && d.roll()<.5) { const auto& have=site->have; static thread_local std::vector<int> clear_; clear_.clear(); for (int j=2;j<kinds;++j) if (have[std::size_t(j)].clear && have[std::size_t(j)].tight) clear_.push_back(j+1);
                const auto some=[&]() { const double q=d.roll(); if (q<.2) return 0; if (q<.6 || clear_.empty()) return kinds+1+d.pick(hung); return clear_[std::size_t(d.pick(int(clear_.size())))]; };
                const int along=d.pick(2) ? 1 : b.nx, across=along==1 ? b.nx : 1; const auto inside=[&](int j) { const int x=j%b.nx, y=j/b.nx%b.ny, z=j/sheet; return j>=0 && x>0 && y>0 && z>=b.ground && x<b.nx-1 && y<b.ny-1 && z<b.nz-1 && owns(*site,b,x,y); };
                if (bars(i)) { const int wide=1+d.pick(6), high=1+d.pick(5), to=some(); const int way=d.pick(2) ? across : -across; static thread_local std::vector<int> cuts; cuts.clear();
                    for (int k=0;k<wide*high;++k) { int at=i+k%wide*along+k/wide*sheet; if (!inside(at) || bars(at+way)) return false; if (!bars(at)) continue; int n=0; while (n<5 && inside(at-n*way) && bars(at-n*way)) ++n; if (n>4 || !inside(at-n*way)) return false; for (int q=0;q<n;++q) cuts.push_back(q ? -(at-q*way) : at); }
                    if (cuts.empty()) return false; for (int q:cuts) b.s[std::size_t(std::abs(q))]=std::uint8_t(q>0 ? to : 0); return true; }
                const auto open=[&](int j) { return inside(j) && !bars(j) && hangs(*site,b,j%b.nx,j/b.nx%b.ny,j/sheet); }; for (int go=0;go<400 && !open(i);++go) { const int x=1+d.pick(b.nx-2), y=1+d.pick(b.ny-2), z=b.ground+d.pick(b.nz-1-b.ground); i=b.at(x,y,z); } if (!open(i)) return false;
                int a=i, e=i; const int most=1+d.pick(b.nx); while (a-along>=0 && open(a-along) && (e-a)/along<most) a-=along; while (open(e+along) && (e-a)/along<most) e+=along; static thread_local std::vector<int> all; all.clear(); int top=0, foot=b.nz; for (int j=a;j<=e;j+=along) { int k=j; while (open(k+sheet)) k+=sheet; for (;open(k);k-=sheet) { all.push_back(k); top=std::max(top,k/sheet); foot=std::min(foot,k/sheet); } }
                const int wide=(e-a)/along+1, base=a%sheet; int to=0; if (d.roll()<.6) to=3+d.pick(kinds-2); else to=kinds+1+d.pick(hung); for (int j:all) b.s[std::size_t(j)]=std::uint8_t(to);
                for (int n=d.pick(4);n>0;--n) { const int u=d.pick(wide), w=1+d.pick(5), v=foot+d.pick(top-foot+1), h=1+d.pick(5), in=some(); for (int j:all) { const int U=(j%sheet-base)/along, V=j/sheet; if (U>=u && U<u+w && V>=v && V<v+h) b.s[std::size_t(j)]=std::uint8_t(in); } } return b.s!=now.block.s; }
            // Two openings may become one: what is cut in one place is cut beside another instead.
            if (only && d.roll()<.35) { static thread_local std::vector<int> has; has.clear(); for (int j=0;j<b.size();++j) if (b.s[std::size_t(j)] && bars(j) && site->have[std::size_t(b.s[std::size_t(j)]-1)].from) has.push_back(j); if (has.size()<2) return false;
                const int a=has[std::size_t(d.pick(int(has.size())))], e=has[std::size_t(d.pick(int(has.size())))], to=a+side[d.pick(6)]; auto& q=b.s[std::size_t(to)]; if (a==e || to==e || q<3 || site->have[std::size_t(q-1)].from) return false; const auto &A=site->have[std::size_t(b.s[std::size_t(a)]-1)];
                for (int j=0;j<int(site->have.size());++j) { const auto& u=site->have[std::size_t(j)]; if (u.from==q && u.in==A.in && u.moves==A.moves && std::fabs(u.gap-A.gap)<1e-6) { q=std::uint8_t(j+1); b.s[std::size_t(e)]=std::uint8_t(site->have[std::size_t(b.s[std::size_t(e)]-1)].from); return true; } } return false; }
            if (bars(i)) { // All the way through, from air to air, or not at all.
                const int way=side[d.pick(6)], which=d.pick(13), next=side[d.pick(6)]; const bool two=d.roll()<.3; bool any=false; const auto cut=[&](int at) { if (bars(at+way)) return; int n=0; while (n<5 && at-n*way>=sheet && at-n*way<b.size()-sheet && bars(at-n*way) && b.s[std::size_t(at-n*way)]>2) ++n; if (!n || n>4 || at-n*way<sheet || at-n*way>=b.size()-sheet || bars(at-n*way)) return;
                    for (int k=0;k<n;++k) { auto& q=b.s[std::size_t(at-k*way)]; int to=gapped(site->have,q,which); if (k) for (int j=0;j<int(site->have.size());++j) { const auto &u=site->have[std::size_t(j)], &m=site->have[std::size_t(to-1)]; if (u.from && u.from==m.from && !u.in && !u.moves && std::fabs(u.gap-m.gap)<1e-6) { to=j+1; break; } } if (q!=to) { any=true; q=std::uint8_t(to); } } };
                cut(i); if (two && next!=way && next!=-way) cut(i+next); return any; }
            if (b.s[std::size_t(i)]) { b.s[std::size_t(i)]=0; return true; } if (!free(i)) return false; const int to=kinds+1+d.pick(hung); int a=i, e=i; while (a-sheet>=sheet && free(a-sheet)) a-=sheet; while (e+sheet<b.size()-sheet && free(e+sheet)) e+=sheet; for (int j=a;j<=e;j+=sheet) b.s[std::size_t(j)]=std::uint8_t(to); return true; }
        int to=b.s[std::size_t(i+side[d.pick(6)])]; if (to && site->have[std::size_t(to-1)].from) to=site->have[std::size_t(to-1)].from; if (d.roll()<.25) to=d.roll()<.5 ? 0 : 3+d.pick(kinds-2); bool any=false; const auto put=[&](int j) { const int x=j%b.nx, y=j/b.nx%b.ny, z=j/sheet; if (x<1 || y<1 || z<1 || x>b.nx-2 || y>b.ny-2 || z>b.nz-2 || !owns(*site,b,x,y)) return; const int c=to && z<b.ground ? b.born(z) : to==1 || to==2 ? 3 : to; auto& q=b.s[std::size_t(j)]; if (q!=c) { any=true; q=std::uint8_t(c); } }; put(i); if (d.roll()<.35) put(i+side[d.pick(6)]); return any;
    }
};
inline constexpr int kStarts=12; inline constexpr double kPart=.06;
/// Trials and errors of many generations (src/Seek.h), a few at a time: in a worker of a page while somebody flies to the planet, or all at once with live(). There is
/// something to show long before the end: best() is what stands and pays so far. The size of the steps changes nothing in what comes out.
///   cells::Life l(site,cells::ground(site),seed);  while (!l.step(20)) { if (l.found()>shown) ...l.best(); }  const auto& k=l.kept();
class Life {
public:
    Life(Site s, Block b, std::uint64_t seed, int trials=1500, int polish=100, int again=2) : site_(std::move(s)), from_(std::move(b)), seed_(seed), trials_(trials), polish_(polish), again_(again) { kept_.block=from_; kept_.verdict=judge(site_,from_); begin(); }
    Life(const Life&)=delete; Life& operator=(const Life&)=delete;
    /// n trials more; true when all is done.
    bool step(int n) {
        if (race_ && opening_<hands_.size()) { auto& h=hands_[opening_]; if (!h.begun(race_->all[opening_].luck,n)) return false; ++opening_; kept_.tried+=h.asked; if (!h.now.recipe.empty() && Trials::whole(h.now.verdict) && h.now.verdict.net>kept_.verdict.net) { const auto sure=judge(site_,h.now.block); if (Trials::whole(sure) && sure.net>kept_.verdict.net) { kept_.block=h.now.block; kept_.recipe=h.now.recipe; kept_.verdict=sure; } } return false; }
        if (race_) { if (!race_->step(n)) return false; auto& a=race_->lead(); for (const auto& q:race_->all) count(q); const double had=kept_.verdict.net; keep(a); bool led=kept_.verdict.net>had; for (auto& q:race_->all) if (&q!=&a && q.any()) { const double v=kept_.verdict.net; keep(q); led=led && kept_.verdict.net==v; }
            if (kept_.recipe.empty()) { race_.reset(); if (again_>0) { seed_^=0x6a09e667f3bcc909ull*std::uint64_t(again_--); begin(); return false; } return over_=true; }       // nobody finds everything at the first go
            Trials::Shape first{kept_.block,kept_.recipe,{},kept_.verdict}; if (led) first=a.shape(); const double much=a.task.scale; const auto luck=a.luck; race_.reset(); hands_.clear(); touches_=std::make_unique<Touches>(site_,std::move(first),much); last_=std::make_unique<seek::Search<Touches>>(*touches_,luck,polish_,kept_.verdict.net); return false; }
        if (last_) { if (!last_->step(n)) return false; count(*last_); keep(*last_); last_.reset(); touches_.reset(); over_=true; } return over_;
    }
    bool done() const { return over_; }
    /// Labour a year that the best so far saves; 0: nothing yet.
    double found() const { double v=kept_.verdict.net; if (race_) for (const auto& q:race_->all) if (q.any()) v=std::max(v,q.best()); if (last_ && last_->any()) v=std::max(v,last_->best()); return v; }
    const Block& best() const { double v=kept_.verdict.net; const Block* b=&kept_.block; if (race_) for (const auto& q:race_->all) if (q.any() && q.best()>v) { v=q.best(); b=&q.shape().block; } if (last_ && last_->any() && last_->best()>v) b=&last_->shape().block; return *b; }
    /// What came out, looked at from nothing, so that it depends on the block alone. It stands and pays, or it is the untouched ground.
    const Kept& kept() const { return kept_; }
private:
    Site site_; Block from_; std::uint64_t seed_; int trials_, polish_, again_; bool over_=false; Kept kept_; std::vector<Lumps> hands_; std::size_t opening_=0; std::unique_ptr<seek::Race<Lumps>> race_; std::unique_ptr<Touches> touches_; std::unique_ptr<seek::Search<Touches>> last_;
    // What it will be is decided early, and by luck, so several begin (seek::Race).
    void begin() { opening_=0; hands_.assign(std::size_t(kStarts),Lumps(site_,from_)); race_=std::make_unique<seek::Race<Lumps>>(hands_,seed_,trials_,kPart,kept_.verdict.net); }
    template<class Q> void count(const Q& q) { kept_.tried+=q.tried; kept_.stood+=q.weighed; }
    template<class Q> void keep(Q& q) { for (;q.any() && q.best()>kept_.verdict.net;q.drop()) { const auto& h=q.shape(); const auto sure=judge(site_,h.block); if (Trials::whole(sure) && sure.net>kept_.verdict.net) { kept_.block=h.block; kept_.recipe=h.recipe; kept_.verdict=sure; return; } } }
};
inline Kept live(const Site& s, const Block& from, std::uint64_t seed, int trials=1500, int polish=100, int again=2) { Life l(s,from,seed,trials,polish,again); while (!l.step(1000)) {} return l.kept(); }
/// What the search left lying because it hardly costs anything: whole layers from above and from the sides, and whatever sticks out, are taken off as long as the
/// rest stands and is worth no less. Where a lot of it is needed and a little is not, it is asked half by half. Nothing is ever added, and no wish for beauty is in it.
class Tidy {
public:
    Tidy(const Site& s, Kept k, int rounds=8) : site_(&s), kept_(std::move(k)), rounds_(rounds), over_(kept_.verdict.net<=0 || rounds<=0) {}
    /// n questions more; true when all is done.
    bool step(int n) {
        while (n>0 && !over_) {
            if (asks_.empty()) { if (side_==5) { if (!any_ || ++round_>=rounds_) { over_=true; kept_.tried+=asked_; break; } side_=-1; any_=false; } gather(side_++); if (!what_.empty()) asks_.push_back({0,what_.size(),side_==0 ? 4 : 3}); continue; }
            const auto a=asks_.back(); asks_.pop_back(); if (asked_>600) continue; Block b=kept_.block; for (std::size_t q=a.from;q<a.to;++q) b.s[std::size_t(what_[q])]=0; ++asked_; --n; const auto v=judge(*site_,b); if (v.over<=0 && v.loose<=0 && v.net>=kept_.verdict.net) { kept_.block=std::move(b); kept_.verdict=v; any_=true; continue; }
            if (a.deep<=0 || a.to-a.from<2) continue; const std::size_t mid=(a.from+a.to)/2; asks_.push_back({mid,a.to,a.deep-1}); asks_.push_back({a.from,mid,a.deep-1}); }
        return over_;
    }
    const Kept& kept() const { return kept_; }
private:
    struct Ask { std::size_t from, to; int deep; }; const Site* site_; Kept kept_; int rounds_, round_=0, side_=-1, asked_=0; bool any_=false, over_; std::vector<int> what_; std::vector<Ask> asks_;
    /// side -1: what sticks out; 0: the layer seen from above; 1 to 4: from the sides.
    void gather(int side) {
        what_.clear(); const Block& b=kept_.block; const int nx=b.nx, ny=b.ny, nz=b.nz, sheet=nx*ny; const auto part=[&](int i) { return b.s[std::size_t(i)] && int(b.s[std::size_t(i)])!=b.born(i/sheet); };
        if (side<0) { for (int z=b.ground;z<nz-1;++z) for (int y=1;y<ny-1;++y) for (int x=1;x<nx-1;++x) { const int i=b.at(x,y,z); if (!part(i)) continue; int on=0; for (int j:{i-1,i+1,i-nx,i+nx,i-sheet,i+sheet}) on+=b.s[std::size_t(j)]!=0; if (on<=2) what_.push_back(i); } return; }
        const int a=side==0 ? sheet : side<3 ? ny*nz : nx*nz; for (int q=0;q<a;++q) { const int u=side==0 ? q%nx : side<3 ? q%ny : q%nx, w=side==0 ? q/nx : side<3 ? q/ny : q/nx, far=side==0 ? nz : side<3 ? nx : ny; for (int d=0;d<far;++d) { const int i=side==0 ? b.at(u,w,far-1-d) : side<3 ? b.at(side==1 ? d : far-1-d,u,w) : b.at(u,side==3 ? d : far-1-d,w); if (!b.s[std::size_t(i)]) continue; if (i/sheet>=b.ground && part(i)) what_.push_back(i); break; } }
    }
};
inline Kept tidy(const Site& s, Kept k, int rounds=8) { Tidy t(s,std::move(k),rounds); while (!t.step(1000)) {} return t.kept(); }
/// Then only what is narrower than a cell, and what moves: tried where a wall that tidy() has left thin has air on both sides, and taken back wherever it does not pay.
class Opened {
public:
    Opened(const Site& s, Kept k, std::uint64_t seed, int trials=3000) : site_(&s), kept_(std::move(k)) {
        if (kept_.verdict.net<=0 || plain(s.have)==int(s.have.size())) { over_=true; return; } Trials::Shape first{kept_.block,kept_.recipe,{},kept_.verdict}; first.verdict=judge(s,first.block,first.fields,400);
        touches_=std::make_unique<Touches>(s,std::move(first),std::max(1.,kept_.verdict.gives/60)); touches_->only=true; search_=std::make_unique<seek::Search<Touches>>(*touches_,seek::dice(seed^0x3c6ef372fe94f82bull),trials,kept_.verdict.net); }
    /// n trials more, or cells looked over at the end; true when all is done.
    bool step(int n) {
        if (search_) { if (!search_->step(n)) return false; auto& q=*search_; kept_.tried+=q.tried; kept_.stood+=q.weighed; for (;q.any();q.drop()) { const auto v=judge(*site_,q.shape().block); if (Trials::whole(v) && v.net>kept_.verdict.net) { kept_.block=q.shape().block; kept_.verdict=v; break; } } search_.reset(); touches_.reset(); return false; }
        for (;!over_ && n>0;++at_) { if (at_>=kept_.block.size()) { over_=true; break; } const int is=kept_.block.s[std::size_t(at_)]; if (!is || !site_->have[std::size_t(is-1)].from) continue; const auto& m=site_->have[std::size_t(is-1)]; Block b=kept_.block; b.s[std::size_t(at_)]=std::uint8_t(m.moves && !m.in ? 0 : m.from); const auto v=judge(*site_,b); ++kept_.tried; --n; if (Trials::whole(v) && v.net>=kept_.verdict.net) { kept_.block=std::move(b); kept_.verdict=v; } }
        return over_;
    }
    const Kept& kept() const { return kept_; }
private:
    const Site* site_; Kept kept_; std::unique_ptr<Touches> touches_; std::unique_ptr<seek::Search<Touches>> search_; int at_=0; bool over_=false;
};
inline Kept opened(const Site& s, Kept k, std::uint64_t seed, int trials=3000) { Opened o(s,std::move(k),seed,trials); while (!o.step(1000)) {} return o.kept(); }
/// What Life has found, laid out in cells `fine` times smaller, so that walls are as thin and roofs as even as they are and not in steps. A roof bends there as it does, which large cells do
/// not see: first the layers are tried thicker by halves, then the numbers of the recipe are changed a little. If nothing comes out that is worth nearly as much and stands, found() is false.
class Finer {
public:
    Finer(const Site& s, const Block& from, const Kept& k, std::uint64_t seed, int trials=400, double fine=2) : site_(s), least_(k.verdict.net*.93), trials_(trials), luck_(seek::dice(seed^0x510e527fade682d1ull)) {
        const double c=from.c*from.fine; from_=ground(s,int(from.nx/from.fine+.5),int((from.nz-from.ground)/from.fine+.5),int(from.ground/from.fine+.5),fine); if (from.ny!=from.nx || from.fine!=1 || k.recipe.empty() || k.verdict.net<=0) { over_=true; return; } site_.have=finer(s.have,c,fine); start_=finer(k.recipe,s.have,c,fine); }
    Finer(const Finer&)=delete; Finer& operator=(const Finer&)=delete;
    /// n trials more; true when all is done.
    bool step(int n) {
        for (;n>0 && !over_ && asked_<kLadder;++asked_,--n) { auto r=start_; for (auto& a:r) if (a.skin>0) { if (a.over<=0) a.over=a.skin; a.over+=.5*(asked_%5); a.skin+=.5*(asked_/5); } const auto b=done(site_,from_,r); const auto v=judge(site_,b); if (Trials::whole(v) && v.net>std::max(least_,kept_.verdict.net)) { kept_.block=b; kept_.recipe=r; kept_.verdict=v; } const double m=v.net-v.gives/30*(v.over+v.loose); if (!asked_ || m>top_) { top_=m; best_=r; } }
        if (over_ || n<=0) return over_;
        if (!search_) { hands_=std::make_unique<Calm>(site_,from_); auto& h=*hands_; h.now.recipe=best_; h.now.block=done(site_,from_,best_); h.now.verdict=judge(site_,h.now.block,h.now.fields,400); h.scale=std::max(1.,h.now.verdict.gives/60); auto luck=luck_; luck.r^=std::uint64_t(again_)*0xa54ff53a5f1d36f1ull; search_=std::make_unique<seek::Search<Calm>>(h,luck,trials_,std::max(least_,kept_.verdict.net)); }
        if (!search_->step(n)) return false; auto& q=*search_; kept_.tried+=q.tried+(again_ ? 0 : asked_); kept_.stood+=q.weighed; for (;q.any();q.drop()) { const auto v=judge(site_,q.shape().block); if (Trials::whole(v) && v.net>std::max(least_,kept_.verdict.net)) { kept_.block=q.shape().block; kept_.recipe=q.shape().recipe; kept_.verdict=v; break; } } search_.reset(); hands_.reset(); if (!found() && ++again_<3) return false;      // what stands in large cells may need another try
        // An act that brings less than a hundredth of it all is clutter: a lump on the floor, a dent.
        for (std::size_t i=kept_.recipe.size();i-->0 && kept_.recipe.size()>1;) { auto r=kept_.recipe; r.erase(r.begin()+std::ptrdiff_t(i)); const auto b=done(site_,from_,r); const auto v=judge(site_,b); ++kept_.tried; if (Trials::whole(v) && v.net>=kept_.verdict.net*(1-1/100.)) { kept_.block=b; kept_.recipe=r; kept_.verdict=v; } } return over_=true;
    }
    bool found() const { return kept_.verdict.net>0; } const Kept& kept() const { return kept_; }
    /// The site with the stuffs of these cells: the numbers in kept().block are theirs.
    const Site& site() const { return site_; }
private:
    /// The end of a long search over acts, without its beginning.
    struct Calm : Lumps { Calm(const Site& s, const Block& b) : Lumps(s,b) { calm=true; turns=16; solves=60; } static double late(double at) { return .85+.15*at; } bool change(seek::Dice& d, double at) { return Lumps::change(d,late(at)); } double hope(double at) { return Lumps::hope(late(at)); } double weigh(double at, double least) { return Lumps::weigh(late(at),least); } double mark(double at) const { return Lumps::mark(late(at)); } double heat(double at) const { return Lumps::heat(late(at)); } };
    static constexpr int kLadder=20; Site site_; Block from_; Recipe start_, best_; Kept kept_; double least_, top_=0; int trials_, asked_=0, again_=0; bool over_=false; seek::Dice luck_; std::unique_ptr<Calm> hands_; std::unique_ptr<seek::Search<Calm>> search_;
};
/// All of them one after another, a few trials at a time. fine 1: what opened(tidy(live())) gives, to the bit. More: then in cells so many times smaller, with fewer trials for the openings; if that finds
/// nothing, in the large ones. What best() and kept() give is made of the stuffs of site(), not of those that were handed in. Used like Life.
class Home {
public:
    Home(Site s, Block b, std::uint64_t seed, int trials=1500, int polish=100, double fine=1) : site_(std::move(s)), from_(std::move(b)), seed_(seed), fine_(fine), life_(std::make_unique<Life>(site_,from_,seed,trials,polish)) {}
    Home(const Home&)=delete; Home& operator=(const Home&)=delete;
    /// n trials more; true when all is done.
    bool step(int n) {
        if (life_) { if (!life_->step(n)) return false; rough_=life_->kept(); life_.reset(); if (fine_>1) finer_=std::make_unique<Finer>(site_,from_,rough_,seed_,400,fine_); else tidy_=std::make_unique<Tidy>(site_,rough_); return false; }
        if (finer_ && !opened_) { if (!finer_->step(n)) return false; if (finer_->found()) opened_=std::make_unique<Opened>(finer_->site(),finer_->kept(),seed_,600); else { finer_.reset(); tidy_=std::make_unique<Tidy>(site_,rough_); } return false; }
        if (tidy_) { if (!tidy_->step(n)) return false; opened_=std::make_unique<Opened>(site_,tidy_->kept(),seed_); tidy_.reset(); return false; } return opened_->step(n);
    }
    /// What there is to show by now, and labour a year that it saves.
    const Block& best() const { return life_ ? life_->best() : kept().block; } double found() const { return life_ ? life_->found() : kept().verdict.net; }
    const Kept& kept() const { return life_ ? life_->kept() : opened_ ? opened_->kept() : tidy_ ? tidy_->kept() : finer_ && finer_->found() ? finer_->kept() : rough_; }
    const Site& site() const { return finer_ && finer_->found() ? finer_->site() : site_; }
private:
    Site site_; Block from_; std::uint64_t seed_; double fine_; Kept rough_; std::unique_ptr<Life> life_; std::unique_ptr<Finer> finer_; std::unique_ptr<Tidy> tidy_; std::unique_ptr<Opened> opened_;
};
} // namespace aiverse::genesis::cells
