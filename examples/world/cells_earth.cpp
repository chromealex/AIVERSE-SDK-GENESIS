// The search of src/Cells.h on the Earth: places with their weather, ground and stuffs, and nothing about what people built there (docs/earth-houses.md).
//   cells_earth list
//   cells_earth PLACE SEED TRIALS        what the search comes to; a line of JSON
//   cells_earth PLACE known              the same place with the house that was built there, put together by hand, for judge() alone
// Weather is of a real station, rounded; what a stuff is and costs comes from src/Fabric.h. Hands are the same everywhere: fire, no metal, no kiln, no glass.
// Eight people share the thing, everywhere, so that their number tells nothing.
#include "Cells.h"
#if __has_include("Pieces.h")
#include "Pieces.h"      // bricks, cut stone and sods, where the model knows them
#define PIECES 1
#endif
#if __has_include("Woods.h")
#include "Woods.h"      // what grows about the place, cut for fires and houses alike
#define WOODS 1
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>

namespace {
using namespace aiverse::genesis; using cells::Block; using cells::Site; using fabric::Kind;
struct Spot { const char *id, *where, *known; double warm, under, season, day, wind, storm, rain, clear, hPa, soil, rock, quake, beasts; bool trees, plants, ice; dig::Kind ground; bool wool; double fuel, stay; };
// warm: mean of the year or of the months they stay; season: half of the way from the coldest month to the warmest; day: half of the swing of a day, degrees C. under: deep in the ground, a little warmer than the year; under the snow house is the sea. fuel: hours for a megajoule. stay: years in one place, from what they live on.
constexpr Spot kSpots[]{
    {"arctic","Igloolik, camp of the winter hunt on the sea ice","snow house",-27,-3,5,3,4.5,25,60,.6,1010,.4,.2,.01,.3,false,false,true,dig::Kind::Frozen,false,.5,.1},
    {"tundra","Point Barrow, village of whalers","house of turf over a dug floor",-11,-9,16,3,5.5,28,115,.45,1012,.4,.1,.01,.4,false,true,true,dig::Kind::Frozen,false,.5,15},
    {"desert","Kharga, oasis farmers","rooms of mud with thick walls",25,26,9,8.5,3.5,25,2,.95,1008,4,.1,.02,.2,false,true,false,dig::Kind::Loam,false,.3,25},
    {"nomads","Negev, herders on the move","tent of woven hair",19,20,8,7,3.5,25,90,.85,960,1.5,.3,.03,.3,false,true,false,dig::Kind::Loam,true,.2,.12},
    {"matmata","Matmata, soft hills at the edge of the Sahara","rooms cut round a sunken yard",20,21,9,6.5,4,25,220,.8,960,12,.1,.02,.3,false,true,false,dig::Kind::Soft,false,.2,40},
    {"rainforest","Manaus, gardens in the forest","roof of leaves on poles, open sides",27,27,.9,4.5,1.8,22,2300,.4,1005,6,.02,.01,.8,true,true,false,dig::Kind::Clay,false,.05,6},
    {"steppe","Central Mongolia, herders on the move","round tent of felt on a lattice",-1,1,20,6.5,3.5,27,250,.7,870,1.5,.2,.03,.4,false,true,false,dig::Kind::Loam,true,.15,.2},
    {"loess","Yan'an, millet farmers on loess","rooms cut into the slope",9.5,11,14.5,6.5,2,20,520,.6,905,30,.02,.05,.3,false,true,false,dig::Kind::Soft,false,.15,40},
    {"altiplano","Puno, farmers and herders at 3800 m","stone or earth walls under thatch",8.5,10,2.3,7.5,3,22,720,.55,645,1,.4,.08,.2,false,true,false,dig::Kind::Loam,true,.3,40},
    {"oakwoods","Lower Rhine, first farmers in the woods","long house of posts, wattle, clay and thatch",10,10.5,8,4.5,3.5,30,780,.35,1013,3,.05,.01,.5,true,true,false,dig::Kind::Loam,false,.05,25},
};
const Spot* find(const char* id) { for (const auto& s:kSpots) if (!std::strcmp(s.id,id)) return &s; return nullptr; }

#ifdef WOODS
#define WALK(t) (t).woodKm,(t).stalkKm
#else
#define WALK(t) -1.,-1.
#endif
Site site(const Spot& k) {
    Site s; auto& p=s.place; p.warmC=k.warm; p.groundC=k.under; p.seasonC=k.season; p.dayC=k.day; p.windMps=k.wind; p.stormMps=k.storm; p.rainMm=k.rain; p.clear=k.clear; p.airPa=k.hPa*100; p.airDense=p.airPa/287/(273.15+k.warm); p.sunK=8*k.clear*1.6; p.soilM=k.soil; p.rock=k.rock; p.quake=k.quake; p.beasts=k.beasts; p.column=p.airPa/p.gravity/10; p.trees=k.trees ? .6 : 0; p.grow=(k.trees ? 1 : k.plants ? .4 : 0)*std::clamp((k.rain-120)/480,.02,1.);
    auto& t=s.time; t.hand=1; t.patience=23; t.stay=k.stay; t.spare=.3; t.indoor=.2; t.people=k.stay>2 ? 120 : 30; t.foodHours=.9*shelter::kHours/(s.body.watts*shelter::kYear/1e6); t.fuelHours=k.fuel; t.haulKm=k.stay<1 ? .4 : .8; if (k.wool && k.stay<1) { t.carryHours=.7; t.carryKg=100; }      // one herder leads three pack animals with 120 kg each at a walk, a household of eight has four of them: estimates
   
#ifdef WOODS
    // Then the walk for the next load says what fire costs, not the table: .05 hours a megajoule with trees at the door. Those who move leave the place to itself; villages have others half a day away.
    if (k.trees || k.plants) { t.fuelHours=.05; woods::Take take; take.people=t.people; take.years=k.stay; take.build=take.straw=25; take.roomKm2=80; take.fields=k.stay<1 ? 0 : .4; woods::settle(t,p,s.body,take); }
#endif
    s.people=8; cells::Hands h; h.fire=true; h.trees=k.trees; h.plants=k.plants; h.ice=k.ice; h.stone=k.rock>.02; h.wool=k.wool; s.soil=k.ground; 
#ifdef WOODS
    if (k.trees || k.plants) { h.stemM=woods::stem(p); h.sod=woods::sod(p); } h.ice=k.ice && woods::snow(p,t);
#endif
    s.have=cells::stuffs(h,s.body.heightM/4.5,t.fuelHours,k.ground,k.rain);
#ifdef PIECES
    pieces::lay(s,h,s.body.heightM/4.5);
#endif

    return s;
}

// ---- what was built there, for judge() alone; the search never sees it --------------------------------------------------------------------------------------
/// Of a kind the heaviest way to lay it, or the lightest.
int stuff(const Site& s, Kind k, bool tight=true, bool light=false) { int o=0; for (std::size_t i=0;i<s.have.size();++i) if (const auto& m=s.have[i];m.kind==k && !m.own && !m.from && !m.moves && m.tight==tight && (!o || (m.dense<s.have[std::size_t(o-1)].dense)==light)) o=int(i)+1; return o; }
using In=std::function<bool(double,double,double)>;
void fill(Block& b, int k, const In& in) { for (int z=1;z<b.nz-1;++z) for (int y=1;y<b.ny-1;++y) for (int x=1;x<b.nx-1;++x) if (in((x+.5-b.nx/2.)*b.c,(y+.5-b.ny/2.)*b.c,(z+.5-b.ground)*b.c)) b.s[std::size_t(b.at(x,y,z))]=std::uint8_t(k); }
Block known(const Spot& k, const Site& s) {
    Block b=cells::ground(s,22,12,std::strcmp(k.id,"matmata") && std::strcmp(k.id,"loess") ? 6 : 11); const std::string id=k.id; const double c=b.c; const auto round=[](double x, double y, double z) { return std::sqrt(x*x+y*y+z*z); };
    if (id=="arctic") { const int ice=stuff(s,Kind::Ice,true,true); fill(b,ice,[&](double x, double y, double z) { return z>0 && round(x,y,z)<2.4; }); fill(b,ice,[&](double x, double y, double z) { return z>0 && z<3*c && y>-2*c && y<c && x>1.6 && x<3.6; }); fill(b,0,[&](double x, double y, double z) { return z>0 && round(x,y,z)<1.95; }); fill(b,ice,[&](double x, double y, double z) { return z>0 && z<(x<.4 ? 2 : 1)*c && x<.8 && round(x,y,z)<1.95; }); fill(b,0,[&](double x, double y, double z) { return z<2*c && z>-c && y>-c && y<0 && x>.7 && x<3.9; }); }
    else if (id=="tundra") { const int turf=stuff(s,Kind::Turf), roof=stuff(s,Kind::Woven,false); fill(b,turf,[&](double x, double y, double z) { return z>0 && z<4*c && std::fabs(x)<2.7 && std::fabs(y)<2.7; }); fill(b,0,[&](double x, double y, double z) { return z>-2*c && z<4*c && std::fabs(x)<1.9 && std::fabs(y)<1.9; }); fill(b,roof,[&](double x, double y, double z) { return z>3*c && z<4*c && std::fabs(x)<2.7 && std::fabs(y)<2.7; }); fill(b,turf,[&](double x, double y, double z) { return z>4*c && z<5*c && std::fabs(x)<2.7 && std::fabs(y)<2.7; }); fill(b,0,[&](double x, double y, double z) { return z>-2*c && z<c && std::fabs(y)<c && x>1 && x<4; }); }
    else if (id=="desert" || id=="altiplano" || id=="oakwoods") { const bool sand=id=="desert"; const int wall=id=="oakwoods" ? stuff(s,Kind::Woven) : stuff(s,id=="desert" ? Kind::Cob : Kind::Rubble), beam=stuff(s,k.trees ? Kind::Timber : Kind::Woven,false), roof=stuff(s,sand ? Kind::Cob : Kind::Thatch); const double w=2.65, in=id=="oakwoods" ? 2.27 : 1.9;
        fill(b,wall,[&](double x, double y, double z) { return z>0 && z<6*c && std::fabs(x)<w && std::fabs(y)<w; }); fill(b,0,[&](double x, double y, double z) { return z>0 && z<6*c && std::fabs(x)<in && std::fabs(y)<in; }); fill(b,beam,[&](double x, double y, double z) { return z>6*c && z<7*c && std::fabs(x)<w && std::fabs(y)<w; }); fill(b,roof,[&](double x, double y, double z) { return z>7*c && z<8*c && std::fabs(x)<w && std::fabs(y)<w; }); fill(b,0,[&](double x, double y, double z) { return z>0 && z<5*c && std::fabs(y)<c && x>1; }); }
    else if (id=="nomads") { const int hide=stuff(s,Kind::Felt), pole=stuff(s,Kind::Woven,false,true); fill(b,pole,[&](double x, double y, double z) { return z>4*c && z<5*c && std::fabs(x)<2.3 && std::fabs(y)<2.3; }); fill(b,hide,[&](double x, double y, double z) { return z>5*c && z<6*c && std::fabs(x)<2.3 && std::fabs(y)<2.3; }); fill(b,hide,[&](double x, double y, double z) { return z>0 && z<5*c && x<-1.9 && x>-2.3 && std::fabs(y)<2.3; }); fill(b,pole,[&](double x, double y, double z) { return z>0 && z<5*c && x>1.9 && x<2.3 && std::fabs(y)>1.9 && std::fabs(y)<2.3; }); }
    else if (id=="matmata") { fill(b,0,[&](double x, double y, double z) { return z>-7*c && std::fabs(x)<1.6 && std::fabs(y)<1.6; }); fill(b,0,[&](double x, double y, double z) { return z>-7*c && z<-1*c && std::fabs(y)<.8 && x>1 && x<3.9; }); fill(b,0,[&](double x, double y, double z) { return z>-7*c && z<-2*c && std::fabs(y)<1.2 && x<-1 && x>-3.9; }); for (int i=0;i<7;++i) fill(b,0,[&](double x, double y, double z) { return x>1.5+i*c && x<1.5+(i+1)*c && y>-1.6 && y<-1.6+2*c && z>(i-7)*c; }); }
    else if (id=="loess") { fill(b,0,[&](double x, double, double z) { return z>-8*c && x>1.2; }); fill(b,0,[&](double x, double y, double z) { return z>-8*c && x>-3.4 && x<1.5 && std::fabs(y)<1.35 && z<-8*c+1.4+std::sqrt(std::max(0.,1.35*1.35-y*y)); }); const int wall=stuff(s,Kind::Cob); fill(b,wall,[&](double x, double y, double z) { return z>-8*c && z<-c && x>.8 && x<1.2 && std::fabs(y)<1.35 && !(y<.1 && y>-.7 && z<-3*c) && !(y>.35 && y<1.1 && z>-6*c && z<-4*c); }); for (int step=0;step<8;++step) fill(b,1,[&](double x, double y, double z) { return x>1.9 && y>3.7-(step+1)*2*c && y<3.7-step*2*c+c && x<3.1 && z<(-step)*c; }); }
    else if (id=="rainforest") { const int post=stuff(s,Kind::Timber), beam=stuff(s,Kind::Timber,false), leaf=stuff(s,Kind::Thatch); for (int i=0;i<9;++i) fill(b,post,[&](double x, double y, double z) { return z>0 && z<5*c && std::fabs(x-(i%3-1)*1.9)<c*.5 && std::fabs(y-(i/3-1)*1.9)<c*.5; }); fill(b,beam,[&](double x, double y, double z) { return z>5*c && z<6*c && std::fabs(x)<2.7 && std::fabs(y)<2.7; }); fill(b,leaf,[&](double x, double y, double z) { return z>6*c && z<7*c && std::fabs(x)<2.7 && std::fabs(y)<2.7; }); }
    else if (id=="steppe") { const int hide=stuff(s,Kind::Felt), pole=stuff(s,Kind::Woven,false,true); const auto shell=[&](double r) { return [=](double x, double y, double z) { return z>0 && std::hypot(x,y)<r && z<4*c+(r-2.1)+std::max(0.,2.1-std::hypot(x,y))*.45; }; }; fill(b,hide,shell(2.9)); fill(b,pole,shell(2.5)); fill(b,0,shell(2.1)); fill(b,0,[&](double x, double y, double z) { return z>0 && z<4*c && std::fabs(y)<c && x>1; }); fill(b,0,[&](double x, double y, double z) { return z>2 && std::hypot(x,y)<c; }); }
    return b;
}
}

