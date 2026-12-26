#pragma once
// GENESIS, what the lands of a planet do to one another: they deal, they catch each other's illnesses, they fight, give way, join and part.
//
// The laws are in Barter.h (what is cheaper from beyond), Plague.h (what a germ does) and Strife.h (when a fight pays). Here they meet, over the lands of Decline.h, and each feeds the others:
//   goods carry people, people carry germs and crafts; a border with much coming and going is both the richer and the sooner ill.
//   a plague empties a land, its neighbours see a weak one; a war shuts the ways, burns fields and marches germs about.
//   a sea that nobody can cross yet keeps two halves apart: each has its own crafts and its own germs until the first ship.
//   what is earned by dealing and taken by force goes to towns, towns carry crafts, crafts carry farther.
//
//   decline::Tale tale; decline::with(home,seed,&tale,{},true)      // true: they meet; tale.met: what happened between them
//
// Chance: which germ comes from the beasts, who misjudges whom and who wins, out of the seed; the same on every machine. No engine, no files.
#include "Chart.h"
#include "Choice.h"
#include "Plague.h"
#include "Strife.h"
#include <array>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::among {
using barter::pow; using barter::ln; using weigh::Skill; using weigh::kSkills; using weigh::kStuffs;
inline constexpr int kLands=chart::kLands;
struct Luck { std::uint64_t s; double unit() { s+=0x9e3779b97f4a7c15ull; std::uint64_t z=s; z=(z^(z>>30))*0xbf58476d1ce4e5b9ull; z=(z^(z>>27))*0x94d049bb133111ebull; return double((z^(z>>31))>>11)*0x1p-53; } double bell() { double v=-6; for (int i=0;i<12;++i) v+=unit(); return v; } };

enum class What : std::uint8_t { Plague, Stays, Knows, War, Taken, Gives, Joined, Parted, Reached, Raids, Allied }; inline constexpr int kWhats=11;
inline constexpr std::array<nation::Said,kWhats> kWhatSaid{{{"болезнь прошла по земле","an illness went through the land"},{"болезнь осталась навсегда, теперь ею болеют дети","the illness is there to stay, now children have it"},{"поняли, откуда берётся болезнь, и научились её останавливать","understood where the illness comes from and how to stop it"},{"война","war"},{"земля покорена","the land was taken"},{"платят соседу, чтобы не воевать","pay a neighbour not to fight"},{"две земли объединились","two lands joined"},{"земля отделилась","the land broke away"},{"впервые пересекли открытое море","crossed the open sea for the first time"},{"живут набегами на соседа","live by robbing a neighbour"},{"вместе стерегут границу от одних и тех же грабителей","keep watch together against the same robbers"}}};
/// land: where, or who began; other: with whom, -1: nobody; germ: number of the illness; medium: how most of it goes; lost: share of the people of `land` who died; theirs: of `other`.
struct Event { double year=0; What what=What::War; int land=0, other=-1, germ=-1, medium=0; double lost=0, theirs=0; };
struct Row { double year=0, bought=0, goers=0, ill=0, fought=0, wars=0, spent=0, care=0, robbed=0, fed=0; int realms=0, germs=0; };      // bought: share of their stuffs from beyond; goers: over all borders in a year; ill, fought: share of all who died of it in a year; wars: share of lands, or parts of one, that fight; spent: share of free work, less than 0: they gain; care: share of illness they can shut out; robbed: share of all food that robbers take; fed: share that comes of herders and sowers dealing with one another
struct Met { std::vector<Event> events; std::vector<Row> rows; std::vector<plague::Germ> germs; double ill=0, fought=0; };       // ill, fought: all who died of it

/// A land as its neighbours find it. eats: what it has to eat in these years, in mouths; idle: share of the work not needed for food.
struct Side { double people=0, eats=0, hand=1, idle=.1, warmC=15, wet=.5, trees=0, urban=0, town=0, clerks=0; bool words=false; std::array<double,kSkills> level{}; double rain=900, river=-1; };      // river: share of the land that water from elsewhere can be led to, below 0: nobody has said
struct Asked { double year=0, dt=5, watts=0, herded=0, watered=0; std::array<double,kStuffs> kg{}; std::array<Side,kLands> lands{}; };
/// food: mouths brought from beyond, or taken away and burnt, less than 0; dead: share who died, fell: of these in war; burnt: share of the towns that was burnt down; towns: how many more, or fewer, a town lives off; spent: share of free work; arms: work a year in arms.
struct Got { double food=0, dead=0, fell=0, burnt=0, towns=0, spent=0, arms=0; };

struct Lands {
    struct Alive { plague::Germ g; std::array<double,kLands> safeNot{}, never{}, hard{}, last{}; std::array<bool,kLands> on{}; int id=0; };      // safeNot: share who can still catch it; never: who never had it: it is they who die of it; last: ill at a time in the last years; hard: how much of what it kills they have grown out of
    std::vector<barter::Border> borders; std::array<std::array<double,barter::kGoods>,kLands> rich{}; std::array<int,kLands> realm{}; std::array<std::array<double,plague::kMedia>,kLands> compared{}; std::array<double,kLands> split{}, scar{}; std::array<bool,kLands> knew{}; std::array<double,kLands> tied{};      // scar: share lost to an illness, as they remember it; tied: the year a land last joined, was taken or broke away
    std::vector<std::array<double,2>> guess; std::vector<double> foe, tried; std::vector<Alive> germs; std::vector<barter::Way> ways; barter::Settled dealt; std::array<std::array<double,kLands>,kLands> days{}, holds{}; Luck luck{1}; int age=0, born=0; std::array<double,kLands> area{}; double load=20, foodKg=1.7, patience=23, lives=70, gravity=1; int bodies=1, keeps=1; bool rooted=false; Met* met=nullptr; std::vector<char> open;
    choice::Lands lands; society::Who who; std::array<society::Ground,kLands> soil{}; std::array<society::Living,kLands> lives_{}; std::array<society::Prey,kLands> prey{}; std::array<double,kLands> camp{}, missing{}, clans{}; std::vector<double> robbed, pact, watch, raided; std::array<double,kLands> pacts{}; int ages=0;      // how each land feeds its people now (Society.h); robbed: the year of the last raid over a border

