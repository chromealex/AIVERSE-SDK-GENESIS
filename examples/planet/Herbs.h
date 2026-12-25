#pragma once
// The plants of an invented world as a wood of Wood.h: who the herbarium lets live there, and where each stands. No renderer. The bodies are grown
// later, one by one, by a worker (examples/world/Worker.cpp, world_plant()), from the same list.
//
//   globe.json   plants.generated: true      an invented planet, or the world of a film that says so. Never the Earth nor a real planet
//   plants.undergrowth: true                 the trees of the planet stay (Flora.h), and under them grow kinds of the herbarium: none of its trees
//   plants.blooming: 1 .. 5                  of those so many are showy flowers near the ground (herbarium::blooming())
//   plants.glade: metres                     the trees leave the places of herds and groves open that far (Spot.h)
//   model        gen:PLANET:plant:NUMBER     NUMBER: place in herbs(); main trees come first
//
// Same numbers, same list, wherever it is made: the worker that plants the trees and the page that draws them each make their own.
#include "../../src/Herbarium.h"
#include "Json.h"
#include "Wood.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace genesis::planet {
namespace herbal=aiverse::genesis::herbarium;
/// Models of a planet at most: with three or four individuals each they stay within the forms of Forest.h.
inline constexpr int kHerbs=16;

/// Kinds under trees that are not of the herbarium: beside the flowers, and at most so many altogether.
inline constexpr int kUnder=5;

/// Only what is under the trees is grown here.
inline bool beneath(const Json& g) { return g.yes("plants.undergrowth") && !g.yes("plants.generated"); }
inline bool flourishes(const Json& g) { return !g.has("plants.canopy.agoMa") && (g.yes("plants.generated") || beneath(g)) && g.has("make.env.13") && g.word("name")!="Earth"; }

/// Height of the roof of this wood: where most crowns are. Without one, the tallest plant.
inline double roofOf(const std::vector<herbal::Species>& all) { double sum=0, n=0, top=.1; for (const auto& s:all) if (!s.giant) { top=std::max(top,s.tallM); if (s.storey==herbal::Storey::roof && s.warmTo>12) { sum+=s.tallM*s.share; n+=s.share; } } return n>0 ? sum/n : top; }
/// 0 a tree, 1 between and under the trees, 2 on the floor: by what it reaches beside the roof, whatever the herbarium calls it.
inline int storey(double tallM, double roofM) { return tallM<std::min(1.3,roofM*.3) ? 2 : tallM<std::clamp(roofM*.33,1.4,13.) ? 1 : 0; }

/// The giant of these lands (GreatTrees.h), where one grows well above every other tree; one or none.
inline std::vector<herbal::Species> giantOf(const herbal::Input& in, const std::vector<herbal::Species>& all) {
    const auto lands=herbal::detail::lands(in.planet); double top=0, high=0; int land=-1; for (const auto& s:all) top=std::max(top,s.tallM);
    for (std::size_t i=0;i<lands.size();++i) if (const auto& l=lands[i];l.cover>=.35) if (const double h=giants::height(double(in.planet.env.gravity_mg)/1000,l.T,l.rain,l.arid,l.wind,l.light);h>high) { high=h; land=int(i); }
    return land>=0 && high>=giants::kAbove*top ? herbal::colossus(in,all,lands[std::size_t(land)],land,high) : std::vector<herbal::Species>{};
}

/// THE ONE PLACE that knows the herbarium: numbers of a planet in, its species out, main trees first.
inline std::vector<herbal::Species> herbs(const Json& j) {
    herbal::Input in; auto& P=in.planet; auto& e=P.env; int k=0;
    for (auto* x:{&e.gravity_mg,&e.pressure_Pa,&e.oxygen_permille,&e.temperature_C,&e.light_permille,&e.red_permille,&e.ocean_permille,&e.rain_mm,&e.carbon_ppm,&e.locked,&P.tiltTenths,&P.dayHours,&P.orbitMilliAU,&P.eccentricityPermille}) *x=std::llround(j.number("make.env."+std::to_string(k++)));
    in.seed=std::strtoull(j.word("seed").c_str(),nullptr,10); in.starK=j.number("star.temperatureK",5772); in.airKg=1.2*j.number("air.densityPermille",1000)/1000;
    const auto colour=[&](const std::string& at, auto& o) { if (j.has(at+".2")) o={j.number(at+".0"),j.number(at+".1"),j.number(at+".2")}; };
    colour("ground.soil",in.soil); colour("ground.sand",in.sand); colour("plants.canopy.leafColor",in.cover);
    auto all=herbal::make(in,kHerbs); if (all.size()>std::size_t(kHerbs)) all.resize(std::size_t(kHerbs)); auto giant=beneath(j) ? std::vector<herbal::Species>{} : giantOf(in,all);
    // Its shares are those within a storey; a wood has one giant to a dozen trees of the roof.
    using S=herbal::Storey; for (auto& s:all) s.share*=[&] { switch (s.storey) { case S::emergent: return .10; case S::middle: return .55; case S::understorey: return .65; case S::shore: return .15; case S::climber: return .35; case S::guest: return .25; default: return 1.; } }();
    const auto rank=[roof=roofOf(all)](const herbal::Species& s) { return storey(s.tallM,roof); };
    std::stable_sort(all.begin(),all.end(),[&](const auto& a, const auto& b) { const int p=rank(a), q=rank(b); return p!=q ? p<q : a.share*(p ? 1 : a.wideM*a.wideM)>b.share*(p ? 1 : b.wideM*b.wideM); });
    if (beneath(j)) {
        // What lives between and under trees, the main land's first; then the flowers.
        const double roof=j.number("plants.canopy.heightM",20); std::erase_if(all,[&](const auto& s) { return !storey(s.tallM,roof) || s.land; }); if (all.size()>std::size_t(kUnder)) { std::stable_sort(all.begin(),all.end(),[&](const auto& a, const auto& b) { return a.share>b.share; }); all.resize(std::size_t(kUnder)); }
        for (auto& s:herbal::blooming(in,int(j.number("plants.blooming",0)))) { s.share*=1.6; all.push_back(std::move(s)); }
    } else if (j.has("plants.canopy.leafColor.2")) {
        // As dark as the planet's numbers say its wood is: the species keep their own hues, and which of them is lighter, but not all their light.
        const auto lum=[](const auto& c) { return .2126*c.x+.7152*c.y+.0722*c.z; }; const double roof=roofOf(all); double sum=0, light=0;
        for (const auto& s:all) if (!storey(s.tallM,roof) && s.genome.leaf.present) { const auto& f=s.genome.leaf; const double part=s.share*s.wideM*s.wideM; sum+=part; light+=part*lum(f.top*.75+f.under*.10+f.young*.15); }
        if (sum>0) if (const double k=std::clamp(1.35*lum(in.cover)*sum/std::max(light,1e-9),.3,1.); k<1) { const auto darker=[&](herbal::Species s) { for (auto* c:{&s.genome.leaf.top,&s.genome.leaf.under,&s.genome.leaf.young,&s.genome.leaf.vein}) *c=*c*k; return s; }; for (auto& s:all) s=darker(std::move(s)); for (auto& s:giant) s=darker(std::move(s)); }
    }
    // The last of the list, so that the others keep their numbers; the rarest plant of the floor makes room for it.
    if (!giant.empty() && !all.empty()) { if (all.size()>=std::size_t(kHerbs)) all.resize(std::size_t(kHerbs-1)); all.push_back(std::move(giant[0])); }
    return all;
}

