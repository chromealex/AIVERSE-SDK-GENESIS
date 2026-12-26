// Puts the houses a people came to into one file for the viewer (Found.h).
//   world_found OUT.bin < LIST       a line for each: FILE.mass EAST NORTH TURN FROM TO [SCALE]        metres from the middle of the settlement, degrees, years; a file named again is kept once
//                                  way WIDTH GRADE FROM TO X Y X Y ...        grade: 0 a path, 1 earth, 2 paved, 3 a highway
//                                  place LAT LON PEOPLE        a whole city with a place of its own, degrees
//                                  fence HEIGHT FROM TO GATES X Y ... X Y ...        first so many gates, then the line itself
//                                  # tree X Y ACROSS HIGH UNTIL       a trunk they counted on, metres across its foot, its height, the year it is felled
#include "Found.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>

int main(int argc, char** argv) {
    using namespace genesis::world; if (argc!=2) { std::fputs("world_found OUT.bin < LIST\n",stderr); return 2; }
    abode::Found f; std::map<std::string,int> known; std::string line; while (std::getline(std::cin,line)) {
        if (line.starts_with("# tree ")) { abode::Bole q; if (std::sscanf(line.c_str()+7,"%lf %lf %lf %lf %lf",&q.x,&q.y,&q.girth,&q.high,&q.gone)!=5) { std::fprintf(stderr,"not understood: %s\n",line.c_str()); return 1; } f.trunks.push_back(q); continue; }
        if (line.empty() || line[0]=='#') continue; std::istringstream in(line); std::string name; abode::Work w;
        if (line.starts_with("way ") || line.starts_with("fence ")) { in>>name; abode::Way way; abode::Fence fence; int gates=0; const bool wall=name=="fence"; if (wall) in>>fence.height>>fence.built>>fence.gone>>gates; else in>>way.width>>way.grade>>way.built>>way.gone; if (!in) { std::fprintf(stderr,"not understood: %s\n",line.c_str()); return 1; } for (std::array<double,2> p;in>>p[0]>>p[1];) (!wall ? way.line : gates-->0 ? fence.gates : fence.line).push_back(p); if (wall) f.walls.push_back(std::move(fence)); else f.ways.push_back(std::move(way)); continue; }
        if (line.starts_with("place ")) { if (!(in>>name>>f.place.lat>>f.place.lon>>f.place.people)) { std::fprintf(stderr,"not understood: %s\n",line.c_str()); return 1; } continue; }
        if (!(in>>name>>w.x>>w.y>>w.turn>>w.from>>w.to)) { std::fprintf(stderr,"not understood: %s\n",line.c_str()); return 1; } w.turn*=3.14159265358979/180; if (!(in>>w.scale)) w.scale=1;
        const auto [i,fresh]=known.try_emplace(name,int(f.masses.size())); if (fresh) { std::ifstream file(name,std::ios::binary); const std::string all{std::istreambuf_iterator<char>(file),{}}; std::size_t at=0; mass::Mass m; mass::Raised r; const auto* bytes=reinterpret_cast<const std::uint8_t*>(all.data()); const bool whole=m.read(bytes,all.size(),at); r.read(bytes,all.size(),at); if (!whole && r.empty()) { at=0; r.read(bytes,all.size(),at); }
            if (!whole) {      // only poles and sheets, as a trunk that was built: the plot it stands on goes with it, empty
                if (r.empty()) { std::fprintf(stderr,"no house in %s\n",name.c_str()); return 1; } float half=.5f; for (const auto& p:r.poles) for (const auto& e:{p.a,p.b}) if (e[2]<2) half=std::max({half,std::fabs(e[0])+p.r,std::fabs(e[1])+p.r}); for (const auto& l:r.leaves) for (const auto& e:l.rim) if (e[2]<2) half=std::max({half,std::fabs(e[0]),std::fabs(e[1])}); m={}; m.make(2*half,-half,-half,0,1,1,1); }
            f.masses.push_back(std::move(m)); f.raised.push_back(std::move(r)); } w.mass=i->second; f.works.push_back(w); }
    std::vector<std::uint8_t> o; f.write(o); abode::Found back; if (!back.read(o.data(),o.size()) || back.works.size()!=f.works.size() || back.ways.size()!=f.ways.size() || back.walls.size()!=f.walls.size() || back.masses.size()!=f.masses.size() || back.trunks.size()!=f.trunks.size()) { std::fputs("what was written cannot be read\n",stderr); return 1; } for (std::size_t cut:{std::size_t(3),o.size()/2,o.size()-1}) if (back.read(o.data(),cut)) { std::fputs("a damaged file is taken for a whole one\n",stderr); return 1; }
    std::ofstream(argv[1],std::ios::binary).write(reinterpret_cast<const char*>(o.data()),std::streamsize(o.size())); std::printf("%zu houses of %zu kinds, %zu ways, %zu walls, %zu trunks, %zu bytes\n",f.works.size(),f.masses.size(),f.ways.size(),f.walls.size(),f.trunks.size(),o.size());
}
