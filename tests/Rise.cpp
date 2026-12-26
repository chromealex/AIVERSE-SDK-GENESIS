// What stands free and what lies between (src/Rise.h, docs/tall.md). Nobody tells it a height or an outline, so here is asked whether what comes out stands, and whether it answers as it should
// to the price of the place, to the storm and to whether its people fly.
//   c++ -std=c++20 -O2 -Isrc tests/Rise.cpp -lpthread -o rise && ./rise
#include "Rise.h"
#include <cstdio>
#include <thread>

using namespace aiverse::genesis;
namespace { int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } } }
int main() {
    using K=fabric::Kind; rise::Place p; auto& s=p.site; s.gravity=9; for (const K k:{K::Concrete,K::Reinforced,K::Metal}) s.have.push_back(tall::stuff(k,.002)); s.cover=tall::stuff(K::Reinforced,.002); s.liftMps=15; s.liftHoursJ=1e-9; s.roomM2=40; s.dark=.4; p.floor=5; p.lobes=0;
    std::vector<rise::Place> ask(8,p); ask[1].floor=6.5; ask[2].floor=6.5; ask[2].flies=false; ask[3].floor=6.5; ask[3].site.gravity=27; ask[4].floor=6.5; ask[4].lobes=6; ask[5].floor=6.5; ask[5].site.stormMps*=1.7; ask[6]=ask[1]; ask[7].site.have.clear();
    std::vector<rise::Rise> got(ask.size()); std::vector<std::thread> hands; for (int h=0;h<4;++h) hands.emplace_back([&,h] { for (std::size_t i=std::size_t(h);i<ask.size();i+=4) got[i]=rise::grow(ask[i],3); }); for (auto& h:hands) h.join();
    const char* name[]{"a cheap place","a dear place","the same, nobody flies","the same, three g","the same, six lobes","the same, a worse storm"}; for (int i=0;i<6;++i) { const auto& r=got[std::size_t(i)]; std::printf("%-24s %4.0f m, foot %.0f, top %.0f, %3.0f kg/m2, sways %.3f, %zu decks, %d places\n",name[i],r.high,r.at[0].r,r.at.back().r,r.kg/std::max(r.m2,1.),r.sway,r.decks.size(),r.places); check(r.net>0 && r.worst<=.4 && r.sway<=p.sway*1.05,name[i],r.worst,r.sway); }
    check(got[1].high>got[0].high*1.2,"a dear place is built higher",got[0].high,got[1].high); check(got[1].at.back().r<got[1].at[0].r,"it grows thinner upwards",got[1].at[0].r,got[1].at.back().r);
    check(!got[1].decks.empty() && got[2].decks.empty(),"decks only where they fly",double(got[1].decks.size()),double(got[2].decks.size())); check(got[1].net>got[2].net,"and they pay"); check(got[3].kg/got[3].m2>got[1].kg/got[1].m2 || got[3].high<got[1].high,"weight tells"); check(got[5].net<got[1].net,"a storm costs"); check(got[7].net<0,"out of nothing, nothing");
    // Weighed a second time by hand: what stands at the foot bears all floors above with room to spare.
    { const auto& r=got[1]; const tall::Stuff* own=nullptr; for (const auto& t:s.have) if (t.kind==r.stuff) own=&t; double load=r.kg*s.gravity, cut=0; const double pi=shelter::kPi, storey=1.85*s.tallM; for (int i=0;i<rise::kLevels;++i) { const double q=(r.at[std::size_t(i)].r+r.at[std::size_t(i+1)].r)/2; load+=pi*q*q*(r.high/rise::kLevels/storey)*360*s.gravity; } cut=r.worst*pi*r.at[0].r*r.at[0].r; check(own && load/cut<own->press,"the foot is not crushed",load/cut,own ? own->press : 0); }
    { double area=0; const rise::Level l{0,20,.3,1.8,.7}; auto a=rise::Rise::edge(l,6,0); for (int i=1;i<=2000;++i) { const auto b=rise::Rise::edge(l,6,i/2000.); area+=(a[0]*b[1]-a[1]*b[0])/2; a=b; } check(std::fabs(area/(shelter::kPi*400)-1)<.01,"r is that of a round one as large",area,shelter::kPi*400); }
    auto low=p, high=p; low.floor=4.5; high.floor=6; const auto a=rise::mat(low), b=rise::mat(high); std::printf("between them: %.0f m high round courts of %.0f m; where it is dear %.0f and %.0f m\n",a.high,a.court,b.high,b.court); check(a.net>0 && a.court>10 && a.court<a.each,"houses have a court",a.court,a.each); check(b.high>a.high && b.places>a.places,"dearer: higher, and more craft",a.high,b.high);
    bool same=got[6].high==got[1].high; for (std::size_t i=0;i<got[1].at.size();++i) same=same && got[6].at[i].r==got[1].at[i].r; check(same,"the same seed, another tower"); std::printf("%d faults\n",bad); return bad!=0;
}
