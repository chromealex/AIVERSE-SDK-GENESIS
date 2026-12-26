#pragma once
// GENESIS, what a thinking people can make its clothes of, and dye and fasten them with. Nothing here is a list of cloths. There are fibres and skins, each with what a body or a stalk makes it
// by: how thick, how long, how curly, whether its scales catch, whether it grew as a sheet already; and there are ways to make a sheet: cross threads, mat, beat, cure, lay stems side by side, draw
// a thread out of a melt, pour a film. Every way is tried on everything that is there. Warmth, weight, stiffness, holes, wear and the hours follow from that, and the year the people lives in says
// what its fire, its needle and its spindle can do (Reach.h). Dyes are earths, metals, soot, lime and leaves of the planet itself (Lithos.h, Metals.h, Pigment.h). docs/clothes.md.
#include "Creature.h"
#include "Lithos.h"
#include "Metals.h"
#include "Toil.h"
#include "Upright.h"

namespace aiverse::genesis::attire {
using creature::V; using creature::Clothes; using creature::Piece; using creature::Stuff; using creature::Strap; using creature::Bag; using creature::Jewel; using creature::mix;

/// Who wears it and where. Shares of the height for lengths.
struct Wearer {
    double massKg=66, heightM=1.7, girth=1, fur=0, fat=0, tail=0, head=.075, neck=.03, dark=.4; int arms=1, wings=0; bool feet=true, hood=false, braids=false, sac=false;      // head: half of its width with all that stands out of it; feet: they go into a boot
    double run=0, climb=0, swim=0, dig=0, browse=0, fly=0, night=0, hunt=0;      // the work, 0..1
    double fingers=5, fire=1, knows=1, vivid=.3;      // fire: whether they have it, by what of its work they can do; knows: how far they went on the way from the first tools to towns; vivid: how bright their own skin is
    double warmth=1; V skin{.3,.2,.12}; int guise=10; std::uint64_t people=0;      // warmth: heat the body makes against that of a grown one
    // A body that is not built as we are: Stood is a trunk with whatever limbs come out of it, Long one that lies along the ground, with a front that rises.
    enum Build { Ours, Stood, Long }; int build=Ours; double shell=0, water=0, bed=1, show=0, spread=0, back=0, rise=1; std::string shown, because, huddle; std::array<double,8> share{.21,.15,.09,.08,.19,.13,.06,.09}; bool stands() const { return rise>=(build==Long ? .20 : build ? .12 : 0); }      // shell: how much of the back is armour; water: it lives in it; bed: and how much of that on the bottom, where there is something to scrape it; show: how much it needs its skin seen, lit or washed, and in words; spread: how far the legs stand out beyond the trunk; back: how long the back is, of the height; rise: how tall the part is that stands and has a neck above it; huddle: why small bodies that stand close need no clothes; share: the skin by parts, as in Weigher
};
struct Land { double gravityG=1, meanC=14, swingK=12, rainMm=800, windMps=4, uv=.4, dry=0, wet=0, dim=0, airKg=1.2; V soil{.2,.15,.1}, leaf{.05,.15,.04}, fall{.35,.20,.04}, chill{.25,.04,.05}; double oxygenPermille=210; std::array<double,lithos::kElements> have{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}; double rust=1, lime=1, salt=1; std::array<metals::Lode,metals::kMetals> lode{}; std::array<double,weigh::kSkills> craft{-1}; };      // fall, chill: its leaves when the green goes, and when they are cold or young (Pigment.h); have: elements of the ground against the Earth's, rust, lime, salt: of the soil against the Earth's (Lithos.h); lode: its ores (Metals.h); craft: how far they have come in the year asked for (weigh::Skill, choice::Year), below 0: not told
/// What their hands know, 0..1, and the levels of Reach.h it comes from. metal: which one they work, count: none.
struct Skills { double sew=.5, weave=.5, tan=.5, dye=.5, metal=.5; std::array<double,weigh::kSkills> level{}; metals::Metal of=metals::Metal::count; double at(weigh::Skill s) const { return level[std::size_t(s)]; } };
struct Luck { std::uint64_t y; explicit Luck(std::uint64_t s):y(s) {} double roll(double a=0, double b=1) { y+=0x9e3779b97f4a7c15ull; std::uint64_t z=y; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; } bool is(double p) { return roll()<p; } };
inline double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }

