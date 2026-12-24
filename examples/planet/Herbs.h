#pragma once
// The plants of an invented world as a wood of Wood.h: who the herbarium lets live there, and where each stands. No renderer. The bodies are grown
// later, one by one, by a worker (examples/world/Worker.cpp, world_plant()), from the same list.
//
//   globe.json   plants.generated: true      an invented planet, or the world of a film that says so. Never the Earth nor a real planet
//   model        gen:PLANET:plant:NUMBER     NUMBER: place in herbs(); main trees come first
//
// Same numbers, same list, wherever it is made: the worker that plants the trees and the page that draws them each make their own.
#include "HerbDraft.h"        // src/Herbarium.h takes its place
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

inline bool flourishes(const Json& g) { return !g.has("plants.canopy.agoMa") && g.yes("plants.generated") && g.has("make.env.13") && g.word("name")!="Earth"; }

/// Height of the roof of this wood: where most crowns are. Without one, the tallest plant.
inline double roofOf(const std::vector<herbal::Species>& all) { double sum=0, n=0, top=.1; for (const auto& s:all) { top=std::max(top,s.tallM); if (s.storey==herbal::Storey::roof && s.warmTo>12) { sum+=s.tallM*s.share; n+=s.share; } } return n>0 ? sum/n : top; }
/// 0 a tree, 1 between and under the trees, 2 on the floor: by what it reaches beside the roof, whatever the herbarium calls it.
inline int storey(double tallM, double roofM) { return tallM<std::min(1.3,roofM*.3) ? 2 : tallM<std::clamp(roofM*.33,1.4,13.) ? 1 : 0; }

/// THE ONE PLACE that knows the herbarium: numbers of a planet in, its species out, main trees first.
inline std::vector<herbal::Species> herbs(const Json& j) {
    herbal::Input in; auto& P=in.planet; auto& e=P.env; int k=0;
    for (auto* x:{&e.gravity_mg,&e.pressure_Pa,&e.oxygen_permille,&e.temperature_C,&e.light_permille,&e.red_permille,&e.ocean_permille,&e.rain_mm,&e.carbon_ppm,&e.locked,&P.tiltTenths,&P.dayHours,&P.orbitMilliAU,&P.eccentricityPermille}) *x=std::llround(j.number("make.env."+std::to_string(k++)));
    in.seed=std::strtoull(j.word("seed").c_str(),nullptr,10); in.starK=j.number("star.temperatureK",5772); in.airKg=1.2*j.number("air.densityPermille",1000)/1000;
    const auto colour=[&](const std::string& at, auto& o) { if (j.has(at+".2")) o={j.number(at+".0"),j.number(at+".1"),j.number(at+".2")}; };
    colour("ground.soil",in.soil); colour("ground.sand",in.sand); colour("plants.canopy.leafColor",in.cover);
    auto all=herbal::make(in,kHerbs); if (all.size()>std::size_t(kHerbs)) all.resize(std::size_t(kHerbs));
    // Its shares are those within a storey; a wood has one giant to a dozen trees of the roof.
    using S=herbal::Storey; for (auto& s:all) s.share*=[&] { switch (s.storey) { case S::emergent: return .10; case S::middle: return .55; case S::understorey: return .65; case S::shore: return .15; case S::climber: return .35; case S::guest: return .25; default: return 1.; } }();
    const auto rank=[roof=roofOf(all)](const herbal::Species& s) { return storey(s.tallM,roof); };
    std::stable_sort(all.begin(),all.end(),[&](const auto& a, const auto& b) { const int p=rank(a), q=rank(b); return p!=q ? p<q : a.share*(p ? 1 : a.wideM*a.wideM)>b.share*(p ? 1 : b.wideM*b.wideM); }); return all;
}

/// The wood of these species in place of the one `w` had. id: names the models.
inline void settle(Wood& w, const std::vector<herbal::Species>& all, const std::string& id) {
    if (all.empty()) return;
    w.kinds.clear(); w.own=true; double sum=0; float mean[3]{};
    // Room for crowns as wide as these have: twice as wide as the planet's plain numbers say, they would stand in one another.
    const double roof=roofOf(all); { double wide=0, n=0; for (const auto& s:all) if (!storey(s.tallM,roof) && s.warmTo>12) { wide+=s.share*s.wideM; n+=s.share; } if (n>0) w.crownM=std::clamp(wide/n*.70,2.,24.); w.heightM=roof; }
    for (std::size_t i=0;i<all.size();++i) {
        const auto& s=all[i]; WoodKind k; k.model=kept("gen:"+id+":plant:"+std::to_string(i)); k.share=s.share; k.metres=std::clamp(s.tallM,.02,120.); k.storey=storey(k.metres,roof); k.open=s.open; k.bush=s.bush && k.storey>0;
        k.from=s.warmFrom-1.5; k.full=s.warmFrom+1.5; k.fade=s.warmTo-1.5; k.to=s.warmTo+1.5; w.kinds.push_back(k);
        // From above one sees the crowns, each as large as it is.
        const auto& g=s.genome; const double part=k.storey ? .02 : s.share*s.wideM*s.wideM/std::max(w.crownM*w.crownM,1.); const auto c=g.leaf.present ? g.leaf.top*.75+g.leaf.under*.10+g.leaf.young*.15 : g.flesh.form!=aiverse::genesis::flora::Form::none ? g.flesh.skin : g.rind.base; sum+=part; mean[0]+=float(c.x*part); mean[1]+=float(c.y*part); mean[2]+=float(c.z*part);
    }
    for (int i=0;i<3;++i) w.leaf[i]=mean[i]/float(sum);
}
} // namespace genesis::planet
