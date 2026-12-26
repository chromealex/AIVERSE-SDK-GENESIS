// Houses of one skin or grown ones (src/SkinsCast.h) of a people of the project as files for the scene (examples/world/Found.h, abodes_stills with MASS_FILE).
//   c++ -std=c++20 -O3 -I. -Isrc -Iexamples/world -I$AIVERSE_ROOT tools/world/skins_told.cpp -o skins_told && ./skins_told shells|bred PEOPLE OUT-DIR [SEED TRIALS CELL]        PEOPLE: tools/world/peoples_table.h
#include "../../examples/world/AbodeMass.h"
#include "../../src/SkinsCast.h"
#include "peoples_table.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
int main(int c, char** v) {
    if (c<4) { std::fputs("skins_told shells|bred PEOPLE OUT-DIR [SEED TRIALS CELL]\n",stderr); return 2; } using namespace aiverse::genesis; const std::string what=v[1]; const int seed=c>4 ? std::atoi(v[4]) : 1, trials=c>5 ? std::atoi(v[5]) : 0; const double cell=c>6 ? std::atof(v[6]) : .07;
    for (const auto& r:peoples::rows()) { if (std::string(r.id)!=v[2]) continue; auto place=peoples::made(r).site; int n=0;
        const auto tell=[&](genesis::world::mass::Raised up, const std::array<double,6>& b, const std::string& name) { const std::size_t was=up.skin.face.size(); up.skin=genesis::world::abode::slim(up.skin,28000,.008); std::vector<std::uint8_t> o; skins::ground(b,std::uint32_t(seed)).write(o); up.write(o); const std::string to=std::string(v[3])+"/"+r.id+"-"+name+".mass"; std::ofstream(to,std::ios::binary).write(reinterpret_cast<const char*>(o.data()),std::streamsize(o.size())); std::printf("%s: %zu faces of %zu, %.1f x %.1f x %.1f m, %.0f kB\n",to.c_str(),up.skin.face.size(),was,b[3]-b[0],b[4]-b[1],b[5],o.size()/1e3); std::fflush(stdout); };
        if (what=="shells") for (const auto& a:shells::offers(place,std::uint64_t(seed),trials>0 ? trials : 4000,8)) { const shells::Form f(a.fine.site,a.fine.kept.plan); tell(skins::raised(f,cell),f.box,"shell"+std::to_string(n++)); }
        else for (const auto& f:bred::live(place,bred::Nature::of(place),std::uint64_t(seed),trials>0 ? trials : 260)) tell(skins::raised(f,cell),skins::box(f.house),bred::kNames[std::size_t(f.way.come)]);
        return 0; }
    std::fprintf(stderr,"no people %s\n",v[2]); return 2;
}
