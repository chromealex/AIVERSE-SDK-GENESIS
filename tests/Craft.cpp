// The form of what flies, src/Craft.h: it carries itself with a round standing still, is no louder than they bear, its arms and legs hold, nothing stands in anything else, and what was found is cheaper
// than its neighbours. Run with a word to see all of it.
#include "../src/Craft.h"
#include "Peoples.h"

#include <cstdio>
#include <set>
#include <string>

using namespace aiverse::genesis;
int main(int argc, char**) {
    int bad=0, seen=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } }; std::set<int> forms;
    for (const auto& q:peoples::all()) { const auto home=phenomena::with(q.home,q.seed); const auto story=choice::live(home,-10000,9000); const goods::Years years(home,story,q.seed); goods::Frame f; f.massKg=q.home.ground.bodyKg; f.gravityG=q.home.ground.gravityG;
        for (const double year:{-6000.,1000.,4000.,8000.}) { const auto t=years.at(year); ride::Place town; town.deckM=15; const auto p=ride::placeOf(t,f,town); double before=0; for (const double load:{120.,400.}) { const auto who=std::string(q.name)+" "+std::to_string(int(year))+", "+std::to_string(int(load))+" kg"; const auto o=craft::seek(t,f,p,{.loadKg=load,.mps=40});
            if (p.engineW<=0 || p.storeJ<=0) need(!o.known,who,"flies without an engine"); if (!o.known) continue; ++seen; const double g=p.gravity, r=o.blade.longM; const int n=int(o.hubs.size());
            if (argc>1) std::printf("%-24s %5.0f kg, %2d rounds of %.2f m, %d blades, %4.0f dB, wing %4.1f m, hull %.2f x %.2f x %.2f, %zu legs, %s\n",who.c_str(),o.kg,n,2*r,o.blade.count,o.noiseDb,o.spanM,o.hull.longM,o.hull.wideM,o.hull.highM,o.legs.size(),o.holds);
            forms.insert(n*1000+o.blade.count*100+int(o.spanM*2)); need(std::fabs(load+o.bladesKg+o.armsKg+o.hullKg+o.legsKg+o.tailKg+o.enginesKg+o.storeKg-o.kg)<.03*o.kg,who,"parts do not add up"); need(o.kg>before,who,"a heavier load flies in a lighter craft"); before=o.kg;
            need(o.noiseDb<=p.loudest+1e-6,who,"too loud"); need(n>=4 && o.blade.tipMps<.72*p.sound,who,"blades as fast as sound");
            // Every round for itself: clear of the others, and all of them about the middle, or it hangs askew.
            double mx=0, my=0; for (int i=0;i<n;++i) { mx+=o.hubs[std::size_t(i)][0]; my+=o.hubs[std::size_t(i)][1]; for (int k=0;k<i;++k) need(std::hypot(o.hubs[std::size_t(i)][0]-o.hubs[std::size_t(k)][0],o.hubs[std::size_t(i)][1]-o.hubs[std::size_t(k)][1])>2*r,who,"two rounds stand in each other"); } need(std::hypot(mx,my)<1e-6*n+1e-6,who,"hangs askew");
            // Power of a round out of momentum alone, without any loss: no craft hangs in the air for less.
            const double N=o.kg*g, ideal=N*std::sqrt(N/(2*p.airDense*n*3.14159*r*r)); need(o.hoverW>ideal && o.hoverW<3*ideal,who,"hangs for nothing, or for too much"); need(o.enginesKg*p.engineW>=o.hoverW*std::pow(double(n)/(n-2),1.5)*.99,who,"falls when a round fails");
            // An arm of its own holds what its round pulls in a gust; the wall of the tube is told, so its strength can be reckoned anew.
            const auto& bone=t.stuff[std::size_t(o.frame)]; for (const auto& b:o.arms) { need(b.wallM>0 && b.thickA>=b.wallM && b.thickB>=b.wallM && b.thickA<.5,who,"a beam that is none"); if (std::string(o.holds)!="each by its own arm") continue; const double L=std::hypot(b.a[0]-b.b[0],b.a[1]-b.b[1]), M=N/n*L*craft::kGusts/2, W=3.14159/4*b.wallM*b.thickA*b.thickA*(1+3*b.broad); need(M/W<bone.pa,who,"an arm breaks"); }
            // It stands: as wide as its legs reach the wind of a storm does not turn it over, and the ground bears its soles.
            const auto soil=under::soil(t); double reach=1e9; for (std::size_t i=0;i<o.legs.size();++i) reach=std::min(reach,std::hypot(o.legs[i].b[0],o.legs[i].b[1])); need(o.legs.size()>=3 && reach>.2*o.hull.highM,who,"falls over"); need(N/(double(o.legs.size())*3.14159*o.soles[0]*o.soles[0])<=soil.most*1.01,who,"sinks in"); need(o.hull.floorM>=.15 && o.hubs[0][2]>=p.tallM,who,"its blades at the height of heads");
            // What was found is no dearer than what it is given by hand.
            for (const int by:{4,8}) { auto a=craft::Ask{.loadKg=load,.mps=o.mps}; a.rounds=by; a.across=2; a.spanM=o.spanM; a.chordM=o.spanM/10; const auto k=craft::seek(t,f,p,a); if (k.known && std::fabs(k.mps-o.mps)<1e-6) need(o.hours<=k.hours*1.03,who,"a number of rounds given by hand is cheaper"); }
        } } }
    if (argc>1) std::printf("%d forms of %d\n",int(forms.size()),seen); need(seen>=6,"all","hardly anybody flies"); need(forms.size()>=6,"all","one form for everybody")      /* who learns nothing new flies the same for ages */; if (argc<2) std::puts(bad ? "craft: FAILED" : "craft: ok"); return bad ? 1 : 0;
}