/// What grows and runs about there, 0..1 but for the last three, which are millimetres and kilograms.
struct Wild { double green=0, woods=0, reeds=0, tufts=0, herds=0, cocoons=0, fish=0, resin=0, hairMm=0, hideMm=0, beastKg=0; };
inline Wild wild(const Wearer& w, const Land& l) {
    Wild o; const double warm=ramp(-14,8,l.meanC)*(1-ramp(44,68,l.meanC)); o.green=ramp(40,600,l.rainMm)*warm*(1-.8*w.water); o.woods=o.green*ramp(350,1200,l.rainMm)*ramp(1.8,.7,l.gravityG*.8); o.reeds=o.green*(1-.6*o.woods)*(.5+.5*l.wet); o.tufts=o.green*ramp(15,25,l.meanC)*(1-.5*l.wet); o.cocoons=o.woods*ramp(12,24,l.meanC)*ramp(.4,1.2,l.airKg); o.resin=o.woods*(1-.4*l.wet); o.fish=std::max(w.water,ramp(.35,.8,w.swim));
    // Cold grows hair on the beasts and weight on their bones; the hide goes with the length of the body.
    const double cold=ramp(14,-6,l.meanC); o.herds=std::max(ramp(.05,.4,o.green),.35*cold)*(1-.9*w.water)*(1-w.fly); o.beastKg=(90+260*cold+180*(1-o.woods))/std::max(.35,l.gravityG); o.hideMm=.48*std::cbrt(o.beastKg); o.hairMm=3+42*cold; return o; }
/// One stuff of the land: how it does per millimetre, and what a square metre of it asks.
struct Ware { int kind=0; double there=1, warm=1, dense=300, tight=.2, stiff=.2, breath=1, hours=20, thinMm=.6, thickMm=3, tough=.3; double airy=.3, life=3; V colour{.6,.55,.45}; bool tarred=false, quilted=false, dyes=true, drawn=false; };      // airy: how freely wind goes through; life: years of wear; warm: clo of a millimetre; dense: kg/m3; tight: rain kept out; breath: sweat let through; there: 0 not to be had; tarred: soaked with resin

