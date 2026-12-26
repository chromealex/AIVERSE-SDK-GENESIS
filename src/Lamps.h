#pragma once
// GENESIS, light on the ways at night: whether a people wants it, what gives it and what holds it, how high and how far apart. Out of its eyes, its night and moons, the crowd on its ways and what
// it has found out by that year (Later.h, LaterTale.h, Devise.h). Most villages of most peoples have none, and that is an answer too.
//
//   const auto k=lamps::seek(lamps::night(tale,year,moons),3);      // k.any; k.glow, k.hold, k.of, k.highM, k.apartM, k.lumen: for ways with three times the usual crowd
//   const auto all=lamps::years(tale,moons);                        // from which year on which light, for ways that so many pass in a night (kLevels); a current lights lamps only from the year they have both a net and a lamp for it
//   lamps::told(k,ru);  lamps::because(n,k,ru);
//
// Whoever goes out in the dark goes slowly, falls and is afraid; or carries a light; or stays at home. A lamp that stands there has to be worth more, over a year, than what it eats, its post and
// whoever climbs up to it every evening. Nothing here is called a street lamp.
#include "LampWays.h"
#include "LaterTale.h"
#include <cstdio>
#include <string>

namespace aiverse::genesis::lamps {
using fabric::Kind; using hollows::Moves; using shelter::kPi; using goods::Make; using cells::ramp;

/// One night of a town, as plain numbers. crowd: how often a night somebody passes any one metre of a common way.
struct Night {
    Moves moves=Moves::Walks; bool eyes=true, fire=true, climbs=false, day=true, line=true; double keen=1, eyeM=1.6, mps=1.3, heads=1e4, crowd=20, darkHours=4, moon=.4, clear=.5, wayM=4, wallM=5, walls=.8;      // keen: light their eyes need less of than ours; moon: share of nights with one; walls: how much of a way has houses at it
    double g=9.81, stormPa=480, netLumen=0, netHoursMJ=0, woodHoursMJ=.05, fatHoursMJ=.3, bred=0, patience=20; std::array<double,goods::kMakes> hoursKg{}; double year=0, starK=5772, trips=1, eachM2=30;      // hours: of their own work; bred: how far they are with living things
};
struct Kept { Glow glow=Glow::None; Hold hold=Hold::Low; Kind of=Kind::Timber; double highM=0, apartM=0, lumen=0, watts=0, thickM=.05, kelvin=1900, lux=0, net=0, saves=0, costs=0; bool any=false; };      // lux: midway between two; net, saves, costs: hours a year for a metre of way; thickM: radius of the post at the ground

/// Share of its pace who goes there loses by so little light, out of one.
// GIVEN(dusk): by the light of the stars, a thousandth of a lux, our kind goes half as fast as by day, under a full moon nine tenths; one lux is enough and more light helps no feet. By eyes grown from their rods (docs/cloak.md) once the peoples have them.
inline double lost(const Night& n, double lux) { const auto by=[&](double e) { return .6/(1+e/.02); }; return std::max(0.,by(std::max(lux,1e-7)*n.keen)-by(1.)); }
/// Hours of theirs that the dark takes a year from who passes one metre so often: time, falls and fear.
// GIVEN(falls): what the dark costs besides time, falls and strangers, is as much again.
inline double dark(const Night& n, double lux) { return n.crowd*365/n.mps/3600*2*(1/(1-lost(n,lux))-1); }
/// The sky alone: under a moon that is up and not behind clouds, and without.
inline double sky(const Night& n, double add=0) { const double up=.5*n.moon*n.clear; return up*dark(n,.08+add)+(1-up)*dark(n,.001*(.3+.7*n.clear)+add); }
/// A light in one's own hand: it is held, it eats, and it blinds a little. None for who has neither fire, nor a shining thing, nor a current.
// GIVEN(torches): ten lumens in the hand light three metres ahead; to hold it costs a twentieth of the way.
inline double carried(const Night& n) { double fuel=1e9; if (n.netLumen>0) fuel=20/n.netLumen*.0036*n.netHoursMJ*20; if (n.fire) fuel=std::min({fuel,80*.0036*n.fatHoursMJ,400*.0036*n.woodHoursMJ}); if (n.bred>=5) fuel=std::min(fuel,.02); if (fuel>1e8 || n.moves==Moves::Swims) return 1e9; return dark(n,.12)+n.crowd*365/n.mps/3600*(.05+fuel); }

namespace detail {
struct Post { Kind kind; Make make; double pull, dense, lasts; bool hollow; };
// GIVEN(posts): what a post may be drawn out of and how many years it stands in the wet; by the same stuffs as in Fabric.h and Phenomena.h.
inline constexpr std::array<Post,6> kPosts{{{Kind::Timber,Make::Timber,20e6,550,15,false},{Kind::Reed,Make::Reed,60e6,600,5,true},{Kind::Bone,Make::Bone,60e6,1900,25,true},{Kind::Living,Make::Living,8e6,900,40,false},{Kind::Metal,Make::Iron,2.5e8,7800,40,true},{Kind::Metal,Make::Light,1.5e8,2700,40,true}}};
/// Radius at the foot that holds the storm on a post so high and on the lamp at its end, three times over; the weight too, where the planet pulls hard.
inline double foot(const Night& n, const Post& p, double h, double lampKg) { double r=.02; for (int i=0;i<6;++i) { const double M=n.stormPa*(.06*h+1.1*r*h*h/2)+lampKg*n.g*.08*h, W=p.hollow ? .35 : .785; r=std::max(.012,dmath::pow(3*M/(p.pull*W),1/3.)); } return r; }
inline double kilos(const Post& p, double r, double h) { return kPi*r*r*(p.hollow ? .28 : 1)*(h+.18*h)*p.dense*.75; }
/// The mean light on a way with a lamp every d metres, as what the dark still takes; middle: that light half way between two.
inline double left(const Night& n, double lm, double h, double d, double share, double& middle) { double all=0; for (double u:{0.,.25,.5}) { double e=0; for (int k=-1;k<3;++k) { const double x=(k-u)*d, q=h*h+x*x+.25*n.wayM*n.wayM; e+=lm*share/(2*kPi)*h/(q*std::sqrt(q)); } middle=e; const double by=h<1.25*n.eyeM ? .4 : 1; all+=(u==.25 ? .5 : .25)*sky(n,e*by); } return all; }      // a light at the height of the eyes blinds more than it shows
}

/// The best way to light a way with so many times the usual crowd, or none.
// GIVEN(burns): wood in a bowl gives six hundredths of a lumen for a watt, a wick in fat two tenths; shining tissue sixteen tenths of a lumen a square metre, a hundredth of what it eats turned to light, and who breeds it knows living things to the fifth step; a third of the light of a flame falls on the way, six tenths of what has a shade. A lamp that glows shines as 2700 K do, a better one as they like it, like their own star.
// GIVEN(tended): a flame is lit and fed every evening, a minute and a half, and longer the higher it hangs, unless they climb or fly; a lamp on a current is seen to once a year, an hour with the way there; its wire lies in a trench, two hours and 40 g of copper a metre, for forty years. To set a post up takes four hours and two for every metre of it. Under a line a loaded cart goes through, twice as high as their eyes.
inline Kept seek(Night n, double crowd=1) {
    using namespace detail; Kept best; n.crowd*=crowd; if (!n.eyes || n.crowd<=0) return best; const double bare=std::min(sky(n),carried(n)), hours=n.darkHours*365; const bool air=n.moves==Moves::Flies || n.moves==Moves::Floats, sea=n.moves==Moves::Swims; const auto price=[&](Make k) { return n.hoursKg[std::size_t(k)]; };
    for (const Glow g:{Glow::Bowl,Glow::Wick,Glow::Living,Glow::Current}) {
        if ((g==Glow::Bowl || g==Glow::Wick) && (!n.fire || sea)) continue; if (g==Glow::Living && n.bred<5) continue; if (g==Glow::Current && (n.netLumen<14 || sea)) continue;
        for (double lm:{.3,1.,3.,12.,40.,120.,400.,1200.,4000.}) {
            double watts=0, eats=0, share=.35, tend=0, lampKg=1, make=0; switch (g) {
                case Glow::Bowl: if (lm<40 || lm>400) continue; watts=lm/.06; eats=watts*hours*.0036*n.woodHoursMJ; lampKg=6; tend=.03; make=price(Make::Iron)>0 ? 4*price(Make::Iron)/20 : 6*price(Make::Earth)/8; break;
                case Glow::Wick: if (lm<3 || lm>120) continue; watts=lm/.2; eats=watts*hours*.0036*n.fatHoursMJ; tend=.025; lampKg=1.5; make=(price(Make::Glass)>0 ? price(Make::Glass) : price(Make::Earth))*1.2/8; if (price(Make::Glass)<=0) eats*=1.5; else share=.45; break;      // without a pane the wind blows it out
                case Glow::Living: if (lm>3) continue; watts=lm/1.6*.4; eats=watts*8766*.0036*n.fatHoursMJ; share=.5; lampKg=lm*6; make=.5*lm*.1; break;
                default: if (lm<120) continue; watts=lm/n.netLumen; eats=watts*hours*.0036*n.netHoursMJ; share=.6; lampKg=3; make=(price(Make::Glass)*.4+price(Make::Iron)*2+price(Make::Copper)*.3)/12+1; }
            for (const Hold hold:{Hold::Low,Hold::Post,Hold::Wall,Hold::Line}) {
                if ((hold==Hold::Wall && n.walls<.3) || (hold==Hold::Line && (air || !n.line))) continue;
                for (double h:{.35,1.,1.6,2.2,3.,4.2,6.,8.5}) { if ((h<=.35)!=(hold==Hold::Low)) continue; if ((hold==Hold::Wall || hold==Hold::Line) && (h>n.wallM*.9 || h<(hold==Hold::Line ? 2 : 1.3)*n.eyeM)) continue; if (g==Glow::Bowl && h<1.2*n.eyeM && hold!=Hold::Low) continue;
                    double year=eats+make+(n.climbs || air ? tend : tend*(1+.8*std::max(0.,h-1.3*n.eyeM)))*(g==Glow::Bowl || g==Glow::Wick ? 365 : 0), r=.03; Kind of=Kind::Timber;
                    if (hold==Hold::Post || (hold==Hold::Line && n.walls<.3)) { const int two=hold==Hold::Line ? 2 : 1; double least=1e9; for (const auto& p:kPosts) { if (price(p.make)<=0 || (p.kind==Kind::Living && n.bred<3)) continue; const double q=foot(n,p,h,lampKg), kg=kilos(p,q,h); const double c=(kg*price(p.make)+(h>1.2 ? 4+2*h : 1))/p.lasts*(1+p.lasts/std::max(n.patience,2.)*.5); if (c<least) { least=c; r=q; of=p.kind; } } if (least>1e8) continue; year+=least*two; }
                    else if (hold==Hold::Wall) { const bool iron=price(Make::Iron)>0; of=iron ? Kind::Metal : Kind::Timber; year+=(iron ? 3*price(Make::Iron) : 5*price(Make::Timber))/20+.3/20; }
                    if (hold==Hold::Line) { if (price(Make::Thread)<=0) continue; year+=(1.4*n.wayM*.05*price(Make::Thread)+.8)/6; }
                    const double throws=share*(hold==Hold::Line ? 1.25 : hold==Hold::Wall ? .75 : 1);
                    for (double k:{3.,4.5,7.,11.,17.,27.,42.}) { const double d=k*std::max(1.,h*.5); if (d>90) break; double middle=0; const double dim=left(n,lm,h,d,throws,middle), wire=g==Glow::Current ? (.04*price(Make::Copper)+2)/40 : 0, costs=year/d+wire, saves=bare-std::min(dim,bare); if (hold==Hold::Wall && d<4) continue;
                        if (saves-costs>best.net) { best={g,hold,of,h,d,lm,watts,r,g==Glow::Current ? (n.netLumen<30 ? 2700 : std::clamp(n.starK,2700.,6500.)) : g==Glow::Living ? 0. : 1900.,middle,saves-costs,saves,costs,true}; } } } } } }
    return best; }

/// What a night is like in their towns of that year. moons: how many go round their world.
// GIVEN(walks): three ways out of the house for a waking day, as many in the dark as it takes of the hours they are awake; a sleep is a third of the day where the day is as short as ours, and where it is several of ours long they are up two thirds of the night. Whoever flies takes a fifth of its ways on the ground.
// GIVEN(moonlight): a moon shines in half the hours of its nights as ours does; two moons in three quarters of them. By their real size and distance.
// GIVEN(apart): houses of theirs stand free, each with its land round it (Later.h), so none has a wall at the way to put an arm in, and a line hangs between two posts. By who builds wall to wall, once Later.h tells.
inline Night night(const later::Tale& t, double year, int moons) {
    Night n; const auto f=later::folk(t,year); const auto s=later::site(f); const auto& P=f.place; const auto then=t.years->at(year); const auto num=devise::numbers(t.life.at(year),then,t.frame); n.moves=f.who.moves; n.climbs=f.who.climbs; n.eyes=f.who.eyes; n.year=year; n.fire=t.fire && f.hotK>0; n.keen=std::max(.2,t.at.eyes); n.day=t.at.eyes<3; const bool air=n.moves==Moves::Flies || n.moves==Moves::Floats;
    n.eyeM=.92*f.who.highM; n.mps=std::max(.3,f.walkMps); n.g=P.gravity; n.stormPa=.5*P.airDense*P.stormMps*P.stormMps; n.clear=P.clear; n.moon=1-dmath::pow(.5,double(std::clamp(moons,0,6))); n.patience=f.patience; n.bred=f.living; n.hoursKg=f.hoursKg;
    // A town as Later.h packs it: a head to so many square metres; ways sixty metres from each other; one goes from one's door half way to the middle.
    n.heads=f.hand>=3 ? s.townHeads : std::min(300.,s.townHeads); const double each=std::max(f.hand>=3 ? s.eachM2 : 100,5.), half=std::sqrt(n.heads*each/kPi), day=std::max(4.,P.dayHours), sleep=day/3; n.darkHours=n.day ? std::max(.5,(day/2-sleep)+ramp(30,90,day)*(day/2*2/3-(day/2-sleep))) : day/2; const double awake=day-sleep, trips=3*std::min(1.,n.darkHours/awake)*24/std::max(24.,day)*(air ? .2 : 1);
    n.darkHours*=24/day; n.crowd=trips*.5*half*30/each; n.wayM=std::max(2.,2*f.who.wideM+1.5*(n.heads>5000)*2); n.wallM=(f.hand>=3 ? 2.2 : 1.1)*s.storeyM; n.walls=0; n.trips=trips; n.eachM2=each;
    n.woodHoursMJ=f.heatHoursMJ>0 ? f.heatHoursMJ : 1e6; n.fatHoursMJ=.9*shelter::kHours/(P.gravity>0 ? f.watts*shelter::kYear/1e6 : 1)/std::max(1.,f.hand)*.7; n.netLumen=then.net && f.lumenW>=14 ? num.lumenW : 0; if (then.net) n.netHoursMJ=then.watt*1e6/3.156e7/(std::max(1.,then.hand)/devise::detail::kHours); return n; }

/// From which year on which light, by how many pass: a village and a city of one year light their ways otherwise, and so do a lane and the way through the middle. A new entry where anything one can see has changed.
struct Since { double year=0, trips=1; std::array<Kept,kLevels> at; };
inline bool same(const Kept& a, const Kept& b) { return a.any==b.any && (!a.any || (a.glow==b.glow && a.hold==b.hold && a.of==b.of && std::fabs(a.highM/b.highM-1)<.3 && std::fabs(a.apartM/b.apartM-1)<.35)); }
inline std::vector<Since> years(const later::Tale& t, int moons, double starK=5772, double step=100) {
    std::vector<Night> all; for (double y=-9900;y<=t.until;y+=step) { all.push_back(night(t,y,moons)); all.back().starK=starK; } for (std::size_t i=all.size(), gone=0;i-->0;) { gone|=all[i].netLumen<14; if (gone) all[i].netLumen=0; }      // a net of one century that the next one has no more is no net for the ways
    std::vector<Since> o; for (auto& n:all) { const double y=n.year; Since s{y,n.trips,{}}; for (int k=0;k<kLevels;++k) { n.crowd=level(k); s.at[std::size_t(k)]=seek(n); }
        bool other=o.empty() ? std::any_of(s.at.begin(),s.at.end(),[](auto& k) { return k.any; }) : false; if (!o.empty()) for (int k=0;k<kLevels;++k) other|=!same(o.back().at[std::size_t(k)],s.at[std::size_t(k)]); if (other) o.push_back(s); } return o; }

/// The same for who draws them.
inline std::vector<Light> lights(const std::vector<Since>& all) {
    std::vector<Light> o; for (const auto& s:all) for (int k=0;k<kLevels;++k) { const auto& a=s.at[std::size_t(k)]; Light l; l.year=float(s.year); l.trips=float(s.trips); l.level=std::uint8_t(k); l.glow=std::uint8_t(a.any ? int(a.glow) : 0); l.hold=std::uint8_t(a.hold); l.of=std::uint8_t(a.of); l.high=float(a.highM); l.apart=float(a.apartM); l.lumen=float(a.lumen); l.thick=float(a.thickM); l.kelvin=float(a.kelvin); o.push_back(l); } return o; }

inline std::string told(const Kept& k, bool ru) {
    if (!k.any) return ru ? "без света" : "no light"; static constexpr const char* G[2][5]{{"","a fire in a bowl","a wick in fat","tissue that shines","a lamp on a current"},{"","огонь в чаше","фитиль в жире","светящаяся ткань","лампа на токе"}}; static constexpr const char* H[2][4]{{"on the ground","on a post","on an arm from the wall","on a line across the way"},{"на земле","на столбе","на кронштейне стены","на нити поперёк дороги"}};
    char b[320]; std::snprintf(b,sizeof b,ru ? "%s %s, высота %.1f м, через %.0f м, %.0f лм, между ними %.3f лк" : "%s %s, %.1f m up, every %.0f m, %.0f lm, %.3f lux between them",G[ru][int(k.glow)],H[ru][int(k.hold)],k.highM,k.apartM,k.lumen,k.lux); return b; }
inline std::string because(const Night& n, const Kept& k, bool ru) {
    if (!n.eyes) return ru ? "глаз нет" : "no eyes"; char b[320]; std::snprintf(b,sizeof b,ru ? "глаза в %.1f раза чутче наших, в темноте не спят %.1f ч в сутки, за ночь мимо проходят %.0f раз; метр дороги экономит %.2f ч в год и стоит %.2f" : "eyes %.1f times as keen as ours, awake %.1f h a day in the dark, %.0f pass in a night; a metre of way saves %.2f h a year and costs %.2f",n.keen,n.darkHours,n.crowd,k.saves,k.costs); return b; }
} // namespace aiverse::genesis::lamps
