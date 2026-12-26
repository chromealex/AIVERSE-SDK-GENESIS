// What food, hunters and a watt are worth to bodies that grew from the first animal (src/Descent.h): the numbers kWarm, kCold and kWater of src/Senses.h.
//   g++ -std=c++20 -O2 -Isrc -pthread tools/world/lives.cpp -o lives && ./lives [seeds=6] [children=300000]
// It needs the bodies that grow up (descent::Ages, Kin::young). Five sorts of planet: ours, cold, warm and wet, dry, light.
// Of every kind whose numbers have come to rest it asks: how many more grown children, in ln, for a hundredth more food, a hundredth fewer hunters, a hundredth of its rest less to burn.
#include "Flesh.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>
using namespace aiverse::genesis; using namespace aiverse::genesis::descent;

struct Kept { double kg, warm, food, hunt, need, field; bool water; };

static void ask(const Descent& d, std::vector<Kept>& out) {
    for (const auto& k:d.living) { const auto& t=k.trait; const std::size_t place=std::size_t(k.place); if (std::fabs(k.worth)>=.15) continue;
        double prey=0, killed=0; Ages lost{}, less{}; const Prey me(t); const Brood kids(t);
        for (const auto& o:d.living) { if (o.place!=k.place) continue; const double by=o.many*o.hunt; if (by>1e-12) for (std::size_t a=0;a<lost.size();++a) lost[a]+=hunts(o.trait,kids.at[a])*by;
            const auto finds=[&](const Prey& b, double kg) { const double m=hunts(t,b), joules=kg*kFare[flesh].joule; prey+=m*joules; if (m>0) for (std::size_t a=0;a<less.size();++a) less[a]+=takes(t,kids.at[a].kg,b,m)*joules; };
            for (std::size_t a=0;a<o.young.size();++a) if (o.young[a]>0) finds(o.small.at[a],o.many*o.young[a]);
            if (o.number==k.number) continue; finds(o.grown,o.many*o.trait.kg); killed+=hunts(o.trait,me)*by; }
        const auto worth=[&](double food, double risk, double watt) { Trait q=t; for (double& v:q.finds) v*=food; q.needW+=watt*t.restW; Ages l=less, r=lost; for (double& v:l) v*=food; for (double& v:r) v*=risk; std::array<double,foods> diet{}; double eaten=0, full=0; return d.leaves(q,int(place),prey*food,l,killed*risk,r,diet,&eaten,&full); };
        constexpr double h=.02; const Kept s{t.kg,t.sheds/t.restW,(worth(1+h,1,0)-worth(1-h,1,0))/(2*h),-(worth(1,1+h,0)-worth(1,1-h,0))/(2*h),-(worth(1,1,h)-worth(1,1,-h))/(2*h),t.needW/t.restW,wet(d.world.places[place].realm) || d.world.places[place].realm==Realm::shore};
        if (s.need>0) out.push_back(s); } }

int main(int c, char** v) {
    const int seeds=c>1 ? std::atoi(v[1]) : 6; const long children=c>2 ? std::atol(v[2]) : 300000; std::vector<Kept> all; std::mutex lock; std::atomic<int> next{0}; std::vector<std::thread> crew;
    for (unsigned i=0;i<std::max(1u,std::thread::hardware_concurrency());++i) crew.emplace_back([&] { for (int n;(n=next++)<seeds*5;) { bodyplan::Environment e; const int sort=n%5; if (sort==1) e.temperature_C=2; if (sort==2) { e.temperature_C=26; e.rain_mm=2000; } if (sort==3) e.rain_mm=350; if (sort==4) e.gravity_mg=600;
        Descent d(world(e),std::uint64_t(n/5+1)); d.run(children); for (int i=0;i<200;++i) d.settle(); std::vector<Kept> own; ask(d,own); const std::lock_guard<std::mutex> hold(lock); all.insert(all.end(),own.begin(),own.end()); } });
    for (auto& t:crew) t.join(); std::printf("%zu kinds of %d planets whose numbers rest\n",all.size(),seeds*5);
    // Only who is found out by food counts; on land from a gram up, for the senses of the smallest are another matter.
    const auto say=[&](const char* name, bool water, bool warm) { std::vector<double> need, field; double food=0, hunt=0; for (const auto& s:all) { if (s.water!=water || s.food<=.3) continue; if (!water && (s.kg<1e-3 || (s.warm>.3)!=warm)) continue; need.push_back(s.need/s.food); field.push_back(s.field-1); food+=s.food; hunt+=std::max(s.hunt,0.); }
        if (need.empty()) return; const auto middle=[](std::vector<double>& x) { std::sort(x.begin(),x.end()); return x[x.size()/2]; }; const std::size_t n=need.size(); const double a=middle(need), b=middle(field); std::printf("%-5s need %.2f  hunt %.2f  roam %.2f   (%zu kinds)\n",name,a,hunt/food,b,n); };
    say("warm",false,true); say("cold",false,false); say("water",true,false); return 0; }
