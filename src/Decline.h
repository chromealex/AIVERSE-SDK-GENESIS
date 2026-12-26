#pragma once
// GENESIS, what the years take from a people: its soil, its woods, its climate, its harvests, its towns, and with them what it knew.
//
// No fall is written down here and none has a date. The dry land is looked at in kLands parts, each with its own rain, warmth, slope, soil, woods and people. What happens there follows:
//   soil     rain carries off bare ground faster than rock turns to soil; how fast, by slope and rain. Fields that are cropped each year tire; dung, rest and later force give it back.
//   salt     water led to dry fields leaves its salt behind.
//   woods    hearths and fields eat them, they grow back in a lifetime. Where wood is short dung is burnt and does not reach the field, less rain comes back, and bare slopes wash off.
//   climate  what is burnt out of the ground warms the planet; crops are used to the climate they grew in.
//   harvest  every year has its weather, the drier the land the wilder. Stores and what can be carried in from elsewhere make up for some of it, for the rest they go hungry.
//   towns    live on what fields give beyond the mouths of those who till them. That rest is thin, so a small loss of harvest is a great loss of town.
//   lore     so few of a town left, its crafts end with their keepers (Lore.h); worse craft feeds fewer. Neighbours who still know bring it back, or marks, if someone can read them.
// They do mend their land: when the loss can be told from bad weather over as many years as they remember, and mending pays within their patience. Marks make memory longer, so who writes sees sooner.
//
//   decline::Tale tale; const auto s=choice::live(decline::with(home,seed,&tale));      // tale: towns that fell and why, first marks, what was forgotten; without `tale` only the story changes
//
// The weather of a year is drawn from the seed: the same planet has the same years on every machine. Rates are those measured on the Earth, right to a factor of two or three (docs/lore.md).
// Plagues, trade and war between the lands: Among.h, when asked for. No engine, no renderer, no files.
#include "Among.h"
#include "Larder.h"
#include "Choice.h"
#include "Daily.h"
#include "Lore.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace aiverse::genesis::decline {
using nation::Said; using weigh::Skill; using weigh::kSkills;
// GIVEN(rates): how fast rock turns to soil and rain carries it off, how fields tire and rest, three degrees for twice the carbon: measured on the Earth, to come out of the climate and rock of each planet.
// GIVEN(lands): twenty-four lands drawn round the means of the planet; to come out of its map (Nation.h).
inline constexpr double kUsual=1.5;    // food for so many times those who are there is the usual state of a land that grows slowly; where a fall has left more than that, more children live
inline constexpr double kYields=.75;    // how much of a lost harvest is missed where hands are free for other work: the rest they make up by working longer and eating less
// GIVEN(anew): how much of the growth of plenty a land has that war or illness has emptied: Europe after 1350.
inline constexpr double kAnew=.5;
inline constexpr double kGreat=5000;   // from how many on a town is told of; it changes nothing in the reckoning
inline constexpr int kLands=chart::kLands;        // how finely the dry land is looked at; not a number of peoples