    /// map: the lands as they lie (Chart.h); without it a ring of them is drawn.
    Lands(const choice::Home& home, std::uint64_t seed, Met* m, const chart::Map* map=nullptr) : met(m), lands(home.lands), who(home.who) {
        const auto& g=home.ground; luck.s=seed^0x616d6f6e67ull; const double even=4*starswarm::kPi*g.radius*g.radius*home.land/kLands; area.fill(even); gravity=std::max(g.gravityG,.05); load=22*pow(home.folk.kg/66,.67)/gravity; foodKg=home.folk.foodW/110*1.7; patience=home.folk.patience; lives=home.folk.lives; bodies=home.folk.bodies; keeps=home.folk.keeps; rooted=home.folk.rooted; const double km=std::sqrt(even)/1000;
        if (map) { borders=map->borders; for (int i=0;i<kLands;++i) area[std::size_t(i)]=map->lands[std::size_t(i)].km2*1e6; } else {
        // GIVEN(lands): where the sea parts them is drawn, by how much of the planet is sea, for a planet without a map.
        borders.resize(kLands*2); const int masses=1+int(g.sea*5*(.6+.6*luck.unit())); std::array<int,kLands> mass{}; { std::array<bool,kLands> cut{}; for (int k=1;k<masses;++k) cut[std::size_t(3+luck.unit()*(kLands-3))]=true; int at=0; for (int i=0;i<kLands;++i) { at+=cut[std::size_t(i)]; mass[std::size_t(i)]=at; } }
        for (int i=0;i<kLands;++i) for (int d=0;d<2;++d) { auto& b=borders[std::size_t(i*2+d)]; b.a=i; b.b=(i+(d ? 3 : 1))%kLands; b.km=km*dmath::exp(.3*luck.bell()); const double wide=luck.unit(), shore=luck.unit(); if (mass[std::size_t(b.a)]!=mass[std::size_t(b.b)]) { b.gap=g.radius/1000*(.05+.9*wide*wide); b.km+=b.gap; } else b.coast=shore<g.sea; } }
        // GIVEN(lodes): how unlike the lands are in what lies and grows in them; to come out of the rocks of the map.
        const auto n=borders.size(); guess.resize(n); foe.assign(n,-1e9); tried.assign(n,-1e9); open.assign(n,false); walk.assign(n,0); march.assign(n,0); robbed.assign(n,-1e9); pact.assign(n,-1e9); watch.assign(n,0); raided.assign(n,0); for (auto& r:rich) for (int k=0;k<barter::kGoods;++k) r[std::size_t(k)]=k==kStuffs ? dmath::exp(1.5*luck.bell()) : dmath::exp((k==int(weigh::Stuff::Earth) ? .2 : k==int(weigh::Stuff::Iron) || k==int(weigh::Stuff::Light) ? .9 : .4)*luck.bell()); for (int i=0;i<kLands;++i) realm[std::size_t(i)]=i; split.fill(1e3); tied.fill(-1e9); for (auto& q:guess) q={luck.bell(),luck.bell()};
    }
    void say(const Event& e) { if (met) met->events.push_back(e); }
    /// Work a year, over what they live on.
    static double freeOf(const Side& s) { return s.people*std::max(s.hand-.9,.02); }
    strife::Host host(const Side& s, int i, double watts) const { strife::Host h; h.people=s.people; h.idle=s.idle; h.hand=s.hand; h.split=split[std::size_t(i)]; h.watts=watts; const double p=dealt.deals.empty() ? 0 : dealt.deals[std::size_t(i)].price[std::size_t(weigh::Stuff::Iron)]; h.metal=p>0 ? 1/(1+p/.02) : 0; return h; }
    /// How many can be told a craft in a generation: whoever comes with goods knows a little of what is done at home.
    double tells(int border, double level, double generation) const { if (dealt.roads.empty() || !open[std::size_t(border)]) return 0; return 1-dmath::exp(-.01*goers(border)*generation/pow(4,level)); }
    double goers(int border) const { return open[std::size_t(border)] ? dealt.roads[std::size_t(border)].goers+walk[std::size_t(border)] : 0; }
    std::vector<double> walk;      // who go for no goods: to marry, to see, to live there

    /// Days of way, and the share of a host that arrives, from every land to every other.
    void reach() {
        for (int i=0;i<kLands;++i) for (int j=0;j<kLands;++j) { days[std::size_t(i)][std::size_t(j)]=i==j ? 0 : 1e9; holds[std::size_t(i)][std::size_t(j)]=i==j ? 1 : 0; }
        for (std::size_t e=0;e<borders.size();++e) if (ways[e].open) { const auto a=std::size_t(borders[e].a), b=std::size_t(borders[e].b); days[a][b]=days[b][a]=std::min(days[a][b],ways[e].days); holds[a][b]=holds[b][a]=std::max(holds[a][b],strife::arrives(ways[e],foodKg)); }
        for (std::size_t k=0;k<std::size_t(kLands);++k) for (std::size_t i=0;i<std::size_t(kLands);++i) { const double x=days[i][k], y=holds[i][k]; if (x>1e8) continue; for (std::size_t j=0;j<std::size_t(kLands);++j) { days[i][j]=std::min(days[i][j],x+days[k][j]); holds[i][j]=std::max(holds[i][j],y*holds[k][j]); } }
    }

