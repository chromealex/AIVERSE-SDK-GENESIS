#pragma once
// All peoples of the project that have a body, with the numbers of their planets, for the sheets of houses (tools/world/peoples_homes.cpp). The numbers are those printed
// on the sheets of bodies (Upright.h, Minds.h); what is not on them, rain above all, follows from the sea and the warmth by rains().
#include "../../src/Cells.h"
#include "../../src/Craftwork.h"
#include "../../src/Hollows.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace peoples {
using namespace aiverse::genesis;
enum class Home { Land, Shore, Seabed, Air }; enum class Gait { Legs, Crawl, Rooted, Float, Wing };
struct Row {
    const char *id, *ru; double heightM, kg, g, warmC, sea, atm, oxygen, starK, rainMm;      // sea, oxygen: shares; atm: against the Earth; rainMm -1: by rains()
    Home home; Gait gait; int legs; double longM, wideM; int minds; bool eyes, crust, climbs; double band; double windF; const char* body; double dayHours=24, tiltDeg=23;      // body: the file of it, without .ply; longM: from front to back; minds: bodies to a mind; windF: storms against what the air alone would say; dayHours, tiltDeg: as ours unless spin.h has said how their planet turns
};
inline double rains(double sea, double warmC) { return 1500*std::clamp(sea,0.,1.)*std::exp(.045*(std::clamp(warmC,-10.,32.)-15))*.95; }
inline const std::vector<Row>& rows() {
    using enum Home; using enum Gait; static const std::vector<Row> o{
        // people like us
        {"earth","Земляне",1.70,65,1,15,.71,1,.21,5770,900,Land,Legs,2,.3,.45,1,true,false,false,30,1,""},
        {"verna","Равнинные, Верна",1.75,68,.90,14,.5,1,.21,5770,650,Land,Legs,2,.3,.45,1,true,false,false,30,1,"h1-Verna"},
        {"nox","Сумеречные, Нокс",1.56,45,.95,8,.4,1,.20,3200,500,Land,Legs,2,.3,.4,1,true,false,false,30,1,"h1-Nox"},
        {"grava","Коренастые, Грава",1.18,110,2.7,18,.5,3,.21,5400,800,Land,Legs,2,.45,.75,1,true,false,false,25,1,"h1-Grava"},
        {"krona","Четырёхрукие, Крона",1.65,50,.55,22,.6,1.1,.23,5600,2100,Land,Legs,2,.3,.45,1,true,false,true,30,1,"h1-Krona"},
        {"aera","Парящие, Аэра",1.02,12,.58,23,.49,2.2,.22,4900,769,Land,Wing,2,.35,.4,1,true,false,true,36,1,"h1-Aera"},
        {"lethe","Высокие, Лета",2.63,105,.333,16,.30,.9,.30,5200,693,Land,Legs,2,.35,.5,1,true,false,false,43,1,"h1-Lethe"},
        {"vihor","Пустынные, Вихор",1.61,48,.744,17,.25,.8,.20,5600,361,Land,Legs,2,.3,.42,1,true,false,false,41,1.5,"h1-Vihor"},
        {"moros","Дождевые, Морос",1.42,42,.8,27,.85,1.2,.21,5300,3600,Land,Legs,2,.3,.4,1,true,false,false,30,1,"h1-Moros"},
        {"lizards","Ящеры, Аэра",1.62,60,.58,23,.49,2.2,.22,4900,769,Land,Legs,2,1.1,.42,1,true,false,true,30,1,"z1-Aera"},
        {"birds","Птичьи, Лета",2.81,140,.333,16,.30,.9,.30,5200,693,Land,Legs,2,.6,.55,1,true,false,true,36,1,"z1-Lethe"},
        // first sheet of others
        {"floaters","Плывущие в воздухе",2.4,8,1.29,33,.88,3.5,.21,7000,-1,Air,Float,0,1.45,1.27,1,true,false,true,25,1,"n1-R1"},
        {"seafloor","Донные",2.6,870,.65,17,.89,1.9,.25,3300,-1,Seabed,Legs,6,1.6,1.6,1,true,false,false,25,1,"n1-R14"},
        {"standing","Стоячие",3.3,1400,.27,23,.64,1,.32,4600,-1,Land,Rooted,0,2.0,2.0,1,true,false,false,20,1,"n1b-R6"},
        {"clawed","Панцирные с клешнями",1.6,310,.49,9,.49,.7,.16,7200,-1,Land,Legs,8,1.74,1.33,1,true,false,true,25,1,"n1-R30"},
        {"winged","Крылатые",1.2,54,.59,7,.65,3,.17,4700,-1,Land,Wing,4,1.15,0.5,1,true,false,true,30,1,"n1-R8"},
        {"round4","Круглые, глаза кругом",1.5,380,1.01,8,.40,.6,.20,5800,-1,Land,Legs,4,1.0,0.9,1,true,false,false,25,1,"n1-R15"},
        {"four4","Четвероногие, четверорукие",1.6,290,.89,13,.16,2,.30,5800,-1,Land,Legs,4,1.91,0.81,1,true,false,false,40,1,"n1-R21"},
        {"crawlers","Ползущие",1.5,240,.97,25,.59,1.4,.15,5700,-1,Land,Crawl,0,2.35,0.71,1,true,false,false,25,1,"n1-R11"},
        {"swarm","Рой с одним умом",1.1,72,.58,19,.57,.5,.21,4700,-1,Land,Legs,8,1.15,0.6,6,true,false,true,36,1,"n1b-R18"},
        {"round6","Шестиногие, глаза кругом",1.7,360,.66,16,.62,.7,.16,7100,-1,Land,Legs,6,1.15,1.15,1,true,false,false,25,1,"n1-R7"},
        // second sheet of others
        {"stone5","Каменные, без глаз",1.5,420,1.05,36,.64,22.8,.29,3300,-1,Land,Legs,5,1.26,1.1,1,false,true,false,25,1,"n2-R23"},
        {"crown","С венцом щупалец",1.6,410,1.14,16,.13,.8,.16,7200,-1,Land,Legs,4,1.1,1.0,1,true,false,false,30,1,"n2b-R20"},
        {"reefers","Донные на твёрдых ногах",2.1,370,1.84,5,.76,1.3,.23,4700,-1,Seabed,Legs,8,1.33,1.2,1,true,false,false,25,1,"n2b-R43"},
        {"serpents","Змеи с крыльями",2.0,320,.55,5,.55,1.1,.18,5800,-1,Land,Crawl,0,2.96,1.0,1,true,false,true,20,1,"n2b-R24"},
        {"white4","Белые с четырьмя клешнями",1.3,150,1.07,27,.56,1.8,.18,3300,-1,Land,Legs,4,0.95,0.71,1,true,false,false,25,1,"n2b-R27"},
        {"flyers4","Летуны на четырёх крыльях",1.6,85,.27,9,.62,.8,.22,4600,-1,Land,Wing,4,1.53,0.64,1,true,false,true,30,1,"n2b-R35"},
        {"centipedes","Длинные многоножки",.9,68,2.6,13,.79,1.5,.37,4700,-1,Land,Legs,8,1.85,0.45,1,true,false,true,25,1,"n2c-R40"},
        {"stilts","На ходулях",1.9,350,.51,11,.80,1.2,.10,7000,-1,Land,Legs,4,2.44,0.92,1,true,false,false,35,1,"n2c-R33"},
        {"flock","Летучий рой",.8,22,.88,34,.86,1.2,.20,7100,-1,Land,Wing,8,0.6,0.4,6,true,false,true,48,1,"n2c-R7"},
        {"stonesoft","Каменные на мягких ногах",1.3,480,1.25,40,.81,17.5,.15,7000,-1,Land,Legs,5,1.06,0.94,1,false,true,false,25,1,"n2-R55"}};
    return o;
}
struct Made { cells::Site site; bool fire=false; };
/// Their place and what their hands can in the same moment of every history: they have settled, till or keep something, and whoever has a fire burns clay.
inline Made made(const Row& r) {
    Made m; auto& s=m.site; nation::Ground g; g.gravityG=r.g; g.radius=6.371e6*std::sqrt(std::max(.2,r.g)); g.airPa=101325*r.atm; g.oxygenPermille=r.oxygen*1000; g.warmC=g.homeC=r.warmC; g.sea=r.sea; g.rainMm=r.rainMm>=0 ? r.rainMm : rains(r.sea,r.warmC); g.cloud=std::clamp(.25+.35*r.sea+.00008*g.rainMm+(r.atm>10 ? .35 : 0),.1,.97); g.flux=r.starK<3600 ? .8 : 1; const double green=nation::Ground::ramp(150,900,g.rainMm); g.trees=.5*nation::Ground::ramp(600,1400,g.rainMm)*(r.warmC>2); g.mats=0; g.grass=.7*green; g.bodyKg=r.kg; g.dayHours=r.dayHours; g.of();
    const auto w=nation::craftwork(g); s.place=shelter::place(g,r.tiltDeg); s.place.stormMps*=r.windF; auto& b=s.body; b.kg=r.kg; b.heightM=r.heightM; b.wideM=r.wideM; b.skinM2=.11*dmath::pow(r.kg,.667); b.watts=100*dmath::pow(r.kg/65,.75); b.loadKg=22*dmath::pow(r.kg/66,.67)/r.g; b.walkMps=1.3*std::sqrt(r.g*r.heightM/1.7)*(r.gait==Gait::Crawl ? .5 : r.gait==Gait::Rooted ? .01 : 1); b.band=int(r.band); b.climbs=r.climbs; m.fire=r.home!=Home::Seabed && g.lights && g.oxygenPermille<=300; b.fire=m.fire;
    s.time=shelter::time(w,b,nation::Era::Rooted,b.watts*1.3,300); s.time.stay=30; s.light=(r.starK<3600 ? .15 : r.starK<5000 ? .6 : 1)*(r.atm>10 ? .1 : 1); s.eyes=r.eyes ? (r.starK<3600 ? 2 : 1) : 0; s.people=8; cells::Hands h; h.fire=m.fire; h.hotK=m.fire ? 1250 : 0; h.hotHours=m.fire ? s.time.fuelHours : 1e12; h.trees=g.trees>.05; h.plants=g.grass>.05; h.ice=r.warmC<-9; h.wool=false; h.living=r.home==Home::Seabed ? 3 : 0;      /* walls grown of a living reef */  s.have=cells::stuffs(h,b.heightM/4.5,s.time.fuelHours,s.soil,s.place.rainMm); return m;
}
/// How they are built, for Hollows.h.
inline hollows::Who who(const Row& r) { hollows::Who w; using hollows::Moves; w.moves=r.home==Home::Seabed ? Moves::Swims : r.gait==Gait::Crawl ? Moves::Crawls : r.gait==Gait::Rooted ? Moves::Stays : r.gait==Gait::Float ? Moves::Floats : r.gait==Gait::Wing ? Moves::Flies : Moves::Walks; w.longM=r.longM; w.wideM=r.wideM; w.highM=r.heightM; w.turns=(r.longM<r.wideM*1.3 && r.legs!=2) || r.gait==Gait::Crawl; w.eyes=r.eyes; w.climbs=r.climbs; w.basks=r.gait==Gait::Rooted; w.minds=r.minds; return w; }
/// The best house of one household out of several sizes of households, and out of the places a wood has for it; the parents' house and the neighbours' may be handed on.
struct Home_ { hollows::Site site; hollows::Kept kept; std::array<double,3> stands{-1,-1,-1}; };      // stands: what the best was worth on cleared ground, between trunks, on them; -1: none
inline Home_ settle(const Row& r, std::uint64_t seed, int trials, const cells::Site* place=nullptr, const hollows::Habit* habit=nullptr, const hollows::Habit* near_=nullptr, const hollows::Plan* like=nullptr) {
    const auto m=made(r); const auto& at=place ? *place : m.site; const auto w=who(r); auto life=hollows::lives(w,at,seed); std::vector<Home_> all; const bool wood=at.place.trees>=.08 && w.moves!=hollows::Moves::Swims;
    const auto add=[&](int heads, hollows::Stand where, int n) { life.heads=heads; Home_ h{hollows::stands_in(hollows::site(at,w,life),where),{}}; if (habit) { h.site.habit=*habit; h.site.keeps=.5; h.site.charm=.1; if (like) h.site.like=*like; } if (near_) h.site.near_=*near_; h.kept=hollows::live(h.site,seed*7+std::uint64_t(heads)+1000*std::uint64_t(where),n); all.push_back(std::move(h)); };
    const auto best=[&] { std::size_t b=0; for (std::size_t i=1;i<all.size();++i) if (all[i].kept.sum.net>all[b].kept.sum.net) b=i; return b; };
    for (int n:{4,8,14,24}) { const int heads=n*(w.minds>1 ? w.minds/2 : 1); if (heads<=std::max(8.,r.band)) add(heads,hollows::Stand::Clear,trials/4); } if (wood) { const int heads=all[best()].site.life.heads; for (auto where:{hollows::Stand::Among,hollows::Stand::Aloft}) add(heads,where,trials/2); }
    // The two best get the whole of the search: what is close is not settled by a short one.
    std::array<double,3> stands{-1,-1,-1}; std::sort(all.begin(),all.end(),[](const Home_& a, const Home_& b) { return a.kept.sum.net>b.kept.sum.net; }); for (std::size_t i=0;i<all.size();++i) { auto& h=all[i]; if (i<(wood ? 2u : 1u)) { auto again=hollows::live(h.site,seed*7+99,trials); if (again.sum.net>h.kept.sum.net) h.kept=std::move(again); h.kept=hollows::tidy(h.site,std::move(h.kept)); } auto& v=stands[std::size_t(h.site.stand)]; v=std::max(v,h.kept.sum.net); }
    // What does not hold is no house: the best is asked of the elastic body and built anew where it breaks, and when it loses by that, the next is asked too.
    std::vector<char> asked(all.size(),0); int won=-1; for (std::size_t n=0;n<std::min<std::size_t>(4,all.size());++n) { int b=-1; for (std::size_t i=0;i<all.size();++i) if (!asked[i] && (b<0 || all[i].kept.sum.net>all[std::size_t(b)].kept.sum.net)) b=int(i); auto& h=all[std::size_t(b)]; if (won>=0 && all[std::size_t(won)].kept.holds && h.kept.sum.net<=all[std::size_t(won)].kept.sum.net) break; asked[std::size_t(b)]=1; if (h.kept.sum.net<=0 || h.kept.plan.all.empty()) break; h.kept=hollows::firm(h.site,std::move(h.kept),seed*7+31,std::max(500,trials/2));
        if (won<0 || (h.kept.holds!=all[std::size_t(won)].kept.holds ? h.kept.holds : h.kept.sum.net>all[std::size_t(won)].kept.sum.net)) won=b; }
    auto o=std::move(all[won<0 ? best() : std::size_t(won)]); o.stands=stands; return o; }
} // namespace peoples
