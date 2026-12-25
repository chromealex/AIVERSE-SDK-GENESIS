// The wave of a people over the galaxy for the page (examples/site/alien/wave.js): the places into a file, what there is to say about them as JSON to stdout.
//   world_diaspora_told OUT.bin NAME RA DEC PC      NAME: Vihor, Aera, Lethe; who they are, when they can go and with what engines the general model of a people says (src/Choice.h, src/Thrust.h)
// The file, little endian, places in the order they were reached: for all r (u16, pc), then turn (u16, 65536 to a circle), year (u16, 65535 is the last), from (u16), clan (u8).
#include "../../src/Diaspora.h"
#include "../../src/Fit.h"
#include "ChoicePeople.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <numeric>
using namespace aiverse::genesis;

/// Where a star of the sky is in the galaxy: J2000 degrees and parsecs from the Sun.
static diaspora::At home(double ra, double dec, double pc) {
    constexpr double k=starflight::kPi/180, pole=192.85948*k, high=27.12825*k; ra*=k; dec*=k; const double sb=std::sin(high)*std::sin(dec)+std::cos(high)*std::cos(dec)*std::cos(ra-pole), b=std::asin(sb);
    const double l=122.93192*k-std::atan2(std::cos(dec)*std::sin(ra-pole),std::cos(high)*std::sin(dec)-std::sin(high)*std::cos(dec)*std::cos(ra-pole)); return {-8178+pc*std::cos(b)*std::cos(l),pc*std::cos(b)*std::sin(l),20+pc*sb};
}
static void said(const starflight::Crossing& c) { std::printf("\"years\":%.0f,\"light\":%.4f,\"who\":%d,\"push\":%d,\"engine\":%d,\"exhaustKmS\":%.0f",c.years,c.speed/starflight::kC,int(starflight::named(c)),int(c.push),c.push==starflight::Push::Tank ? c.engine.id : 0,c.push==starflight::Push::Tank ? c.engine.exhaust/1000 : 0); }

int main(int argc, char** argv) {
    if (argc<6) { std::fprintf(stderr,"see the head of diaspora_told.cpp\n"); return 2; } const auto n=[&](int i) { return std::atof(argv[i]); }; const auto all=genesis::world::people::peoples(); const genesis::world::people::People* who=nullptr; for (const auto& p:all) if (!std::strcmp(p.name,argv[2])) who=&p; if (!who) return 2;
    const auto life=phenomena::with(who->home,who->seed); const auto story=choice::live(life,-10000,20000); const auto tale=phenomena::unfold(life,story,who->seed); double watts=0, urge=0; const double when=fit::leaves(story,choice::Room::OtherStars); for (const auto& c:story.choices) if (c.year==when) watts=std::max(watts,c.watts);
    if (when>1e9) { std::fprintf(stderr,"%s never goes to other stars\n",argv[2]); return 3; } double most=0; for (const auto& y:story.years) { if (y.year<=when) urge=y.urge; most=std::max(most,y.homeW+y.awayW); }
    // Births: what is left of them where all are well off.
    const auto& body=who->home.folk; diaspora::Settings s; s.home=home(n(3),n(4),n(5)); s.folk={body.kg,body.lives,body.births*(1-body.calms),body.enough,urge,false}; s.might.watts=watts; s.might.star=who->home.sun.watts/starswarm::kSunW; s.might.mass=who->home.sun.gm/starswarm::kSunGM; fit::stars(s.might,thrust::engines(tale,life,story,when),body.enough*starflight::kYear);
    s.later=s.might; s.later.watts=most; fit::stars(s.later,thrust::engines(tale,life,story,story.years.back().year),body.enough*starflight::kYear); s.places=12000; if (std::getenv("TELL")) { for (const auto* m:{&s.might,&s.later}) { std::fprintf(stderr,"%s: %.3g W, sheet %d %.3g kg/m2 %.0f K, urge %.5f births %.4f\n",argv[2],m->watts,int(m->sheets),m->film,m->hotK,urge,s.folk.births); for (const auto& e:m->engines) std::fprintf(stderr,"  %d %.3g m/s %.3g W/kg %.3g N/kg %.3g J/kg tank %.2f\n",e.id,e.exhaust,e.watts,e.pull,e.joules,e.tank); } }
    const auto w=diaspora::spread(s); if (w.first.speed<=0) { std::fprintf(stderr,"%s cannot reach the next star\n",argv[2]); return 4; }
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
