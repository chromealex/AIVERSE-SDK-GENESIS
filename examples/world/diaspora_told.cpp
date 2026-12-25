// The wave of a people over the galaxy for the page (examples/site/alien/wave.js): the places into a file, what there is to say about them as JSON to stdout.
//   world_diaspora_told OUT.bin RA DEC PC KG LIVES BIRTHS ENOUGH URGE WATTS LATER STAR MASS
// The file, little endian, places in the order they were reached: for all r (u16, pc), then turn (u16, 65536 to a circle), year (u16, 65535 is the last), from (u16), clan (u8).
#include "../../src/Diaspora.h"
#include <cstdio>
#include <cstdlib>
#include <numeric>
using namespace aiverse::genesis;

/// Where a star of the sky is in the galaxy: J2000 degrees and parsecs from the Sun.
static diaspora::At home(double ra, double dec, double pc) {
    constexpr double k=starflight::kPi/180, pole=192.85948*k, high=27.12825*k; ra*=k; dec*=k; const double sb=std::sin(high)*std::sin(dec)+std::cos(high)*std::cos(dec)*std::cos(ra-pole), b=std::asin(sb);
    const double l=122.93192*k-std::atan2(std::cos(dec)*std::sin(ra-pole),std::cos(high)*std::sin(dec)-std::sin(high)*std::cos(dec)*std::cos(ra-pole)); return {-8178+pc*std::cos(b)*std::cos(l),pc*std::cos(b)*std::sin(l),20+pc*sb};
}
static void said(const starflight::Crossing& c) { std::printf("\"years\":%.0f,\"light\":%.4f,\"who\":%d,\"push\":%d",c.years,c.speed/starflight::kC,int(starflight::named(c)),int(c.push)); }

int main(int argc, char** argv) {
    if (argc<14) { std::fprintf(stderr,"see the head of diaspora_told.cpp\n"); return 2; } const auto n=[&](int i) { return std::atof(argv[i]); };
    diaspora::Settings s; s.home=home(n(2),n(3),n(4)); s.folk={n(5),n(6),n(7),n(8),n(9),false}; s.might.watts=n(10); s.later=n(11); s.might.star=n(12); s.might.mass=n(13); s.places=12000; const auto w=diaspora::spread(s);
    std::vector<int> order; for (std::size_t i=0;i<w.places.size();++i) if (w.places[i].year>=0) order.push_back(int(i)); std::sort(order.begin(),order.end(),[&](int a, int b) { const auto x=w.places[std::size_t(a)].year, y=w.places[std::size_t(b)].year; return x<y || (x==y && a<b); });
    std::vector<int> rank(w.places.size(),0); for (std::size_t i=0;i<order.size();++i) rank[std::size_t(order[i])]=int(i); std::vector<std::uint8_t> out; const auto two=[&](double v) { const auto q=std::uint32_t(std::clamp(std::lround(v),0L,65535L)); out.push_back(std::uint8_t(q)); out.push_back(std::uint8_t(q>>8)); };
    for (int i:order) two(w.places[std::size_t(i)].r);
    for (int i:order) { const double a=w.places[std::size_t(i)].turn/(2*starflight::kPi); two((a-std::floor(a))*65536>65535 ? 0 : (a-std::floor(a))*65536); }
    for (int i:order) two(w.places[std::size_t(i)].year/w.last*65535);
    for (int i:order) two(std::max(0,w.places[std::size_t(i)].from<0 ? 0 : rank[std::size_t(w.places[std::size_t(i)].from)]));
    for (int i:order) out.push_back(std::uint8_t(w.places[std::size_t(i)].clan));
    std::FILE* f=std::fopen(argv[1],"wb"); if (!f || std::fwrite(out.data(),1,out.size(),f)!=out.size()) return 1; std::fclose(f);
    std::printf("{\"places\":%zu,\"last\":%.0f,\"half\":%.0f,\"hopLy\":%.1f,\"wait\":%.0f,\"quiet\":%.3f,\"first\":{",order.size(),w.last,w.half,w.first.hop/starflight::kLy,w.first.wait,double(w.quiet)/double(w.places.size())); said(w.first.way); std::printf("},\"outside\":[");
    bool some=false; for (const auto& o:w.outside) if (o.from>=0 && o.way.can) { std::printf("%s{\"name\":\"%s\",\"left\":%.0f,\"year\":%.0f,",some ? "," : "",o.ru,o.left,o.year); said(o.way); std::printf("}"); some=true; } std::printf("]}\n"); return 0;
}
