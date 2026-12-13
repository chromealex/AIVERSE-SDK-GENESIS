#include "../../../src/atmospheric/Shortwave.h"
#include "../../../src/atmospheric/Longwave.h"
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>

using namespace aiverse::genesis::atm;
namespace f=aiverse::genesis::forcing;
namespace {
constexpr double tol=1e-9;
void check(bool good) {
    if (!good) throw std::runtime_error("Failed shortwave diagnostic");
}
void close(double a,double b) {
    check(std::abs(a-b)<tol);
}
template<class F> void reject(F attempt) {
    try { attempt(); } catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("Invalid input accepted");
}
double validate(const Flux& flux,double input) {
    const auto& d=flux.down;
    const auto& u=flux.up;
    check(!d.empty() && d.size()==u.size());
    close(d.back(),input);
    double air=0;
    for (std::size_t k=0;k<d.size();++k) {
        check(d[k]>=0 && u[k]>=0 && u[k]<=d[k]+tol);
        if (!k) continue;
        const double absorbed=d[k]+u[k-1]-d[k-1]-u[k];
        check(absorbed>=-tol);
        air+=absorbed;
    }
    close(input,air+(d[0]-u[0])+u.back());
    return air;
}
void tests() {
    const auto transparent=sw_detail::slab(0,0);
    close(transparent.r,0);
    close(transparent.t,1);
    close(sw_detail::slab(1e-250,0).t,1);
    const auto pure=sw_detail::slab(.7,0);
    close(pure.r,0);
    close(pure.t,std::exp(-.7));
    for (double tau:{.001,1.,1e4}) {
        auto [r,t]=sw_detail::slab(0,tau);
        close(r+t,1);
        close(r,tau/(1+tau));
    }
    close(surfaceAlbedo(Surface::Ocean,0).nearIR,1);
    close(surfaceAlbedo(Surface::Ocean,1).visible,std::pow(.333/2.333,2));
    close(cloudOptics(.06,10).sw,9);
    close(cloudOptics(.06,10).lw,4.5);
    close(cloudOptics(.06,10,1).sw,9/.917);
    Solar s;
    for (double star:{2000.,3000.,5772.,8000.}) {
        s.starK=star;
        const auto bare=shortwave({},340,.6,s);
        close(bare.up[0],340*f::bandAlbedo(star,s.visibleAlbedo,s.nearIRAlbedo));
        close(validate(bare,340),0);
    }
    Layer layer{50000,270,10000,25,0,9};
    close(validate(shortwave({layer},0,0,s),0),0);
    reject([&]{ shortwave({layer},340,0,s); });
    reject([&]{ shortwave({layer},-1,.5,s); });
    reject([&]{ shortwave({layer},340,1.1,s); });
    reject([&]{ cloudOptics(.06,0); });
    reject([&]{ cloudOptics(.06,10,1.1); });
    reject([&]{ cloudOptics(-1,10); });
    reject([&]{ shortwave({},340,.5,Solar{5000,1.1,.2,.1}); });
    reject([&]{ shortwave({},340,.5,Solar{5000,.1,.2,-.1}); });
    reject([&]{ auto bad=layer; bad.vaporKgM2=-.1; shortwave({bad},340,.5,s); });
    reject([&]{ auto bad=layer; bad.cloudSW=std::numeric_limits<double>::quiet_NaN();
                 shortwave({bad},340,.5,s); });
    const auto ref=shortwave({layer},340,.6,s);
    // Non-scattering water-only layer over a black surface at solar colour.
    Layer vapor{};
    vapor.vaporKgM2=25;
    const auto water=shortwave({vapor},340,1,Solar{5772,0,0,0,0});
    const double x=2.5/(1+.50572*std::pow(96.07995,-1.6364));
    const double extinction=2.4959*x/(std::pow(1+79.034*x,.6828)+6.385*x);
    close(water.down.front(),340*(1-extinction));
    close(water.up.back(),0);
    for (int n:{2,4,8,16,32,64,128}) {
        Layer part=layer;
        part.massKgM2/=n; part.vaporKgM2/=n; part.cloudSW/=n;
        auto out=shortwave(std::vector<Layer>(n,part),340,.6,s);
        validate(out,340);
        close(out.up.back(),ref.up.back());
        close(out.down.front(),ref.down.front());
    }
    for (double mu:{1.,.5,.1,1e-8}) for (double a:{0.,1.}) for (double cloud:{0.,1e5}) {
        layer.cloudSW=cloud;
        Solar extreme{8000,a,a,10,1000};
        validate(shortwave({layer},340,mu,extreme),340);
    }
}

struct Case {
    std::string name="control";
    Solar star{};
    double mu=.6, coverage=.5, path=.06, radius=10, frozen=0, iceArea=.25;
    Surface ice=Surface::SeaIce;
    int height=0;
    double water=25;
    Surface ground=Surface::Ocean;
};
struct Response { double r, air, ground, olr; };
Response mix(double weight,Response a,Response b) {
    auto mean=[&](double x,double y){return x+(y-x)*weight;};
    return {mean(a.r,b.r),mean(a.air,b.air),mean(a.ground,b.ground),mean(a.olr,b.olr)};
}
Response run(const Case& c) {
    const Gases gas{400,1.8,.33,.3,0};
    const double m=101325/9.80665;
    const auto cloud=cloudOptics(c.path,c.radius,c.frozen);
    std::vector<Layer> air{{87500,280,.25*m,.65*c.water},{62500,260,.25*m,.25*c.water},
                           {37500,240,.25*m,.09*c.water},{12500,220,.25*m,.01*c.water}};
    auto scene=[&](Surface surface) {
        auto solar=c.star;
        const auto a=surfaceAlbedo(surface,c.mu);
        solar.visibleAlbedo=a.visible;
        solar.nearIRAlbedo=a.nearIR;
        auto column=[&](double sw,double lw) {
            air[c.height].cloudSW=sw;
            air[c.height].cloudLW=lw;
            const auto beam=shortwave(air,340,c.mu,solar);
            const auto thermal=longwave(air,288,gas);
            return Response{beam.up.back(),validate(beam,340),
                            beam.down[0]-beam.up[0],thermal.up.back()};
        };
        const auto clear=column(0,0);
        const auto over=column(cloud.sw,cloud.lw);
        close(column(0,cloud.lw).r,clear.r);
        close(column(cloud.sw,0).olr,clear.olr);
        return std::pair{clear,over};
    };
    auto [open0,open1]=scene(c.ground);
    auto [ice0,ice1]=scene(c.ice);
    const auto clear=mix(c.iceArea,open0,ice0);
    const auto over=mix(c.iceArea,open1,ice1);
    const auto avg=mix(c.coverage,clear,over);
    close(avg.r+avg.air+avg.ground,340);
    close(avg.olr,open0.olr+c.coverage*(open1.olr-open0.olr));
    const auto iceA=surfaceAlbedo(c.ice,c.mu);
    const auto openA=surfaceAlbedo(c.ground,c.mu);
    const double reservoir=1-c.coverage*c.path;
    check(reservoir>=0);
    close(c.water+1,c.water+reservoir+c.coverage*c.path);
    std::cout<<c.name<<','<<c.star.starK<<','<<f::shortFraction(c.star.starK)<<','<<c.mu<<','
             <<c.star.aerosolTau<<','<<c.star.aerosolSSA<<','<<c.star.ozoneDU<<','<<c.water<<','<<c.coverage<<','
             <<c.height<<','<<c.path<<','<<c.radius<<','<<c.frozen<<','<<reservoir<<','
             <<cloud.sw<<','<<cloud.lw<<','<<c.iceArea<<','<<openA.visible<<','<<openA.nearIR<<','
             <<iceA.visible<<','<<iceA.nearIR<<','<<avg.r<<','<<avg.air<<','<<avg.ground<<','
             <<avg.olr<<','<<clear.r-avg.r<<','<<clear.olr-avg.olr<<','
             <<ice0.r-open0.r<<','<<ice1.r-open1.r<<'\n';
    return avg;
}
} // namespace

