// Motion of the trains and of the airliners of the world viewer: examples/world/Trains.h and Flights.h.
#include "../examples/world/Flights.h"
#include "../examples/world/Trains.h"
#include <cstdio>
#include <cstdlib>

using namespace genesis;
using world::Rail; using world::Vec;
static void check(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"FAILED: %s\n",what); std::exit(1); } }

static constexpr double R=6371000;
// East and north of 50 N, 10 E, metres; height over the sphere.
static Vec at(double e, double n, double h) { const double lat=50+n/111195, lon=10+e/(111195*std::cos(50*planet::kPi/180)); return planet::direction(lat,lon)*(R+h); }

static void trains() {
    world::Trains t; t.size=[](world::Stock s) { return s==world::Stock::Loco ? std::pair{19.,10.} : std::pair{24.,16.}; };
    t.height=[](Vec) { return 200.; };
    // A double line of 24 km with a bend, cut into tiles; the simplified one goes on on both sides.
    const auto line=[](double side, double a, double b, double h, double step) { Rail r; for (double x=a;x<=b+.01;x+=step) r.line.push_back(at(x,1500*std::sin(x/6000)+side,h)); return r; };
    int key=1;
    for (double a=-60000;a<60000;a+=20000) for (double s:{-2.,2.}) { auto r=line(s,a,a+20000,0,400); r.far=true; t.tile(1000+key++,{r}); }
    for (double a=-12000;a<12000;a+=1500) t.tile(key++,{line(-2,a,a+1500,200,30),line(2,a,a+1500,200,30)});
    const Vec eye=at(0,-800,350); bool shown=false; const auto hidden=[&](Vec p, double r) { return shown && planet::length(p-eye)>9000+r; };
    std::size_t near=0, far=0, most=0; double moved=0; std::map<std::uint32_t,std::pair<Vec,double>> last; std::map<std::uint32_t,bool> net; int passed=0;
    for (int i=0;i<30*600;++i) {
        const double dt=1/30.; t.step(dt,eye,40000,hidden); shown=true; near=far=0;
        std::map<std::uint32_t,std::pair<Vec,double>> now;
        for (const auto& q:t.all) {
            ++(q.far ? far : near); Vec p,x,y,z; world::Trains::place(q,q.cars[0],14,p,x,y,z); p=q.at(q.head-q.length*.5)+q.slip*(q.slid*q.slid*(3-2*q.slid)); now[q.seed]={p,q.speed};
            if (const auto o=last.find(q.seed); o!=last.end()) { const double step=planet::length(p-o->second.first); check(step<q.speed*dt+30*1.5*dt/4*2+(q.slid>.95 ? 30 : .8),"a train jumps"); check(std::fabs(q.speed-o->second.second)<=1.2*dt+1e-6 || q.speed<=60,"speed jumps"); moved+=step; }
            else check(i==0 || i<120 || planet::length(p-eye)>8000,"a train appears before the eyes");
            if (const auto n=net.find(q.seed); n!=net.end() && n->second!=q.far) ++passed;
            net[q.seed]=q.far;
            check(std::fabs(planet::dot(x,y))<1e-9 && std::fabs(planet::dot(y,z))<1e-9 && planet::dot(y,planet::normalize(p))>.99,"axes of a car");
            if (!q.far && q.slid==0) for (std::size_t c=1;c<q.cars.size();++c) {
                Vec a,b; world::Trains::place(q,q.cars[c-1],14,a,x,y,z); world::Trains::place(q,q.cars[c],14,b,x,y,z);
                check(std::fabs(planet::length(a-b)-(q.cars[c].at-q.cars[c-1].at))<.35,"cars part or run into each other");
            }
        }
        if (i%60==0) { for (const auto& a:t.all) for (const auto& b:t.all) if (&a<&b && !a.far && !b.far && a.slid==0 && b.slid==0) for (const auto& c:a.cars) for (const auto& e:b.cars) {
            Vec p,q,x,y,z; world::Trains::place(a,c,14,p,x,y,z); world::Trains::place(b,e,14,q,x,y,z); check(planet::length(p-q)>3.2,"two trains in one place");
        } }
        for (const auto& [s,o]:last) if (!now.count(s)) check(planet::length(o.first-eye)>8000,"a train goes before the eyes");
        last=std::move(now); most=std::max(most,t.all.size());
    }
    std::printf("trains: %zu detailed, %zu simplified, %zu at most, %.0f km in 10 minutes, %d passed from net to net\n",near,far,most,moved/1000,passed);
    check(near>1 && far>1 && moved>20000 && passed>0,"trains run on both nets");
    {   // A line of 3 km that ends on both sides: a train goes to and fro.
        world::Trains e; e.tile(1,{line(0,-1500,0,200,30),line(0,0,1500,200,30)}); double least=1e9, most=-1e9; const Vec east=planet::normalize(at(100,0,0)-at(0,0,0)); int many=0;
        for (int i=0;i<20*1500;++i) { e.step(.05,at(0,-50,205),9000,[](Vec,double) { return false; }); for (const auto& q:e.all) if (q.kind!=2 && q.kind!=5) { ++many; const double x=planet::dot(q.at(q.head-q.length*.5)-at(0,0,200),east); least=std::min(least,x); most=std::max(most,x); } }
        std::printf("to and fro: %d, from %.0f to %.0f m\n",many,least,most); check(most-least>2000,"a train goes back from the end of the line");
    }
    {   // A tunnel of 1 km in the middle of a line: no car is drawn in it, all are outside. A simplified train is not drawn where the detailed rails are.
        world::Trains u; auto pipe=line(0,-500,500,200,25); pipe.tunnel=true; u.tile(1,{line(0,-3000,-500,200,25),pipe,line(0,500,3000,200,25)}); const Vec east=planet::normalize(at(100,0,0)-at(0,0,0)); int in=0, out=0;
        for (int i=0;i<20*600;++i) { u.step(.05,at(0,-50,205),9000,[](Vec,double) { return false; }); for (const auto& q:u.all) for (const auto& c:q.cars) { Vec p,x,y,z; world::Trains::place(q,c,14,p,x,y,z); const double e=std::fabs(planet::dot(p-at(0,0,200),east)); if (std::fabs(e-500)<30) continue; const bool gone=u.gone(q,c,p); check(gone==(e<500),"a car in a tunnel is seen, or one outside is not"); ++(gone ? in : out); } }
        std::printf("tunnel: %d cars in, %d outside\n",in,out); check(in>100 && out>100,"trains go through the tunnel");
        int over=0; t.detailed=[](Vec) { return true; }; for (const auto& q:t.all) if (q.far) { ++over; check(t.gone(q,q.cars[0],q.here),"a simplified train over the detailed rails"); } check(over>0,"no simplified train to look at"); t.detailed=nullptr;
    }
    for (int k=0;k<key;++k) { t.tile(std::uint64_t(k),{}); t.tile(std::uint64_t(1000+k),{}); }
    check(t.lines()==0,"rails of tiles that are gone"); for (int i=0;i<4000;++i) t.step(.5,eye,40000,[](Vec,double) { return true; }); check(t.all.empty(),"trains without rails");
}

