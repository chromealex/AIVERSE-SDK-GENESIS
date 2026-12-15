// The numbers behind every data figure of paper A (the exoplanet model and its
// validation), written as CSV files that tools/reproduce/figures.py draws. Each
// file is figN-slug.csv in the directory given, the names agreed with the
// manuscript (paper/A/figures.md). Everything comes from the same headers the
// plugin ships and the tests assert, so a figure cannot drift from the model.
//
//   genesis_paper <out dir> [--samples N]   (N: catalogue-error samples per planet, default 256)
//
// Built in both numeric modes (genesis_paper0, genesis_paper1); the reproduce
// script compares their output byte for byte.
#include "Exoplanet.h"
#include "ExoplanetCatalog.h"
#include "ExoplanetColumn.h"
#include "ExoplanetReference.h"
#include "ExoplanetShoreline.h"
#include "ExoplanetValidation.h"
// Set by CMakeLists.txt when src/ has the catalogue-error sampler (the staged
// package copy can hold stale headers, so __has_include is not trusted).
#ifdef GENESIS_PAPER_UNCERTAINTY
#include "ExoplanetUncertainty.h"
#endif
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace ex=aiverse::genesis::exoplanet;

namespace {

struct Csv {
    std::FILE* f=nullptr;
    std::string path;
    Csv(const std::string& dir,const char* name,const char* header) : path(dir+"/"+name) {
        f=std::fopen(path.c_str(),"wb");
        if (!f) { std::fprintf(stderr,"genesis_paper: cannot write %s\n",path.c_str()); std::exit(1); }
        std::fprintf(f,"%s\n",header);
    }
    ~Csv() { std::fclose(f); std::printf("  %s\n",path.c_str()); }
};
// Text cells are quoted; numbers have 6 significant digits, enough for a figure
// and identical across compilers.
std::string q(const std::string& s) {
    std::string o="\"";
    for (char c : s) { if (c=='"') o+='"'; o+=c; }
    return o+"\"";
}
std::string n(double v) {
    if (!std::isfinite(v)) return "";
    char b[32];
    std::snprintf(b,sizeof b,"%.6g",v);
    return b;
}

// An Earth twin (Earth's mass, radius, spin and air derived) receiving `flux`
// Earth fluxes from a main-sequence star of `teff`, fast-rotating.
ex::Input twin(double teff,double flux) {
    ex::Input p=ex::catalog::sun({});
    p.name="twin"; p.teffK=teff;
    p.semiMajorAU=std::sqrt(1/flux); p.eccentricity=0; p.massEarth=1; p.radiusEarth=1;
    p.rotationHours=24; p.tiltDeg=23.44; p.locked=0; p.retained=true;
    return p;
}

// fig2-validation: every validation row (the table of docs/validation.md).
void validation(const std::string& dir) {
    Csv c(dir,"fig2-validation.csv","group,check,model,reference,low,high,unit,result,source");
    for (const auto& r : ex::validation::rows()) {
        const char* result=r.known ? (r.pass() ? "known miss" : "now passes") : (r.pass() ? "pass" : "FAIL");
        std::fprintf(c.f,"%s,%s,%s,%s,%s,%s,%s,%s,%s\n",q(r.group).c_str(),q(r.item).c_str(),n(r.model).c_str(),n(r.reference).c_str(),
                     n(r.lo).c_str(),n(r.hi).c_str(),q(r.unit).c_str(),q(result).c_str(),q(r.source).c_str());
    }
}

// fig3-lbl-olr: the column's emission against line by line on the same 85 profiles.
void lblOlr(const std::string& dir) {
    Csv c(dir,"fig3-lbl-olr.csv","case,surface_k,co2_ppm,pressure_pa,wet,olr_model,olr_lbl,error_wm2");
    int i=0;
    for (const auto& r : ex::reference::cases) {
        ex::column::Air a;
        a.surfaceK=r.surfaceK; a.co2Pa=r.co2Pa; a.backgroundPa=r.backgroundPa; a.wet=r.wet; a.g=9.81;
        const double m=ex::column::olr(a,200).olr, pa=r.co2Pa+r.backgroundPa;
        std::fprintf(c.f,"%d,%s,%s,%s,%s,%s,%s,%s\n",i++,n(r.surfaceK).c_str(),n(1e6*r.co2Pa/pa).c_str(),n(pa).c_str(),n(r.wet).c_str(),
                     n(m).c_str(),n(r.olr).c_str(),n(m-r.olr).c_str());
    }
}

// fig4-shortwave-teff: Bond albedo of Earth's air over Earth's ground at 288 K under
// stars of each temperature (the shortwave tables): clear sky, with Earth's cloud
// cover, with the day-side deck a locked planet at 1 S_earth would carry; and the
// albedo of the derived Earth twin (its own temperature, ice and air) at 1 S_earth.
void shortwaveTeff(const std::string& dir) {
    namespace d=ex::detail;
    Csv c(dir,"fig4-shortwave-teff.csv","star_k,albedo_clear,albedo_clouds,albedo_locked_deck,albedo_twin,surface_k_twin,climate_twin");
    for (int t=2400;t<=7200;t+=100) {
        ex::column::Air a;
        a.surfaceK=288.15; a.co2Pa=d::earthCo2Pa; a.backgroundPa=d::earthPa-d::earthCo2Pa; a.wet=1; a.g=9.81;
        const auto r=ex::column::reflect(a,d::ozone(0.2095),d::groundAlbedo(),t,ex::column::starBands(t));
        const double clouds=r.clear+d::earthShortwave().cover*(r.overcast-r.clear);
        const double deck=r.clear+std::min(d::lockedCover(1361),1.0)*(r.thick-r.clear);
        const ex::Planet p=ex::derive(twin(t,1));
        std::fprintf(c.f,"%d,%s,%s,%s,%s,%s,%s\n",t,n(r.clear).c_str(),n(clouds).c_str(),n(deck).c_str(),
                     n(ex::value(p,"bondAlbedo")).c_str(),n(ex::value(p,"surfaceK")).c_str(),q(p.climate).c_str());
    }
}

// fig5-locked-clouds: albedo of a locked aqua planet of a 3300 K star against the
// flux it gets (the day-side deck) and the cloud-permitting and GCM planets of
// Yang et al. (2023); the deck's cover was fitted on the two SAM planets.
void lockedClouds(const std::string& dir) {
    namespace v=ex::validation::detail;
    Csv c(dir,"fig5-locked-clouds.csv","source,star_k,flux_wm2,albedo,fitted,climate");
    for (int w=600;w<=2000;w+=50) {
        const ex::Planet p=ex::derive(v::sweepSam(w,28.47*std::pow(w/1000.0,-0.75)));   // Kepler: P ~ a^1.5 ~ S^-0.75
        std::fprintf(c.f,"model,3300,%d,%s,0,%s\n",w,n(ex::value(p,"bondAlbedo")).c_str(),q(p.climate).c_str());
    }
    struct Ref { const char* source; int teff, flux; double albedo; int fitted; };
    const Ref refs[]={{"SAM",2566,900,0.18,1},{"CAM3",2566,900,0.29,0},{"ExoCAM",2566,900,0.22,0},
                      {"SAM",3400,1510,0.37,1},{"CAM3",3400,1510,0.47,0},{"ExoCAM",3400,1510,0.39,0}};
    for (const auto& r : refs) std::fprintf(c.f,"%s,%d,%d,%s,%d,\n",r.source,r.teff,r.flux,n(r.albedo).c_str(),r.fitted);
    const ex::Planet t1=ex::derive(v::trappistSam()), k2=ex::derive(v::k2_72Sam());
    std::fprintf(c.f,"model,2566,900,%s,0,%s\n",n(ex::value(t1,"bondAlbedo")).c_str(),q(t1.climate).c_str());
    std::fprintf(c.f,"model,3400,1510,%s,0,%s\n",n(ex::value(k2,"bondAlbedo")).c_str(),q(k2.climate).c_str());
}

// fig6-hz-edges: Kopparapu et al. (2014, 1 M_earth) edges against the column's own
// runaway (steam limit over the 330 K albedo) and maximum greenhouse (8 bar CO2),
// and the flux below which the model's Earth twin freezes over.
void hzEdges(const std::string& dir) {
    namespace d=ex::detail;
    namespace v=ex::validation::detail;
    Csv c(dir,"fig6-hz-edges.csv","star_k,k14_runaway,column_runaway,k14_maxgh,column_maxgh,twin_freeze");
    for (int t=2600;t<=7200;t+=200)
        std::fprintf(c.f,"%d,%s,%s,%s,%s,%s\n",t,n(d::seff(d::runaway,t)).c_str(),n(v::columnInner(t)).c_str(),
                     n(d::seff(d::maxGreenhouse,t)).c_str(),n(v::columnOuter(t)).c_str(),n(v::modelOuter(t)).c_str());
}

// fig7-shoreline: the calibration sample of the cosmic shoreline, each body's
// derived pressure, whether a fit without it still puts it in its band
// (leave-one-out, as genesis_shoreline --no-lava; -1 for the lava worlds), and the fitted line
// r = scale (v/v_earth)^exponent / XUV = 1, where half the air is kept.
void shoreline(const std::string& dir) {
    namespace s=ex::shoreline;
    const auto& b=s::bodies();
    const auto g=s::evaluate(b,true);
    {
        Csv c(dir,"fig7-shoreline.csv","body,group,vesc_kms,xuv_rel,pressure_bar,band_low_bar,band_high_bar,loo_pressure_bar,loo_right,reference");
        for (size_t k=0;k<b.size();++k) {
            const ex::Planet p=ex::derive(b[k].input);
            // The shipped fit leaves the lava worlds out (their air is likely outgassed),
            // so they have no held-out prediction.
            const auto f=s::best(g,b,int(k),false);
            const double loo=b[k].lava ? NAN : g.pa(f.i,f.j,f.l,k);
            const std::string& nm=b[k].name;
            const bool solar=nm=="Mercury" || nm=="Moon" || nm=="Mars" || nm=="Earth" || nm=="Venus";
            std::fprintf(c.f,"%s,%s,%s,%s,%s,%s,%s,%s,%d,%s\n",q(nm).c_str(),b[k].lava ? "lava" : solar ? "solar" : "jwst",
                         n(ex::value(p,"escapeKmS")).c_str(),n(ex::value(p,"xuvTotalEarth")).c_str(),n(ex::value(p,"pressurePa")/1e5).c_str(),
                         n(b[k].lo/1e5).c_str(),n(b[k].hi>=s::open ? NAN : b[k].hi/1e5).c_str(),n(loo/1e5).c_str(),b[k].lava ? -1 : int(s::inside(b[k],loo)),q(b[k].ref).c_str());
        }
    }
    const double scale=ex::Input{}.shorelineScale, exponent=ex::Input{}.shorelineExponent;
    Csv c(dir,"fig7-shoreline-line.csv","vesc_kms,xuv_rel,scale,exponent");
    for (int i=0;i<=60;++i) {
        const double v=std::pow(10.0,i*2.0/60);      // 1..100 km/s
        std::fprintf(c.f,"%s,%s,%s,%s\n",n(v).c_str(),n(scale*std::pow(v/11.186,exponent)).c_str(),n(scale).c_str(),n(exponent).c_str());
    }
}

// fig8-verdicts: the share of samples giving each climate and each stage of life
// when the catalogue inputs are drawn within their published errors.
void verdicts(const std::string& dir,int samples) {
#ifdef GENESIS_PAPER_UNCERTAINTY
    Csv c(dir,"fig8-verdicts.csv","planet,kind,verdict,share,samples");
    for (const auto& e : ex::entries) {
        const auto r=ex::uncertainty::run(e.make(),samples,0x9E3779B97F4A7C15ull);
        for (const auto& [k,v] : r.climate) std::fprintf(c.f,"%s,climate,%s,%s,%d\n",q(e.name).c_str(),q(k).c_str(),n(double(v)/r.samples).c_str(),r.samples);
        for (const auto& [k,v] : r.stage) std::fprintf(c.f,"%s,stage,%s,%s,%d\n",q(e.name).c_str(),q(k).c_str(),n(double(v)/r.samples).c_str(),r.samples);
    }
#else
    (void)dir; (void)samples;
    std::printf("  fig8-verdicts skipped: this checkout has no src/ExoplanetUncertainty.h\n");
#endif
}

// fig9-timelines: every catalogue planet through its life (the ages of the
// `timeline` key), with its measured age.
void timelines(const std::string& dir) {
    Csv c(dir,"fig9-timelines.csv","planet,age_gyr,luminosity_sun,surface_c,pressure_pa,oxygen_permille,climate,stage,measured_age_gyr");
    const double ages[]={0.5,1,1.5,2,3,4,4.57,5,6,8,10,12,14,16,18,20};
    for (const auto& e : ex::entries) {
        const ex::Input base=e.make();
        for (double t : ages) {
            ex::Input in=base;
            in.atAgeGyr=t;
            const ex::Planet p=ex::derive(in);
            std::fprintf(c.f,"%s,%s,%s,%s,%s,%s,%s,%s,%s\n",q(e.name).c_str(),n(t).c_str(),n(ex::value(p,"luminosityAtAgeSun")).c_str(),
                         n(ex::value(p,"surfaceK")-273.15).c_str(),n(ex::value(p,"pressurePa")).c_str(),n(ex::value(p,"oxygenPermille")).c_str(),
                         q(p.climate).c_str(),ex::name(p.stage),n(ex::known(base.ageGyr) ? base.ageGyr : NAN).c_str());
        }
    }
}

} // namespace

int main(int argc,char** argv) {
    if (argc<2) { std::fprintf(stderr,"usage: genesis_paper <out dir> [--samples N]\n"); return 2; }
    const std::string dir=argv[1];
    int samples=256;
    for (int i=2;i+1<argc;++i) if (std::string(argv[i])=="--samples") samples=std::atoi(argv[i+1]);
    std::printf("genesis_paper: writing figure data to %s\n",dir.c_str());
    validation(dir);
    lblOlr(dir);
    shortwaveTeff(dir);
    lockedClouds(dir);
    hzEdges(dir);
    shoreline(dir);
    verdicts(dir,samples);
    timelines(dir);
    return 0;
}
