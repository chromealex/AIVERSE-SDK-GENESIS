#pragma once
// GENESIS, the ways between houses that hang in trees: whether one is made at all, or they climb down and up again; of how many ropes, how thick, how deep it sags (docs/hangway.md).
//
//   const auto k=hangway::seek(hangway::walker(tale,year),11,8);      // eleven metres from house to house, eight above the ground; k.w.how None: they climb down
//   const auto all=hangway::years(tale,8);                             // for all gaps, from which year on which way (HangwayWays.h)
//   hangway::told(k,ru);
//
//   to save    whoever goes to a neighbour climbs down, walks and climbs up; how long that takes follows from the body
//   to bear    a rope that sags little is pulled hard, one that sags deep is steep at its ends; it bears two who meet, six times over
//   to go      one rope asks for hands that hold a body; two let others creep; planks let everybody walk, and cost most
//   to fall    each crossing is a chance to fall, and a fall costs more the higher they live and the heavier it is there
// Who flies or swims needs none. What is guessed is marked GIVEN and stands in docs/given.md.
#include "HangwayWays.h"
#include "Rampart.h"

namespace aiverse::genesis::hangway {
using fabric::Kind; using hollows::Moves;
struct Walker : rampart::Folk { double mps=1.3, loadKg=20, heads=6; int hands=2; };      // heads: of a house
struct Kept { Hang w; double hours=0, saves=0, net=0, falls=0, seconds=0, climbs=0; const char* why=""; };      // hours: work for all of it; saves, net: hours a year; falls: a year; seconds: over it; climbs: seconds down, along and up instead

// GIVEN(hang-trips): each head of a house goes to the next one twice a day and comes back. By the days of the inhabitants (Dwellers.h).
// GIVEN(hang-falls): one of so many crossings ends in a fall: of planks with something to hold ten million, of two ropes a million, of one three hundred thousand; hands that climb by nature fall ten times less. A fall of three metres here costs a hundred hours, and it goes with the square of its energy, up to a life of work.
// GIVEN(hang-ropes): twisted stalks bear a sixth of what a fibre of them does and last two years in the weather, hide three, thread five, metal thirty; a rope takes thrice the work of its stuff.
inline Kept seek(const Walker& p, double gap, double floorM) {
    Kept best; if (p.moves==Moves::Flies || p.moves==Moves::Floats || p.moves==Moves::Swims) { best.why="over"; return best; } if (p.moves==Moves::Stays) { best.why="rooted"; return best; } best.why="dear";
    const double hand=std::max(1.,p.hand), body=p.kg/65, up=13.6*(p.climbs ? .4 : 1)*std::sqrt(p.g/9.81), down=.6*up, on=gap/std::max(.1,p.mps)*1.2; best.climbs=floorM*(up+down)+on; const double goes=p.heads*4*365, life=60000, hurt=std::min(life,100*dmath::pow(floorM/3*p.g/9.81*std::sqrt(body),2.));
    struct Cord { Kind kind; double pull, lasts; }; const Cord cords[]{{Kind::Reed,20e6,2},{Kind::Thatch,12e6,2},{Kind::Hide,fabric::kPhysics[std::size_t(Kind::Hide)].pull*1e6,3},{Kind::Thread,fabric::kPhysics[std::size_t(Kind::Thread)].pull*.25e6,5},{Kind::Metal,fabric::kPhysics[std::size_t(Kind::Metal)].pull*1e6,30}};
    for (How how:{How::One,How::Two,How::Deck}) { if (how==How::One && (!p.climbs || p.hands<2)) continue; if (how==How::Two && p.hands<1) continue; const double wide=how==How::Deck ? std::max(1.3*p.wideM,.25) : 0, rail=how==How::One ? 0 : how==How::Two ? .8*p.highM : std::min(.62*p.highM,1.2*std::cbrt(body)+.2);
        double plankKg=0, plank=0; Kind deck=Kind::Timber; if (how==How::Deck) { double least=1e300; for (Kind k:{Kind::Timber,Kind::Reed,Kind::Woven}) { const double h=p.hours[std::size_t(k)]; if (h<=0) continue; const double pull=k==Kind::Timber ? 40e6 : 12e6, foot=.12*std::cbrt(body), M=1.5*p.kg*p.g*wide/4, t=std::max(.012,std::sqrt(6*M/(foot*pull/4))), kg=t*wide*.8*fabric::kPhysics[std::size_t(k)].dense; if (kg*h<least) { least=kg*h; plank=t; plankKg=kg; deck=k; } } if (least>1e299) continue; }
        for (const auto& c:cords) { const double price=p.hours[std::size_t(c.kind)]*3; if (price<=0) continue; const double dense=c.kind==Kind::Metal ? 7800 : 900; for (double sag:{.02,.035,.05,.07,.1,.14,.2}) { const int bear=how==How::Deck ? 2 : 1; double r=.004; for (int turn=0;turn<6;++turn) { const double line=bear*shelter::kPi*r*r*dense+plankKg, pulls=(line*p.g*gap/8+2*1.2*p.kg*p.g/4)/sag/bear; r=std::max(.004,std::sqrt(pulls*6/(shelter::kPi*c.pull))); } if (r>.12*std::cbrt(body)) continue;
                const double hold=how==How::One ? 0 : std::max(.004,r*.45), len=gap*(1+8/3.*sag*sag)+3, kg=(bear*r*r+(how==How::One ? 0 : how==How::Two ? 1 : 2)*hold*hold)*shelter::kPi*dense*len, steep=4*sag, slow=how==How::Deck ? .75 : how==How::Two ? .3 : .4, over=gap/(std::max(.1,p.mps)*slow)*(1+6*steep*steep), work=(kg*price+plankKg*gap*p.hours[std::size_t(deck)]*1.5+(4+gap*.3)/hand);
                const double chance=(how==How::Deck ? 1e-7 : how==How::Two ? 1e-6 : 3.3e-6)*(p.climbs ? .1 : 1)*(1+2*steep), falls=goes*chance, saves=goes*(best.climbs-over)/3600, year=kg*price/c.lasts+plankKg*gap*p.hours[std::size_t(deck)]*1.5/std::max(3.,p.lasts[std::size_t(deck)]*.3)+work/std::max(5.,p.patience)+falls*hurt; if (const double net=saves-year;net>best.net) { best.net=net; best.saves=saves; best.hours=work; best.falls=falls; best.seconds=over; best.why=""; best.w={float(p.year),float(sag),float(r),float(hold),float(wide),float(rail),float(plank),std::uint8_t(std::max(0,nearest(gap))),std::uint8_t(how),std::uint8_t(c.kind),std::uint8_t(deck)}; } } } }
    return best; }

inline Walker walker(const later::Tale& t, double year) { Walker p; static_cast<rampart::Folk&>(p)=rampart::besieged(t,year); const auto f=later::folk(t,year); p.mps=f.walkMps; p.loadKg=t.frame.loadKg; p.hands=t.frame.hands; p.heads=f.kin; return p; }

inline bool same(const Hang& a, const Hang& b) { return a.how==b.how && (!a.how || (a.of==b.of && a.deck==b.deck && std::fabs(a.sag/b.sag-1)<.45f && std::fabs(a.rope/b.rope-1)<.35f)); }
// GIVEN(hang-floor): floors lie five and a half metres up, as most of those which hang do (docs/grove.md). By the house itself.
inline constexpr double kFloorM=5.5;
/// A new entry where anything one can see has changed and stays so for another century. floorM: how high they live.
inline std::vector<Hang> years(const later::Tale& t, double floorM=kFloorM, double step=100) {
    std::vector<std::array<Hang,kGaps>> all; for (double y=-9900;y<=t.until;y+=step) { const auto p=walker(t,y); auto& o=all.emplace_back(); for (int k=0;k<kGaps;++k) { o[std::size_t(k)]=seek(p,kGap[k],floorM).w; o[std::size_t(k)].year=float(y); o[std::size_t(k)].gap=std::uint8_t(k); } }
    std::vector<Hang> o; for (int k=0;k<kGaps;++k) { const Hang* was=nullptr; for (std::size_t i=0;i<all.size();++i) { const auto& a=all[i][std::size_t(k)]; if (was ? same(*was,a) : !a.how) continue; if (i+1<all.size() && !same(a,all[i+1][std::size_t(k)])) continue; o.push_back(a); was=&a; } } if (o.empty() && !all.empty()) o.push_back(all.front()[0]); return o; }      // one entry without a way says: it was reckoned, and there is none

inline std::string told(const Kept& k, bool ru=false) {
    char o[360]; const auto& w=k.w; if (!w.how) { const std::string y=k.why; return ru ? y=="over" ? "мостков нет: они летают или плавают" : y=="rooted" ? "мостков нет: никто не ходит" : "мостков нет: проще слезть и залезть" : y=="over" ? "no hanging way: they fly or swim" : y=="rooted" ? "no hanging way: nobody walks" : "no hanging way: climbing down and up is cheaper"; }
    static constexpr const char* R[]{"","одна верёвка","две верёвки, для ног и для рук","настил на верёвках"}; static constexpr const char* E[]{"","one rope","two ropes, for feet and for hands","planks on ropes"};
    std::snprintf(o,sizeof o,ru ? "%s, вещество: %s, верёвка %.0f мм, провис %.0f%%, переход %.0f с вместо %.0f с, %.0f ч труда, срываются раз в %.0f лет" : "%s of %s, rope %.0f mm, sags %.0f%%, %.0f s over it instead of %.0f s, %.0f hours of work, a fall every %.0f years",(ru ? R : E)[w.how],fabric::kNames[w.of],2000.*double(w.rope),100.*double(w.sag),k.seconds,k.climbs,k.hours,1/std::max(k.falls,1e-9)); return o; }
} // namespace aiverse::genesis::hangway