static void flights() {
    // Two rows as tools/traffic/aircraft.py writes them: one in cruise with two fixes, one on the ground.
    std::vector<std::uint8_t> b; const auto put=[&](std::uint64_t v, int n) { for (int i=0;i<n;++i) b.push_back(std::uint8_t(v>>(8*i))); };
    const auto text=[&](const char* s, int n) { for (int i=0;i<n;++i) b.push_back(std::uint8_t(*s ? *s++ : ' ')); };
    const auto fix=[&](int age, double lat, double lon, int h, double course, double v, double c) { put(std::uint64_t(age),2); put(std::uint64_t(std::int64_t(std::lround(lat*8388608/180))),3); put(std::uint64_t(std::int64_t(std::lround(lon*8388608/180))),3); put(std::uint64_t(h),2); put(std::uint64_t(std::lround(course*65536/360)),2); put(std::uint64_t(std::lround(v/1.5)),1); put(std::uint64_t(std::int64_t(std::lround(c/.2))),1); };
    text("GAIR",4); put(1,4); put(2,4); put(1000000,4);
    put(0x4ca123,4); text("RYR12AB",8); text("B38M",4); fix(10,50,10,5500,90,231,0); fix(910,50,7.1,5000,90,231,.6); put(65535,2); put(0,12);
    put(7,4); text("",8); text("A388",4); fix(3,-30,-60,-32768,45,0,0); put(65535,2); put(0,12); put(65535,2); put(0,12);
    world::Flights f; check(f.read(b.data(),b.size(),1000000,R) && f.all.size()==2,"snapshot is read"); check(!f.read(b.data(),b.size()-1,0,R) && f.all.size()==2,"a cut one is refused");
    const auto& a=f.all[0]; check(a.call=="RYR12AB" && a.type=="B38M" && a.model==2 && a.fixes.size()==2 && f.all[1].model==7,"names");
    Vec was; double way=0;
    for (int s=-900;s<=5000;++s) { const auto o=world::Flights::place(a,1000000+s-10,R); const Vec p=o.up*(R+o.altitude); if (s>-900) { const double v=planet::length(p-was); check(v>150 && v<320,"an aircraft flies at an aircraft's speed"); way+=v; } was=p; check(std::fabs(planet::length(o.ahead)-1)<1e-9 && std::fabs(planet::dot(o.up,o.ahead))<1e-6,"its axes"); if (s>0) check(o.altitude==11000 && o.sure==1,"keeps its height"); }
    check(std::fabs(world::Flights::at(a,1000000+6000).sure)<1e-9,"forgotten after an hour and a half");
    check(world::Flights::at(f.all[1],1000100).ground,"stands on the ground");
    std::printf("flights: %.0f km flown\n",way/1000);
    // A newer fix 3 km beside: no jump.
    b[12]=std::uint8_t((1000900)&255); b[13]=std::uint8_t(1000900>>8&255); b[14]=std::uint8_t(1000900>>16);
    const auto before=world::Flights::place(a,1000900,R); std::vector<std::uint8_t> n=b; b.resize(32); fix(5,50.03,12.88,5500,90,231,0); fix(915,50,10,5500,90,231,0); put(65535,2); put(0,12); std::copy(b.begin(),b.begin()+74,n.begin());
    check(f.read(n.data(),n.size(),1000900,R),"next snapshot"); const auto after=world::Flights::place(f.all[0],1000900,R);
    check(planet::length(after.up*(R+after.altitude)-before.up*(R+before.altitude))<5,"the correction is no jump"); const auto end=world::Flights::place(f.all[0],1000900+901,R), pure=world::Flights::at(f.all[0],1000900+901); check(planet::length(end.up-pure.up)<1e-12,"and is made good");
}

int main() { trains(); flights(); std::puts("traffic: ok"); }
