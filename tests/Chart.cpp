// The dry land of a planet cut into lands out of its map (src/Chart.h). `chart 7` draws the lands of the planet of seed 7.
#include "../src/Chart.h"
#include "../src/Decline.h"
#include "../src/Globe.h"
#include "Peoples.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <set>
#include <string>
using namespace aiverse::genesis;
namespace {
struct Flat { int w=256, h=128; std::vector<float> height, rain, temperature, trees; };
/// A planet drawn by hand: `up` gives the height at a latitude and longitude, 0 or less is sea.
Flat flat(const std::function<double(double,double)>& up) { Flat m; for (int y=0;y<m.h;++y) for (int x=0;x<m.w;++x) { const double lat=90-(y+.5)/m.h*180, lon=(x+.5)/m.w*360-180; m.height.push_back(float(up(lat,lon))); m.rain.push_back(900); m.temperature.push_back(float(28-std::fabs(lat)*.5)); m.trees.push_back(.5f); } return m; }
globe::Maps planet(std::uint64_t seed, int width) { globe::Input in; in.width=width; in.seed=seed; auto& e=in.planet.env; e.gravity_mg=1000; e.pressure_Pa=101325; e.oxygen_permille=210; e.temperature_C=15; e.light_permille=1000; e.ocean_permille=710; e.rain_mm=900; e.carbon_ppm=400; return globe::make(in); }
int count(const chart::Map& m, const std::function<bool(const barter::Border&)>& f) { int n=0; for (const auto& b:m.borders) n+=f(b); return n; }
}
int main(int argc, char** argv) {
    int bad=0; const auto need=[&](bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED: %s\n",what); } };
    if (argc>1) { const auto m=chart::cut(planet(std::strtoull(argv[1],nullptr,10),1024),6371); if (!m) { std::puts("нет земли, где что-то растёт"); return 1; }
        for (int y=0;y<m->h;y+=8) { std::string s; for (int x=0;x<m->w;x+=4) { const int n=m->of[std::size_t(y)*std::size_t(m->w)+std::size_t(x)]; s+=n<0 ? '.' : char('A'+n); } std::puts(s.c_str()); }
        for (int i=0;i<chart::kLands;++i) { const auto& p=m->lands[std::size_t(i)]; std::printf("%c  широта %4.0f, долгота %4.0f: дождь %.0f мм, %.0f °C, уклон %.3f, лес %.2f, %.2f млн км²\n",'A'+i,p.lat,p.lon,p.rain,p.warm,p.slope,p.trees,p.km2/1e6); }
        for (const auto& b:m->borders) std::printf("%c и %c: путь %.0f км, открытого моря %.0f%s\n",'A'+b.a,'A'+b.b,b.km,b.gap,b.coast ? ", вдоль берега" : ""); return 0; }
    // Whatever the planet: every land feeds somebody and has neighbours, all of them hang together over land and sea, and no land is lost or counted twice.
    const auto whole=[&](const chart::Map& m) { std::array<int,chart::kLands> root{}; for (int i=0;i<chart::kLands;++i) root[std::size_t(i)]=i; std::set<std::pair<int,int>> seen; for (const auto& b:m.borders) { need(b.a<b.b && seen.insert({b.a,b.b}).second,"a border twice"); need(b.km>0 && b.km<1e6 && b.gap>=0 && b.gap<=b.km && b.folk>=0 && b.folk<=1.0001,"a border out of all measure"); const int from=root[std::size_t(b.b)], to=root[std::size_t(b.a)]; for (auto& r:root) if (r==from) r=to; } for (int r:root) need(r==root[0],"a land that nobody can reach"); for (const auto& p:m.lands) need(p.km2>0 && p.gives>0 && p.gives<=p.km2*1.05 && p.rain>0 && p.slope>=0 && p.flat>0 && p.flat<=1,"a land with nothing on it"); };
    // Two masses with an ocean between them; a high range cuts the greater one.
    { const auto m=chart::cut(flat([](double lat, double lon) { const bool west=lon>-120 && lon<-80 && std::fabs(lat)<40, east=lon>0 && lon<80 && std::fabs(lat)<40; if (!west && !east) return -3000.; return std::fabs(lon-40)<4 ? 3000+2500*std::sin(lat*2)*std::sin(lon*3) : 200.; }),6371); need(bool(m),"nothing cut"); if (m) { whole(*m);
        const auto west=[&](int i) { return m->lands[std::size_t(i)].lon<-60; }; int n=0; for (int i=0;i<chart::kLands;++i) n+=west(i); need(n>=7 && n<=9,"a mass does not get its share of the lands"); double narrow=1e18; for (const auto& b:m->borders) if (west(b.a)!=west(b.b)) narrow=std::min(narrow,b.gap); need(narrow>6000 && narrow<9500,"the ocean is not as wide as it is");
        need(count(*m,[&](const auto& b) { return west(b.a)==west(b.b) && b.gap==0; })>20,"lands that touch do not know it"); const auto side=[&](int i) { return m->lands[std::size_t(i)].lon<40; }; double over=0, along=0; int o=0, a=0; for (const auto& b:m->borders) if (!west(b.a) && !west(b.b) && b.gap==0) { if (side(b.a)!=side(b.b)) { over+=b.km; ++o; } else { along+=b.km; ++a; } } need(o>0 && a>0 && over/o>along/a,"a range is no harder to cross than a plain");
        double least=1e18, most=0; for (const auto& p:m->lands) { least=std::min(least,p.gives); most=std::max(most,p.gives); } need(most<least*3,"one land feeds many times more than another"); } }
    // A strait is a small thing beside an ocean; a planet without ground, or without rain, is cut into nothing.
    { const auto m=chart::cut(flat([](double lat, double lon) { return std::fabs(lat)<40 && std::fabs(lon)<60 && std::fabs(lon)>2 ? 200. : -3000.; }),6371); need(bool(m),"nothing cut"); if (m) { whole(*m); need(count(*m,[&](const auto& b) { return b.gap>250 && b.gap<500; })>=2,"nobody looks over the strait"); }
        need(!chart::cut(flat([](double,double) { return -10.; }),6371),"lands in the sea"); auto dry=flat([](double,double) { return 100.; }); for (auto& r:dry.rain) r=0; need(!chart::cut(dry,6371),"lands where nothing grows"); }
    // Planets as they are drawn, and a people that lives on one of them.
    for (std::uint64_t seed:{3,7}) { const auto maps=planet(seed,256); const auto m=chart::cut(maps,6371), again=chart::cut(maps,6371); need(m && again && m->of==again->of,"another cut of the same planet"); if (!m) continue; whole(*m); double all=0; for (const auto& p:m->lands) all+=p.km2; need(all>2e7 && all<1.6e8,"more ground than there is");
        for (const auto& p:peoples::all()) if (std::string(p.name)=="Earth") { decline::Tale tale; const auto s=choice::live(decline::with(phenomena::with(p.home,p.seed),p.seed,&tale,{},true,&*m),-10000,3000); int fought=0, reached=0; for (const auto& e:tale.met.events) { fought+=e.what==among::What::War; reached+=e.what==among::What::Reached; } need(!tale.rows.empty() && tale.rows.back().people>1e6 && fought>0 && reached>0 && tale.met.ill>0,"nobody lives on the map"); std::printf("planet %d: %.0f M km2, %zu borders, off it in %.0f\n",int(seed),all/1e6,m->borders.size(),choice::upYear(s)); } }
    std::puts(bad ? "chart: FAILED" : "chart: ok"); return bad!=0;
}
