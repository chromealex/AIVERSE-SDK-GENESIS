// The way to the animals of an invented sea (examples/planet/Shoal.h): from any place over Pandora, whose coasts are steep, there is a place to dive at.
#include "../examples/planet/Imagine.h"
#include "../examples/planet/Shoal.h"
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace genesis::planet;

int main(int argc, char** argv) {
    std::ifstream films(argc>1 ? argv[1] : "examples/site/films/systems.json"); const std::string told{std::istreambuf_iterator<char>(films),{}};
    const auto at=told.find("\"numbers\"",told.find("\"id\":\"film-pandora\"")); if (at==std::string::npos) { std::puts("shoal: no Pandora in the list"); return 1; }
    const std::size_t from=told.find('{',at); std::size_t to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; }
    const auto o=imagine(told.substr(from,to-from+1),1024); const auto s=open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}});
    int bad=0, all=0; double most=0;
    for (int lat=-60;lat<=60;lat+=30) for (int lon=-180;lon<180;lon+=60) {
        ++all; Shoal p; const Vec eye=direction(lat,lon); if (!shoal(*s,eye,p)) { ++bad; std::printf("shoal: nothing from %d %d\n",lat,lon); continue; }
        const double bed=s->sea()-s->height(p.at,2); if (bed<12 || bed>24 || s->warmth(p.at)<3) { ++bad; std::printf("shoal: from %d %d a bed at %.1f m, %.0f C\n",lat,lon,bed,s->warmth(p.at)); }
        most=std::max(most,std::acos(std::clamp(dot(eye,p.at),-1.,1.))*s->radius()/1000);
    }
    // The open deep for the giants (Leviathan.h): when one is found, water stands over it and half a kilometre around it.
    int deeps=0; for (int lat=-50;lat<=50;lat+=50) for (int lon=-150;lon<180;lon+=100) {
        Shoal p; if (!deep(*s,direction(lat,lon),p)) continue; ++deeps; const Vec e=normalize(cross(Vec{0,1,0},p.at)), n=cross(p.at,e);
        for (int k=0;k<6;++k) { const double a=k*kPi/3; const double bed=s->sea()-s->height(normalize(p.at+(e*std::cos(a)+n*std::sin(a))*((k ? 350. : 0.)/s->radius())),2); if (bed<350) { ++bad; std::printf("deep: from %d %d a bed at %.0f m\n",lat,lon,bed); } } }
    std::printf("deep: found from %d of 12 places\n",deeps); if (!deeps) ++bad;
    std::printf("shoal: %d places, %d faults, the farthest over %.0f km\n",all,bad,most); return bad!=0;
}
