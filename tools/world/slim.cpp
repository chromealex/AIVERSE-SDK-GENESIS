// The skin of a house (src/Cast.h in a file of world_found) of fewer triangles: flat places keep few, bends and rims keep theirs. In place.
//   c++ -std=c++20 -O3 -I. -Isrc -Iexamples/world -I$AIVERSE_ROOT tools/world/slim.cpp -o slim && ./slim FACES FILE.mass ...        FACES: at most so many to a skin; the loss it takes grows from 8 mm until they suffice
#include "../../examples/world/AbodeMass.h"
#include <cstdio>
#include <fstream>
#include <iterator>
int main(int c, char** v) {
    using namespace genesis::world; if (c<3) { std::fputs("slim FACES FILE.mass ...\n",stderr); return 2; } const auto most=std::size_t(std::atoi(v[1]));
    for (int i=2;i<c;++i) { std::ifstream in(v[i],std::ios::binary); const std::string all{std::istreambuf_iterator<char>(in),{}}; in.close(); const auto* b=reinterpret_cast<const std::uint8_t*>(all.data()); std::size_t at=0; mass::Mass m; mass::Raised r; if (!m.read(b,all.size(),at)) { std::fprintf(stderr,"no house in %s\n",v[i]); return 1; } if (!r.read(b,all.size(),at) || r.skin.empty()) continue;
        const std::size_t was=r.skin.face.size(); double loss=.008; r.skin=abode::slim(r.skin,most,loss); while (r.skin.face.size()>most && loss<.1) r.skin=abode::slim(r.skin,most,loss*=1.35); std::vector<std::uint8_t> o; m.write(o); r.write(o); std::ofstream(v[i],std::ios::binary).write(reinterpret_cast<const char*>(o.data()),std::streamsize(o.size())); std::printf("%s: %zu faces of %zu, off by %.0f mm, %zu poles, %zu kB\n",v[i],r.skin.face.size(),was,loss*1000,r.poles.size(),o.size()/1000); }
}