/// What one of the living things there or their hands give, before it is a cloth. micron, longMm: of a fibre; curl: 0 straight, .4 a crimped hair; hooks: scales that catch; web: it grew as a sheet of crossed fibres; whole: stems as they are; skin: a sheet with no hair, haired: with hair; melt: 1 a thread drawn from what was boiled out of sap, 2 a film of it.
struct Raw { double there=0, grain=1500, micron=25, longMm=30, curl=0, hooks=0, sheds=0; bool plant=true, web=false, whole=false, skin=false, haired=false, scaled=false; int melt=0; V colour{.62,.55,.42}; };
// GIVEN(fibre): how thick and curly the fibres of stalks, seed tufts, hair, cocoons and bark are, as on the Earth, and which parts of plants and beasts have any. By the bodies and plants the planet itself has grown (Soma.h, Flora.h).
inline std::vector<Raw> raws(const Wearer& w, const Land& l, const Skills& s, const Wild& q) {
    const double most=std::max({l.leaf.x,l.leaf.y,l.leaf.z,.02}), hot=ramp(4,16,l.meanC); const V green=l.leaf*(.5/most), soil=l.soil*(.4/std::max({l.soil.x,l.soil.y,l.soil.z,.02})); const bool haired=q.hairMm>8; std::vector<Raw> o; const auto put=[&](Raw r) { if (r.there>.03) o.push_back(r); };
    put({ramp(.04,.35,q.green),1500,25,40,0,0,0,true,false,false,false,false,false,0,creature::mix(V{.62,.55,.42},green,.12)});      // threads in the stalks of herbs
    put({ramp(.15,.6,q.tufts),1500,16,25,.22,0,0,true,false,false,false,false,false,0,{.70,.67,.58}});      // the tufts seeds fly on
    put({ramp(.25,.7,q.woods)*hot,1450,16,3,0,0,0,true,true,false,false,false,false,0,creature::mix(V{.44,.29,.17},soil,.25)});      // the inner bark of trees
    put({ramp(.15,.6,q.reeds),900,90,600,0,0,.62,true,false,true,false,false,false,0,creature::mix(V{.56,.45,.28},green,.28)});      // stems and leaves as they stand
    put({ramp(.15,.5,q.cocoons),1300,12,4e5,0,0,.05,false,false,false,false,false,false,0,{.72,.66,.52}});      // what small ones wrap their young in
    if (haired) put({ramp(.2,.7,q.herds)*ramp(8,22,q.hairMm),1300,35,2.5*q.hairMm,.4,1,.16,false,false,false,false,false,false,0,{.42,.34,.25}});      // the undercoat of beasts
    put({ramp(.05,.4,q.herds),1350,36,0,0,0,0,false,false,false,true,false,false,0,{.27,.145,.070}});
    if (haired) put({ramp(.2,.7,q.herds)*ramp(14,34,q.hairMm),1350,40,0,0,0,.42,false,false,false,true,true,false,0,{.33,.23,.145}});
    put({q.fish,1300,8,0,0,0,.27,false,false,false,true,false,true,0,{.42,.38,.27}});
    // Sap boiled out and drawn or poured (the levels at which Phenomena.h lets thread and film be made of it): once they can, weather and beasts have no more say.
    if (const double k=ramp(4,5.5,s.at(weigh::Skill::Spin));k>0 && !w.water) { put({k,1350,14,4e5,.12,0,.10,false,false,false,false,false,false,1,{.70,.69,.66}}); put({k*ramp(5,6.5,s.at(weigh::Skill::Spin)),1350,8,0,0,0,.9,false,false,false,false,false,false,2,{.60,.61,.62}}); }
    return o; }

