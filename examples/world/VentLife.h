#pragma once
// Who lives at the hot springs of the sea floor, place by place, after what expeditions wrote (docs/volcanoes.md). Where nobody saw
// animals there are none: Kolumbo has bacteria alone. The places of single animals and their numbers are drawn.
#include "SeaKinds.h"

namespace genesis::world {
struct VentTenant {
    const char* place; LifeModel model;
    int onChimney, around;              // so many on a chimney six metres high and more; on the bed of the field
    Range size, high;                   // share of the model; heights on a chimney, 0..1
    double stray=0, restless=1;         // how far one walks, m, and how often
    double rise=0;                      // turns up from the wall as it grows
};
inline const std::vector<VentTenant> kVentLife=[] {
    std::vector<VentTenant> o;
    const auto live=[&](std::initializer_list<const char*> places, LifeModel m, int on, int around, Range size, Range high, double stray=0, double restless=1, double rise=0) { for (const char* p:places) o.push_back({p,m,on,around,size,high,stray,restless,rise}); };
    const auto pale=[](LifeModel m, std::array<float,3> a, std::array<float,3> b) { m.tinted=true; m.main=a; m.second=b; return m; };
    // The Atlantic and the Indian Ocean: swarms of shrimps on the hot walls.
    live({"beebe"},{"ventshrimp","Креветка-римикарис","Rimicaris hybisae",8,5,1},240,40,{.55,.85},{.03,.93},.03,3);
    live({"beebe","tag","rainbow","kairei"},{"shrimpswarm","Креветка-римикарис","Rimicaris",0,1,0},430,40,{.85,1.5},{.02,.90});
    live({"beebe"},pale({"anemone","Белая актиния источников","Actiniaria",6,1,.06},{.62,.58,.52},{.74,.70,.62}),0,46,{.12,.26},{0,1});
    live({"tag","rainbow"},{"ventshrimp","Креветка-римикарис","Rimicaris exoculata",8,5,1},240,30,{.8,1.1},{.03,.93},.03,3);
    live({"kairei"},{"ventshrimp","Креветка-римикарис","Rimicaris kairei",8,5,1},240,30,{.8,1.1},{.03,.93},.03,3);
    live({"lucky-strike"},{"ventmussel","Мидия источников","Bathymodiolus azoricus"},26,50,{.6,1.1},{.0,.55});
    // The East Pacific Rise: Riftia stands on the bed after SeaKinds.h.
    live({"east-pacific-rise"},{"ventcrab","Краб источников","Bythograea thermydron",8,5,1},9,16,{.8,1.4},{.02,.6},.12,1.4);
    live({"east-pacific-rise"},{"ventmussel","Мидия источников","Bathymodiolus thermophilus"},0,34,{.7,1.2},{0,1});
    // The northeast Pacific.
    live({"axial","endeavour"},{"ridgeia","Риджия","Ridgeia piscesae",6,1,.05},60,44,{.3,.85},{.0,.72},0,1,.9);
    // Arcs of the west and south Pacific.
    live({"brothers"},{"ventbarnacle","Стебельчатый рачок","Vulcanolepas osheai",6,1,.05},170,70,{.28,.62},{.0,.65},0,1,.35);
    live({"brothers"},{"ventshrimp","Креветка источников","Alvinocarididae",8,5,1},60,24,{.5,.8},{.05,.9},.05,2);
    live({"brothers"},{"ventcrab","Краб источников","Bythograeidae",8,5,1},14,10,{.5,.9},{.02,.8},.10,1.4);
    live({"nw-rota-1"},{"ventshrimp","Креветка с Лоихи","Opaepele loihi",8,5,1},0,180,{.4,.7},{0,1},.06,2);
    live({"nw-rota-1"},{"ventcrab","Краб источников","Bythograeidae",8,5,1},0,5,{.6,.9},{0,1},.2,1);
    live({"nw-eifuku"},{"ventmussel","Мидия источников","Bathymodiolus",0,1,0},0,150,{.7,1.2},{0,1});
    live({"nw-eifuku"},{"ventshrimp","Креветка источников","Alvinocarididae",8,5,1},0,40,{.4,.7},{0,1},.06,2);
    live({"nw-eifuku"},{"ventcrab","Краб источников","Bythograeidae",8,5,1},0,12,{.6,1},{0,1},.15,1);
    live({"kamaehuakanaloa"},{"ventshrimp","Креветка с Лоихи","Opaepele loihi",8,5,1},0,34,{.4,.7},{0,1},.06,2);
    // After the great blast of 2022 whoever sat on hard ground above the ash stayed or came first.
    live({"hunga"},pale({"seafan","Гидроидный полип","Hydrozoa",6,1,.10},{.36,.30,.22},{.44,.38,.28}),0,46,{.10,.26},{0,1});
    live({"hunga"},pale({"anemone","Актиния","Actiniaria",6,1,.06},{.50,.30,.20},{.62,.44,.30}),0,24,{.10,.22},{0,1});
    live({"hunga"},{"ventshrimp","Креветка","Caridea",8,5,1},0,16,{.6,1},{0,1},.08,1);
    // The Caribbean and the Arctic.
    live({"kick-em-jenny"},{"ventshrimp","Креветка источников","Alvinocaris",8,5,1},0,46,{.5,.8},{0,1},.05,2);
    live({"lokis-castle"},{"sclerolinum","Погонофора-склеролинум","Sclerolinum contortum",6,1,.06},16,200,{.7,1.3},{.0,.25},0,1,.8);
    return o;
}();
} // namespace genesis::world
