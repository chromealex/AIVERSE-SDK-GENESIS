// How a village of a people comes to be, year by year (src/Dwell.h, docs/dwell.md): the numbers of a planet come in, one JSON goes out; tools/world/dwell_map.py draws it.
//   dwell_told SEED YEARS STEP out.json [START] < numbers.json      a made-up valley; START: years after they first stay in one place, 0
#include "DwellSite.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    using namespace aiverse::genesis; if (argc<5) { std::fprintf(stderr,"dwell_told SEED YEARS STEP out.json [START]\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const auto s=::genesis::world::shelterSite(::genesis::planet::Json(numbers)); if (!s.present) return 0; const auto folk=::genesis::world::dwellFolk(s); if (folk.planted>1e8) { std::puts("they never stay in one place"); return 0; }
    const ::genesis::world::Valley v{unsigned(std::atoi(argv[1]))}; const auto land=dwell::land(140,5,[&](double x, double y) { return v.high(x,y); },[&](double x, double y) { return v.water(x,y); },[&](double x, double y) { return v.good(x,y); });
    const double from=folk.planted+(argc>5 ? std::atof(argv[5]) : 0); const auto o=dwell::live(land,folk.people,::genesis::world::dwellLives(s,folk),from,from+std::atof(argv[2]),std::atof(argv[3]));
    std::FILE* f=std::fopen(argv[4],"w"); if (!f) return 1; const auto list=[&](const auto& all, const auto& one) { std::fputc('[',f); bool first=true; for (const auto& a:all) { if (!first) std::fputc(',',f); first=false; one(a); } std::fputc(']',f); }; const auto point=[&](const std::array<float,2>& p) { std::fprintf(f,"[%.1f,%.1f]",p[0],p[1]); };
    std::fprintf(f,"{\"n\":%d,\"c\":%g,\"high\":",land.n,land.c); list(land.high,[&](float h) { std::fprintf(f,"%.2f",h); }); std::fputs(",\"wet\":",f); list(land.wet,[&](float h) { std::fprintf(f,"%.2f",h); });
    std::fputs(",\"sites\":",f); list(o.sites,[&](const dwell::Site& a) { const auto n=dwell::name(a), w=dwell::because(a); std::fprintf(f,"{\"id\":%d,\"x\":%.2f,\"y\":%.2f,\"turn\":%.3f,\"wide\":%.2f,\"deep\":%.2f,\"high\":%.2f,\"below\":%.2f,\"from\":%.0f,\"to\":%.0f,\"users\":%d,\"storeys\":%d,\"needs\":%d,\"shell\":%d,\"glory\":%.0f,\"name\":\"%s\",\"why\":\"%s\"}",a.id,a.x,a.y,a.turn,a.wide,a.deep,a.high,a.below,a.from,a.to,a.users,a.storeys,int(a.needs),int(a.shell),a.glory,n.ru,w.ru); });
    std::fputs(",\"ways\":",f); list(o.ways,[&](const dwell::Way& w) { std::fprintf(f,"{\"w\":%.2f,\"p\":%.0f,\"paved\":%d,\"bridge\":%d,\"from\":%.0f,\"to\":%.0f,\"line\":",w.width,w.passes,int(w.paved),int(w.bridge),w.from,w.to); list(w.line,point); std::fputc('}',f); });
    std::fputs(",\"rings\":",f); list(o.rings,[&](const dwell::Ring& r) { std::fprintf(f,"{\"from\":%.0f,\"to\":%.0f,\"high\":%.1f,\"line\":",r.from,r.to,r.high); list(r.line,point); std::fputs(",\"gates\":",f); list(r.gates,point); std::fputc('}',f); });
    std::fputs(",\"events\":",f); list(o.events,[&](const dwell::Event& e) { std::fprintf(f,"[%.0f,\"%s\"]",e.year,e.ru.c_str()); }); std::fputs(",\"years\":",f); list(o.years,[&](const dwell::Year& y) { std::fprintf(f,"[%.0f,%d,%d,%d,%d]",y.year,y.people,y.houses,y.shared,y.left); }); std::fputs("}\n",f); std::fclose(f);
    std::printf("planted %.0f births %.4f hand-watch: beasts %.2f bond %.2f rival %.2f\n",folk.planted,folk.people.births,s.place.beasts,folk.people.mores.bond,folk.people.mores.rival);
    const auto lives=::genesis::world::dwellLives(s,folk); for (std::size_t i=0;i<o.years.size();i+=std::max<std::size_t>(1,o.years.size()/12)) { const auto& y=o.years[i]; const auto q=lives(y.year,y.landHours); std::printf("%6.0f people %4d houses %3d shared %2d left %3d here %6.0f away %6.0f land %.2f walk %4.0f ways %5.0f paved %5.0f | hand %.1f stay %.0f field %.0f heads %.1f %.1fx%.1f st %d h %.0f lasts %.0f\n",y.year,y.people,y.houses,y.shared,y.left,y.hereNet,y.awayNet,y.landHours,y.walk,y.wayM,y.pavedM,q.time.hand,q.time.stay,q.fieldM2,q.house.heads,q.house.wide,q.house.deep,q.house.storeys,q.house.hours,q.house.lasts); }
    for (const auto& e:o.events) std::printf("  %6.0f %s\n",e.year,e.ru.c_str());
}