/// Every way to make a sheet, tried on everything there is.
inline std::vector<Ware> wares(const Wearer& w, const Land& l, const Skills& s) {
    const Wild q=wild(w,l); const auto may=[](double skill, double least) { return skill<least ? 0. : .4+.6*(skill-least)/(1-least); }; std::vector<Ware> o;
    enum How { Cross, Mat, Beat, Lay, Cure, Pour }; const double busy=1+.5*std::max({w.climb,w.dig,.6*w.run,.6*w.hunt});
    const auto put=[&](int kind, double there, How how, const Raw& r, double solid, double hours, double thin, double thick, double tough, double gap, double lets) { Ware a; a.kind=kind; a.there=std::clamp(there,0.,1.); a.dense=solid*r.grain; const bool joined=how!=Cross && how!=Lay;
        a.warm=6.45e-3/(.026+(joined && solid>.4 ? .15 : r.grain>1400 ? .10 : .07)*solid+.012*gap)*(r.haired ? .8 : 2); a.tight=std::clamp((joined ? 1 : .4)*(1-std::exp(-2.2*solid))+r.sheds,0.,.97); a.breath=lets*(1-std::pow(a.tight,1.5)); a.stiff=std::clamp((joined && !r.melt ? .58*std::min(1.,thick/2.5) : 0)+.35*std::min(2.,r.micron/40)*(joined && solid>.4 ? 1 : .9)-(how==Cross ? .12 : 0),.05,.92); a.hours=hours; a.thinMm=thin; a.thickMm=thick; a.tough=tough; a.airy=std::clamp((std::log10(gap)+1.3)/2.2,0.,1.); a.life=10*tough*(r.plant && !r.melt ? 1-.45*l.wet : 1)/busy; a.dyes=!r.skin && !r.whole; a.drawn=r.melt>0; a.colour=r.colour; o.push_back(a); };
    // Spinning a kilogram by hand is most of a cloth. Every level of the spindle past the wheel and the loom asks six tenths of the work of the one before, as Choice.h reckons it.
    const double wheel=std::max(.02,std::pow(.6,std::max(0.,s.at(weigh::Skill::Spin)-2)));
    for (const Raw& r:raws(w,l,s,q)) {
        const double strong=r.plant ? .25 : .35;
        // A thread needs fibres many times as long as they are thick; finer fibres make a finer yarn with narrower holes, curly ones a loose and thick one.
        if (!r.web && !r.whole && !r.skin && r.melt<2 && r.longMm>400*r.micron*1e-3) { const double fine=ramp(1e3,1e5,r.longMm), yarn=.016*r.micron, loft=1+2.8*r.curl, least=.18+.10*(r.micron<20)+.14*fine; const int kind=r.melt || fine>.5 ? Stuff::Silk : r.hooks>0 ? Stuff::Wool : r.micron<20 ? Stuff::Down : Stuff::Linen;
            put(kind,(r.melt ? 1 : may(s.weave,least))*r.there*(fine>.5 && !r.melt ? .9 : 1),Cross,r,.29*(1-r.curl)+.05*fine,(22+300/r.micron)*(1+.25*fine)/(.5+s.weave)*wheel*(r.melt ? .4 : 1),yarn*loft,4*yarn*loft,strong*(1-.3*(r.micron<20 && fine<.5 && r.plant ? .4 : 0)),.012*r.micron*(1-.45*fine)*(1+.5*r.curl),1.05); }
        if (r.hooks>0) { Raw f=r; f.micron=22; f.colour=r.colour*.86; put(Stuff::Felt,r.there*(1-.5*l.wet),Mat,f,.155,16*std::max(.2,wheel),2.5,7,.35,.06,.85); }
        if (r.web) put(Stuff::Bark,r.there,Beat,r,.30,13,.8,2.2,.16,.04,.9);      // soaked and beaten till it is soft
        if (r.whole) put(Stuff::Straw,r.there,Lay,r,.12,24,8,18,.06,4,.95);      // stems laid as on a roof; they last a season and are laid again
        if (r.skin && r.haired) put(Stuff::Fur,r.there*(.3+.7*s.tan),Cure,r,.10,12,std::max(6.,.28*q.hairMm),std::max(9.,.75*q.hairMm),.7,.2,.68);
        else if (r.skin && r.scaled) put(Stuff::Film,r.there*(.4+.6*s.sew),Cure,r,.55,26,.4,1.2,.3,.01,.9);
        else if (r.skin) put(Stuff::Leather,may(s.tan,.12)*r.there,Cure,r,.63,14/(.5+s.tan),std::min(1.,.25*q.hideMm),std::clamp(q.hideMm,1.4,4.2),1.,.01,.72);
        if (r.melt==2) put(Stuff::Film,r.there,Pour,r,.95,2,.1,.5,.5,.002,.15);
    }
    // Two cloths sewn through with the down, dry grass or hair that lies about between them: warm and light, wind stops at the cloth, and it takes a needle and long evenings.
    if (const double fill=std::max({q.tufts,.75*q.reeds,q.herds*ramp(6,20,q.hairMm),ramp(4,5.5,s.at(weigh::Skill::Spin))}), needle=may(s.sew,.35); fill>.2 && needle>0) for (std::size_t i=0;i<o.size();++i) if ((o[i].kind==Stuff::Linen || (o[i].kind==Stuff::Silk && wheel<.4)) && o[i].there>0) { Ware a=o[i]; a.quilted=true; a.there*=(.4+.6*fill)*needle; a.warm=6.45e-3/.036*1.6; a.dense=115; a.tight=.18; a.airy=.16; a.breath=.7; a.stiff=.34; a.hours=2*a.hours+20/(.5+s.sew)*std::sqrt(wheel); a.thinMm=4; a.thickMm=10; o.push_back(a); break; }
    // Resin of trees or the fat of beasts shuts the holes of whatever is thin and stiffens it.
    const double soak=std::max(ramp(.2,.6,q.resin),.5*q.herds*ramp(.4,.8,s.tan)); if (soak>.2 && l.rainMm>500) for (const int k:{int(Stuff::Linen),int(Stuff::Leather)}) for (std::size_t i=0,n=o.size();i<n;++i) if (o[i].kind==k && !o[i].quilted && o[i].there>0) { Ware a=o[i]; a.tarred=true; a.there*=.5+.5*soak; a.tight=1-(1-a.tight)*.25; a.breath*=.35; a.stiff=std::min(.92,a.stiff+.18); a.airy*=.3; a.dyes=false; a.dense*=1.25; a.hours+=5; a.colour=a.colour*.72; o.push_back(a); }
    std::erase_if(o,[](const Ware& a) { return a.there<.06; }); if (o.empty()) { Raw r; r.grain=1350; r.micron=36; r.plant=false; r.skin=true; r.colour={.27,.145,.070}; put(Stuff::Leather,.3,Cure,r,.63,20,1,3,1,.01,.72); }
    return o;
}