/// What a harvest, and so a town, can lose by.
enum class Why : std::uint8_t { Soil, Tired, Salt, Heat, Rain, Weather, Crowd, Lore, War, Ill }; inline constexpr int kWhys=10, kFields=8;      // the first kFields are of the field
inline constexpr std::array<Said,kWhys> kWhySaid{{{"почву смыло","the soil was washed off"},{"земля истощилась","the fields were tired"},{"поля засолились","salt in the fields"},{"климат стал чужим","the climate went out from under the crops"},{"без леса стало суше","drier without its woods"},{"череда плохих лет","a run of bad years"},{"людей больше, чем кормит земля","more people than the land feeds"},{"забыли ремёсла","crafts were forgotten"},{"война","a war"},{"болезнь","an illness"}}};
enum class What : std::uint8_t { Town, Fell, Again, Marks, Words, Pressed, Unread, Lost, Sheet }; inline constexpr int kWhats=9;
inline constexpr std::array<Said,kWhats> kWhatSaid{{{"первый большой город","a first great town"},{"город опустел","a town was left"},{"город вырос снова","the town grew again"},{"ведут счёт знаками","keep count by marks"},{"записывают речь и знания","set down speech and what they know"},{"режут знак один раз и печатают много","cut a mark once and press it many times"},{"читать знаки больше некому","nobody left to read the marks"},{"забыли часть умения","part of a skill was forgotten"},{"пишут на другом веществе","write on another stuff"}}};
struct Event { double year=0; What what=What::Town; int land=0; Why why=Why::Soil; double people=0; int stuff=-1, skill=-1; double levels=0; Why worn=Why::Soil; };     // people: of the town, at its greatest when it fell; stuff: of the marks; levels: how much was forgotten; land -1: on the whole planet; why: what took the most of the harvest in the year of the fall; worn: the same without the weather and the crowd, what had made the land weak before
struct Row { double year=0, people=0, bounty=1, soilM=0, woods=0, warmK=0, hungry=0, written=0, towns=0; std::array<double,kWhys> takes{}; };         // means over the people; hungry: share of them; written: share of what is known that is in marks and can be read; towns: great ones standing; takes: share of the harvest left by each Why alone
struct Tale { std::vector<Event> events; std::vector<Row> rows; double hunger=0; among::Met met; };      // hunger: all who died of it; met: what the lands did to one another

/// To ask what would have been: in `year` only a share `left` of all is alive, whatever the cause; mute: they never make marks.
struct Trial { double year=1e9, left=1; bool mute=false, raids=true; };      // raids: where lands meet some live by robbing their neighbours, others deal in food and keep watch together (Among.h); how often that comes out as it was on the Earth: tests/Raids.cpp
struct Land {
    double rain=900, warm=15, slope=.06, weight=0, wet=1, dry=0, trees0=0;        // as it is by nature
    double flat=.4, keeps=0, soil=1, soil0=1, good=1, salt=0, trees=0, used=0, care=0;              // flat: share of the fields on valley floors, which gain what the slopes lose; soil: metres on the slopes; keeps: what is carried off under its own cover, as much as is made; good: what cropping has left in it, 0..1
    double gone=0, ruin=0, sick=0; double people=0, luck=0, slow=0, store=0, urban=0, town=0, peak=0; bool great=false, was=false;
    std::array<double,kSkills> head{}, wrote{}; double reads=0; bool marks=false, words=false; int sheet=-1; double since=1e9; std::array<double,kSkills> knew{};      // head: level that lives in heads; wrote: level that stands in marks; reads: share of the clerks they would need who can read; ruin, sick: what war burnt and illness took in the last generation; gone: share who died in war or illness and are not made good; since: the year their words go back to; knew: the most they knew before they forgot
};

namespace detail {
using choice::detail::exp; using choice::detail::pow;
inline double ramp(double a, double b, double v) { return nation::Ground::ramp(a,b,v); }
struct Luck { std::uint64_t s; double unit() { s+=0x9e3779b97f4a7c15ull; std::uint64_t z=s; z=(z^(z>>30))*0xbf58476d1ce4e5b9ull; z=(z^(z>>27))*0x94d049bb133111ebull; return double((z^(z>>31))>>11)*0x1p-53; } double bell() { double v=-6; for (int i=0;i<12;++i) v+=unit(); return v; } };
inline double rooted(double m) { return 1-exp(-m/.3); }         // roots want some thirty centimetres
/// Soil a year, m. Rock turns to soil the faster the thinner its cover; Heimsath and Montgomery (2007) for the rates.
inline double makes(const Land& l) { return 1.2e-4*exp((l.warm-15)/15)*std::sqrt(std::max(l.rain,20.)/900)*exp(-l.soil/.5); }
inline double washes(const Land& l, double bare) { return 1.2e-3*(l.rain/900)*(l.slope/.06)*bare; }       // the weight of the planet drops out: what pulls the water also holds the grain
}

