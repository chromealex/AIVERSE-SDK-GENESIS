// The wave of a people over the galaxy for the page (examples/site/alien/wave.js): the places into a file, what there is to say about them as JSON to stdout.
//   world_diaspora_told OUT.bin NAME RA DEC PC [TALL CRAFT]      TALL, CRAFT: metres and the word of `spaceport` in systems.json, then the first ship gets its form (src/Farship.h); NAME: Vihor, Aera, Lethe; who they are, when they can go and with what engines the general model of a people says (src/Choice.h, src/Thrust.h)
// The file, little endian, places in the order they were reached: for all r (u16, pc), then turn (u16, 65536 to a circle), year (u16, 65535 is the last), from (u16), clan (u8).
#include "../../src/Diaspora.h"
#include "../../src/Farship.h"
#include "../../src/Fit.h"
#include "../../src/StarWork.h"
#include "ChoicePeople.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <future>
#include <numeric>
using namespace aiverse::genesis;

/// Where a star of the sky is in the galaxy: J2000 degrees and parsecs from the Sun.
static diaspora::At home(double ra, double dec, double pc) {
    constexpr double k=starflight::kPi/180, pole=192.85948*k, high=27.12825*k; ra*=k; dec*=k; const double sb=std::sin(high)*std::sin(dec)+std::cos(high)*std::cos(dec)*std::cos(ra-pole), b=std::asin(sb);
    const double l=122.93192*k-std::atan2(std::cos(dec)*std::sin(ra-pole),std::cos(high)*std::sin(dec)-std::sin(high)*std::cos(dec)*std::cos(ra-pole)); return {-8178+pc*std::cos(b)*std::cos(l),pc*std::cos(b)*std::sin(l),20+pc*sb};
}
static void said(const starflight::Crossing& c) { std::printf("\"years\":%.0f,\"light\":%.4f,\"who\":%d,\"push\":%d,\"engine\":%d,\"exhaustKmS\":%.0f",c.years,c.speed/starflight::kC,int(starflight::named(c)),int(c.push),c.push==starflight::Push::Tank ? c.engine.id : 0,c.push==starflight::Push::Tank ? c.engine.exhaust/1000 : 0); }

/// What becomes of the light where they have lived for so many years: visible, the share of it that is left; heat, the share of all light that leaves as warmth; at so many kelvin.
/// Stars by how many are born of each mass (Kroupa 2001) and how long they shine, giants as one kind. Assumed: a quarter of the stars has homes, as in the wave; the rest, where
/// machines only work, gets its sheets when all light at home is not enough any more and the way to the next star has been gone once more; a colony grows as its people did at home; one star in twenty has a world with life of its own, which keeps its light.
struct Kind { double suns, light, seen; };      // light, seen: its share of all light and of what the eye sees of the galaxy
static std::vector<Kind> kinds() {
    std::vector<Kind> o; double all=0, eye=0; const auto put=[&](double suns, double kelvin, double many) { const auto planck=[&](double um) { return 1/(std::pow(um,5)*(std::exp(14387.77/(um*kelvin))-1)); }; double band=0; for (double um=.41;um<.7;um+=.02) band+=planck(um)*.02; const double seen=band*2*3.7418e8/3.14159/2*3.14159/(5.670374e-8*std::pow(kelvin,4)); Kind k{suns,many*suns,many*suns*seen}; all+=k.light; eye+=k.seen; o.push_back(k); };
    const double edge[]{.1,.25,.45,.7,.95,1.2,1.6,2.2,3.5,6,12}; double born=0; for (int i=0;i<10;++i) { const double a=edge[i], b=edge[i+1], m=std::sqrt(a*b), slope=m<.5 ? 1.3 : 2.3, top=m<.5 ? 2 : 1, many=top*std::pow(m,-slope)*(b-a), suns=m<.43 ? .23*std::pow(m,2.3) : m<2 ? std::pow(m,4) : 1.5*std::pow(m,3.5), lives=std::min(1.,10*m/suns/10); const auto sun=starwork::sunBy(suns); put(suns,sun.kelvin,many*lives); if (m>.95 && m<2.2) born+=many*.012; } put(60,4500,born); for (auto& k:o) { k.light/=all; k.seen/=eye; } return o;
}
/// What a people wants of its star so many years after the first ships left it, W, by its own story; 1e30 from the year on when it takes all that the light at home gives.
struct Want { std::vector<std::pair<double,double>> years; double full=1e30; double in(double year) const { if (year>=full) return 1e30; double w=0; for (const auto& [y,q]:years) { if (y>year) break; w=std::max(w,q); } return w; } };
static Want wants(const choice::Story& story, double from, double sunW) { Want o; double most=0; for (const auto& y:story.years) most=std::max(most,y.homeW+y.awayW); for (const auto& y:story.years) { const double w=y.homeW+y.awayW; if (most>.1*sunW && w>=.95*most) o.full=std::min(o.full,std::max(y.year-from,0.)); if (y.year>=from) o.years.push_back({y.year-from,w}); } return o; }
static void dims(const starwork::Can& can, const starwork::Need& need, const Want& want, double hop, double wait) {
    constexpr double kHomes=.25, kLiving=.05; struct One { Kind k; starwork::Design free, living; }; std::vector<One> all; for (const auto& k:kinds()) all.push_back({k,starwork::designFor(can,need,k.suns,false),starwork::designFor(can,need,k.suns,true)});
    if (std::getenv("TELL")) for (const auto& o:all) std::fprintf(stderr,"  %.3g suns, light %.3f, seen %.3f: stops %.2f in %.0f years at %.0f K, for %.3g years; with life %.2f\n",o.k.suns,o.k.light,o.k.seen,o.free.cover,o.free.years,o.free.kelvin,o.free.runsOut,o.living.cover);
    std::string at, left, heat, warm; char b[32]; const auto say=[&](std::string& to, const char* f, double v) { std::snprintf(b,sizeof b,f,v); to+=(to.empty() ? "" : ",")+std::string(b); };
    for (int i=0;i<=44;++i) { const double year=30*std::pow(10,i/44.*7.6); double seen=0, hot=0, kelvin=0; for (const auto& o:all) for (int homes=0;homes<2;++homes) for (int life=0;life<2;++life) { const double part=(homes ? kHomes : 1-kHomes)*(life ? kLiving : 1-kLiving), age=homes ? year : year-want.full-wait-hop; auto n=need; if (!life) n.keep=0; auto c=age>0 ? starwork::coverIn(life ? o.living : o.free,n,age) : starwork::Cover{}; if (homes) c.share=std::min(c.share,year>wait ? want.in(year-wait)/(o.k.suns*starswarm::kSunW*std::max((life ? o.living : o.free).turns,.05)) : 0.); seen+=part*o.k.seen*(1-c.share); hot+=part*o.k.light*c.share; kelvin+=part*o.k.light*c.share*c.heatK; } say(at,"%.0f",year); say(left,"%.3f",seen); say(heat,"%.3f",hot); say(warm,"%.0f",hot>1e-6 ? kelvin/hot : 0); }
    std::printf(",\"light\":{\"years\":[%s],\"seen\":[%s],\"heat\":[%s],\"kelvin\":[%s]}",at.c_str(),left.c_str(),heat.c_str(),warm.c_str());
}

