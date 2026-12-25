// Steam and smoke over lava (examples/planet/Fumes.h, Fires.h): planet_fumes worlds.json. None without air, steam only where there is water and it can turn into drops,
// more of it in rain and cold; the wind lays it over; the map of a flow carries the heights the fumes start from and the place where it runs into a sea.
#include "../examples/planet/Fires.h"
#include "../examples/planet/Fumes.h"
#include "../examples/planet/Imagine.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

using namespace genesis::planet;
namespace {
int bad=0;
void check(bool ok, const std::string& what, double got=0) { if (!ok) { ++bad; std::cout<<"FAILED "<<what<<": "<<got<<"\n"; } }
/// A cone in a sea: its flow must reach the water.
struct Island final : Surface {
    double radius() const override { return 6e6; }
    double sea() const override { return 0; }
    double warmth(Vec) const override { return 15; }
    double height(Vec d, double) const override { return 300-.25*length(normalize(d)-direction(10,20))*radius(); }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override { for (std::size_t i=0;i<8;++i) h[i]=height(d[i],step); }
    void fill(const Tile&, int, double*, Cover*) const override {}
};
void map(const Surface& s, const Fire& f, bool shore, const std::string& id) {
    std::vector<std::uint8_t> b; fires::pour(s,f,b); FireMap m; std::memcpy(&m,b.data()+sizeof(Fire),sizeof m); constexpr int S=FireMap::kSide, N=S*S; const auto* p=b.data()+sizeof(Fire)+sizeof m; const auto seat=fires::seat(f); const double cell=2*m.half/S;
    int wet=0, off=0; double worst=0; for (int k=0;k<N;++k) {
        const double x=m.x-m.half+(k%S+.5)*cell, y=m.y-m.half+(k/S+.5)*cell, h=std::max(s.height(normalize(seat.up+seat.east*(x/s.radius())+seat.north*(y/s.radius())),cell),s.sea()), got=m.low+p[4*(N+k)+2]*m.rise;
        worst=std::max(worst,std::fabs(got-h)-m.rise); if (p[4*(N+k)+3]>40) { ++wet; off+=h>25; } }
    check(worst<1,id+": the heights of the map are those of the ground, m",worst); check((wet>0)==shore,id+": where lava meets the sea",wet); check(off==0,id+": only at the shore",off);
}
}

int main(int argc, char** argv) {
    if (argc<2) return 2;
    const auto of=[](double pa, double c, double mm, double now=0, double wind=4, double g=9.8) { FumesAir a; a.pressurePa=pa; a.groundC=c; a.rainMm=mm; a.water=mm>20; a.fallMmh=now; a.wind=wind; a.gravity=g; return Fumes::of(a); };
    const auto earth=of(101325,15,1200), moon=of(0,15,0), io=of(1e-4,-140,0), mars=of(610,-60,0), dry=of(101325,15,0), rain=of(101325,15,1200,6), snow=of(101325,-10,1200), venus=of(9.2e6,464,0), hot=of(101325,98,1200,6);
    check(!moon.any() && !io.any() && moon.smoke==0 && moon.steam==0,"no puffs without air"); check(mars.hold>.05 && mars.hold<.5,"thin air holds little",mars.hold); check(earth.hold==1,"the Earth holds all",earth.hold);
    check(dry.steam==0 && dry.smoke>0,"a dry world: smoke alone",dry.steam); check(earth.steam>0 && rain.steam>earth.steam*2,"rain on lava",rain.steam/earth.steam); check(snow.steam>earth.steam*1.5,"snow and cold",snow.steam/earth.steam);
    check(std::fabs(Fumes::boilC(101325)-100)<.1 && std::fabs(Fumes::boilC(33700)-72)<3 && Fumes::boilC(1e9)<=374.1,"water boils",Fumes::boilC(33700)); check(hot.steam<rain.steam*.1,"steam near its boiling point stays clear",hot.steam); check(venus.steam==0 && venus.shore==0 && venus.smoke>0,"Venus",venus.shore);
    check(of(101325,15,1200,0,15).lean>earth.lean && of(101325,15,1200,0,15).tall<earth.tall,"the wind lays it over"); check(of(101325,15,1200,0,4,3).tall>earth.tall,"higher on a light body");
    for (double pa=1;pa<1e8;pa*=1.7) for (double c=-150;c<700;c+=25) for (double w:{0.,60.}) { const auto f=of(pa,c,1200,3,w,.2); for (double v:{f.hold,f.steam,f.smoke,f.shore,f.rain}) check(v>=0 && v<=1,"a share",v); check(std::isfinite(f.tall+f.rise+f.lean) && f.tall>=0 && f.tall<=130 && f.lean<=3,"sizes",f.tall); }
    { Fire f; f.lat=10; f.lon=20; f.runs=2500; f.mouth=60; f.seed=5; const Island s; map(s,f,true,"an island"); }
    { std::ifstream in(argv[1]); const std::string all{std::istreambuf_iterator<char>(in),{}}; auto a=all.find("\"kepler-452-b\":{"); a=all.find('{',a); auto e=a; int deep=0; do { deep+=all[e]=='{'; deep-=all[e]=='}'; ++e; } while (deep && e<all.size());
      const auto o=imagine(all.substr(a,e-a),512); const auto rgba=[](const std::vector<std::uint8_t>& v) { std::vector<std::uint8_t> q; for (std::size_t i=0;i+2<v.size();i+=3) q.insert(q.end(),{v[i],v[i+1],v[i+2],255}); return q; }; const auto life=rgba(o.life), soil=rgba(o.ground);
      const auto s=open({o.globe,512,256,o.relief.data(),{256,128,life.data()},{256,128,soil.data()},{},{}}); std::vector<std::uint8_t> b; growFires(*s,fires::list(),b); check(b.size()>=sizeof(Fire),"volcanoes"); if (b.size()>=sizeof(Fire)) { Fire f; std::memcpy(&f,b.data(),sizeof f); map(*s,f,false,"kepler-452-b"); } }
    std::cout<<(bad ? "FAILED" : "OK")<<"\n"; return bad!=0;
}
