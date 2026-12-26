// What is promised of the ground round houses a people came to by itself: its people live in them (AtHome.h), their feet leave trails from the doors that go round the houses of others (Dwellers::worn),
// the edges of the roofs get to the scene with them (abode::Rim), and rain drips off these as the pull of the planet will have it (src/Drip.h).
//   world_trails systems.json PLANET YEAR FILE.houses [great | v]      great: with great houses among them, see below; v: tells which houses are walked through; MAP=out.pgm in the environment: what feet have worn
#include "TownshipOf.h"
#include "../planet/Imagine.h"
#include "../../src/Drip.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
namespace gw=genesis::world; namespace gp=genesis::planet; namespace ab=genesis::world::abode; namespace dr=aiverse::genesis::drip;
static int bad=0; static void sure(bool is, const char* what) { if (!is) { std::printf("NOT: %s\n",what); ++bad; } }
static void drips() {
    const auto here=dr::edge({1,10,1,2}), light=dr::edge({.33,10,1,2}), heavy=dr::edge({2.66,10,1,2}), dry=dr::edge({1,0,0,2}), after=dr::edge({1,0,.6,2});
    sure(here.dropM>.004 && here.dropM<.0055 && here.apartM>.025 && here.apartM<.034,"drops off an eave on Earth are 4 to 5 mm wide and about 3 cm apart"); sure(light.dropM>here.dropM && here.dropM>heavy.dropM && light.apartM>here.apartM && here.apartM>heavy.apartM,"the weaker the pull, the larger the drops and the farther apart");
    const auto m3=[](const dr::Edge& e) { return e.often/e.apartM*3.14159265/6*e.dropM*e.dropM*e.dropM*3.6e6/2; }; sure(std::fabs(m3(here)-12.5)<.01 && std::fabs(m3(light)-12.5)<.01,"what drips is what has fallen on the roof"); sure(dry.often==0 && after.often>0 && after.often<here.often,"a dry roof does not drip, a wet one does for a while");
    sure(dr::stands(0)==0 && dr::stands(2)<dr::stands(20) && dr::stands(2,8)>dr::stands(2) && dr::stands(1e3)<1,"puddles by the rain"); sure(gw::Dwellers::heals(-10,100)<gw::Dwellers::heals(14,800) && gw::Dwellers::heals(14,800)<gw::Dwellers::heals(25,2000),"a trail closes sooner where it is warm and wet");
}
int main(int argc, char** argv) {
    drips(); if (argc<5) { std::puts(bad ? "drops: FAILED" : "drops: ok"); return bad!=0; }
    std::ifstream in(argv[1]); const std::string told{std::istreambuf_iterator<char>(in),{}}; std::string body; for (std::size_t at=0;(at=told.find("\"numbers\"",at))!=std::string::npos;++at) { const auto from=told.find('{',at); auto to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; } const auto one=told.substr(from,to-from+1); if (gp::Json(one).word("name")==argv[2]) { body=one; break; } } if (body.empty()) { std::fprintf(stderr,"no such planet\n"); return 2; }
    std::ifstream file(argv[4],std::ios::binary); const std::string bytes{std::istreambuf_iterator<char>(file),{}}; ab::Found found; if (!found.read(reinterpret_cast<const std::uint8_t*>(bytes.data()),bytes.size()) || !found.loose) { std::fprintf(stderr,"no houses in %s\n",argv[4]); return 2; }
    // "great": a town of great houses, each for forty, twice as large as the largest of these, along streets of its own (Found::into).
    const bool great=argc>5 && std::string(argv[5])=="great"; if (great) { std::size_t k=0; for (std::size_t i=0;i<found.masses.size();++i) if (found.masses[i].nx*found.masses[i].cell>found.masses[k].nx*found.masses[k].cell) k=i; auto m=found.masses[k]; auto q=k<found.raised.size() ? found.raised[k] : genesis::world::mass::Raised{}; found.raised.resize(found.masses.size()); found.masses.push_back(std::move(m)); found.raised.push_back(std::move(q)); ab::Found::Late l; l.heads=40; l.land=600; l.built=-1e9f; found.late.push_back(l); }
    const auto o=gp::imagine(body,1024); const auto surface=gp::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); if (!surface) return 2; const double year=std::atof(argv[3]);
    const gw::Townships all(*surface,body); gw::Township plain, t; sure(all.of(0,year,plain) && all.of(0,year,t,-1,&found),"there is a town in that year"); sure(!t.homes.works.empty(),"the houses stand in it");
    int before=0, now=0, homeless=0, lost=0, moved=0; for (const auto& p:plain.plan.plots) if (p.gone>year) before+=p.sleepers;
    for (const auto& p:t.plan.plots) { if (p.gone<=year) { homeless+=p.sleepers; continue; } now+=p.sleepers; if (!p.sleepers || p.kind==aiverse::genesis::nation::Kind::Hearth) continue; bool own=false; for (const auto& w:t.homes.works) own|=(great || w.plot==p.id) && std::hypot(w.x-p.x,w.y-p.z)<1e-6 && std::hypot(p.door.x-w.x,p.door.z-w.y)<p.width; lost+=!own; moved+=own; }
    sure(great ? now>0 : before==now && homeless==0,"nobody is lost when they move"); sure(moved>0 && lost==0,"everybody goes in by the door of a house that stands");
    constexpr int side=gw::Township::kWorn;      // of a large town one square of the map is wider than a step
    const double half=t.homes.radius*gw::Township::kRound; sure(t.worn.size()==std::size_t(side)*side,"there are trails"); if (t.worn.size()!=std::size_t(side)*side) return 1;
    const auto worn=[&](double x, double y, int round=1) { int m=0; for (int j=-round;j<=round;++j) for (int i=-round;i<=round;++i) { const int a=int((x/half*.5+.5)*side)+i, b=int((y/half*.5+.5)*side)+j; if (a>=0 && b>=0 && a<side && b<side) m=std::max(m,int(t.worn[std::size_t(b*side+a)])); } return m; };
    int doors=0, trodden=0, inside=0; double bare=0; for (const auto& p:t.plan.plots) if (p.gone>year && p.sleepers && p.kind!=aiverse::genesis::nation::Kind::Hearth) { ++doors; trodden+=worn(p.door.x+.9*std::sin(p.heading),p.door.z+.9*std::cos(p.heading))>100; if (p.width>7 && std::hypot(p.door.x-p.x,p.door.z-p.z)>3) if (worn(p.x,p.z,int(1.2*side/(2*half)))>100) { ++inside; if (argc>5 && !great) std::printf("  through %.1f %.1f, %.1f m wide, its door %.1f %.1f\n",p.x,p.z,p.width,p.door.x-p.x,p.door.z-p.z); } } for (const auto v:t.worn) bare+=v/255.;
    sure(trodden>=doors*.9,"a trail begins at every door"); sure(inside<=doors*.15,"trails go round houses, not through them"); bare/=double(t.worn.size()); sure(bare>.002 && bare<(great ? .35 : .25),"trails, not a bare town");
    if (const char* out=std::getenv("MAP")) { std::ofstream f(out,std::ios::binary); f<<"P5\n"<<side<<" "<<side<<"\n255\n"; f.write(reinterpret_cast<const char*>(t.worn.data()),std::streamsize(t.worn.size())); }
    const auto parts=gw::Townships::sow(t,false); gw::Township u; const auto sent=t.packed(); sure(u.unpack(sent.data(),sent.size()),"it unpacks"); int edges=0, ways=0; for (std::size_t i=0;i<u.homes.masses.size();++i) { const auto r=ab::rim(u.homes,i); edges+=r.run>0; ways+=r.known; } sure(u.homes.rims.size()==u.homes.masses.size() && edges>0 && ways>0,"the scene knows the eaves and the ways in without the skins"); sure(great || !ab::entries(u.homes,year,1).empty(),"and the lines at the doors");
    std::printf("%s in %.0f: %zu houses, %d of %d doors with a trail, %d houses walked through, %.1f %% of the ground bare; %d of %zu forms with an eave, %d ways in: %s\n",argv[2],year,t.homes.works.size(),trodden,doors,inside,bare*100,edges,u.homes.masses.size(),ways,bad ? "FAILED" : "ok"); return bad!=0;
}
