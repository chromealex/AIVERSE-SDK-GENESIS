// Whether the people of an imagined planet keeps a living cover round its town (src/Mat.h, docs/mat.md), and where it lies.
//   mat_told YEAR [CITY.bin] [MAP.ppm] < numbers.json      an empty line: nobody has a town there in that year; CITY: a file of Found.h; MAP: thickness, veins and how wet it is, for the eye
#include "TownshipOf.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace genesis; using namespace genesis::world;

int main(int argc, char** argv) {
    const std::string text{std::istreambuf_iterator<char>(std::cin),{}}; const double year=argc>1 ? std::atof(argv[1]) : 0; abode::Found found; bool city=false;
    if (argc>2 && *argv[2]) { std::ifstream f(argv[2],std::ios::binary); const std::string b{std::istreambuf_iterator<char>(f),{}}; if (!(city=found.read(reinterpret_cast<const std::uint8_t*>(b.data()),b.size()))) return std::fprintf(stderr,"not a file of houses\n"),1; }
    const auto m=planet::imagine(text,1024); if (m.globe.empty()) return std::cout<<"\n",0; const int w=m.width; const auto ground=planet::open({m.globe,w,w/2,m.relief.data(),{w/2,w/4,nullptr,m.life},{w/2,w/4,nullptr,m.ground},{},{}}); if (!ground) return 1;
    const Townships all(*ground,text,0,city); Township t; if (!all.of(0,year,t,-1,city ? &found : nullptr)) return std::cout<<"\n",0; const auto s=told(t.sod); std::cout<<s.substr(0,s.size()-1)<<",\"people\":"<<long(t.homes.population)<<",\"half\":"<<t.sod.half<<"}\n";
    if (argc>3 && !t.sod.map.empty()) { std::ofstream f(argv[3],std::ios::binary); f<<"P6 "<<mat::kSide<<" "<<mat::kSide<<" 255\n"; for (std::size_t i=0;i<t.sod.map.size();i+=4) { const auto* k=&t.sod.map[i]; const char o[3]{char(k[1]>128 ? 255 : k[0]),char(k[0]),char(k[3])}; f.write(o,3); } }
}