struct Life {
    nation::Ground ground; double landM2=0, area=0, grown=16, patience=23, lives=70, sea=.5; std::array<Land,kLands> lands{}; detail::Luck luck{1}; double carbon=0, base=1, warm=0, used=0; bool begun=false; Tale* tale=nullptr; Trial trial{}; std::array<double,kSkills> top{}, told{}; std::optional<among::Lands> among; double pace=0; struct Near { int a, b; }; std::vector<Near> near; std::array<double,kLands> parts{};      // near: who are neighbours, in the order of the borders of Among.h; parts: into how many of its size the land would go

    Life(const choice::Home& home, std::uint64_t seed, Tale* t, bool meet=false, const chart::Map* map=nullptr) : ground(home.ground), tale(t), pace(home.pace) {
        if (meet) among.emplace(home,seed,t ? &t->met : nullptr,map);
        parts.fill(kLands); if (map) { for (const auto& b:map->borders) near.push_back({b.a,b.b}); } else for (int i=0;i<kLands;++i) for (int d:{1,3}) near.push_back({i,(i+d)%kLands});
        const auto& g=ground; area=4*starswarm::kPi*g.radius*g.radius; landM2=area*home.land; grown=home.folk.grown; patience=home.folk.patience; lives=home.folk.lives; sea=g.sea; luck.s=seed^0x6c6f7265ull;
        base=28/std::max(g.gravityG*9.80665,.1)*area*12/44;      // carbon in the air: as much of it over a square metre as here before engines, for want of a better number
        double sum=0; if (map) { double all=0; for (const auto& p:map->lands) all+=p.km2; landM2=all*1e6; for (int i=0;i<kLands;++i) { auto& l=lands[std::size_t(i)]; const auto& p=map->lands[std::size_t(i)]; parts[std::size_t(i)]=all/p.km2; l.rain=p.rain; l.warm=p.warm; l.slope=p.slope; l.flat=p.flat; l.wet=p.wet; l.dry=p.dry; l.trees=l.trees0=p.trees; l.weight=p.gives; } }
        else for (auto& l:lands) { l.rain=g.rainMm*detail::exp(.5*luck.bell()-.125); l.warm=g.warmC+7*luck.bell(); l.slope=.06/std::max(g.gravityG,.1)*detail::exp(.7*luck.bell()-.245);
            l.flat=detail::exp(-l.slope/.06); l.wet=detail::ramp(150,700,l.rain); l.dry=detail::ramp(800,300,l.rain); l.trees=l.trees0=g.trees*std::min(1.5*l.wet,1.); l.weight=l.wet*detail::ramp(-8,8,l.warm)*(1-detail::ramp(.12,.4,l.slope)*.7); }
        for (auto& l:lands) { sum+=l.weight; for (int i=0;i<400;++i) l.soil=std::clamp(l.soil+500*(detail::makes(l)-detail::washes(l,.03)),.15,3.); l.soil0=l.soil; l.keeps=detail::makes(l); }
        for (auto& l:lands) l.weight=sum>0 ? l.weight/sum : 1./kLands;
    }
    void say(Event e) { if (tale) tale->events.push_back(e); }

