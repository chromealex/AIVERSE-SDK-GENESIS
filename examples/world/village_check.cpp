// The village of one visitor's people up in the trees, reckoned as a page does it (Village.h): in pieces, and again, and with a house in place of its plot.
//   world_village systems.json
#include "Village.h"
#include <cstdio>
#include <fstream>
#include <iterator>

int main(int argc, char** argv) {
    using namespace genesis::world; if (argc<2) { std::fprintf(stderr,"world_village systems.json\n"); return 2; } int bad=0; const auto sure=[&](bool ok, const char* what) { if (!ok) { ++bad; std::printf("NOT: %s\n",what); } };
    std::ifstream in(argv[1]); const std::string all{std::istreambuf_iterator<char>(in),{}}; std::string numbers;
    for (std::size_t at=0;numbers.empty() && (at=all.find("\"numbers\"",at))!=std::string::npos;++at) { const auto from=all.find('{',at); std::size_t to=from; for (int deep=0;to<all.size();) { deep+=(all[to]=='{')-(all[to]=='}'); ++to; if (!deep) break; } const auto one=all.substr(from,to-from); if (genesis::planet::Json(one).word("name")=="Aera") numbers=one; } if (numbers.empty()) { std::puts("no such planet"); return 2; }
    const Valley v{3}; village::Place place; place.people=60; place.lat=40; place.lon=-70; place.before=20; place.land=aiverse::genesis::dwell::land(village::kCells,village::kCell,[&](double x, double y) { return v.high(x,y); },[&](double x, double y) { return v.water(x,y); },[&](double x, double y) { return v.good(x,y); },[&](double x, double y) { return v.wood(x,y); });
    const auto bytes=village::pack(place); village::Place back; sure(village::unpack(bytes.data(),bytes.size(),back) && back.land.high==place.land.high && back.land.wood==place.land.wood && back.land.far==place.land.far && back.people==60,"the ground is the same on the other side"); for (std::size_t cut:{std::size_t(3),bytes.size()/2,bytes.size()-1}) sure(!village::unpack(bytes.data(),cut,back),"a torn ground is not taken");
    { village::Village walks(numbers,"w1",-6200); sure(!walks.may(),"who walks has no village in the trees"); }      // w1, test: visitors whose people walk, and fly
    std::vector<std::uint8_t> first; for (int again=0;again<2;++again) {
        village::Village w(numbers,"test",-6200); sure(w.may(),"who flies may live in the trees"); auto many=place; many.people=9000; sure(!w.begin(many),"a city is not told house by house"); if (!w.begin(place)) { sure(false,"there is a village"); break; } while (!w.step()) {} const auto p=w.plan();
        sure(p.houses>4 && p.aloft*2>p.houses,"most of them live up in the trees"); sure(!p.kinds.empty() && p.kinds.size()<=p.plots.size() && p.kinds.front().count>=p.kinds.back().count,"the commonest first");
        const auto file=[&](const std::vector<std::uint8_t>& house) { auto o=p.head; for (std::size_t i=0;i<p.plots.size();++i) { const auto& b=!i && !house.empty() ? house : p.plots[i]; o.insert(o.end(),b.begin(),b.end()); } o.insert(o.end(),p.tail.begin(),p.tail.end()); return o; };
        abode::Found f; const auto bare=file({}); double x=0, y=0; sure(f.read(bare.data(),bare.size()) && f.at(-6200) && f.masses.size()==p.plots.size() && !f.trunks.empty() && f.works.size()>=std::size_t(p.houses),"what goes out can be read"); for (const auto& k:f.works) if (k.from<=-6200 && k.to>-6200) { x+=k.x; y+=k.y; } sure(std::fabs(x)+std::fabs(y)<1e-6 && std::fabs(f.place.lat-40)<.01 && std::fabs(f.place.lon+70)<.02 && !f.place.people,"it lies round its own middle, not far from the town"); if (again) { sure(bare==first,"the same visitor finds the same village"); continue; } first=bare;
        w.seek(p.kinds.front(),0,300); while (!w.seek(20)) {} const auto house=w.house(); sure(!house.empty(),"a house is found soon"); const auto whole=file(house); sure(f.read(whole.data(),whole.size()) && !f.raised.front().empty() && f.masses.size()==p.plots.size(),"a house takes the place of its plot"); if (p.kinds.front().floor>1) { float low=1e9f; for (const auto& l:f.raised.front().leaves) for (const auto& q:l.rim) low=std::min(low,q[2]); sure(low>p.kinds.front().floor-1,"its boards hang where they were reckoned"); }
        std::printf("%d houses, %d of them aloft, %zu kinds, %zu trunks, %zu bytes\n",p.houses,p.aloft,p.kinds.size(),f.trunks.size(),whole.size()); }
    if (!bad) std::puts("ok"); return bad!=0;
}
