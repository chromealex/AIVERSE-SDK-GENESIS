// Planets made from their numbers (examples/planet/Imagine.h): planet_imagine worlds.json systems.json. A bare rock, a dry lava world, a planet of ice and land and an
// ocean without shores open as surfaces, are the same world from orbit and near, and come out the same twice.
#include "../examples/planet/Imagine.h"
#include "../examples/planet/Ground.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>

using namespace genesis::planet;
namespace {
int bad=0;
void check(bool ok, const std::string& what, double got=0) { if (!ok) { ++bad; std::cout<<"FAILED "<<what<<": "<<got<<"\n"; } }
}

int main(int argc, char** argv) {
    if (argc<2) return 2;
    std::ifstream f(argv[1]); int lines=0, seen=0; constexpr int n=128, row=n+3;
    std::vector<double> h(row*row); std::vector<Cover> c(row*row);
    for (std::string line;std::getline(f,line);) {
        const auto colon=line.find("\":{"); if (colon==std::string::npos) continue; ++lines;
        const std::string id=line.substr(1,colon-1), body=line.substr(colon+2,line.rfind('}')-colon-1);
        const bool dry=id=="trappist-1-c", lava=id=="corot-7-b", land=id=="proxima-cen-b", ocean=id=="toi-2285-b";
        if (!dry && !lava && !land && !ocean) continue;
        ++seen; auto o=imagine(body,256); const auto again=imagine(body,256);
        check(!o.globe.empty(),id+" is made"); if (o.globe.empty()) continue;
        check(o.globe==again.globe && o.relief==again.relief && o.life==again.life && o.ground==again.ground && o.clouds==again.clouds,id+" is the same twice");
        check(o.relief.size()==256*128*2 && o.life.size()==128*64*3 && o.ground.size()==o.life.size() && (o.clouds.empty() || o.clouds.size()==256*128*3),id+": sizes of the files");
        const Json g(o.globe); const double sea=g.number("shares.ocean");
        check(g.has("warmC.1") && g.has("heightM.1") && g.number("width")==256 && g.has("air.starK"),id+": globe.json is whole");
        check(ocean ? sea>.999 : land ? sea>.02 && sea<.5 : sea==0,id+": share of the sea",sea); check(o.clouds.empty()==(dry || lava),id+": clouds"); check(g.yes("cratered")==(dry || lava),id+": craters");
        const auto rgba=[](const std::vector<std::uint8_t>& v) { std::vector<std::uint8_t> q; for (std::size_t i=0;i<v.size();i+=3) q.insert(q.end(),{v[i],v[i+1],v[i+2],255}); return q; };
        const auto life=rgba(o.life), ground=rgba(o.ground);
        const auto s=open({o.globe,256,128,o.relief.data(),{128,64,life.data()},{128,64,ground.data()},{},{}}); check(bool(s),id+" opens"); if (!s) continue;
        check((s->sea()>-1e9)==(land || ocean),id+": sea level",s->sea());
        // From orbit and from three metres: heights apart by no more than the relief that the coarse mesh cannot show.
        const Tile far{0,3,2,5}, near{0,21,(2<<18)+99,(5<<18)+99}; double flows=0;
        s->fill(near,n,h.data(),c.data()); const double low=h[row+1]; for (const auto& q:c) flows+=q.lava;
        s->fill(far,n,h.data(),c.data()); double lo=1e9, hi=-1e9; for (int j=0;j<8;++j) for (int i=0;i<8;++i) { const double v=h[std::size_t((j+1)*row+i+1)]; lo=std::min(lo,v); hi=std::max(hi,v); }
        check(low>lo-900 && low<hi+900,id+": one world from orbit and near",low); check(ocean || (flows>0)==lava,id+": skin of lava",flows);      // the deep bed of an ocean has pillows of its own
    }
    // Moons without air (docs/invented-moons.md): craters and no volcanoes, heights like those of Mimas and our Moon, frozen water is the ground they stand in.
    for (const auto& [km,mg,water]:std::vector<std::array<int,3>>{{100,9,0},{640,55,234},{640,55,1000},{1737,150,0},{2600,220,1000}}) {
        const std::string id="moon of "+std::to_string(km)+" km, water "+std::to_string(water);
        const auto o=imagine("{\"name\":\"Moon\",\"seed\":77,\"radiusKm\":"+std::to_string(km)+",\"cratered\":true,\"ground\":{\"kind\":\"regolith\"},\"make\":{\"env\":["+std::to_string(mg)+",0,0,-60,300,565,"+std::to_string(water)+",0,0,0,0,627,1630,0],\"is\":[1,0,0,0,0],\"ageGyr\":4.5,\"oceans\":1,\"cloud\":-1}}",512);
        const Json g(o.globe); const double tall=(g.number("heightM.1")-g.number("heightM.0"))/(km*1000.0);
        check(tall>.004 && tall<(km<200 ? .10 : km<1000 ? .035 : .016),id+": height of the relief against the radius",tall); check(g.number("shares.ocean")==0 && g.number("shares.ice")==0,id+": no sea and no caps",g.number("shares.ice"));
    }
    // Mountains of ten kilometres on a planet with a sea: hollows are filled up there, and rounding must not lay steps along the slope (dark lines on the snow of Lethe).
    std::ifstream tall(argc>2 ? argv[2] : ""); const std::string all{std::istreambuf_iterator<char>(tall),{}}; const auto from=all.find("{",all.find("\"numbers\"",all.find("\"life-lethe\"")));
    check(from!=std::string::npos,"the planet with mountains is in the list");
    if (from!=std::string::npos) {
        std::size_t to=from; for (int deep=0;to<all.size();++to) { deep+=(all[to]=='{')-(all[to]=='}'); if (!deep) break; }
        // The page reads the seed as a number of 53 bits, so its planet is that of the rounded one.
        std::string body=all.substr(from,to-from+1); const auto seed=body.find("4450912626212365782"); check(seed!=std::string::npos,"the seed of Lethe"); if (seed!=std::string::npos) body.replace(seed,19,"4450912626212366000");
        auto o=imagine(body,1024); const auto s=open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}});
        double a, b; const int face=faceOf(direction(-29.861016,-12.656779),a,b); const double q=std::ldexp(1.,23); const Tile t{face,24,int((a+1)*q),int((b+1)*q)};
        s->fill(t,n,h.data(),c.data()); check(h[row+1]>11000,"the mountain is there",h[row+1]);
        const double step=t.side(s->radius())/n; int steps=0;
        for (int j=1;j<=n;++j) for (int i=1;i<=n;++i) { const double* p=&h[std::size_t(j*row+i)]; steps+=std::max(std::fabs(p[1]+p[-1]-2*p[0]),std::fabs(p[row]+p[-row]-2*p[0]))>.1*step; }
        check(steps<20,"no lines of steps on a mountain",steps);
    }
    // The sea of sand of Arrakis (docs/film-planets.md): dunes as tall as the tallest of the Earth, no steeper than sand lies, islands of rock, caps, storms; the heights
    // of one place do not depend on the tile that is asked.
    std::ifstream films(argc>3 ? argv[3] : ""); const std::string told{std::istreambuf_iterator<char>(films),{}}; const auto start=told.find("{",told.find("\"numbers\"",told.find("\"id\":\"film-arrakis\"",told.find("film-canopus"))));
    check(start!=std::string::npos,"the planet of sand is in the list");
    if (start!=std::string::npos) {
        // Its numbers come after those of its moons: the entry that has a sea of sand.
        std::string body; for (auto at=told.find("\"numbers\"",told.find("film-canopus"));at!=std::string::npos;at=told.find("\"numbers\"",at+9)) {
            const auto from2=told.find("{",at); std::size_t to=from2; for (int deep=0;to<told.size();++to) { deep+=(told[to]=='{')-(told[to]=='}'); if (!deep) break; }
            if (const auto one=told.substr(from2,to-from2+1); one.find("sandSea")!=std::string::npos) body=one; }
        auto o=imagine(body,1024); const Json g(o.globe); const auto s=open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}});
        check(g.number("sandSea")>50 && g.yes("clouds.sand") && g.number("shares.ocean")==0,"a sea of sand under storms",g.number("sandSea")); const double ice=g.number("shares.ice"); check(ice>.01 && ice<.04,"small caps",ice);
        double a, b; const int face=faceOf(direction(10,-120),a,b); const double wide=std::ldexp(1.,8); int x=int((a+1)*wide), y=int((b+1)*wide);
        const auto range=[&](Tile t) { s->fill(t,n,h.data(),c.data()); double lo=1e9, hi=-1e9; for (int j=1;j<=n+1;++j) for (int i=1;i<=n+1;++i) { lo=std::min(lo,h[std::size_t(j*row+i)]); hi=std::max(hi,h[std::size_t(j*row+i)]); } return hi-lo; };
        const Tile t{face,9,x,y}; const double all2=range(t); check(all2>280 && all2<900,"dunes of hundreds of metres",all2);
        double sandy=0; for (const auto& q:c) sandy+=q.sand/255.; check(sandy/double(c.size())>.75,"the ground is sand",sandy/double(c.size()));
        std::vector<double> edge(row); for (int j=0;j<row;++j) edge[std::size_t(j)]=h[std::size_t(j*row+n+1)]; const auto whole=h;
        range({face,9,x+1,y}); double gap=0; for (int j=1;j<=n+1;++j) gap=std::max(gap,std::fabs(h[std::size_t(j*row+1)]-edge[std::size_t(j)])); check(gap<.01,"no step between tiles",gap);
        // A quarter of the tile twice as fine: its even points are points of the wide one. Between the two only the waves come up that the wide one is too coarse for.
        range({face,10,2*x,2*y}); double off=0; for (int j=0;j<=n/2;++j) for (int i=0;i<=n/2;++i) off+=std::fabs(h[std::size_t((2*j+1)*row+2*i+1)]-whole[std::size_t((j+1)*row+i+1)]); off/=double((n/2+1)*(n/2+1)); check(off<25,"the same dunes on the way down",off);
        const Tile near{face,14,(x<<5)+9,(y<<5)+17}; range(near); const double step=near.side(s->radius())/n; double steep=0; for (int j=1;j<=n;++j) for (int i=1;i<=n;++i) { const double* p=&h[std::size_t(j*row+i)]; steep=std::max(steep,std::hypot(p[1]-p[0],p[row]-p[0])/step); }
        check(steep<1.1,"sand does not stand as a wall",steep);
    }
    check(lines>1000,"planets in the list",lines); check(seen==4,"planets looked at",seen);
    check(imagine("{}",256).globe.empty() && imagine(R"({"radiusKm":6371,"seed":1})",256).globe.empty(),"other numbers are refused");
    if (!bad) std::cout<<"planet imagine: ok, "<<lines<<" planets\n";
    return bad!=0;
}
