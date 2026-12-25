// How high a people hangs its dwellings once ground is dear, and how the trunks under them stand by each other (src/Spire.h, docs/spire.md): the numbers of a planet come in, the trunks go out. Some seconds.
//   spires_told YEAR FOLK [out.mass] < numbers.json      YEAR: of their own story; FOLK: how many live in that town, which says what a m2 of its ground costs
//        out.mass: an empty Mass (src/Mass.h) and after it stems, ways and ropes (src/Raised.h); a line of JSON goes to stdout
#include "DwellSite.h"
#include "Means.h"
#include "ShelterSite.h"
#include "SpireShape.h"
#include "Tall.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    using namespace aiverse::genesis; if (argc<3) { std::fprintf(stderr,"spires_told YEAR FOLK [out.mass]\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const ::genesis::planet::Json j(numbers); const auto at=::genesis::world::shelterSite(j); if (!at.present) { std::cout<<"\n"; return 0; }
    const double year=std::atof(argv[1]), folk=std::atof(argv[2]); const means::People people(::genesis::world::shelterHome(at),at.seed,at.folk,year); auto m=people.at(year); ::genesis::world::dwellPrices(m.time,m.hands,people.home.ground,choice::purse(people.story,year,people.home.folk)); const spire::Site site{at.place,at.body,m.time};
    // One family's dwelling: as heavy as a room of theirs of light stuff with all who are in it.
    // GIVEN(hung): a dwelling is 3.2 body heights wide, 1.8 high, 60 kg for a m2 of its skin; comes from Later.h and Grove.h once they are joined on.
    const double tall=at.body.heightM, wide=3.2*tall, high=1.8*tall; const int kin=std::max(2,int(at.body.kin+.5)); spire::Home home{60*(3.1416*wide*high+1.57*wide*wide)+kin*at.body.kg*2,wide*high,wide,high,double(kin)};
    spire::Ask ask; ask.clear=1.8*tall; ask.landHours=tall::land(folk,30,at.body.walkMps); const auto h=spire::heights(site,home,ask); const auto& g=h.group; int n[4]{}; for (const auto& b:g.bonds) ++n[int(b.how)];
    std::printf("{\"year\":%.0f,\"folk\":%.0f,\"gravity\":%.2f,\"storm\":%.0f,\"land\":%.2f,\"stands\":%d",year,folk,site.place.gravity/9.81,site.place.stormMps,ask.landHours,int(h.stands()));
    if (h.stands()) std::printf(",\"over\":%d,\"about\":%d,\"high\":%.1f,\"apart\":%.1f,\"stuff\":\"%s\",\"below\":%.2f,\"middle\":%.2f,\"top\":%.2f,\"wall\":%.2f,\"foot\":%.2f,\"deep\":%.1f,\"kg\":%.0f,\"ways\":%d,\"ropes\":%d,\"feet\":%d,\"grown\":%d,\"year_head\":%.1f,\"m2_head\":%.2f,\"alone\":%.0f,\"together\":%.0f",h.over,h.about,h.high,g.ties.apartM,shelter::matter(int(g.one.stuff)).name.en,g.one.at[0].r,g.one.r(h.high/2),g.one.r(h.high),g.one.at[0].wall,g.one.foot,g.one.deep,g.one.kg,n[0],n[1],n[2],n[3],h.year,h.m2,g.alone,g.year);
    std::puts("}"); if (argc>3 && h.stands()) { std::vector<std::uint8_t> o; ::genesis::world::mass::Mass{}.write(o); spire::shape(g,h.hangs).write(o); std::ofstream(argv[3],std::ios::binary).write(reinterpret_cast<const char*>(o.data()),std::streamsize(o.size())); }
}
