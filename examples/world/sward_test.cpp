// The mat of single blades (Sward.h) as layers.json brings it: it opens, and a ray straight down finds in the table every blade it can see, for the shader asks nobody else.
//   world_sward examples/world/materials/layers.json
#include "Sward.h"
#include <cstdio>
#include <fstream>
#include <iterator>

int main(int argc, char** argv) {
    if (argc<2) return 2;
    std::ifstream f(argv[1],std::ios::binary); const std::string s{std::istreambuf_iterator<char>(f),{}}; const auto layers=aiverse::Json::parse(s)["layers"];
    for (const char* name:{"turf","straw"}) {
        const auto& j=layers[name]["sward"]; genesis::world::Sward m; if (!m.read(j)) { std::printf("%s: no mat\n",name); return 1; }
        constexpr int S=genesis::world::Sward::kSize, C=genesis::world::Sward::kCells, R=genesis::world::Sward::kRow; const int n=int(j.getStr("blades").size()/24); const double len=j["long"].toDouble(0), wide=j["wide"].toDouble(0); int seen=0, lost=0;
        for (int k=0;k<4000;++k) {
            const double x=std::fmod(k*.7548776662466927,1.)*m.side, y=std::fmod(k*.5698402909980532,1.)*m.side; double top=0; int best=0;
            for (int i=0;i<n;++i) {
                const auto* b=&m.bytes[std::size_t(((C+i/R)*S+i%R*3)*4)]; const double a=(b[4]*256+b[5])/65536.*6.283185307179586, half=b[6]/255.*len; double u=x-(b[0]*256+b[1])/65536.*m.side, v=y-(b[2]*256+b[3])/65536.*m.side;
                u-=m.side*std::round(u/m.side); v-=m.side*std::round(v/m.side); const double l=(u*std::cos(a)+v*std::sin(a))/half, across=-u*std::sin(a)+v*std::cos(a)-(b[10]/255.-.5)*l*l*half, z=(b[8]/255.+(b[9]/255.-.5)*l)*m.high;
                if (std::fabs(l)<1 && std::fabs(across)<b[7]/255.*wide*std::min(1.,(1-l)*2.4+.06) && z>top) { top=z; best=i+1; }
            }
            if (!best) continue;
            ++seen; const auto* c=&m.bytes[std::size_t((int(y/m.side*C)*S+int(x/m.side*C)*4)*4)]; bool there=false; for (int e=0;e<genesis::world::Sward::kEach;++e) there|=c[e*2]+c[e*2+1]*256==best; lost+=!there;
        }
        std::printf("%s: %d blades, %d of 4000 places are covered, at %d the table lacks the one on top\n",name,n,seen,lost); if (seen<3200 || lost*100>seen) return 1;
    }
}
