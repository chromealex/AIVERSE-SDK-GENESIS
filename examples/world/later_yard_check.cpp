// The late buildings of one visitor's people, reckoned as the page does it (LaterYard.h) but by one thread and with the time told; and that what goes out is a file the scene reads (Found.h).
//   world_later_yard systems.json PLANET WHO [TRIES] [OUT-DIR]
#include "Found.h"
#include "LaterYard.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
using namespace genesis::world;
int main(int c, char** v) {
    if (c<4) { std::fputs("world_later_yard systems.json PLANET WHO [TRIES] [OUT-DIR]\n",stderr); return 2; } int bad=0; const auto sure=[&](bool ok, const char* what) { if (!ok) { ++bad; std::printf("NOT: %s\n",what); } };
    std::ifstream in(v[1]); const std::string all{std::istreambuf_iterator<char>(in),{}}; std::string numbers; for (std::size_t at=0;numbers.empty() && (at=all.find("\"numbers\"",at))!=std::string::npos;++at) { const auto from=all.find('{',at); std::size_t to=from; for (int deep=0;to<all.size();) { deep+=(all[to]=='{')-(all[to]=='}'); ++to; if (!deep) break; } const auto one=all.substr(from,to-from); if (genesis::planet::Json(one).word("name")==v[2]) numbers=one; } if (numbers.empty()) { std::puts("no such planet"); return 2; }
    numbers.pop_back(); numbers+=",\"who\":\""+std::string(v[3])+"\",\"upright\":true,\"strange\":true}";      // as site/own.js names a visitor
    const int tries=c>4 ? std::atoi(v[4]) : 4; const auto now=[] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    later_yard::Yard y(numbers,v[3]); if (!y.may()) { std::puts("nobody who builds towns in the scene"); return 1; } const double began=now(); double worst=0; for (bool over=false;!over;) { const double t=now(); over=y.step(); worst=std::max(worst,now()-t); }
    const auto& w=y.tale().who; { const auto s=shelterSite(genesis::planet::Json(numbers)); if (!s.life.who.empty()) { const auto kin=whoLives(s.life).traits; std::printf("the scene: %.2f m, %.0f kg, %s\n",kin.heightM,kin.massKg,kin.forebear.c_str()); sure(std::fabs(kin.heightM-w.highM)<1e-9 && (w.minds>1 || std::fabs(kin.massKg-y.tale().kg)<1e-9),"they are who the scene shows"); } } std::printf("%.2f m, %.0f kg, moves %d; years, parents and prices %.1f s, the longest step %.1f s; %zu ages\n",w.highM,y.tale().kg,int(w.moves),now()-began,worst,y.ages.size()); sure(!y.ages.empty(),"they come to kilns"); for (std::size_t i=1;i<y.ages.size();++i) sure(y.ages[i].from>=y.ages[i-1].from && y.ages[i].engines>y.ages[i-1].engines,"kilns first, then engines");
    for (const auto& a:y.ages) { std::vector<std::uint8_t> file; std::size_t houses=0; for (int i=0;i<tries;++i) { later_yard::Rise r(a,i,4000); const double t=now(); worst=0; for (bool over=false;!over;) { const double u=now(); over=r.step(); worst=std::max(worst,now()-u); } const auto& k=r.kept(); std::printf("  from %.0f %s: %s, %.0f m high, %.0f wide, %.0f heads, net %.1f, %.2f MB, %.1f s, the longest step %.1f s\n",a.from,a.engines>0 ? "engines" : "kilns",r.stands() ? "stands" : "none",k.sum.high,r.wide(),k.sum.heads,k.sum.net,double(r.file().size())/1e6,now()-t,worst); std::fflush(stdout);
            sure(r.stands()==!r.file().empty(),"what stands is drawn, and nothing else"); if (!r.stands()) continue; ++houses; file.insert(file.end(),r.file().begin(),r.file().end()); if (c>5) { std::ofstream f(std::string(v[5])+"/late-"+std::to_string(int(a.engines))+"-"+std::to_string(i)+".mass",std::ios::binary); f.write(reinterpret_cast<const char*>(r.file().data()),std::streamsize(r.file().size())); } }
        abode::Found f; sure(houses>0 && f.read(file.data(),file.size()) && f.loose && f.masses.size()==houses && f.at(a.from),"the buildings of an age are a file of houses"); }
    if (!bad) std::puts("ok"); return bad!=0;
}
