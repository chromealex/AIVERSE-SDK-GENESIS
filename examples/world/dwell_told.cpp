// How a village of a people comes to be, year by year (src/Dwell.h, docs/dwell.md): the numbers of a planet come in, one JSON goes out; tools/world/dwell_map.py draws it.
//   dwell_told SEED YEARS STEP out.json [START] < numbers.json      a made-up valley; START: years after they first stay in one place, 0
//   dwell_told LAT,LON YEARS STEP out.json [START] < numbers.json   the real ground of that planet about that place, degrees
//   In the environment: BODY=KG:HEIGHT:GRIP[:fly] another body for the same people; BARE=1 nobody tells of trees; MASSES a file of lines KIND YEAR HEADS HOURS FILE.mass (DwellSite.h), so that they build those houses; LIST a file to write for world_found (Found.h)
#include "DwellSite.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    using namespace aiverse::genesis; if (argc<5) { std::fprintf(stderr,"dwell_told SEED YEARS STEP out.json [START]\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; auto s=::genesis::world::shelterSite(::genesis::planet::Json(numbers)); if (!s.present) return 0;
    double kg=0, tall=0, grip=0; char how[8]{}; if (const char* b=std::getenv("BODY"); b && std::sscanf(b,"%lf:%lf:%lf:%7s",&kg,&tall,&grip,how)>=3) ::genesis::world::dwellBody(s,kg,tall); auto folk=::genesis::world::dwellFolk(s); if (kg>0) { folk.people.mover.grip=grip; if (*how) folk.people.mover=grove::flyer(s.body,s.place,grip); } if (folk.planted>1e8) { std::puts("they never stay in one place"); return 0; }
    const ::genesis::world::Valley v{unsigned(std::atoi(argv[1]))};
    dwell::Land land; double lat=0, lon=0; if (std::sscanf(argv[1],"%lf,%lf",&lat,&lon)==2) {
        namespace gp=::genesis::planet; const auto m=gp::imagine(numbers,1024); const auto surface=gp::open({m.globe,m.width,m.width/2,m.relief.data(),{m.width/2,m.width/4,nullptr,m.life},{m.width/2,m.width/4,nullptr,m.ground},{},{}}); if (!surface) { std::fputs("this planet has no surface to stand on\n",stderr); return 1; }
        land=::genesis::world::Ground(*surface,lat,lon).land(140,5);
    } else land=dwell::land(140,5,[&](double x, double y) { return v.high(x,y); },[&](double x, double y) { return v.water(x,y); },[&](double x, double y) { return v.good(x,y); },[&](double x, double y) { return v.wood(x,y)*std::min(1.,s.place.trees*1.8); }); if (std::getenv("BARE")) land.wood.clear();
    const double from=folk.planted+(argc>5 ? std::atof(argv[5]) : 0); std::vector<::genesis::world::DwellMass> masses; auto lives=::genesis::world::dwellLives(s,folk); if (const char* m=std::getenv("MASSES")) { std::ifstream in(m); if (!::genesis::world::dwellMasses(in,masses)) { std::fprintf(stderr,"no houses in %s\n",m); return 1; } lives=::genesis::world::dwellWith(lives,masses); }
    const auto o=dwell::live(land,folk.people,lives,from,from+std::atof(argv[2]),std::atof(argv[3]));
    // For world_found: what stands, the ways and the walls. Common places without a block of their own kind are left out and counted.
    if (const char* to=std::getenv("LIST")) { std::ofstream out(to); int none=0; const auto line=[&](const std::vector<std::array<float,2>>& l) { for (const auto& p:l) out<<' '<<p[0]<<' '<<p[1]; out<<'\n'; };
        for (const auto& a:o.sites) { int is=a.mass; if (a.needs) { is=-1; for (std::size_t i=0;i<masses.size();++i) if ((masses[i].kind&int(a.needs))!=0 && (is<0 || (masses[i].year<=a.from && masses[i].year>=masses[std::size_t(is)].year))) is=int(i); } if (is<0) { ++none; continue; } const auto& m=masses[std::size_t(is)]; const double c=std::cos(a.turn), z=std::sin(a.turn); out<<m.file<<' '<<a.x-m.x*c+m.y*z<<' '<<a.y-m.x*z-m.y*c<<' '<<a.turn*180/3.14159265358979<<' '<<a.from<<' '<<a.to<<'\n'; }
        for (const auto& w:o.ways) if (w.line.size()>1) { out<<"way "<<w.width<<' '<<(w.paved || w.bridge ? 2 : 0)<<' '<<w.from<<' '<<w.to; line(w.line); }
        for (const auto& r:o.rings) for (std::size_t i=0;i<r.dry.size();++i) { out<<"fence "<<r.high<<' '<<r.from<<' '<<r.to<<' '<<(i ? 0 : r.gates.size()); if (!i) for (const auto& g:r.gates) out<<' '<<g[0]<<' '<<g[1]; line(r.dry[i]); } if (none) std::fprintf(stderr,"%d common places have no block yet\n",none); }
    std::FILE* f=std::fopen(argv[4],"w"); if (!f) return 1; const auto list=[&](const auto& all, const auto& one) { std::fputc('[',f); bool first=true; for (const auto& a:all) { if (!first) std::fputc(',',f); first=false; one(a); } std::fputc(']',f); }; const auto point=[&](const std::array<float,2>& p) { std::fprintf(f,"[%.1f,%.1f]",p[0],p[1]); };
    std::fprintf(f,"{\"n\":%d,\"c\":%g,\"high\":",land.n,land.c); list(land.high,[&](float h) { std::fprintf(f,"%.2f",h); }); std::fputs(",\"wet\":",f); list(land.wet,[&](float h) { std::fprintf(f,"%.2f",h); });
    std::fputs(",\"wood\":",f); list(land.wood,[&](float w) { std::fprintf(f,"%.2f",w); }); std::fputs(",\"sites\":",f); list(o.sites,[&](const dwell::Site& a) { const auto n=dwell::name(a), w=dwell::because(a); std::fprintf(f,"{\"id\":%d,\"x\":%.2f,\"y\":%.2f,\"turn\":%.3f,\"wide\":%.2f,\"deep\":%.2f,\"high\":%.2f,\"below\":%.2f,\"from\":%.0f,\"to\":%.0f,\"users\":%d,\"storeys\":%d,\"floor\":%.1f,\"on\":%d,\"posts\":%d,\"needs\":%d,\"shell\":%d,\"glory\":%.0f,\"name\":\"%s\",\"why\":\"%s\"}",a.id,a.x,a.y,a.turn,a.wide,a.deep,a.high,a.below,a.from,a.to,a.users,a.storeys,a.floor,a.on,a.posts,int(a.needs),int(a.shell),a.glory,n.ru,w.ru); });
    std::fputs(",\"ways\":",f); list(o.ways,[&](const dwell::Way& w) { std::fprintf(f,"{\"w\":%.2f,\"p\":%.0f,\"paved\":%d,\"bridge\":%d,\"from\":%.0f,\"to\":%.0f,\"line\":",w.width,w.passes,int(w.paved),int(w.bridge),w.from,w.to); list(w.line,point); std::fputc('}',f); });
    std::fputs(",\"rings\":",f); list(o.rings,[&](const dwell::Ring& r) { std::fprintf(f,"{\"from\":%.0f,\"to\":%.0f,\"high\":%.1f,\"line\":",r.from,r.to,r.high); list(r.line,point); std::fputs(",\"dry\":",f); list(r.dry,[&](const auto& piece) { list(piece,point); }); std::fputs(",\"gates\":",f); list(r.gates,point); std::fputc('}',f); });
    std::fputs(",\"fields\":",f); list(o.fields,[&](const dwell::Field& a) { std::fprintf(f,"{\"x\":%.0f,\"y\":%.0f,\"near\":%.0f,\"far\":%.0f,\"angle\":%.4f,\"wide\":%.4f,\"m2\":%.0f,\"from\":%.0f,\"to\":%.0f}",a.x,a.y,a.near,a.far,a.angle,a.wide,a.m2,a.from,a.to); });
    std::fputs(",\"events\":",f); list(o.events,[&](const dwell::Event& e) { std::fprintf(f,"[%.0f,\"%s\"]",e.year,e.ru.c_str()); }); std::fputs(",\"years\":",f); list(o.years,[&](const dwell::Year& y) { std::fprintf(f,"[%.0f,%d,%d,%d,%d]",y.year,y.people,y.houses,y.shared,y.left); }); std::fputs("}\n",f); std::fclose(f);
    std::printf("planted %.0f births %.4f hand-watch: beasts %.2f bond %.2f rival %.2f\n",folk.planted,folk.people.births,s.place.beasts,folk.people.mores.bond,folk.people.mores.rival);
    for (std::size_t i=0;i<o.years.size();i+=std::max<std::size_t>(1,o.years.size()/12)) { const auto& y=o.years[i]; const auto q=lives(y.year,y.landHours); std::printf("%6.0f people %4d houses %3d shared %2d left %3d here %6.0f away %6.0f land %.2f walk %4.0f ways %5.0f paved %5.0f | hand %.1f stay %.0f field %.0f heads %.1f %.1fx%.1f st %d h %.0f lasts %.0f | up %d of %d\n",y.year,y.people,y.houses,y.shared,y.left,y.hereNet,y.awayNet,y.landHours,y.walk,y.wayM,y.pavedM,q.time.hand,q.time.stay,q.fieldM2,q.house.heads,q.house.wide,q.house.deep,q.house.storeys,q.house.hours,q.house.lasts,int(std::count_if(o.sites.begin(),o.sites.end(),[&](const dwell::Site& a) { return a.home() && a.floor>0 && a.from<=y.year && a.to>y.year; })),y.houses); }
    for (const auto& e:o.events) std::printf("  %6.0f %s\n",e.year,e.ru.c_str());
}