    std::array<Got,kLands> step(const Asked& in) {
        std::array<Got,kLands> out{}; const auto L=[&](int i) -> const Side& { return in.lands[std::size_t(i)]; }; double all=0; for (const auto& s:in.lands) all+=s.people; const auto& mat=weigh::kMatter; Row row; row.year=in.year;
        // Ways and dealings. The better of the two has the ships.
        ways.resize(borders.size()); std::vector<double> risk(borders.size(),1.); for (int e=0;e<int(borders.size());++e) { const auto& b=borders[std::size_t(e)]; const auto &p=L(b.a), &q=L(b.b); const auto fine=std::size_t(Skill::Fine); ways[std::size_t(e)]=barter::way(b,{load,gravity,std::max(p.level[fine],q.level[fine]),std::max(p.hand,q.hand)}); if (rooted && std::max(p.level[fine],q.level[fine])<2) ways[std::size_t(e)].open=false; /* who stands rooted sends goods only once something else can carry them */ const bool now=ways[std::size_t(e)].open; if (now && !open[std::size_t(e)] && b.gap>0 && age) say({in.year,What::Reached,p.level[fine]>=q.level[fine] ? b.a : b.b,p.level[fine]>=q.level[fine] ? b.b : b.a}); open[std::size_t(e)]=now;
            if (in.year-foe[std::size_t(e)]<20) risk[std::size_t(e)]=4; else if (realm[std::size_t(b.a)]!=realm[std::size_t(b.b)]) risk[std::size_t(e)]=1.5; if (in.year-robbed[std::size_t(e)]<20) risk[std::size_t(e)]=std::max(risk[std::size_t(e)],2.); walk[std::size_t(e)]=now && !rooted ? 2e-5*b.folk*std::min(p.people,q.people)*(ways[std::size_t(e)].days<200 ? 1 : .2) : 0; }      // GIVEN(walks): one in fifty thousand a year goes to live or to marry in the next land
        std::vector<barter::Shop> shops(kLands); for (int i=0;i<kLands;++i) { auto& s=shops[std::size_t(i)]; s.free=freeOf(L(i)); for (std::size_t k=0;k<std::size_t(kStuffs);++k) if (in.kg[k]>0) { const auto sk=std::size_t(mat[k].skill); const double has=L(i).level[sk]; if (int(has+1e-9)<mat[k].level) continue; double best=0; for (const auto& q:in.lands) best=std::max(best,q.level[sk]); s.own[k]=in.kg[k]/rich[std::size_t(i)][k]*pow(1/.6,best-has); } s.own[std::size_t(kStuffs)]=.02/rich[std::size_t(i)][std::size_t(kStuffs)]; }
        if (age%2==0 || dealt.deals.empty()) dealt=barter::settle(shops,borders,ways,risk); if (age++%5==0) reach();
        for (int i=0;i<kLands;++i) { auto& o=out[std::size_t(i)]; const auto& d=dealt.deals[std::size_t(i)]; const double free=shops[std::size_t(i)].free; o.spent-=std::min(d.gain/std::max(free,1.),.5); o.towns+=std::min(d.gain,free)*.5/std::max(L(i).hand,1.); row.bought+=d.bought*L(i).people/std::max(all,1.); }
        // Food goes where it is short, if the way eats less than what arrives is worth to those who starve.
        for (int e=0;e<int(borders.size());++e) if (open[std::size_t(e)]) for (int turn=0;turn<2;++turn) { const int a=turn ? borders[std::size_t(e)].b : borders[std::size_t(e)].a, b=turn ? borders[std::size_t(e)].a : borders[std::size_t(e)].b; const double more=L(a).eats+std::min(out[std::size_t(a)].food,0.)-L(a).people, less=L(b).people-L(b).eats-std::max(out[std::size_t(b)].food,0.); if (more<=0 || less<=0) continue; const double each=ways[std::size_t(e)].work*risk[std::size_t(e)]*foodKg*365, part=each<1 ? (1-each)*std::min(1.,L(b).hand*L(b).idle*2) : 0, q=std::min(more*.5,less)*part; out[std::size_t(a)].food-=q; out[std::size_t(b)].food+=q; }
        sicken(in,out,row,all); if (!rooted) contend(in,out,row,risk);      // nobody goes to war who cannot go
        for (const auto& r:dealt.roads) row.goers+=r.goers; for (const double w:walk) row.goers+=w; for (int i=0;i<kLands;++i) { auto& o=out[std::size_t(i)]; o.dead=std::clamp(o.dead,0.,.85); o.fell=std::min(o.fell,o.dead); if (bodies>1) { const double minds=std::min(kindred::lost(bodies,keeps,o.dead),.95); o.fell*=minds/std::max(o.dead,1e-12); o.dead=minds; } /* up to here bodies died; from here on minds are counted, and a pack that lost one raises another */ o.spent=std::clamp(o.spent,-.5,.8); row.spent+=o.spent*L(i).people/std::max(all,1.); }
        for (int i=0;i<kLands;++i) { bool first=true; for (int j=0;j<i;++j) first=first && realm[std::size_t(j)]!=realm[std::size_t(i)]; row.realms+=first; } row.germs=int(germs.size()); if (met) met->rows.push_back(row); return out;
    }

