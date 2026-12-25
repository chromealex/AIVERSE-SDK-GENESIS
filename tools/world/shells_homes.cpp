// Houses of one skin (src/Shells.h) with one who lives there beside them: several that look different and all stand, best first, whole and cut at the height of a head.
//   c++ -std=c++20 -O3 -march=native -ffp-contract=off -Isrc tools/world/shells_homes.cpp -o shells_homes -pthread && ./shells_homes OUT-DIR BODIES-DIR PEOPLE [TRIALS] [SEED] [HOW MANY]
#include "peoples_table.h"
#include "home_view.h"
#include "../../src/Shells.h"
#include <cstdlib>
using namespace aiverse::genesis;
int main(int c, char** v) {
    if (c<4) { std::fprintf(stderr,"shells_homes OUT-DIR BODIES-DIR PEOPLE [TRIALS] [SEED] [HOW MANY]\n"); return 2; } const std::string out=v[1], bodies=v[2], who=v[3]; const int trials=c>4 ? std::atoi(v[4]) : 4000, seed=c>5 ? std::atoi(v[5]) : 1, most=c>6 ? std::atoi(v[6]) : 8;
    for (const auto& r:peoples::rows()) { if (who!=r.id) continue; auto place=peoples::made(r).site; place.body.flies=r.gait==peoples::Gait::Wing || r.gait==peoples::Gait::Float || r.home==peoples::Home::Seabed; const auto s=shells::site(place); const auto all=shells::offers(place,std::uint64_t(seed),trials,std::size_t(most)); int n=0;
        for (const auto& a:all) { const auto& k=a.fine.kept; const auto& l=k.look; std::printf("%s\t%d\tworth=%.0f\tslim=%d\tswells=%d\topen=%d\tleans=%d\ttops=%d\tsleep=%.1f\tlux=%.0f\tkg=%.0f\tbuild=%.0f\tair=%.2f\tmouth=%.1f\twash=%.0f\tfresh=%.0f\thigh=%.0f\tworst=%.2f\twall=%d\tupper=%d\n",r.id,n,k.worth,l.slim,l.swells,l.open,l.leans,l.tops,k.verdict.sleepers,k.verdict.lux,k.verdict.kg,k.verdict.build,k.weather.airM3s,k.weather.mouthM,k.weather.wash,k.weather.fresh,k.weather.high,k.verdict.worst,int(s.have[std::size_t(k.plan.shoots[0].stuff-1)].kind),int(s.have[std::size_t(k.plan.shoots[0].upper-1)].kind));
            const shells::Form f(s,k.plan); view::Seen scene(f,150); scene.tall=r.heightM; const auto& b=f.box; const double X=b[3]-b[0], Y=b[4]-b[1]; double door=-1; for (const auto& g:k.plan.gaps) if (g.up<0) { door=g.yaw; break; } const double far=.5*std::max(X,Y)+.7*r.heightM, side=door+.45, az=door*180/shelter::kPi+30; scene.px=(b[0]+b[3])/2+far*std::cos(side); scene.py=(b[1]+b[4])/2+far*std::sin(side); if (*r.body) scene.body.load(bodies+"/"+r.body+".ply",{scene.px,scene.py,0},door-1.2);
            const std::string name=out+"/"+r.id+"."+std::to_string(n++); const double wide=std::max((X+Y)*.75,b[5]*1.75)+1.5*r.heightM; view::save((name+".p.ppm").c_str(),view::draw(scene,360,320,az,16,wide,6),360,320); scene.cz=std::max(.8,r.heightM); for (const auto& q:k.plan.decks) scene.cz=std::max(scene.cz,q.z+r.heightM); view::save((name+".q.ppm").c_str(),view::draw(scene,360,320,az,50,wide,6),360,320); } }
}