/// The wood of these species in place of the one `w` had, or `under` it. id: names the models.
inline void settle(Wood& w, const std::vector<herbal::Species>& all, const std::string& id, bool under=false) {
    if (all.empty()) return;
    const auto named=[&](std::size_t i) { return kept("gen:"+id+":plant:"+std::to_string(i)); };
    if (under) {
        // Beside the trees that stand there: ferns and shrubs among those become the storey between, and the colour from above stays that of the crowns.
        w.own=true; w.lush=.3; for (auto& k:w.kinds) if (const double tall=k.tall*w.heightM; tall<9 && k.metres<=0) { k.metres=tall; k.storey=1; k.bush|=tall<4; }
        for (std::size_t i=0;i<all.size();++i) { const auto& s=all[i]; WoodKind k; k.model=named(i); k.share=s.share; k.metres=std::clamp(s.tallM,.02,120.); k.storey=storey(k.metres,w.heightM); k.open=s.open; k.bush=s.bush; k.from=s.warmFrom-1.5; k.full=s.warmFrom+1.5; k.fade=s.warmTo-1.5; k.to=s.warmTo+1.5; k.yearly=true; w.kinds.push_back(k); }
        return;
    }
    w.kinds.clear(); w.own=true; w.scrub=.9; double sum=0; float mean[3]{};
    // Room for crowns as wide as these have: twice as wide as the planet's plain numbers say, they would stand in one another.
    const double roof=roofOf(all); { double wide=0, n=0; for (const auto& s:all) if (!storey(s.tallM,roof) && s.warmTo>12 && !s.giant) { wide+=s.share*s.wideM; n+=s.share; } if (n>0) w.crownM=std::clamp(wide/n*.70,2.,24.); w.heightM=roof; }
    for (std::size_t i=0;i<all.size();++i) {
        const auto& s=all[i]; WoodKind k; k.model=named(i); k.share=s.share; k.metres=std::clamp(s.tallM,.02,120.); k.storey=storey(k.metres,roof); k.open=s.open; k.bush=s.bush && k.storey>0;
        k.from=s.warmFrom-1.5; k.full=s.warmFrom+1.5; k.fade=s.warmTo-1.5; k.to=s.warmTo+1.5; k.yearly=true; if (s.giant) { k.great=.3; k.metres=s.tallM/1.06; w.kinds.push_back(k); continue; } w.kinds.push_back(k);
        // From above one sees the crowns, each as large as it is.
        const auto& g=s.genome; const double part=k.storey ? .02 : s.share*s.wideM*s.wideM/std::max(w.crownM*w.crownM,1.); const auto c=g.leaf.present ? g.leaf.top*.75+g.leaf.under*.10+g.leaf.young*.15 : g.flesh.form!=aiverse::genesis::flora::Form::none ? g.flesh.skin : g.rind.base; sum+=part; mean[0]+=float(c.x*part); mean[1]+=float(c.y*part); mean[2]+=float(c.z*part);
    }
    for (int i=0;i<3;++i) w.leaf[i]=mean[i]/float(sum);
}
/// The same from the numbers of a planet. plants.glade: metres its trees leave open round every place where a herd or a grove may stand (Wood::glade).
inline void settle(Wood& w, const Json& j, const std::string& id) { settle(w,herbs(j),id,beneath(j)); w.glade=j.number("plants.glade",w.glade); }
} // namespace genesis::planet