    void sicken(const Asked& in, std::array<Got,kLands>& out, Row& row, double all) {
        const double dt=in.dt, turn=2/lives; const auto L=[&](int i) -> const Side& { return in.lands[std::size_t(i)]; }; std::array<std::array<double,plague::kMedia>,kLands> at, care;
        for (int i=0;i<kLands;++i) { const auto& s=L(i); const double u=std::clamp(s.urban/std::max(s.people,1.),0.,1.); at[std::size_t(i)]=plague::meets({s.people/area[std::size_t(i)]*1e6,u,s.town,in.watered,s.warmC,s.wet}); auto& c=care[std::size_t(i)]; double mean=0; for (std::size_t m=0;m<c.size();++m) { c[m]=plague::shuts(compared[std::size_t(i)][m])*nation::Ground::ramp(1.2,3,s.hand); mean+=c[m]/3; } row.care+=mean*s.people/std::max(all,1.); scar[std::size_t(i)]*=dmath::exp(-dt/(s.words ? lives*3 : lives*.7));
            // A new one from the beasts.
            double tries=plague::kSpill*dt*plague::beside(s.people,area[std::size_t(i)]/1e6)*(.1+.9*std::min(in.herded*10,1.)); for (int k=0;k<3 && tries>0;++k,tries-=1) if (luck.unit()<tries && germs.size()<24) { Alive a; a.g=plague::drawn([&] { return luck.unit(); }); a.g.year=in.year; a.g.from=i; a.safeNot.fill(1); a.never.fill(1); if (plague::makes(a.g,at[std::size_t(i)],c)<=1.05) continue; a.id=born++; a.last[std::size_t(i)]=-1; germs.push_back(a); if (met) met->germs.push_back(a.g); } }
        std::array<std::array<double,plague::kMedia>,kLands> died{};
        for (auto& a:germs) {
            const auto was=a.last; const double goes=std::max(a.g.goes[0]+a.g.goes[1]+a.g.goes[2],1e-9); int most=0; for (int m=1;m<plague::kMedia;++m) if (a.g.goes[std::size_t(m)]>a.g.goes[std::size_t(most)]) most=m; bool anywhere=false;
            for (int i=0;i<kLands;++i) { const auto n=std::size_t(i); const auto& s=L(i); const double r=plague::makes(a.g,at[n],care[n]), kills=a.g.kills*dmath::exp(-a.hard[n]); double dead=0;
                const auto lose=[&](double share) { dead+=share; for (std::size_t m=0;m<std::size_t(plague::kMedia);++m) died[n][m]+=share*a.g.goes[m]/goes; };
                // Together: those of towns, and a tenth of the others.
                const double together=s.urban+.1*std::max(s.people-s.urban,0.);
                if (a.on[n]) { if (!plague::stays(a.g,r,together,turn)) { a.on[n]=false; a.last[n]=0; } else { const double year=turn*(1-1/r); a.safeNot[n]=1/r; a.never[n]=std::min(a.never[n],1/r); a.last[n]=(year+1/a.g.safe*(1-1/r))*a.g.ill; lose(year*kills*plague::kChild*kAgain*dt); a.hard[n]+=plague::kInherit*year*kills*plague::kChild*dt; anywhere=true; } }
                else { a.never[n]+=(1-a.never[n])*(1-dmath::exp(-dt*turn)); a.safeNot[n]+=(1-a.safeNot[n])*(1-dmath::exp(-dt*(turn+1/a.g.safe))); a.last[n]=0; double comes=was[n]<0 ? 1e9 : a.g.from==i ? a.g.beasts*dt : 0;
                    for (int e=0;e<int(borders.size());++e) { const auto& b=borders[std::size_t(e)]; if ((b.a!=i && b.b!=i) || !open[std::size_t(e)]) continue; const int j=b.a==i ? b.b : b.a; const double there=was[std::size_t(j)]; if (there<=0) continue; double go=goers(e)+march[std::size_t(e)]; const bool shut=s.words && scar[n]*s.people*s.hand*patience/lives>dealt.roads[std::size_t(e)].gain; if (shut) go*=.3; comes+=go*dt*there*dmath::exp(-ways[std::size_t(e)].days/(a.g.ill*365*3)); }      // on the way it goes from one of the company to the next: some three turns of it
                    const double re=r*a.safeNot[n]; if (re>1.05 && comes>0 && luck.unit()<1-dmath::exp(-comes*(1-1/re))) { const double z=plague::wave(re), hungry=std::clamp(1-s.eats/std::max(s.people,1.),0.,1.), share=std::min(z*std::min(a.never[n],a.safeNot[n])*std::min(kills*(1+hungry),.95),.8); lose(share); a.hard[n]+=plague::kInherit*share; a.last[n]=z*a.safeNot[n]*a.g.ill/dt; a.safeNot[n]*=1-z; a.never[n]*=1-z; anywhere=true; const bool stay=plague::stays(a.g,r,together,turn); if (share>.02) { say({in.year,What::Plague,i,-1,a.id,most,share}); scar[n]=std::max(scar[n],share); } if (stay) { a.on[n]=true; if (share>.02) say({in.year,What::Stays,i,-1,a.id,most,share}); } } }
                out[n].dead+=dead; row.ill+=dead/dt*s.people/std::max(all,1.); if (met) met->ill+=dead*s.people; if (a.last[n]>0) anywhere=true; }
            const double end=plague::settles(a.g); if (a.g.kills>end && anywhere) a.g.kills+=(end-a.g.kills)*(1-dmath::exp(-dt/300)); if (!anywhere && a.g.beasts<=0) a.g.from=-1;
        }
        std::erase_if(germs,[](const Alive& a) { return a.g.from<0; });
        // What the ill have in common is told by those who count, and told on to the next land.
        const auto old=compared; const auto reckon=std::size_t(Skill::Reckon); for (int i=0;i<kLands;++i) { const auto n=std::size_t(i); const auto& s=L(i); bool knows=true; for (std::size_t m=0;m<std::size_t(plague::kMedia);++m) { if (s.words) compared[n][m]+=plague::compares(s.clerks,s.level[reckon])*dt*std::min(died[n][m]/dt/1e-3,1.); knows=knows && compared[n][m]>1.5*plague::kSuspects; }
            for (int e=0;e<int(borders.size());++e) { const auto& b=borders[std::size_t(e)]; if ((b.a!=i && b.b!=i) || !s.words) continue; const auto& q=old[std::size_t(b.a==i ? b.b : b.a)]; const double k=tells(e,s.level[reckon],lives*.35)*dt/(lives*.35); for (std::size_t m=0;m<q.size();++m) if (q[m]>compared[n][m]) compared[n][m]+=(q[m]-compared[n][m])*std::min(k,1.); }
            if (knows && !knew[n]) { knew[n]=true; say({in.year,What::Knows,i}); } }
        std::fill(march.begin(),march.end(),0.);
    }
    // GIVEN(again): of children who die of what is always there, three in four would not have grown up anyway, or others are born in their place.
    static constexpr double kAgain=.25; std::vector<double> march;