int main() {
    tests();
    std::cout<<std::fixed<<std::setprecision(6)
             <<"case,starK,below700nm,mu,aod550,aerosolSSA,ozoneDU,vaporKgM2,coverage,cloudLayer,pathKgM2,"
             <<"radiusUm,iceMassFraction,reserveKgM2,cloudSW,cloudLW,iceArea,baseVis,baseNIR,"
             <<"iceVis,iceNIR,reflected,airAbs,surfaceAbs,olr,creSW,creLW,contrastClear,contrastCloud\n";
    const auto base=run({});
    auto change=[](std::string name,auto update) {
        Case c; c.name=name; update(c); return run(c);
    };
    auto cold=change("coolStar",[](Case& c){c.star.starK=3000;});
    auto warm=change("hotStar",[](Case& c){c.star.starK=7000;});
    check(cold.r<warm.r);
    change("overhead",[](Case& c){c.mu=1;});
    change("grazing",[](Case& c){c.mu=.15;});
    change("noAerosol",[](Case& c){c.star.aerosolTau=0;});
    change("absorbingAerosol",[](Case& c){c.star.aerosolSSA=.75;});
    change("noOzoneSW",[](Case& c){c.star.ozoneDU=0;});
    change("dry",[](Case& c){c.water=0;});
    auto clear=change("clear",[](Case& c){c.coverage=0;});
    auto over=change("covered",[](Case& c){c.coverage=1;});
    close(base.r,.5*(clear.r+over.r));
    close(base.olr,.5*(clear.olr+over.olr));
    change("thin",[](Case& c){c.path=.01;});
    change("thick",[](Case& c){c.path=.15;});
    change("largeDrops",[](Case& c){c.radius=25;});
    change("mixed",[](Case& c){c.frozen=.5;});
    change("frozen",[](Case& c){c.frozen=1;});
    auto high=change("higher",[](Case& c){c.height=2;});
    check(high.olr<base.olr);
    auto open=change("open",[](Case& c){c.iceArea=0;});
    auto full=change("allIce",[](Case& c){c.iceArea=1;});
    close(base.r,open.r+.25*(full.r-open.r));
    auto snow=change("freshSnow",[](Case& c){c.ice=Surface::Snow;});
    auto aged=change("agedSnow",[](Case& c){c.ice=Surface::AgedSnow;});
    auto dirty=change("darkenedSnow",[](Case& c){c.ice=Surface::DirtySnow;});
    check(snow.r>aged.r && snow.r>dirty.r);
    change("glacier",[](Case& c){c.ice=Surface::Glacier;});
    change("soil",[](Case& c){c.ground=Surface::Soil;});
    change("forest",[](Case& c){c.ground=Surface::Forest;});
    change("desert",[](Case& c){c.ground=Surface::Desert;});
}
