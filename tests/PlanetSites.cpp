// The land under the farm, the town and the gorges of Tatooine (examples/planet/Sites.h): planet_sites systems.json. The places are level, holes lie where the plan has
// pits and nowhere else, the ramp can be walked, the gorges are deep and can be walked, tiles tell the same as places.
#include "../examples/planet/Imagine.h"
#include "../examples/planet/Sites.h"
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace genesis::planet;
static int bad=0;
static void check(bool ok, const char* what, double got) { std::printf("%s %s: %.6g\n",ok ? "ok  " : "FAILED",what,got); bad+=!ok; }

int main(int argc, char** argv) {
    if (argc<2) return 2;
    std::ifstream in(argv[1],std::ios::binary); const std::string all{std::istreambuf_iterator<char>(in),{}}; const auto at=all.find("\"id\":\"film-tatooine\""), from=all.find("\"numbers\":{",at)+10; if (at==std::string::npos) return 2;
    int deep=0; std::size_t end=from; do { deep+=all[end]=='{'; deep-=all[end]=='}'; ++end; } while (deep && end<all.size());
    const auto o=imagine(all.substr(from,end-from),512); check(!o.globe.empty(),"the numbers make a planet",double(o.globe.size())); if (o.globe.empty()) return 1;
    const auto s=open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); const auto* q=sitesOf(s.get()); check(q!=nullptr,"a layer of places",q!=nullptr); if (!q) return 1;
    const auto f=q->farm(), t=q->town(); const auto h=[&](const Sites::Frame& a, double x, double y, double step=.2) { return s->height(q->place(a,x,y),step); };
    // The farm: level, its pits as deep as the plan, no hole between them.
    double rough=0, hole=0, ramp=0, seen=-1e9; for (int j=-44;j<=44;j+=2) for (int i=-44;i<=44;i+=2) { const double away=Sites::hole(i,j,nullptr); if (away>3 && !(std::fabs(i-sites::kRamp[0])<5 && j<-10)) rough=std::max(rough,std::fabs(h(f,i,j)-f.level)); }
    check(rough<.6,"the farm is level, metres off",rough); for (const auto& p:{sites::kYard,sites::kGarage,sites::kStore}) hole=std::max(hole,std::fabs(h(f,p.x,p.y)-f.level+p.deep)); check(hole<.4,"pits as deep as the plan",hole);
    for (int i=0;i<sites::kFarmRooms;++i) { const auto r=sites::farmRoom(i); const double x=r.x+std::cos(r.turn*sites::kPi180)*r.length/2, y=r.y+std::sin(r.turn*sites::kPi180)*r.length/2; seen=std::max(seen,h(f,x,y)-f.level+r.floor); } check(seen<0,"no soil stands in a room",seen);
    for (double y=sites::kRamp[1]-.5;y>sites::kRamp[3];y-=.5) ramp=std::max(ramp,std::fabs(h(f,sites::kRamp[0],y)-h(f,sites::kRamp[0],y-.5))); check(ramp<.55,"the ramp has no step",ramp);
    // The town.
    rough=0; for (int j=-600;j<=600;j+=24) for (int i=-600;i<=600;i+=24) { bool bay=std::hypot(i,j)>sites::kTownReach; for (const auto& b:sites::kBays) bay|=std::hypot(i-b.x,j-b.y)<b.r+6; if (!bay) { const double off=std::fabs(h(t,i,j)-t.level); if (off>.35) std::printf("%d %d: %.2f\n",i,j,off); rough=std::max(rough,off); } } check(rough<.35,"the town is level",rough);
    hole=0; for (const auto& b:sites::kBays) hole=std::max(hole,h(t,b.x,b.y)-t.level+b.deep); check(hole<.3,"bays are sunk",hole);
    // Gorges: walls of a hundred metres near the way through, and one can walk it.
    double wall=0, steep=0, legs=0; int n=0; for (const auto& l:q->gorges()) { const double x=(l.x0+l.x1)/2, y=(l.y0+l.y1)/2, here=h(f,x,y,2); double most=0; for (int k=0;k<16;++k) most=std::max(most,h(f,x+90*std::cos(k*kPi/8),y+90*std::sin(k*kPi/8),2)-here); wall+=most; ++n; } check(wall/n>45,"mean height of the walls, m",wall/n);
    for (const auto& l:q->gorges()) for (int k=0;k<4;++k) { const auto p=[&](double u) { return h(f,l.x0+(l.x1-l.x0)*u,l.y0+(l.y1-l.y0)*u,4); }; steep+=std::fabs(p((k+1)/4.)-p(k/4.))/(std::hypot(l.x1-l.x0,l.y1-l.y0)/4)>.8; ++legs; } check(steep/legs<.12,"share of the floors that is too steep to walk",steep/legs);
    // Tiles.
    for (const auto* a:{&f,&t}) for (const int level:{12,15,17}) { double x, y; const int face=faceOf(a->up,x,y), m=1<<level, k=32; const Tile one{face,level,int((x+1)*.5*m),int((y+1)*.5*m)}; std::vector<double> g(std::size_t((k+3)*(k+3))); std::vector<Cover> c(g.size()); s->fill(one,k,g.data(),c.data()); double off=0; for (int j=0;j<=k;j+=4) for (int i=0;i<=k;i+=4) off=std::max(off,std::fabs(g[std::size_t((j+1)*(k+3)+i+1)]-s->height(one.at(double(i)/k,double(j)/k),one.side(s->radius())/k))); check(off<.5,"places tell the same as tiles",off); }
    return bad!=0;
}
