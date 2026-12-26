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
    const int tries=c>4 ? std::atoi(v[4]) : 4; const auto now=[] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    later_yard::Yard y(numbers,v[3]); if (!y.may()) { std::puts("nobody who builds towns in the scene"); return 1; } const double began=now(); double worst=0; for (bool over=false;!over;) { const double t=now(); over=y.step(); worst=std::max(worst,now()-t); }
    const auto& w=y.tale().who; std::printf("%.2f m, %.0f kg, moves %d; years, parents and prices %.1f s, the longest step %.1f s; %zu ages\n",w.highM,y.tale().kg,int(w.moves),now()-began,worst,y.ages.size()); sure(!y.ages.empty(),"they come to kilns"); for (std::size_t i=1;i<y.ages.size();++i) sure(y.ages[i].from>=y.ages[i-1].from && y.ages[i].engines+2*y.ages[i].grown!=y.ages[i-1].engines+2*y.ages[i-1].grown,"ages as they came, each once");
    for (const auto& a:y.ages) { std::vector<std::uint8_t> file; std::size_t houses=0; for (int i=0;i<tries;++i) { later_yard::Rise r(a,i,4000); const double t=now(); worst=0; for (bool over=false;!over;) { const double u=now(); over=r.step(); worst=std::max(worst,now()-u); } const auto& k=r.kept(); const auto stuff=[&](int m) { return r.stands() ? aiverse::genesis::fabric::kNames[std::size_t(r.site().have[std::size_t(m)].kind)] : "nothing"; }; std::printf("  from %.0f %s: %s, of %s on %s, %.0f m high, %.0f wide, %.0f heads, net %.1f, %.2f MB, %.1f s, the longest step %.1f s\n",a.from,a.grown>0 ? "walls" : a.engines>0 ? "engines" : "kilns",r.stands() ? "stands" : "none",stuff(k.plan.skin),stuff(k.plan.bear),k.sum.high,r.wide(),k.sum.heads,k.sum.net,double(r.file().size())/1e6,now()-t,worst); std::fflush(stdout);
            sure(r.stands()==!r.file().empty(),"what stands is drawn, and nothing else"); if (!r.stands()) continue; ++houses; file.insert(file.end(),r.file().begin(),r.file().end()); if (c>5) { std::ofstream f(std::string(v[5])+"/late-"+std::to_string(int(a.engines))+"-"+std::to_string(i)+".mass",std::ios::binary); f.write(reinterpret_cast<const char*>(r.file().data()),std::streamsize(r.file().size())); } }
        for (auto use:{late::Use::Hall,late::Use::Vats,late::Use::Water}) { later_yard::Works r(a,use); const double t=now(); worst=0; for (bool over=false;!over;) { const double u=now(); over=r.step(); worst=std::max(worst,now()-u); } const auto& k=r.told(); std::printf("    %s: %s, %d for %.0f, %.0f m high, %.0f wide, of %s, after %.1f years, %.2f MB, %.1f s, the longest step %.1f s\n",late::kUses[int(use)],k.any ? "stands" : "does not pay",k.count,r.heads(),k.highM,k.wideM,k.any ? aiverse::genesis::fabric::kNames[std::size_t(k.skin)] : "nothing",k.growsY,double(r.file().size())/1e6,now()-t,worst); std::fflush(stdout);
            sure(k.any==!r.file().empty() && worst<4,"what pays is drawn, in short steps"); if (k.any) { abode::Found f; sure(f.read(r.file().data(),r.file().size()) && f.masses.size()==1,"a file of one mass"); } }
        abode::Found f; sure(houses>0 && f.read(file.data(),file.size()) && f.loose && f.masses.size()==houses && f.at(a.from),"the buildings of an age are a file of houses"); }
    if (!bad) std::puts("ok"); return bad!=0;
}