/// One dye of the place. there: 0 none, 1 in plenty; fast: how well it stands sun and water; from: what it is, for the words.
struct Pot { V colour; double there=0, fast=1; enum From { Rust, Yellow, Manganese, Soot, Lime, Copper, Chrome, Leaf, Fall, Chill, Boiled } from=Rust; };
// GIVEN(pots): the colours these stuffs have for the eye of a human being; for other eyes by Cloak.h.
inline std::vector<Pot> pots(const Wearer& w, const Land& l, const Skills& s) {
    using metals::Metal; std::vector<Pot> o; const Wild q=wild(w,l); const auto put=[&](V c, double there, double fast, Pot::From from) { if (there>.08) o.push_back({c,std::min(1.,there),fast,from}); }; const auto have=[&](lithos::Element e) { return ramp(.02,.8,l.have[std::size_t(e)]); }; const double heat=w.fire>.5 ? reach::heatOf(s.at(weigh::Skill::Heat)) : 0; const auto ore=[&](Metal m) { return l.lode[std::size_t(m)].lies && heat>metals::kKnown[std::size_t(m)].heatK; };
    const double rust=ramp(.03,.6,l.rust); put({.42,.085,.040},rust*(heat>0 ? 1 : .5*l.dry),1,Pot::Rust); put({.56,.32,.075},rust*ramp(100,500,l.rainMm)*(1-.6*l.dry),1,Pot::Yellow);      // rust that has taken up water is yellow; fire or a desert drives it out and leaves red
    put({.085,.055,.040},have(lithos::Mn)*rust,1,Pot::Manganese); put({.028,.027,.030},heat>0 ? .9 : 0,.9,Pot::Soot); put({.70,.68,.62},l.lime>.05 ? ramp(0,.6,l.lime) : 0,.6,Pot::Lime);
    if (ore(Metal::Copper)) put({.045,.27,.25},.9,.9,Pot::Copper); if (ore(Metal::Chromium) || (s.at(weigh::Skill::Heat)>5 && l.lode[std::size_t(Metal::Chromium)].lies)) put({.62,.42,.030},.8,1,Pot::Chrome);
    const double boil=.45+.10*std::min(5.,s.at(weigh::Skill::Living)); put(l.leaf*(.22/std::max({l.leaf.x,l.leaf.y,l.leaf.z,.02}))+V{.025,.025,.025},q.green,.35*boil+.1,Pot::Leaf); put(l.fall*(.50/std::max({l.fall.x,l.fall.y,l.fall.z,.02}))+V{.025,.025,.025},std::max(q.woods,.6*q.green),.75*boil+.1,Pot::Fall); put(l.chill*(.36/std::max({l.chill.x,l.chill.y,l.chill.z,.02}))+V{.025,.025,.025},q.green,.65*boil+.1,Pot::Chill);      // a cloth out of a pot of leaves is never quite pure
    // Chemists cook any colour out of tar or sap. They take the one that nothing about them has.
    if (s.at(weigh::Skill::Heat)>5.5 && s.at(weigh::Skill::Living)>4) { const V sum=(l.soil+l.leaf+w.skin)*(1./3); const double most=std::max({sum.x,sum.y,sum.z,.02}); const V k=sum*(1/most); const double low=std::min({1-k.x,1-k.y,1-k.z}), high=std::max({1-k.x,1-k.y,1-k.z,.02}); put({.03+.5*(1-k.x-low)/std::max(.02,high-low),.03+.5*(1-k.y-low)/std::max(.02,high-low),.03+.5*(1-k.z-low)/std::max(.02,high-low)},1,.9,Pot::Boiled); }
    return o; }
