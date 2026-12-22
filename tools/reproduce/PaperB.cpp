// The numbers behind every data figure of paper B (probabilistic biosphere
// timelines, src/ExoplanetBiosphere.h), written as CSV files that
// tools/reproduce/figures_b.py draws. Each file is figN-slug.csv or
// tabN-slug.csv in the directory given (names in paper/B/figures.md).
//
//   genesis_paperb <out dir> [part]
//
// part: one of waits, earth, holdout, planets, stars, prior, datings, seeds (default: all but seeds).
//
// Built in both numeric modes (genesis_paperb0, genesis_paperb1); the reproduce
// script compares their output byte for byte.
#include "ExoplanetBiosphere.h"
#include "ExoplanetCatalog.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace ex=aiverse::genesis::exoplanet;
namespace bio=aiverse::genesis::exoplanet::biosphere;

namespace {

struct Csv {
    std::FILE* f=nullptr;
    std::string path;
    Csv(const std::string& dir,const char* name,const char* header) : path(dir+"/"+name) {
        f=std::fopen(path.c_str(),"wb");
        if (!f) { std::fprintf(stderr,"genesis_paperb: cannot write %s\n",path.c_str()); std::exit(1); }
        std::fprintf(f,"%s\n",header);
    }
    ~Csv() { std::fclose(f); std::printf("  %s\n",path.c_str()); }
};
// Fixed, platform-independent text for a number (null when not finite).
std::string n(double v) {
    if (!std::isfinite(v)) return "";
    char b[64];
    std::snprintf(b,sizeof b,"%.6g",v);
    return b;
}
const bio::Hypothesis hypotheses[]={bio::Hypothesis::gated,bio::Hypothesis::hard};

// fig1-waits: the expected wait (1/rate) of each chance step, every posterior draw.
void waits(const std::string& dir) {
    Csv c(dir,"fig1-waits.csv","hypothesis,step,wait_gyr");
    for (auto h : hypotheses) for (const auto& r : bio::defaultPosterior(h).draws)
        for (int k=0;k<bio::chanceCount;++k)
            std::fprintf(c.f,"%s,%s,%s\n",bio::name(h),bio::stepKeys[bio::chanceSteps[k]],n(1/r.rate[std::size_t(k)]).c_str());
}

// fig2-earth: Earth's chance of each step by each age, and the record.
void earth(const std::string& dir) {
    const bio::Settings s;
    {
        Csv c(dir,"fig2-earth.csv","hypothesis,age_gyr,life,oxygenic,oxygen,complexCells,animalAir,animals,intelligence");
        for (auto h : hypotheses) {
            const auto r=bio::predict(bio::earthTrack(),bio::defaultPosterior(h),s,4.567,true);
            for (std::size_t i=0;i<r.curveAge.size();++i) {
                std::fprintf(c.f,"%s,%s",bio::name(h),n(r.curveAge[i]).c_str());
                // Past the window the chain has ended: no value (a gap in the figure).
                const bool open=r.curveAge[i]<bio::earthTrack().endGyr;
                for (double p : r.curve[i]) std::fprintf(c.f,",%s",open ? n(p).c_str() : "");
                std::fprintf(c.f,"\n");
            }
        }
    }
    Csv c(dir,"fig2-record.csv","step,lo_gyr,hi_gyr,source");
    const bio::Record rec;
    const bio::Interval iv[bio::stepCount]={rec.life,rec.oxygenic,rec.oxygen,rec.complexCells,rec.animalAir,rec.animals,rec.intelligence};
    for (int k=0;k<bio::stepCount;++k)
        std::fprintf(c.f,"%s,%s,%s,\"%s\"\n",bio::stepKeys[k],n(iv[k].lo).c_str(),n(iv[k].hi).c_str(),iv[k].source);
    Csv w(dir,"fig2-window.csv","onset_gyr,end_gyr,closed_by,oxygen_delay,animal_air_delay");
    const auto dm=bio::delayMedians(s);
    std::fprintf(w.f,"%s,%s,%s,%s,%s\n",n(bio::earthTrack().onsetGyr).c_str(),n(bio::earthTrack().endGyr).c_str(),bio::earthTrack().endWhy,
                 n(dm.first).c_str(),n(dm.second).c_str());
}

// fig3-holdout: each chance step predicted from the other four.
void holdout(const std::string& dir) {
    Csv c(dir,"fig3-holdout.csv","hypothesis,step,record_lo_gyr,record_hi_gyr,median_gyr,low_gyr,high_gyr,pit_lo,pit_hi");
    for (auto h : hypotheses) for (const auto& x : bio::leaveOneOut(h))
        std::fprintf(c.f,"%s,%s,%s,%s,%s,%s,%s,%s,%s\n",bio::name(h),bio::stepKeys[bio::chanceSteps[x.step]],n(x.recordLow).c_str(),n(x.recordHigh).c_str(),
                     n(x.predictedMedian).c_str(),n(x.predictedLow).c_str(),n(x.predictedHigh).c_str(),n(x.pitLow).c_str(),n(x.pitHigh).c_str());
}

// fig4-planets: every catalogue planet at its measured age.
void planets(const std::string& dir) {
    const bio::Settings s;
    Csv c(dir,"fig4-planets.csv","planet,hypothesis,now_gyr,onset_gyr,end_gyr,closed_by,liquid_gyr,light_gyr,derived_stage,step,by_now,by_now_low,by_now_high,ever,median_gyr,low_gyr,high_gyr");
    for (const auto& e : ex::entries) {
        const auto in=e.make();
        const auto t=bio::track(in);
        const auto stage=ex::name(ex::derive(in).stage);
        for (auto h : hypotheses) {
            const auto r=bio::predict(t,bio::defaultPosterior(h),s,t.nowGyr,false);
            for (const auto& x : r.steps)
                std::fprintf(c.f,"%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",e.id,bio::name(h),n(t.nowGyr).c_str(),n(t.onsetGyr).c_str(),n(t.endGyr).c_str(),
                             *t.endWhy ? t.endWhy : "none",n(t.liquidGyr).c_str(),n(t.lightGyr).c_str(),stage,bio::stepKeys[x.step],n(x.byNow).c_str(),n(x.byNowLow).c_str(),
                             n(x.byNowHigh).c_str(),n(x.ever).c_str(),n(x.median).c_str(),n(x.low).c_str(),n(x.high).c_str());
        }
    }
}

// An Earth twin at 0.78 S_earth on a textbook main sequence, as Exoplanet.h:
// L = M^4 above 0.43 M_sun, 0.23 M^2.3 below; R = M^0.8.
ex::Input twin(double m) {
    const double lum=m>0.43 ? aiverse::genesis::dmath::pow(m,4.0) : 0.23*aiverse::genesis::dmath::pow(m,2.3), rad=aiverse::genesis::dmath::pow(m,0.8);
    ex::Input in;
    in.name="twin";
    in.massSun=m; in.luminositySun=lum; in.radiusSun=rad;
    in.teffK=5772*std::sqrt(std::sqrt(lum/(rad*rad)));
    in.ageGyr=1;
    in.semiMajorAU=std::sqrt(lum/0.78);
    in.massEarth=1; in.radiusEarth=1;
    return in;
}

// fig5-stars: an Earth twin at 0.78 S_earth at 1 Gyr (Earth then: ~0.77) around main-sequence
// stars of 0.1-1.2 M_sun: window, clocks and the chance of each step.
void stars(const std::string& dir) {
    const bio::Settings s;
    Csv c(dir,"fig5-stars.csv","mass_sun,teff_k,semi_major_au,onset_gyr,end_gyr,closed_by,liquid_gyr,light_gyr,hypothesis,step,by_4_57,ever,median_gyr");
    for (double m : {0.1,0.15,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1.0,1.1,1.2}) {
        const auto in=twin(m);
        const auto t=bio::track(in);
        for (auto h : hypotheses) {
            const auto r=bio::predict(t,bio::defaultPosterior(h),s,4.567,false);
            for (const auto& x : r.steps)
                std::fprintf(c.f,"%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",n(m).c_str(),n(in.teffK).c_str(),n(in.semiMajorAU).c_str(),n(t.onsetGyr).c_str(),n(t.endGyr).c_str(),
                             *t.endWhy ? t.endWhy : "none",n(t.liquidGyr).c_str(),n(t.lightGyr).c_str(),bio::name(h),bio::stepKeys[x.step],n(x.byNow).c_str(),n(x.ever).c_str(),n(x.median).c_str());
        }
    }
}

// tab1-prior: how the answer for Earth depends on the slowest wait the prior allows.
void prior(const std::string& dir) {
    Csv c(dir,"tab1-prior.csv","slowest_gyr,hypothesis,effective_samples,share_rare,earth_animals_by_now,earth_intelligence_by_now,earth_intelligence_ever");
    for (double slow : {10.0,100.0,1000.0,10000.0,100000.0}) for (auto h : hypotheses) {
        bio::Settings s;
        s.slowestGyr=slow;
        const auto post=bio::posterior(h,s);
        const auto& e=bio::earthTrack();
        const auto ds=bio::draws(s,s.paths,s.seed^0xD4A3ull);
        int below=0;
        for (const auto& r : post.draws) {
            double p=0;
            for (const auto& d : ds) p+=bio::chance(e,r,d,e.endGyr)[bio::intelligence];
            below+=p/double(ds.size())<0.01;
        }
        const auto r=bio::predict(e,post,s,4.567,false);
        std::fprintf(c.f,"%s,%s,%s,%s,%s,%s,%s\n",n(slow).c_str(),bio::name(h),n(post.effectiveSamples).c_str(),n(below/double(post.draws.size())).c_str(),
                     n(r.steps[bio::animals].byNow).c_str(),n(r.steps[bio::intelligence].byNow).c_str(),n(r.steps[bio::intelligence].ever).c_str());
    }
}

// tab2-datings: how the answer moves with the older, contested dates of life
// (4.1 Ga, Bell et al. 2015) and oxygenic photosynthesis (3.7 Ga, Rosing &
// Frei 2004). "oxygenic_3.7" keeps the oxygen delay measured from 3.2 Ga;
// "oxygenic_3.7_delay" also measures it from 3.7 Ga, as an oxygenic biosphere
// that old would demand. LOO: chance steps whose held-out PIT interval
// overlaps 5-95 %.
void datings(const std::string& dir) {
    Csv c(dir,"tab2-datings.csv","scenario,hypothesis,effective_samples,share_rare,wait_life_gyr,wait_oxygenic_gyr,wait_complex_gyr,wait_animals_gyr,"
          "wait_intelligence_gyr,earth_oxygen_median_gyr,earth_complex_median_gyr,earth_animals_median_gyr,earth_intelligence_by_now,"
          "earth_intelligence_ever,loo_pass,twin_0_4_animals_ever,twin_1_0_animals_ever");
    const double ga=4.567;
    struct Scenario { const char* name; bool earlyLife, earlyOxygenic, delay; };
    const Scenario scenarios[]={{"baseline",false,false,false},{"life_4.1",true,false,false},{"oxygenic_3.7",false,true,false},
                                {"oxygenic_3.7_delay",false,true,true},{"both_delay",true,true,true}};
    const auto& e=bio::earthTrack();
    const bio::Track twins[2]={bio::track(twin(0.4)),bio::track(twin(1.0))};
    for (const auto& sc : scenarios) {
        bio::Record rec;
        bio::Settings s;
        if (sc.earlyLife) rec.life={rec.habitable.lo,ga-4.1,"Bell et al. 2015: graphite in a 4.1 Ga zircon"};
        if (sc.earlyOxygenic) rec.oxygenic={rec.life.lo,ga-3.7,"Rosing & Frei 2004: oxygenic photosynthesis by 3.7 Ga"};
        if (sc.delay) s.oxygenDelayGyr=bio::clockAt(e.age,e.oxygen,ga-2.33)-bio::clockAt(e.age,e.oxygen,ga-3.7);
        for (auto h : hypotheses) {
            const auto post=bio::posterior(h,s,rec);
            const auto ds=bio::draws(s,s.paths,s.seed^0xD4A3ull);
            int below=0;
            for (const auto& r : post.draws) {
                double p=0;
                for (const auto& d : ds) p+=bio::chance(e,r,d,e.endGyr)[bio::intelligence];
                below+=p/double(ds.size())<0.01;
            }
            const auto w=bio::waits(post);
            const auto r=bio::predict(e,post,s,ga,false);
            int pass=0;
            for (const auto& x : bio::leaveOneOut(h,s,rec)) pass+=x.pitHigh>0.05 && x.pitLow<0.95;
            double tw[2];
            for (int i=0;i<2;++i) tw[i]=bio::predict(twins[i],post,s,ga,false).steps[bio::animals].ever;
            std::fprintf(c.f,"%s,%s,%s,%s",sc.name,bio::name(h),n(post.effectiveSamples).c_str(),n(below/double(post.draws.size())).c_str());
            for (const auto& x : w) std::fprintf(c.f,",%s",n(x.median).c_str());
            std::fprintf(c.f,",%s,%s,%s,%s,%s,%d,%s,%s\n",n(r.steps[bio::oxygen].median).c_str(),n(r.steps[bio::complexCells].median).c_str(),
                         n(r.steps[bio::animals].median).c_str(),n(r.steps[bio::intelligence].byNow).c_str(),n(r.steps[bio::intelligence].ever).c_str(),
                         pass,n(tw[0]).c_str(),n(tw[1]).c_str());
        }
    }
}

// tab3-seeds: the main numbers of the paper under other seeds of the same
// sampler (prior draws, delays, histories), to show the Monte Carlo spread.
// Long format: one row per seed, sampler size, hypothesis and quantity.
void seeds(const std::string& dir) {
    Csv c(dir,"tab3-seeds.csv","seed,draws,paths,hypothesis,quantity,value");
    const auto& e=bio::earthTrack();
    struct Planet { const char* id; bio::Track t; };
    std::vector<Planet> planets;
    for (const char* id : {"kepler-452b","kepler-442b","kepler-186f","proxima-b","trappist-1e","trappist-1f","toi-700d","lhs-1140b"})
        if (const auto* p=ex::find(id)) planets.push_back({id,bio::track(p->make())});
    std::vector<std::pair<double,bio::Track>> twins;
    for (double m : {0.2,0.3,0.4,0.5,0.6,0.8,1.0,1.2}) twins.emplace_back(m,bio::track(twin(m)));
    struct Size { int draws, paths; };
    for (const Size z : {Size{512,16}}) for (int k=0;k<8;++k) {
        bio::Settings s;
        s.draws=z.draws; s.paths=z.paths;
        s.seed=bio::Settings{}.seed+0x9E3779B97F4A7C15ull*std::uint64_t(k);
        for (auto h : hypotheses) {
            const auto post=bio::posterior(h,s);
            auto row=[&](const std::string& q,double v) {
                std::fprintf(c.f,"%d,%d,%d,%s,%s,%s\n",k,z.draws,z.paths,bio::name(h),q.c_str(),n(v).c_str());
            };
            row("effective_samples",post.effectiveSamples);
            const auto ds=bio::draws(s,s.paths,s.seed^0xD4A3ull);
            int below=0;
            for (const auto& r : post.draws) {
                double p=0;
                for (const auto& d : ds) p+=bio::chance(e,r,d,e.endGyr)[bio::intelligence];
                below+=p/double(ds.size())<0.01;
            }
            row("share_rare",below/double(post.draws.size()));
            const auto w=bio::waits(post);
            for (int j=0;j<bio::chanceCount;++j) row(std::string("wait_")+bio::stepKeys[bio::chanceSteps[j]],w[std::size_t(j)].median);
            const auto r=bio::predict(e,post,s,4.567,false);
            for (const auto& x : r.steps) {
                row(std::string("earth_")+bio::stepKeys[x.step]+"_by_now",x.byNow);
                row(std::string("earth_")+bio::stepKeys[x.step]+"_by_now_low",x.byNowLow);
                row(std::string("earth_")+bio::stepKeys[x.step]+"_by_now_high",x.byNowHigh);
                row(std::string("earth_")+bio::stepKeys[x.step]+"_median",x.median);
                row(std::string("earth_")+bio::stepKeys[x.step]+"_ever",x.ever);
                row(std::string("earth_")+bio::stepKeys[x.step]+"_low",x.low);
                row(std::string("earth_")+bio::stepKeys[x.step]+"_high",x.high);
            }
            if (z.draws==512) {
                int pass=0;
                for (const auto& x : bio::leaveOneOut(h,s)) pass+=x.pitHigh>0.05 && x.pitLow<0.95;
                row("loo_pass",pass);
            }
            for (const auto& p : planets) {
                const auto q=bio::predict(p.t,post,s,p.t.nowGyr,false);
                row(std::string(p.id)+"_animals_by_now",q.steps[bio::animals].byNow);
                row(std::string(p.id)+"_animals_ever",q.steps[bio::animals].ever);
                row(std::string(p.id)+"_oxygenic_by_now",q.steps[bio::oxygenic].byNow);
                row(std::string(p.id)+"_oxygen_by_now",q.steps[bio::oxygen].byNow);
            }
            for (const auto& [m,t] : twins) {
                const auto q=bio::predict(t,post,s,4.567,false);
                row("twin_"+n(m)+"_animals_by_4_57",q.steps[bio::animals].byNow);
                row("twin_"+n(m)+"_intelligence_by_4_57",q.steps[bio::intelligence].byNow);
                row("twin_"+n(m)+"_animals_ever",q.steps[bio::animals].ever);
                row("twin_"+n(m)+"_intelligence_ever",q.steps[bio::intelligence].ever);
            }
        }
        std::fflush(c.f);
    }
}

} // namespace

int main(int argc,char** argv) {
    if (argc!=2 && argc!=3) { std::fprintf(stderr,"usage: genesis_paperb <out dir> [part]\n"); return 2; }
    const std::string dir=argv[1], part=argc==3 ? argv[2] : "";
    struct Part { const char* name; void (*run)(const std::string&); };
    const Part parts[]={{"waits",waits},{"earth",earth},{"holdout",holdout},{"planets",planets},{"stars",stars},{"prior",prior},{"datings",datings},{"seeds",seeds}};
    std::printf("paper B data:\n");
    bool any=false;
    for (const auto& p : parts) if ((part.empty() && std::string(p.name)!="seeds") || part==p.name) { p.run(dir); any=true; }
    if (!any) { std::fprintf(stderr,"genesis_paperb: unknown part %s\n",part.c_str()); return 2; }
    return 0;
}
