// Probabilistic biosphere timelines (src/ExoplanetBiosphere.h, paper B):
// Earth's window and clocks, the two posteriors, Earth's record recovered,
// leave-one-out on Earth's steps, the catalogue planets and the reply key.
// Writes the table for numeric-mode parity.
#include <array>
#include "ExoplanetBiosphere.h"
#include "ExoplanetCatalog.h"
#include "ExoplanetReply.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace ex=aiverse::genesis::exoplanet;
namespace bio=aiverse::genesis::exoplanet::biosphere;

int main(int argc,char** argv) {
    std::ostringstream out;
    int failed=0;
    auto check=[&](bool ok,const std::string& what) { if (!ok) { ++failed; std::cerr<<"FAIL "<<what<<"\n"; } };
    char b[512];
    const auto& earth=bio::earthTrack();
    std::snprintf(b,sizeof b,"earth onset %.3f end %.3f (%s) liquid %.3f light %.3f oxygen clock at 4.57 Gyr %.3f\n",earth.onsetGyr,earth.endGyr,earth.endWhy,
                  earth.liquidGyr,earth.lightGyr,bio::clockAt(earth.age,earth.oxygen,4.57));
    out<<b;
    // Earth runs away 0.8-1.3 Gyr from now (as assumed by Snyder-Beattie et al. 2021).
    check(earth.onsetGyr==0.17 && earth.endGyr>4.567+0.8 && earth.endGyr<4.567+1.3,"Earth's window");
    const bio::Settings s;
    const auto dm=bio::delayMedians(s);
    std::snprintf(b,sizeof b,"delays on the oxygen clock: oxygen %.3f animal air %.3f\n",dm.first,dm.second); out<<b;
    std::vector<bio::Track> tracks;
    for (const auto& e : ex::entries) tracks.push_back(bio::track(e.make()));
    const bio::Record rec;
    const bio::Interval record[bio::stepCount]={rec.life,rec.oxygenic,rec.oxygen,rec.complexCells,rec.animalAir,rec.animals,rec.intelligence};
    for (auto h : {bio::Hypothesis::gated,bio::Hypothesis::hard}) {
        const std::string hn=bio::name(h);
        const auto& post=bio::defaultPosterior(h);
        const auto w=bio::waits(post);
        std::snprintf(b,sizeof b,"%s: effective samples %.0f\n",hn.c_str(),post.effectiveSamples); out<<b;
        check(post.effectiveSamples>200,hn+" effective samples");
        for (int k=0;k<bio::chanceCount;++k) {
            std::snprintf(b,sizeof b,"  expected wait %-13s %.3g [%.3g, %.3g] Gyr\n",bio::stepKeys[bio::chanceSteps[k]],w[std::size_t(k)].median,w[std::size_t(k)].low,w[std::size_t(k)].high);
            out<<b;
        }
        // The share of rate sets under which Earth's chain would rarely finish in time.
        const auto ds=bio::draws(s,s.paths,s.seed^0xD4A3ull);
        int below=0;
        for (const auto& r : post.draws) {
            double p=0;
            for (const auto& d : ds) p+=bio::chance(earth,r,d,earth.endGyr)[bio::intelligence];
            below+=p/double(ds.size())<0.01;
        }
        const double share=below/double(post.draws.size());
        std::snprintf(b,sizeof b,"  rate sets with P(intelligence in Earth's window) < 1 %%: %.3f\n",share); out<<b;
        // Snyder-Beattie et al. (2021): most posterior weight on rates that make us unlikely.
        if (h==bio::Hypothesis::hard) check(share>0.5,"hard: most rate sets make intelligence rare");
        else check(share<0.2,"gated: few rate sets make intelligence rare");
        // Earth's record recovered on Earth's own clocks: each record interval
        // meets the 16-84 % range of the predicted date.
        const auto er=bio::predict(earth,post,s,4.567,false);
        for (const auto& x : er.steps) {
            std::snprintf(b,sizeof b,"  earth %-13s by now %.3f [%.3g, %.3g] ever %.3f at %.2f [%.2f, %.2f] record %.2f-%.2f\n",bio::stepKeys[x.step],x.byNow,x.byNowLow,x.byNowHigh,
                          x.ever,x.median,x.low,x.high,record[x.step].lo,record[x.step].hi);
            out<<b;
            if (h==bio::Hypothesis::gated) check(record[x.step].hi>=x.low && record[x.step].lo<=x.high,"gated recovers Earth's "+std::string(bio::stepKeys[x.step]));
        }
        // Leave one step out: Earth's recorded wait falls inside 5-95 % of the prediction.
        for (const auto& ho : bio::leaveOneOut(h,s)) {
            const std::string step=bio::stepKeys[bio::chanceSteps[ho.step]];
            std::snprintf(b,sizeof b,"  held out %-13s record %.3f-%.3f predicted %.3g [%.3g, %.3g] PIT %.3f-%.3f\n",step.c_str(),ho.recordLow,ho.recordHigh,
                          ho.predictedMedian,ho.predictedLow,ho.predictedHigh,ho.pitLow,ho.pitHigh);
            out<<b;
            check(ho.pitHigh>=0.05 && ho.pitLow<=0.95,hn+" leave-one-out "+step);
        }
        for (std::size_t i=0;i<tracks.size();++i) {
            const auto& e=ex::entries[i];
            const auto& t=tracks[i];
            const auto r=bio::predict(t,post,s,t.nowGyr,false);
            std::snprintf(b,sizeof b,"  %-12s onset %.2f end %5.2f %-8s liquid %5.2f light %5.2f | by now: life %.3g oxygenic %.3g oxygen %.3g animals %.3g | ever animals %.3g\n",
                          e.id,t.onsetGyr,std::min(t.endGyr,99.0),t.endWhy,t.liquidGyr,t.lightGyr,r.steps[bio::life].byNow,r.steps[bio::oxygenic].byNow,
                          r.steps[bio::oxygen].byNow,r.steps[bio::animals].byNow,r.steps[bio::animals].ever);
            out<<b;
            const std::string id=e.id;
            // No liquid water ever: nothing happens.
            if (id=="venus" || id=="k2-18b" || id=="trappist-1d" || id=="mars") check(r.steps[bio::life].ever==0,id+" stays lifeless");
            // A red dwarf's contraction delays the ocean (Luger & Barnes 2015).
            if (id=="trappist-1e" || id=="proxima-b") check(t.onsetGyr>0.3,id+" waits for its star to settle");
            // The chain is ordered: no step more likely than the one before it.
            for (int k=1;k<bio::stepCount;++k) check(r.steps[std::size_t(k)].ever<=r.steps[std::size_t(k-1)].ever+1e-12,id+" ordered chain");
        }
    }
    // The reply key: a sampled history is reproducible and ordered.
    namespace rp=ex::reply;
    rp::Options o;
    const auto in=rp::parse(R"({"planet":"kepler-452b","biosphere":{"draw":7}})",o);
    check(o.biosphere && o.biosphereDraw==7,"biosphere key parses");
    const auto v=rp::biosphereValue(in,o);
    const auto& draw=v["hypotheses"].arr.front()["draw"];
    // Each step comes after its gate. Complex cells and animal-grade air both
    // wait on the Great Oxidation, so either may come first.
    std::array<double,bio::stepCount> at; at.fill(-1);
    for (int k=0;k<bio::stepCount;++k) {
        const auto& x=draw[bio::stepKeys[k]];
        if (x.type==aiverse::plugins::json::Value::Type::Number) at[std::size_t(k)]=std::stod(x.s);
    }
    const int gate[bio::stepCount]={-1,bio::life,bio::oxygenic,bio::oxygen,bio::oxygen,bio::complexCells,bio::animals};
    for (int k=1;k<bio::stepCount;++k) {
        if (at[std::size_t(k)]<0) continue;
        check(at[std::size_t(gate[k])]>=0 && at[std::size_t(k)]>=at[std::size_t(gate[k])]-1e-9,std::string("draw ordered at ")+bio::stepKeys[k]);
    }
    if (at[bio::animals]>=0) check(at[bio::animals]>=at[bio::animalAir]-1e-9,"draw: animals after animal-grade air");
    out<<"kepler-452b draw 7: "<<aiverse::plugins::json::dump(draw)<<"\n";
    if (argc>1) std::ofstream(argv[1])<<out.str();
    std::cout<<out.str();
    return failed ? 1 : 0;
}