/// How far two colours lie apart for an eye that measures by thirds of a power.
inline double apart(V a, V b) { const auto c=[](double v) { return std::cbrt(std::max(v,0.)); }; const double x=c(a.x)-c(b.x), y=c(a.y)-c(b.y), z=c(a.z)-c(b.z); return std::sqrt(x*x+y*y+z*z); }

/// What their hands have learned. A people that has a history tells it by its level in each of the six measures of Reach.h. Of one that has none told, the days are asked what they are full of (Toil.h).
// GIVEN(cloth-age): a people whose year is not told has worked a million years of hands since it began, less where it knows less. By its own history (Choice.h).
inline Skills skills(const Wearer& w, const Land& l) {
    using weigh::Skill; Skills s; s.level=l.craft; const double hands=std::clamp((w.fingers-1)/4.,0.,1.)*(w.arms>1 ? 1.1 : 1), sees=1-.7*l.dim;
    if (l.craft[0]<0) { const Wild q=wild(w,l); nation::Ground g; g.gravityG=l.gravityG; g.homeC=l.meanC-.3*l.swingK; g.warmC=l.meanC; g.under=w.water>.5; g.lights=w.fire>.5 && l.oxygenPermille>=160; g.tame=g.lights && l.oxygenPermille<=300; g.fuel=std::max(q.woods,.35*q.green); const double tended=w.knows>.9 ? std::max(.6*w.dig,.5*q.herds) : 0; const auto part=toil::year({g,110*std::pow(w.massKg/66,.75),1.6,tended,w.knows>.9 ? .1 : 0.}); double all=0; for (double v:part) all+=v; for (int i=0;i<weigh::kSkills;++i) { const double work=1e6*w.knows*w.knows*part[std::size_t(i)]/std::max(.05,all); s.level[std::size_t(i)]=std::log(1+1.6*work/32000)/std::log(2.6); } }
    // A needle that makes no holes is true to a millimetre, a spindle turns threads of the first level, dye wants a pot over a fire, a hide wants whoever knows beasts.
    const auto step=[](double level, double full) { return std::clamp(level/full,0.,1.); }; const double still=std::clamp(1-.6*w.run-.5*w.fly-.3*w.hunt+.2*w.dig,0.,1.), cold=ramp(16,-6,l.meanC-.5*l.swingK);
    s.sew=std::clamp(.15+.35*hands+.45*step(s.at(Skill::Fine),3)+.15*cold,.2,1.); s.weave=std::clamp((.05+.65*step(s.at(Skill::Spin),3)+.15*still+.2*hands)*sees*(.4+.6*w.knows),0.,1.); s.tan=std::clamp(.15+.35*w.hunt+.40*step(s.at(Skill::Living),3)+.2*cold,.1,1.); s.dye=std::clamp((.12+.38*step(s.at(Skill::Heat),3)+.30*step(s.at(Skill::Living),4)+.15*still)*(1-.8*l.dim),.1,1.);
    if (w.fire>.5 && s.at(Skill::Heat)>1) { s.of=metals::frame(l.lode,reach::heatOf(s.at(Skill::Heat)),s.at(Skill::Heat)>=6,.05); if (s.of!=metals::Metal::count) s.metal=std::clamp(.45+.1*s.at(Skill::Heat),.5,1.); else s.metal=0; } else s.metal=0;
    return s; }
inline int find(const std::vector<Ware>& a, int kind) { for (std::size_t i=0;i<a.size();++i) if (a[i].kind==kind) return int(i); return -1; }
} // namespace aiverse::genesis::attire
