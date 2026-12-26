// The house of a people of the project (src/Hollows.h) as a file for the scene (examples/world/Found.h, abodes_stills with MASS_FILE).
//   c++ -std=c++20 -O3 -I. -Isrc -Iexamples/world -I$AIVERSE_ROOT tools/world/hollows_told.cpp -o hollows_told && ./hollows_told PEOPLE OUT.mass [SEED TRIALS CELL MOST]        PEOPLE: tools/world/peoples_table.h
#include "../../examples/world/AbodeMass.h"
#include "../../src/HollowsCast.h"
#include "../../src/ThingsCast.h"
#include "peoples_table.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
int main(int c, char** v) {
    if (c<3) { std::fputs("hollows_told PEOPLE OUT.mass [SEED TRIALS CELL MOST]\n",stderr); return 2; } using namespace aiverse::genesis; const auto now=[] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    for (const auto& r:peoples::rows()) { if (std::string(r.id)!=v[1]) continue; const int seed=c>3 ? std::atoi(v[3]) : 7; double t=now(); const auto h=peoples::settle(r,std::uint64_t(seed),c>4 ? std::atoi(v[4]) : 8000); const double search=now()-t; if (h.kept.plan.all.empty()) { std::puts("no house pays"); return 1; }
        t=now(); hollows::Solid q(h.site,h.kept.plan); auto up=hollows::raised(q,c>5 ? std::atof(v[5]) : 0); things::Limbs limbs; limbs.legs=r.legs; limbs.crust=r.crust; const auto who=things::people(h.site,limbs); int lost=0; const auto all=things::furnish(q,who,std::uint64_t(seed),&lost); up.held=things::held(all,who,hollows::middle(q),std::uint64_t(seed)); const auto ground=hollows::ground(q,std::uint32_t(seed)); const double cast=now()-t; const std::size_t was=up.skin.face.size(); t=now(); up.skin=genesis::world::abode::slim(up.skin,c>6 ? std::size_t(std::atoi(v[6])) : 28000,.008);
        std::vector<std::uint8_t> o; ground.write(o); up.write(o); std::ofstream(v[2],std::ios::binary).write(reinterpret_cast<const char*>(o.data()),std::streamsize(o.size())); double low=0; for (const auto& p:h.kept.plan.all) low=std::min(low,p.z);
        std::printf("%s: search %.1f s, cast %.1f s, thinned %.1f s; %zu faces of %zu, %zu poles, %zu sheets, %zu ways; %.0f kB; %.1f x %.1f x %.1f m, up %.1f, sunk %.1f; wall %d cover %d shell %d clear %d leaf %d, %d live there\n",r.id,search,cast,now()-t,up.skin.face.size(),was,up.poles.size(),up.leaves.size(),up.skin.ways.size(),o.size()/1e3,q.box[3]-q.box[0],q.box[4]-q.box[1],q.box[5],q.loft,low,int(q.wall),int(q.cover),int(q.shell),h.site.base.clear,h.site.base.leaf,h.site.life.heads);
        for (const auto& e:all) std::printf("  %s%s: %s\n",things::told(e).c_str(),!e.placed ? " (no room)" : e.indoors ? "" : " (outside)",things::because(e,who).c_str()); if (lost) std::printf("  %d of %zu found no place\n",lost,all.size()); return 0; }
    std::fprintf(stderr,"no people %s\n",v[1]); return 2; }