    choice::Fate step(const choice::Strain& in) {
        using namespace detail; const double dt=in.dt, gen=grown*1.5; const auto& g=ground; const std::size_t living=std::size_t(Skill::Living), fine=std::size_t(Skill::Fine), reckon=std::size_t(Skill::Reckon);
        if (!begun) { begun=true; for (auto& l:lands) { l.people=in.people*l.weight; l.head=in.level; } top=told=in.level; }
        // Somebody may have left for good, or come: that is told from outside.
        { double all=0; for (const auto& l:lands) all+=l.people; const double k=in.people/std::max(all,1e-9); for (auto& l:lands) l.people*=k*(in.year<=trial.year && trial.year<in.year+dt ? trial.left : 1); }
        const double q=std::clamp(in.met/std::max(in.people,1.),0.,1.), carry=ramp(3,30,in.hand), idle=std::max(1-.9/std::max(in.hand,.9),.02);      // q: share of all whose work reaches one another; carry: how far a harvest can be brought from elsewhere
        // Fire. A hearth takes three hundred watts; wood is the dearer the farther the woods are, what is dug the cheaper the more a hand does.
        const bool fire=g.lights && g.tame && g.fuel>.1; const double engines=(in.drawn[0]+in.drawn[5])/.3; double hearths=0, coalW=0;
        { double c=(carbon/base); const double heat=3*dmath::log(1+std::max(c,0.))/dmath::log(2.), want=in.up ? std::min(heat,.5) : heat; warm+=(want-warm)*(1-exp(-dt/30)); }      // three degrees for twice the carbon, thirty years late; who has left the planet can hang a shade
        double gives=0, wants=0, eaten=0, hungry=0; std::array<double,kLands> harvest{}, spare{}; std::array<std::array<double,kWhys>,kLands> part{};
        for (int i=0;i<kLands;++i) { auto& l=lands[std::size_t(i)]; const double share=in.feeds*l.weight, land=landM2/parts[std::size_t(i)]; l.used=std::clamp(l.people/std::max(share,1.),0.,1.)*in.tilled*pow(.03,1-std::min(l.head[living]/4,1.));      // who only plants moves on and lets the field rest for a generation; who breeds the best kinds crops it every year
            // Woods.
            const double cleared=std::clamp(in.feeds*l.weight/std::max(land*.35*.03/110,1.),0.,1.)*.5+.5*l.used*ramp(0,2,l.head[living]), most=l.trees0*(1-.7*cleared*ramp(0,1,l.head[living])); double shortW=0;
            if (fire && l.trees0>.01) { const double need=l.people*300+engines*l.people/std::max(in.people,1.), pw=1/std::max(l.trees/l.trees0,.02), pc=g.coal ? 10/std::max(in.hand,.5) : 1e9, coal=pow(pw,4)/(pow(pw,4)+pow(pc,4)), wood=need*(1-coal), can=.17*land*l.trees; coalW+=need*coal; hearths+=need;
                l.trees=std::max(l.trees-std::max(wood-can,0.)*3.156e7*dt/(3.6e8*land),.01*l.trees0); shortW=std::clamp((wood-can)/std::max(need,1.),0.,1.); }      // a square metre of old wood holds twenty kilograms
            l.trees+=(most-l.trees)*(1-exp(-dt/70)); const double bareWood=l.trees0>.01 ? 1-l.trees/l.trees0 : 0;
            // Soil. Mending: worth it when the harvest it saves within their patience is more than the tenth of their work it takes; seen, when the loss stands out of the weather over the years they remember.
            const double cv=std::clamp(daily::varies(std::max(l.rain,1.),l.warm+warm),.05,.8), memory=std::max(lives*.7,l.reads>.1 && l.since<1e8 ? in.year-l.since : 0.), loss=std::max(washes(l,l.used)*(1-.9*l.care)+l.keeps-makes(l),0.), slopeY=(1-l.flat)*exp(-l.soil/.3)/.3/rooted(l.soil0), seen=loss*slopeY*memory+(1-l.good)*.5+l.salt; const bool sees=seen>2*cv/std::sqrt(memory), worth=(loss*patience*slopeY*.5+(1-l.good)*.3+l.salt)*in.hand>.1;
            l.care+=((sees && worth ? 1 : .15*std::min(l.head[living]/4,1.))-l.care)*(1-exp(-dt/gen));
            l.soil=std::clamp(l.soil+dt*(makes(l)-l.keeps-washes(l,l.used*(1-.9*l.care)+.1*bareWood*l.trees0)),.02,3.);
            const double fed=ramp(3,7,l.head[reckon])*ramp(100,600,in.watts), back=std::min(1.,.012*(1-l.used)+.025*l.care*(1-shortW)*std::min(l.head[living]/3,1.)+.1*fed); l.good=std::clamp(l.good+dt*(-l.used*(l.good-.35)/45+(1-l.good)*back),.2,1.);
            const double led=std::min(in.watered*l.dry*2,1.); l.salt=std::clamp(l.salt+dt*(led*(1-l.salt)*(1-.8*l.care)/200-l.salt*(.002+.01*l.wet)),0.,1.);
            // Weather of these years, less wild over a whole land than over one field, and a slower swing over centuries.
            l.luck=.3*l.luck+cv/std::sqrt(dt)*.7*luck.bell(); l.slow+=-l.slow*dt/250+.35*cv*std::sqrt(2*dt/250)*luck.bell(); const double sway=std::clamp(1+l.luck+l.slow,.3,1.5);
            const double rain=l.rain*(1-.15*std::clamp(bareWood,0.,1.)*l.trees0), crop=ramp(-8,8,l.warm+warm)/std::max(ramp(-8,8,l.warm),.05);
            auto& p=part[std::size_t(i)]; const auto ln=[](double v) { return dmath::log(std::max(v,1e-3)); };
            p[0]=ln(l.flat+(1-l.flat)*rooted(l.soil)/rooted(l.soil0)); p[1]=ln(l.good); p[2]=ln(1-.8*l.salt); p[3]=ln(std::min(crop,1.5)*exp(-.06*std::fabs(warm-adapted))); p[4]=ln(std::max(ramp(150,700,rain),.02)/std::max(l.wet,.02)); p[5]=ln(sway);
            const double behind=std::max(in.level[living]-l.head[living],0.)+.5*std::max(in.level[fine]-l.head[fine],0.); p[7]=behind*ln(.85);
            double y=0; for (int k=0;k<kFields;++k) if (k!=int(Why::Crowd) && k!=int(Why::Weather)) y+=p[std::size_t(k)]; const double even=share*exp(y); harvest[std::size_t(i)]=even*sway; gives+=even;
            // Stores even out some of it: a month's food with bare hands, more with every doubling of what a hand does.
            const double hold=std::min(.08+.08*std::max(dmath::log(std::max(in.hand,1.))/dmath::log(2.),0.),.6)*even; const double over=harvest[std::size_t(i)]-l.people; if (over>0) { const double put=std::min(over*.3,hold-l.store); if (put>0) l.store+=put; } else { const double take=std::min(-over,std::max(l.store,0.)/dt*2); l.store-=take*dt/2; harvest[std::size_t(i)]+=take; }
            spare[std::size_t(i)]=harvest[std::size_t(i)]-l.people; if (spare[std::size_t(i)]>0) eaten+=spare[std::size_t(i)]; else wants-=spare[std::size_t(i)]; }
        adapted+=(warm-adapted)*(1-exp(-dt/100)); used=hearths;
        carbon+=dt*coalW*3.156e7*2.6e-8*.55-carbon*dt/300*std::min(sea/.7,1.);
        // What the lands do to one another. Who meets nobody shares his food with all, as if there were one road.
        std::array<among::Got,kLands> got{}; if (among) { among::Asked a; a.year=in.year; a.dt=dt; a.watts=in.watts; a.herded=in.herded; a.watered=in.watered; a.kg=in.kg; for (int i=0;i<kLands;++i) { const auto& l=lands[std::size_t(i)]; auto& s=a.lands[std::size_t(i)]; s.people=l.people; s.eats=harvest[std::size_t(i)]; s.hand=1+(in.hand-1)*pow(.8,std::max(in.level[fine]-l.head[fine],0.)); s.idle=std::max(1-.9/std::max(s.hand,.9),.02); s.warmC=l.warm+warm; s.rain=l.rain; s.wet=l.wet; s.trees=l.trees; s.urban=std::min(l.urban,l.people); s.town=l.town; s.words=l.words; s.clerks=s.urban*lore::kClerks*l.reads; s.level=l.head; } got=among->step(a); for (int i=0;i<kLands;++i) harvest[std::size_t(i)]=std::max(harvest[std::size_t(i)]+got[std::size_t(i)].food,.05*harvest[std::size_t(i)]); }
        // What can be carried from full lands to hungry ones.
        const double help=wants>0 && !among ? std::min(1.,eaten/wants)*carry : 0; double all=0, townsNow=0, writtenNow=0, dead=0; std::array<double,kLands> next{};
        for (int i=0;i<kLands;++i) { auto& l=lands[std::size_t(i)]; double food=harvest[std::size_t(i)]; if (food<l.people) food+=(l.people-food)*help; const double full=food/std::max(l.people,1e-9); part[std::size_t(i)][int(Why::Crowd)]=.35*dmath::log(std::clamp(full,.2,1.6));
            double r; if (full>=1) r=in.grows*(1-1/full)+.3*in.room*pow(std::max(1-kUsual/full,0.),2); else { r=-.12*pow(1-full,1.3); hungry+=l.people; dead+=l.people*-r*dt; }
            next[std::size_t(i)]=std::max(l.people*exp(std::clamp(r,-.08,.05)*dt)*(1-got[std::size_t(i)].dead),1e-6);
            // Fields whose owners died are free: the young marry sooner and more children live, until those who are gone are made good or nobody remembers that there was room.
            if (among) { const double back=std::min(l.gone,kAnew*in.room*dt)*ramp(1,1.15,full); next[std::size_t(i)]*=1+back; l.gone=(l.gone-back)*exp(-dt/lives)+got[std::size_t(i)].dead/(1-got[std::size_t(i)].dead); } }
        // They go where there is more to eat, to the lands on either side.
        { auto to=next; const double go=std::min(.0015*(1+4*carry)*dt,.2); for (std::size_t e=0;e<near.size();++e) { const auto [i,j]=near[e]; if (among && !among->open[e]) continue; const double fi=harvest[std::size_t(i)]/next[std::size_t(i)], fj=harvest[std::size_t(j)]/next[std::size_t(j)]; const int a=fi<fj ? i : j, b=fi<fj ? j : i; const double lo=std::min(fi,fj), hi=std::max(fi,fj), m=std::min(next[std::size_t(a)],next[std::size_t(b)]+harvest[std::size_t(b)]*.1)*go*std::min((hi-lo)/std::max(hi,1e-9),1.); to[std::size_t(a)]-=m; to[std::size_t(b)]+=m; } next=to; }
        for (int i=0;i<kLands;++i) { lands[std::size_t(i)].people=std::max(next[std::size_t(i)],1e-6); all+=lands[std::size_t(i)].people; }

        // Towns and lore.
        choice::Fate out; out.people=all; out.bounty=gives/std::max(in.feeds,1.); std::array<double,kSkills> best{}; const auto old=lands; double reach=.1+.9*carry;
        for (int i=0;i<kLands;++i) { auto& l=lands[std::size_t(i)]; auto& p=part[std::size_t(i)]; { const auto& q=got[std::size_t(i)]; const double keep=exp(-dt/25); l.ruin=l.ruin*keep+std::max(-dmath::log(1-q.burnt)-dmath::log(1-q.fell),0.); l.sick=l.sick*keep-dmath::log(1-(q.dead-q.fell)); p[int(Why::War)]=-l.ruin; p[int(Why::Ill)]=-l.sick; } double y=0; for (int k=0;k<kFields;++k) y+=p[std::size_t(k)];
            // One hand's harvest against what he eats: on tired or crowded land the rest melts first.
            const double behind=std::max(in.level[fine]-l.head[fine],0.), hand=(1+(in.hand-1)*pow(.8,behind))*exp(kYields*y), rest=std::max(1-.9/std::max(hand,.9),0.), fed_=std::clamp(l.people*rest*in.tilled+got[std::size_t(i)].towns,0.,l.people*std::max(rest*in.tilled,.9*std::min(rest*2,1.))); l.urban=(l.urban+(fed_-l.urban)*(1-exp(-dt/30)))*(1-got[std::size_t(i)].burnt); const double urban=l.urban, town=urban/(std::max(dmath::log(std::max(urban/1000,1.)),0.)+1);
            l.town=town; const double line=kGreat;
            if (!l.great && l.town>line*1.3 && l.town>(l.was ? l.peak*.5 : 0)) { l.great=true; say({in.year,l.was ? What::Again : What::Town,i,Why::Soil,l.town}); l.was=true; l.peak=0; }
            if (l.great) { l.peak=std::max(l.peak,l.town); if (l.town<l.peak*.3 || l.town<line*.4) { l.great=false; const auto takes=[&](int k) { return p[std::size_t(k)]-(k==int(Why::Crowd) ? .35*dmath::log(kUsual) : 0); }; int k=0, slow_=-1; for (int n=0;n<(among ? kWhys : kFields);++n) { if (takes(n)<takes(k)) k=n; if (n!=int(Why::Weather) && n!=int(Why::Crowd) && (slow_<0 || takes(n)<takes(slow_))) slow_=n; } say({in.year,What::Fell,i,Why(k),l.peak,-1,-1,0,Why(slow_)}); } } townsNow+=l.great;
            // How far so many can ply all crafts here: those within reach, and only those whom the land sets free for it.
            const double dens=l.people*parts[std::size_t(i)]/std::max(all,1.), met=std::max(in.met*((1-q)*dens+q),std::min(l.people,800.)), holds=std::max(lore::log4(met/100*std::clamp(rest/idle,.02,1.5)),0.);
            // Marks.
            lore::Desk desk; desk.kg=in.kg; desk.wet=l.wet; desk.warmC=l.warm; desk.fine=l.head[fine]; desk.patience=patience; const double high=*std::max_element(l.head.begin(),l.head.end()); desk.copies=urban*.05*l.reads/pow(4,std::min(high,holds)); const auto m=lore::marks(desk); const double clerks=urban*lore::kClerks, able=!trial.mute && lore::saves(l.town,m,patience)>(l.marks ? 0 : .5) ? 1 : 0;
            l.reads+=(able-l.reads)*(1-exp(-dt/gen)); if (!l.marks && l.reads>.5) { l.marks=true; say({in.year,What::Marks,i,Why::Soil,l.town,m.stuff}); } if (l.marks && l.reads<.05) { l.marks=false; }
            // To set down speech is a craft like any other: it lives where there are enough clerks to hand it on.
            if (!l.words && l.marks && clerks*l.reads>lore::kPly) { l.words=true; l.since=in.year; say({in.year,What::Words,i,Why::Soil,l.town,m.stuff}); } if (l.words && clerks*l.reads<lore::kRoof) { l.words=false; l.since=1e9; say({in.year,What::Unread,i,Why::Soil,l.town,m.stuff}); }
            if (l.words && m.stuff!=l.sheet) { if (l.sheet>=0) say({in.year,What::Sheet,i,Why::Soil,l.town,m.stuff}); l.sheet=m.stuff; }
            if (m.pressed && l.words && !pressed) { pressed=true; say({in.year,What::Pressed,i,Why::Soil,l.town,m.stuff}); }
            const double keep=l.words ? l.reads*lore::kept(high,clerks*l.reads,m) : 0; double w=0, some=0;
            for (std::size_t s=0;s<std::size_t(kSkills);++s) { double& h=l.head[s]; const double was=h; const bool leads=was>=top[s]-1e-9;
                if (leads && in.level[s]>top[s]) h+=in.level[s]-top[s];      // what is new is found by those who already know the most
                if (among && (s==fine || s==std::size_t(Skill::Heat)) && h<6) h+=got[std::size_t(i)].arms*dt*.556*pace*3/(2500*pow(4,h)*1.386);      // arms are practice of the same crafts, no more and no less than other work (Choice.h)
                h-=lore::fades(h,holds,dt,gen);
                // Learnt again from those next to them, or out of old marks.
                double from=0, near_=0; for (std::size_t e=0;e<near.size();++e) { if (near[e].a!=i && near[e].b!=i) continue; const int j=near[e].a==i ? near[e].b : near[e].a; const double has=old[std::size_t(j)].head[s]; if (among) { if (has>h && holds>h) near_=std::max(near_,std::min({has-h,holds-h,(.05*bool(among->open[e])+.95*among->tells(int(e),h,gen))*dt/gen})); } else from=std::max(from,has); } if (from>h && holds>h) h+=std::min({from-h,holds-h,reach*dt/gen}); h+=near_;
                if (l.wrote[s]>h && holds>h && l.words) { h+=std::min({l.wrote[s]-h,holds-h,l.reads*dt/gen}); }
                l.wrote[s]*=exp(-dt/std::max(m.lasts,1.)*(1-keep)); l.wrote[s]+=std::max(h*keep-l.wrote[s],0.)*(1-exp(-dt/gen)); if (h>.1) { w+=l.wrote[s]/h; ++some; } if (h>l.knew[s]) l.knew[s]=h; else if (l.knew[s]-h>=.5) { say({in.year,What::Lost,i,Why::Lore,l.people,-1,int(s),l.knew[s]-h}); l.knew[s]=h; } best[s]=std::max(best[s],h); }
            writtenNow+=std::min(w/std::max(some,1.),1.)*l.words*l.people/std::max(all,1.); }
        for (std::size_t s=0;s<std::size_t(kSkills);++s) { out.level[s]=best[s]; if (best[s]>told[s]) told[s]=best[s]; else if (told[s]-best[s]>=.5) { say({in.year,What::Lost,-1,Why::Lore,all,-1,int(s),told[s]-best[s]}); told[s]=best[s]; } } top=best;
        if (among) { double freeAll=0; for (int i=0;i<kLands;++i) { const double w=lands[std::size_t(i)].people; out.spent+=got[std::size_t(i)].spent*w; freeAll+=w; } out.spent/=std::max(freeAll,1.); }
        out.inMarks=std::min(writtenNow,1.);
        if (tale) { Row r; r.year=in.year; r.people=all; r.bounty=out.bounty; r.warmK=warm; r.hungry=hungry/std::max(all,1.); r.written=writtenNow; r.towns=townsNow; for (const auto& l:lands) { r.soilM+=l.soil*l.people/std::max(all,1.); for (std::size_t k=0;k<std::size_t(kWhys);++k) r.takes[k]+=exp(part[std::size_t(&l-lands.data())][k])*l.people/std::max(all,1.); r.woods+=(l.trees0>0 ? l.trees/l.trees0 : 0)/kLands; } tale->rows.push_back(r); tale->hunger+=dead; }
        return out;
    }
    double adapted=0; bool pressed=false;
};