    /// Who feeds better by taking from the next land than from his own (Society.h): small companies do it, whether or not anybody rules at home. One who rules both lands does not let them. What ends it is reckoned too:
    ///   emptiness   the nearest camp of the others is as far off as so few people live apart; nobody goes farther than his food lasts, or than the booty is worth.
    ///   walls       who stays at home and loses more than a wall costs builds one.
    ///   peace       is kept while it is worth more in a year than what could be taken in one, for who has broken it can go on every year: the raids of the others and the dealings that would end. But a broken word falls on one of all who could have broken it: the more small ones live within reach, the less a promise is worth.
    ///   guards      are kept while they cost less than what they save, out of the work that food does not need: many with much in hand can hold off a few.
    ///   work        a day away costs what the hands could have done in it: the more is in a hand, the less a few beasts are worth it.
    ///   hunger      whose own land fails him has less to leave behind.
    ///   mothers     those who go do not bear. Of a people who loses them as many children are born as before, and in a generation their places are taken; who loses mothers loses the children too.
    // GIVEN(fairs): they come to deal in food from as far as four days on foot, twice a year for each whom it feeds.
    // GIVEN(shore): who comes over the sea robs, and who goes there lives, within a day's walk of the shore; beasts are left behind. A ship out of sight of land goes on by night, three times as long as they walk in a day.
    // GIVEN(clans): who has neither house nor field walks away from a master who forbids what pays, so he keeps the word of those only whom he knows, and of those whom they know, one from each tent; a tent holds five.
    static constexpr double kTent=5;
    // GIVEN(bearers): of ten who fall in raids one could have borne.
    // GIVEN(stubble): where they sow, half of the grass is left for beasts.
    // GIVEN(spoilt): half of what robbers take is eaten or lost on the way.
    // GIVEN(wall): a hundred square metres of village for each, a wall of three cubic metres for a metre, two and a half dug in a day; it lasts twenty years, and before it one is worth two (on the home ground already half as many again: three to one).
    /// Share of a land to which water can be led that fell on the lands next to it.
    // GIVEN(led): half of what falls above 600 mm runs off, a fifth of that into each land beside, and a tenth of it can be led to fields, which drink 600 mm.
    double led(const Asked& in, int i) const { double km3=0; for (const auto& b:borders) if (b.gap<=0 && (b.a==i || b.b==i)) { const auto j=std::size_t(b.a==i ? b.b : b.a); km3+=.2*.5*std::max(in.lands[j].rain-600,0.)*area[j]; } return std::min(.1*km3/600/std::max(area[std::size_t(i)],1.),.3); }
    template<class Lose> void rob(const Asked& in, std::array<Got,kLands>& out, Row& row, const std::array<strife::Host,kLands>& hosts, double all, const Lose& lose) {
        constexpr double kFair=100, kFairs=2, kKeeps=.5, kBear=.1, kStubble=.5, kWall=2, kShore=20, kSails=3, kWallDays=3/2.5*35.4/20; const auto L=[&](int i) -> const Side& { return in.lands[std::size_t(i)]; };
        if (ages++%20==0) for (std::size_t i=0;i<std::size_t(kLands);++i) { const auto& s=in.lands[i]; const double knows=s.level[std::size_t(Skill::Living)]; soil[i]=lands(s.rain,s.warmC,knows,s.hand,s.river>=0 ? s.river : led(in,int(i))); lives_[i]=society::living(soil[i],who,knows>=1); if (lives_[i].on<1) { auto& g=soil[i]; g.fieldMJ=g.ledMJ; g.leanDays=g.ledLean; g.cold=g.ledCold; } auto w=who; w.eats=lives_[i].eats; const auto b=society::body(w,soil[i]); prey[i]=society::prey(society::land(soil[i],w),b,lives_[i].found,w,soil[i]); camp[i]=lives_[i].found.lives ? lives_[i].found.way.n*society::heads(lives_[i].found.year,b) : 1; clans[i]=lives_[i].found.lives && !lives_[i].found.way.home ? s.people/(b.knows*b.knows*kTent) : 1; }
        const double grows=1-dmath::exp(-in.dt/(lives*.35)); std::array<double,kLands> falls{}; const auto fall=[&](int i, double share) { falls[std::size_t(i)]+=share; };
        const auto arms=[](const strife::Host& h) { return std::max(h.hand,1.)*(1+h.metal); };
        struct Gone { int e, i, j; double takes, needMJ; society::Taking t; }; std::vector<Gone> gone;
        std::fill(watch.begin(),watch.end(),0.); std::fill(raided.begin(),raided.end(),0.);
        for (std::size_t e=0;e<borders.size();++e) if (open[e] && realm[std::size_t(borders[e].a)]!=realm[std::size_t(borders[e].b)]) {
            const bool sea=borders[e].gap>0; struct Robs { society::Taking t; double takes=0, guards=0, deals=0, needMJ=0, nets=0, keeps=0, reach=0, near=0, from=0; }; std::array<Robs,2> two;
            for (int turn=0;turn<2;++turn) {
                const int i=turn ? borders[e].b : borders[e].a, j=turn ? borders[e].a : borders[e].b; const auto a=std::size_t(i), c=std::size_t(j); if (!lives_[a].found.lives || !lives_[c].found.lives || L(i).people<1 || L(j).people<1) continue;
                auto w=who, v=who; w.eats=lives_[a].eats; v.eats=lives_[c].eats; auto b=society::body(w,soil[a]); if (sea) { b.rides=kSails*borders[e].km/std::max(ways[e].days,1e-9); b.loadMJ=ways[e].loadKg*b.needMJ/std::max(foodKg,1e-9); } auto own=lives_[a].found; own.year.eats*=std::clamp(L(i).eats/L(i).people,.1,1.)*std::max(L(i).hand,1.);
                auto p=prey[c]; p.force*=arms(hosts[c])*std::sqrt(std::max(split[a],1.)/std::max(split[c],1.)); p.open=p.force;      // whom one word can call together stands behind every village
                // Who sows keeps beasts too, on what grass is left to so many of them; no wall helps those out there.
                const double near1=std::max(area[c]/1e6*lives_[c].on,1.); if (sea) p.hoofMJ=0; else if (v.eats!=society::Eats::herds && soil[c].herdMJ>0 && lives_[c].found.way.home && L(j).level[std::size_t(Skill::Living)]>=1) p.hoofMJ=b.needMJ*society::kHoofDays*std::min(1.,soil[c].herdMJ*kStubble*society::kReach/b.needMJ/std::max(L(j).people/near1,1e-9));
                const double apart=sea ? borders[e].gap : std::sqrt(camp[c]*near1/L(j).people), fast=std::max(b.kmDay*1.6,b.rides), deals=society::dealing(w,v,b,own,lives_[c].found,apart); auto& q=two[std::size_t(turn)]; q.needMJ=b.needMJ;
                const auto go=[&](const society::Prey& at) { Robs o; o.needMJ=b.needMJ; o.t=society::raids(w,b,own,at,apart,deals,L(j).people/L(i).people,society::forceOf(w,soil[a])*arms(hosts[a]),strife::fighters(hosts[a])/std::max(split[a],1.),sea); const double lasts=std::min(b.loadMJ/b.needMJ,o.t.each*o.t.days/std::max(o.t.own,1e-9)); o.reach=std::max(lasts-1,0.)*fast*.5; if (!o.t.pays || o.reach<apart) return o;
                    const double in_=sea ? kShore : o.reach; o.near=std::min(1.,in_/std::sqrt(near1)); o.from=std::min(1.,in_/std::sqrt(area[a]/1e6)); if (o.t.loot>0) o.takes=std::min({o.t.share*L(i).people*o.from/kKeeps,p.spare*L(j).people*o.near,L(j).eats*.25}); return o; };
                q=go(p); 
                if (q.takes>0 && lives_[c].found.way.home && v.eats!=society::Eats::herds && q.takes/std::max(L(j).people*q.near,1e-9)*365>kWallDays*10/std::sqrt(std::max(camp[c],1.))) { p.force*=kWall; q=go(p); }
                // Guards, as many as are worth it and as their work leaves free: who has more in hand and more people behind him can keep more of them.
                if (q.takes>0) { const double each=strife::fighters(hosts[c])*q.near/(1+pacts[c]), free=L(j).people*q.near*hosts[c].idle*.5; auto best=q; double least=q.takes; for (const double more:{1.,2.,4.,8.}) { if (more*each>free) break; auto g=p; g.force*=1+more; g.open*=1+more; auto o=go(g); o.guards=more*each; const double all_=o.takes+o.guards; if (all_<least) { least=all_; best=o; } } q=best; }
                q.nets=q.takes*kKeeps*(1-std::min(q.t.own/std::max(q.t.each,1e-9),1.)); q.keeps=L(i).people*q.from*deals/b.needMJ+(dealt.roads.empty() ? 0 : dealt.roads[e].gain*.5*q.from/std::max(L(i).hand,1.)); q.deals=deals/b.needMJ;
            }
            // Peace between two who speak for their own: so many others who do not obey them could have done it.
            const auto many=[&](int by, double reach) { const auto n=std::size_t(by); const double round=sea ? kShore*std::sqrt(area[n]/1e6) : 1.57*reach*reach; return std::max(1.,std::min(round*L(by).people/(area[n]/1e6)/std::max(camp[n],1.),round/(area[n]/1e6/std::max({split[n],clans[n],1.})))); };
            const auto holds_=[&](int turn) { const auto &q=two[std::size_t(turn)], &r=two[std::size_t(1-turn)]; if (q.takes<=0) return true; const int by=turn ? borders[e].b : borders[e].a; return r.takes+q.keeps>q.nets*many(by,q.reach); };
            // At peace each brings the other what he has too much of, milk and hides for grain; those near the border have it.
            if (holds_(0) && holds_(1)) { for (int turn=0;turn<2;++turn) { const int i=turn ? borders[e].b : borders[e].a; const double near_=std::min(1.,kFair/std::sqrt(area[std::size_t(i)]/1e6)), gets=L(i).people*near_*std::max(two[std::size_t(turn)].deals,0.); out[std::size_t(i)].food+=gets; row.fed+=gets/std::max(all,1.); walk[e]+=gets*kFairs; } continue; }
            for (int turn=0;turn<2;++turn) { const auto& q=two[std::size_t(turn)]; const int i=turn ? borders[e].b : borders[e].a, j=turn ? borders[e].a : borders[e].b; out[std::size_t(j)].spent+=q.guards/std::max(L(j).people*L(j).idle,1.); out[std::size_t(j)].arms+=q.guards; watch[e]+=q.guards; if (q.takes>1e-6*L(j).people) gone.push_back({int(e),i,j,q.takes,q.needMJ,q.t}); } }
        // Nobody can be robbed twice of the same beast, and nobody is away more than all the time: many robbers share what there is to take, many robbed share the robbers.
        // Whom the same robbers visit, and who are at peace with one another, keep watch together: each needs fewer guards.
        { std::array<int,kLands> now{}; for (const auto& b:borders) { const auto x=std::size_t(&b-borders.data()); if (!open[x] || b.gap>0 || in.year-robbed[x]<20 || in.year-foe[x]<20) continue; bool same=false; for (const auto& g:gone) for (const auto& h:gone) same=same || (g.i==h.i && g.j==b.a && h.j==b.b); if (!same) continue; ++now[std::size_t(b.a)]; ++now[std::size_t(b.b)]; if (in.year-pact[x]>60) say({in.year,What::Allied,b.a,b.b}); pact[x]=in.year; } for (std::size_t i=0;i<std::size_t(kLands);++i) pacts[i]=now[i]; }
        std::array<double,kLands> lost{}, got{}; for (const auto& g:gone) lost[std::size_t(g.j)]+=g.takes; for (auto& g:gone) { const auto c=std::size_t(g.j); g.takes*=std::min(1.,std::max(prey[c].spare*L(g.j).people,1e-9)/lost[c]); got[std::size_t(g.i)]+=g.takes*kKeeps; } for (auto& g:gone) if (got[std::size_t(g.i)]>0) g.takes*=std::min(1.,L(g.i).people*g.t.share/got[std::size_t(g.i)]);
        for (const auto& g:gone) { const int i=g.i, j=g.j; const auto a=std::size_t(i), c=std::size_t(j), e=std::size_t(g.e); const auto& t=g.t; const double takes=g.takes; out[a].food+=takes*kKeeps; out[c].food-=takes; raided[e]+=takes*(1-kKeeps); row.robbed+=takes/std::max(all,1.);
            if (t.ends==strife::Ends::War) { const double went=takes*g.needMJ*365/std::max(t.loot,1e-9); fall(i,std::min(went*society::kFalls*2*(1-t.wins)/L(i).people,.01)*in.dt); fall(j,std::min(went*society::kFalls*2*t.wins/L(j).people,.01)*in.dt); if (in.year-robbed[e]>60) say({in.year,What::Raids,i,j}); robbed[e]=in.year; }
            else { if (in.year-tried[e]>60) say({in.year,What::Gives,j,i}); tried[e]=in.year; } }
        for (int i=0;i<kLands;++i) { const auto n=std::size_t(i); const double back=missing[n]*grows, others=falls[n]*(1-kBear); if (falls[n]>0) lose(i,falls[n]); out[n].dead-=std::min(others,back); missing[n]+=others-back; }
    }
    void contend(const Asked& in, std::array<Got,kLands>& out, Row& row, const std::vector<double>& risk) {
        const double dt=in.dt, watts=in.watts; const auto L=[&](int i) -> const Side& { return in.lands[std::size_t(i)]; }; const auto alive=[&](int i) { return L(i).people*(1-std::min(out[std::size_t(i)].dead,.9)); }; double all=0; for (const auto& s:in.lands) all+=s.people;
        // GIVEN(takes): a quarter of what is left over, and of the food of those who are too many, can be taken by who wins; one who rules takes a tenth.
        // GIVEN(shut): a war shuts a way for five years.
        constexpr double kTakes=.25, kTax=.1, kShut=5; std::array<strife::Host,kLands> hosts; std::array<double,kLands> force{}, fight{}; const auto lose=[&](int i, double share) { const auto n=std::size_t(i); out[n].dead+=share; out[n].fell+=share; row.fought+=share/dt*L(i).people/std::max(all,1.); if (met) met->fought+=share*L(i).people; };
        for (int i=0;i<kLands;++i) { const auto n=std::size_t(i); const auto& s=L(i); auto side=s; side.people=alive(i);
            // Into how many a land falls that do not obey one another.
            const double kmDay=barter::kOwnKmDay*pow(std::max(s.hand,1.),.4)*(s.level[std::size_t(Skill::Fine)]>=2 ? 1.5 : 1), far=std::max(strife::rules(kmDay,s.words)*std::clamp(s.idle/.25,.05,1.),kmDay), wants=std::max(area[n]/1e6/(3.1416*far*far),1.); split[n]=split[n]>1e2 ? wants : split[n]+(wants-split[n])*(1-dmath::exp(-dt/60)); hosts[n]=host(side,i,watts); fight[n]=strife::fighters(hosts[n]); force[n]=strife::strength(hosts[n]);
            // Within a land: many small ones, so a share of them fight.
            const double short_=std::max(s.people-s.eats-out[n].food,0.), prize=kTakes*(freeOf(side)+short_)*patience, burn=strife::burns(hosts[n],1,side.people), cost=2*(fight[n]*s.hand*(1+strife::kDies*patience)+burn*side.people*s.hand*3)+dealt.deals[n].gain*.5; const double part=split[n]>1.05 ? strife::often(prize,cost,strife::kBlind*.8)*std::min(split[n]-1,1.) : 0; out[n].spent+=part*fight[n]/std::max(side.people*s.idle,1.)*.5; out[n].arms+=(.1+part)*fight[n]; lose(i,part*dt*(fight[n]*strife::kDies/std::max(s.people,1.)+burn*.1)); out[n].food-=part*burn*s.eats; row.wars+=part/kLands; }
        if (lands) rob(in,out,row,hosts,all,lose);
        // Between lands and realms.
        const auto R=[&](int i) { return realm[std::size_t(i)]; }; const auto sum=[&](int r, int where, int but=-1) { double v=0; for (int m=0;m<kLands;++m) if (R(m)==r && m!=but) v+=force[std::size_t(m)]*holds[std::size_t(m)][std::size_t(where)]; return v; };
        const auto word=[&](int i) { return strife::kRuleDays*(L(i).words ? 3 : 1); }; const auto sure=[](double x) { return 1/(1+dmath::exp(-x)); };
        const auto scatter=[&](int r) { for (int m=0;m<kLands;++m) if (R(m)==r && m!=r) realm[std::size_t(m)]=m; };
        for (int e=0;e<int(borders.size());++e) { const auto x=std::size_t(e); const auto& b=borders[x]; for (auto& g:guess[x]) { const double keep=dmath::exp(-dt/20); g=g*keep+std::sqrt(1-keep*keep)*luck.bell(); } if (!open[x] || R(b.a)==R(b.b) || in.year-foe[x]<10) continue;
            int i=b.a, j=b.b; double si=sum(R(i),j), sj=sum(R(j),i); if (si/std::max(sum(R(j),j),1e-9)<sj/std::max(sum(R(i),i),1e-9)) { std::swap(i,j); std::swap(si,sj); } const auto a=std::size_t(i), c=std::size_t(j); if (split[a]>3) continue;      // those who do not obey one another at home do not go out together
            const double against=sum(R(j),j), odds=ln(std::max(si,1e-9)/std::max(strife::kHome*against,1e-9)), there=holds[a][c]; if (there<.02) continue; const auto &p=L(i), &q=L(j); const double short_=std::max(p.people-p.eats-out[a].food,0.);
            const double prize=(kTakes*freeOf(q)+std::min(short_,kTakes*q.people))*patience, burnB=strife::burns(hosts[a],there,q.people), burnA=strife::burns(hosts[c],there,p.people)*.3, lost=dealt.roads[x].gain*kShut, sent=std::min(fight[a],2*fight[c]); const strife::Quarrel k{prize,sent*p.hand*(1+strife::kDies*patience)+burnA*p.people*p.hand*3+lost,fight[c]*q.hand*(1+strife::kDies*patience)+burnB*q.people*q.hand*3+lost,0,0};
            const double blind=strife::kBlind*(1-.4*(1-dmath::exp(-goers(e)/(1e-3*std::min(p.people,q.people)+1))))*(in.year-foe[x]<40 ? .4 : 1); auto k2=k; k2.thinksA=sure(odds+blind*guess[x][0]); k2.thinksB=sure(odds+blind*guess[x][1]); const auto v=strife::judge(k2);
            if (v.ends==strife::Ends::Gives) { const double pays=std::min(v.gives*kTakes,kTax)*freeOf(q); out[a].towns+=pays*.5/p.hand; out[c].towns-=pays*.5/q.hand; out[a].spent-=pays/std::max(freeOf(p),1.); out[c].spent+=pays/std::max(freeOf(q),1.); if (in.year-tried[x]>60) say({in.year,What::Gives,j,i}); tried[x]=in.year; }
            if (v.ends==strife::Ends::War) { const bool won=luck.unit()<sure(odds); const double da=sent*strife::kDies/std::max(p.people,1.)+burnA*.1, dc=fight[c]*strife::kDies/std::max(q.people,1.)+burnB*.2; lose(i,da); lose(j,dc); out[a].food-=burnA*p.eats*.5; out[c].food-=burnB*q.eats*.5; out[a].burnt=std::max(out[a].burnt,burnA); out[c].burnt=std::max(out[c].burnt,std::min(burnB*1.5,.9)); out[a].spent+=sent/std::max(p.people*p.idle,1.); out[c].spent+=fight[c]/std::max(q.people*q.idle,1.); out[a].arms+=sent; out[c].arms+=fight[c]; march[x]+=sent*2/dt; foe[x]=in.year; row.wars+=2./kLands; say({in.year,What::War,i,j,-1,0,da,dc});
                if (won) { const double take=kTakes*freeOf(q); out[a].spent-=take/std::max(freeOf(p),1.); out[c].spent+=kTakes; if (days[std::size_t(R(i))][c]<=word(R(i))) { if (R(j)==j) scatter(j); realm[c]=R(i); tied[c]=in.year; say({in.year,What::Taken,j,i}); } } }
            else if (days[std::size_t(R(i))][c]<=word(R(i)) && split[a]<1.5 && split[c]<1.5) {      // join: guards and dangers of the border saved, against rule at such a distance
                const double far=days[std::size_t(R(i))][c]/word(R(i)), saves=(lands ? .1*std::min(fight[a]*p.hand,fight[c]*q.hand)+watch[x]*std::max(p.hand,q.hand)+raided[x]+dealt.roads[x].gain*(1-1/risk[x]) : .2*std::min(fight[a]*p.hand,fight[c]*q.hand)+dealt.roads[x].gain*.3)+(v.ends==strife::Ends::Gives ? kTax*freeOf(q)*.5 : 0), rule=.04*(freeOf(p)+freeOf(q))*far; if (saves>rule && R(j)==j && members(j)==1 && in.year-tied[c]>40 && sum(R(i),j)>force[c]) { realm[c]=R(i); tied[c]=in.year; say({in.year,What::Joined,i,j}); } } }
        // Those who are ruled weigh it too.
        for (int i=0;i<kLands;++i) { const int r=R(i); if (r==i) { continue; } const auto n=std::size_t(i); const auto& s=L(i); const double tax=kTax*freeOf(s); out[n].spent+=kTax*.5; out[n].towns-=tax*.25/s.hand; out[std::size_t(r)].towns+=tax*.25/L(r).hand; out[std::size_t(r)].spent-=tax*.25/std::max(freeOf(L(r)),1.);
            const double far=days[std::size_t(r)][n]/word(r), mine=force[n], theirs=sum(r,i,i), guarded=.2*fight[n]*s.hand+.3*inside(i); const strife::Quarrel k{std::max(tax*std::max(far,.3)-guarded,0.)*patience,fight[n]*s.hand*(1+strife::kDies*patience)*.3,fight[n]*s.hand*(1+strife::kDies*patience)*.3,sure(ln(std::max(mine,1e-9)/std::max(theirs,1e-9))+strife::kBlind*.6*luck.bell()*std::sqrt(dt/20)),sure(ln(std::max(mine,1e-9)/std::max(theirs,1e-9)))}; const auto v=strife::judge(k);
            if (far>1.5 || (v.ends==strife::Ends::Gives && in.year-tied[n]>=20)) { realm[n]=i; tied[n]=in.year; say({in.year,What::Parted,i,r}); } else if (v.ends==strife::Ends::War && in.year-tied[n]>=20) { const double d=fight[n]*strife::kDies/std::max(s.people,1.)*1.5, dr=fight[n]*strife::kDies/std::max(L(r).people,1.); lose(i,d); lose(r,dr); row.wars+=2./kLands; say({in.year,What::War,i,r,-1,0,d,dr}); tied[n]=in.year; if (luck.unit()<k.thinksB) { realm[n]=i; say({in.year,What::Parted,i,r}); } } }
    }
    /// Work a year that dealing saves on the borders within its realm: they would be dearer if it left.
    double inside(int i) const { double v=0; for (int e=0;e<int(borders.size());++e) { const auto& b=borders[std::size_t(e)]; if ((b.a==i || b.b==i) && realm[std::size_t(b.a)]==realm[std::size_t(b.b)]) v+=dealt.roads[std::size_t(e)].gain*.5; } return v; }
    int members(int r) const { int n=0; for (int v:realm) n+=v==r; return n; }
};
} // namespace aiverse::genesis::among
