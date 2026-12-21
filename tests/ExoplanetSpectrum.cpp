// Transit spectra (src/ExoplanetSpectrum.h) and the JWST forecast (ExoplanetTelescope.h,
// ExoplanetForecast.h): line-by-line heights, published forecasts, limits that must
// hold, and living against lifeless TRAPPIST-1 e. Writes the table for numeric-mode parity.
#include "ExoplanetCatalog.h"
#include "ExoplanetReply.h"
#include "ExoplanetSpectrumCheck.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace ex=aiverse::genesis::exoplanet;
namespace sp=ex::spectrum;
namespace tel=ex::telescope;
namespace l=ex::lifeless;

int main(int argc,char** argv) {
    std::ostringstream out;
    int failed=0;
    char b[512];
    auto check=[&](bool ok,const std::string& what) { if (!ok) { ++failed; std::cerr<<"FAIL "<<what<<"\n"; } };
    auto band=[](double um) { int i=0; while (sp::edgeUm[i+1]<um) ++i; return i; };

    // Line by line (tools/validation/spectrum_lbl.py), km. One km is 1.7 ppm of TRAPPIST-1 e,
    // a tenth of the error 15 transits leave in a bin of R = 15.
    struct Line { double um, km; };
    auto lines=[&](const char* name,const sp::Air& a,std::initializer_list<Line> list) {
        const auto s=sp::transit(a);
        for (const auto& x : list) {
            const double v=s.heightM[band(x.um)]/1000;
            std::snprintf(b,sizeof b,"%s %.2f um: %.2f km, line by line %.2f\n",name,x.um,v,x.km); out<<b;
            check(std::abs(v-x.km)<1,b);
        }
    };
    const auto earth=sp::check::earth();
    lines("Earth",earth,{{0.691,22.21},{1.013,13.94},{1.367,18.28},{2.003,19.49},{2.327,16.66},{2.703,34.27},{3.300,23.87},{4.028,15.61},{4.305,45.62},{4.602,18.07},{6.366,22.54},{7.774,23.60},{9.493,35.42},{15.132,41.96}});
    const auto e=sp::check::earthOnE(0.042,2.4e-5);
    lines("TRAPPIST-1 e, 1 bar",e,{{0.691,39.74},{1.013,5.53},{1.367,17.21},{2.003,34.49},{2.327,23.21},{2.703,51.27},{3.300,35.25},{4.028,19.56},{4.305,64.33},{4.602,24.35},{6.366,21.83},{7.774,32.00},{9.493,47.80},{15.132,60.91}});

    for (const auto& r : sp::check::rows()) {
        std::snprintf(b,sizeof b,"%-60s %.4g %s  accepted %.3g..%.3g%s\n",r.what.c_str(),r.ours,r.unit,r.low,r.high,r.known ? " (known miss)" : ""); out<<b;
        check(r.ok() || r.known,b);
    }

    {   // Limits: no air, no signal; a deck hides what is below it; no gas makes the planet smaller.
        auto thin=e;
        for (auto& p : thin.pressurePa) p*=1e-9;
        const auto bare=sp::transit(thin), clear=sp::transit(e);
        auto deck=e; deck.cloudPa=1e4;
        const auto cloudy=sp::transit(deck);
        for (int i=0;i<sp::bands;++i) {
            check(bare.heightM[i]<200,"air a billion times thinner is seen");
            check(cloudy.heightM[i]>=clear.heightM[i]-1e-6 && cloudy.heightM[i]>=cloudy.edgeM-1e-6,"clouds lower the disc");
        }
        for (int q=0;q<sp::gases;++q) { const auto less=sp::transit(e,q); for (int i=0;i<sp::bands;++i) check(less.heightM[i]<=clear.heightM[i]+1e-6,std::string("removing ")+sp::table::names[q]+" adds light blocked"); }
        // Finer layers: the same spectrum.
        sp::Air fine=e;
        const std::size_t n=e.pressurePa.size();
        fine.pressurePa.clear(); fine.temperatureK.clear(); for (auto& m : fine.mix) m.clear();
        const double half=std::sqrt(std::sqrt(e.pressurePa[0]/e.pressurePa[1]));
        for (std::size_t i=0;i<n;++i) for (int k=0;k<2;++k) {
            fine.pressurePa.push_back(e.pressurePa[i]*(k ? 1/half : half)); fine.temperatureK.push_back(e.temperatureK[i]);
            for (int q=0;q<sp::gases;++q) fine.mix[q].push_back(e.mix[q][i]);
        }
        const auto twice=sp::transit(fine);
        double worst=0;
        for (int i=0;i<sp::bands;++i) worst=std::max(worst,std::abs(twice.heightM[i]-clear.heightM[i]));
        std::snprintf(b,sizeof b,"half as thick layers move the spectrum by up to %.0f m\n",worst); out<<b;
        check(worst<500,b);
    }
    {   // Statistics: significance grows as the root of the transits; a pure offset or star-spot bend is no signal.
        const auto noise=sp::check::noise(false);
        const auto d=sp::transit(e).depth;
        const tel::Curve flat{};
        check(std::abs(tel::significance(d,flat,noise,40,false)/tel::significance(d,flat,noise,10,false)-2)<1e-9,"four times the transits, twice the sigma");
        tel::Curve same=d, bent=d;
        for (int i=0;i<tel::prism;++i) { const double x=std::log(sp::middleUm(i)); same[i]+=1e-4; bent[i]+=1e-4*x*x-3e-5*x; }
        check(tel::significance(same,d,noise,1000,false)<1e-3,"an offset is no signal");
        check(tel::significance(bent,d,noise,1000,true)<1e-3,"a parabola is no signal with spots");
        const double n=tel::transits(d,flat,noise,5,true);
        check(tel::significance(d,flat,noise,n,true)>=5 && tel::significance(d,flat,noise,n-1,true)<5,"the count of transits is the smallest");
    }
    {   // TRAPPIST-1 e with a sea and 0.7 bar, living and not.
        auto in=ex::find("trappist-1e")->make();
        in.retained=true;
        const auto f=ex::forecast::forecast(l::twin(in),in,in.distancePc);
        check(f.reason.empty() && f.views.size()==10 && f.contests.size()==8,"ten views, eight contests");
        for (const auto& v : f.views) { std::snprintf(b,sizeof b,"%s%s: air in %.0f (%.0f) transits\n",l::runNames[v.run],v.cloudy ? ", clouds" : "",v.air,v.airSpots); out<<b; check(v.air>=2 && v.air<60,b); }
        for (const auto& c : f.contests) {
            std::snprintf(b,sizeof b,"life against %s%s: %.0f (%.0f) transits, a tenth of the CO %.0f, %.0f ppm at %.2f um\n",l::runNames[c.run],c.cloudy ? ", clouds" : "",c.transits,c.transitsSpots,c.tenthMonoxideSpots,c.largestPpm,c.um); out<<b;
            check(c.um>4.4 && c.um<4.8 && c.largestPpm<0,"CO at 4.6 um marks the lifeless air");
            check(c.transitsSpots>=c.transits,"star spots never help");
        }
    }
    {   // The request.
        const auto v=aiverse::plugins::json::parseOr(ex::reply::reply(R"({"planet":"trappist-1e","atmosphere":"retained","spectrum":{"bands":true}})"))["spectrum"];
        check(v["views"].arr.size()==10 && v["um"].arr.size()==std::size_t(sp::bands) && v["noisePpm"].arr.size()==std::size_t(tel::prism) && v["livingAgainstLifeless"].arr.size()==8,"reply key");
        const auto far=aiverse::plugins::json::parseOr(ex::reply::reply(R"({"planet":"mars","spectrum":true})"))["spectrum"];
        check(!far.find("transitsToTellLife") && !far.find("distancePc"),"no distance, no count");
        check(!aiverse::plugins::json::parseOr(ex::reply::reply(R"({"planet":"venus","spectrum":true})"))["spectrum"]["reason"].str().empty(),"Venus is not solved, and says so");
        bool threw=false;
        try { ex::reply::reply(R"({"planet":"mars","spectrum":3})"); } catch (const std::invalid_argument&) { threw=true; }
        check(threw,"bad spectrum value refused");
    }
    const std::string text=out.str();
    if (argc>1) std::ofstream(argv[1],std::ios::binary)<<text;
    std::cout<<text<<(failed ? "FAILED\n" : "ok\n");
    return failed!=0;
}