// GIVEN(pace): and once more when the lands meet: the middle one of many Earths is off its planet about 1950; single ones differ by a century or two.
inline constexpr double kMeets=1.2;
// GIVEN(pace): and once more on the map of a planet: people live where rain is enough, so they lose fewer harvests than on lands drawn at random, and practice has to teach less.
inline constexpr double kMapped=.71;
// GIVEN(pace): robbers hold a planet back, so with them practice has to teach a little more.
inline constexpr double kRobbed=1.125;
/// The home with years that take as well as give. The answer remembers one life; live() asks a copy of it, so every life begins anew. `tale` is written over by each life. meet: the lands deal, fall ill and fight (Among.h). map: the lands as they lie on the planet (Chart.h); without it they are drawn.
inline choice::Home with(choice::Home home, std::uint64_t seed, Tale* tale=nullptr, const Trial& trial={}, bool meet=false, const chart::Map* map=nullptr) {
    // GIVEN(pace): the same number of Choice.h over again: with years that also take, practice has to teach a little more for the Earth to be off its planet about 1950.
    if (meet && trial.raids && !home.lands) home=larder::with(std::move(home)); home.pace*=meet ? (map ? kMapped : kMeets)*(home.lands ? kRobbed : 1) : 1.11; Life first(home,seed,tale,meet,map); first.trial=trial; home.fate=[l=std::move(first),fresh=true](const choice::Strain& s) mutable { if (fresh) { fresh=false; if (l.tale) *l.tale={}; } return l.step(s); }; return home;
}
} // namespace aiverse::genesis::decline