int main(int argc, char** argv) {
    if (argc<2 || !std::strcmp(argv[1],"list")) { for (const auto& k:kSpots) std::printf("%-11s %s\n",k.id,k.where); return 0; }
    const Spot* k=find(argv[1]); if (!k || argc<3) return 2; const Site s=site(*k); const bool told=!std::strcmp(argv[2],"known"); Block b; cells::Verdict v; int tried=0;
    if (told) { std::fprintf(stderr,"%s fuel %.3f wood %.2f km stalks %.2f km\n",k->id,s.time.fuelHours,WALK(s.time)); b=known(*k,s); v=cells::judge(s,b); } else { const int trials=argc>3 ? std::atoi(argv[3]) : 9000; const auto seed=std::uint64_t(std::atoi(argv[2])); const auto r=cells::opened(s,cells::tidy(s,cells::live(s,cells::ground(s,22,12,k->soil>8 ? 11 : 6),std::uint64_t(std::atoi(argv[2])),trials,trials/3)),seed); b=r.block; v=r.verdict; tried=r.tried; }
    std::printf("{\"place\":\"%s\",\"where\":\"%s\",\"known\":\"%s\",\"seed\":\"%s\",\"nx\":%d,\"ny\":%d,\"nz\":%d,\"ground\":%d,\"c\":%.4f,\"tried\":%d,\"net\":%.0f,\"gives\":%.0f,\"cost\":%.0f,\"build\":%.0f,\"waits\":%.4f,\"dug\":%.1f,\"laid\":%.1f,\"kg\":%.0f,\"sleepers\":%.1f,\"night\":%.1f,\"noon\":%.1f,\"lux\":%.0f,\"head\":%.2f,\"over\":%.2f,\"worst\":%.2f,\"loose\":%.0f,\"need\":[",k->id,k->where,k->known,argv[2],b.nx,b.ny,b.nz,b.ground,b.c,tried,v.net,v.gives,v.cost,v.build,v.waits,v.dug,v.laid,v.kg,v.sleepers,v.nightC,v.noonC,v.lux,v.headM,v.over,v.worst,v.loose);
    for (int i=0;i<cells::kNeeds;++i) std::printf("%s%.0f",i ? "," : "",v.need[std::size_t(i)]); std::printf("],\"kinds\":["); for (std::size_t i=0;i<s.have.size();++i) std::printf("%s[%d,%.3f,%d]",i ? "," : "",int(s.have[i].kind),s.have[i].fill,int(s.have[i].tight)); std::printf("],\"s\":["); for (int i=0;i<b.size();++i) std::printf("%s%d",i ? "," : "",int(b.s[std::size_t(i)])); std::printf("]}\n");
}
