// Trees along the streets pay in the heat where many walk, and nowhere else.
#include "src/Avenue.h"
#include <cstdio>
using namespace aiverse::genesis;
static int bad=0; static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what); } }
int main() {
    later::Folk f; f.who.highM=1.7; f.hand=5; f.place.warmC=23; f.place.seasonC=6; f.place.dayC=6; f.place.rainMm=800; f.place.grow=1; f.place.treeM=34; f.place.latDeg=20;
    const auto busy=avenue::row(f,10,8), quiet=avenue::row(f,.0001,8); check(busy.everyM>0 && busy.gives>busy.costs,"a busy street in the heat has its trees"); check(quiet.everyM==0,"a path hardly anybody takes has none"); check(busy.everyM>busy.crownM,"the crowns do not grow into each other"); check(busy.highM<=.6*34+1e-9,"none is taller than the land grows them");
    auto cold=f; cold.place.warmC=2; cold.place.rainMm=800; check(avenue::row(cold,10,8).everyM==0,"none in the cold"); auto bare=f; bare.place.grow=0; check(avenue::row(bare,10,8).everyM==0,"none where nothing grows"); auto sea=f; sea.who.moves=hollows::Moves::Swims; check(avenue::row(sea,10,8).everyM==0,"none under water");
    auto dry=f; dry.place.rainMm=60; const auto d=avenue::row(dry,10,8); check(d.everyM==0 || d.costs/d.crownM>busy.costs/busy.crownM,"in the dry a tree costs its water"); auto dim=f; dim.light=.2; check(avenue::lost(dim)<avenue::lost(f),"a faint sun takes less");
    check(avenue::row(f,10,16).crownM>=avenue::row(f,10,3).crownM,"a broad street has broad crowns");
    std::printf("hot %.1f m every %.1f m, %.2f h against %.2f; %s\n",busy.highM,busy.everyM,busy.gives,busy.costs,bad ? "FAILED" : "ok"); return bad ? 1 : 0;
}