/// The first ship that leaves: of four forms that the search finds the one that weighs least with its frame.
static void ship(const starflight::Front& front, const farship::Folk& folk, const shipform::Matter& of) {
    const auto s=farship::design(front.way,{front.hop,3e5},folk); if (!s.can) return; std::vector<std::future<shipform::Form>> all; for (int i=1;i<=4;++i) all.push_back(std::async(std::launch::async,[&,i] { return farship::grow(s,folk,of,std::uint64_t(i),9000); }));
    shipform::Form best; for (auto& q:all) if (auto f=q.get();f.can && (!best.can || f.bill.all()<best.bill.all())) best=std::move(f); if (!best.can) return;
    std::printf(",\"ship\":{\"heads\":%.0f,\"aged\":%.0f,\"tonnes\":%.4g,\"fuel\":%.3g,\"long\":%.0f,\"ringKm\":%.0f,\"form\":[",s.heads,s.aged,s.start/1000,s.fuel/s.start,shipform::around(best).r*2,s.reach/1000); bool some=false; for (double v:shipform::pack(best)) { std::printf("%s%.4g",some ? "," : "",std::fabs(v)<1e-3 ? 0. : v); some=true; } std::printf("]}");
}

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
    bool some=false; for (const auto& o:w.outside) if (o.from>=0 && o.way.can) { std::printf("%s{\"name\":\"%s\",\"left\":%.0f,\"year\":%.0f,",some ? "," : "",o.ru,o.left,o.year); said(o.way); std::printf("}"); some=true; } std::printf("]"); starwork::Need need; need.patience=who->home.folk.patience; dims(starwork::canOf<phenomena::Turn>(story.years.back().skill,tale,story.years.back().year),need,wants(choice::live(life,-10000,100000),when,who->home.sun.watts),w.first.way.years,w.first.wait);
    if (argc>7) { const bool grown=!std::strcmp(argv[7],"grown"), spun=!std::strcmp(argv[7],"spun"); farship::Folk f; f.kg=body.kg; f.tall=n(6); f.weight=who->home.ground.gravityG*9.81; f.shieldDense=grown || spun ? 1050 : 2600; ship(w.first,f,grown ? shipform::kWood : spun ? shipform::woven(5.8e9,1560) : shipform::kSteel); } std::printf("}\n"); return 0;
}
