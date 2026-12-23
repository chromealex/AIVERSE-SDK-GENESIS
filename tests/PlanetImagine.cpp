// Planets made from their numbers (examples/planet/Imagine.h): planet_imagine worlds.json. A bare rock, a dry lava world, a planet of ice and land and an
// ocean without shores open as surfaces, are the same world from orbit and near, and come out the same twice.
#include "../examples/planet/Imagine.h"
#include "../examples/planet/Ground.h"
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
        const bool dry=id=="trappist-1-c", lava=id=="55-cnc-e", land=id=="proxima-cen-b", ocean=id=="toi-2285-b";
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
    check(lines>1000,"planets in the list",lines); check(seen==4,"planets looked at",seen);
    check(imagine("{}",256).globe.empty() && imagine(R"({"radiusKm":6371,"seed":1})",256).globe.empty(),"other numbers are refused");
    if (!bad) std::cout<<"planet imagine: ok, "<<lines<<" planets\n";
    return bad!=0;
}
