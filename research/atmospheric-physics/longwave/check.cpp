#include "../../../src/atmospheric/Longwave.h"
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <string_view>

namespace a=aiverse::genesis::atm;
namespace f=aiverse::genesis::forcing;
using Column=std::vector<a::Layer>;
constexpr a::Gases gas{400,1.8,.32,.3,0};
constexpr double tol=1e-9; // W/m²

void near(double x,double y) {
    if (!(std::abs(x-y)<=tol)) throw std::logic_error("LW mismatch");
}
template<class F> void reject(F fn) {
    try { fn(); } catch (const std::invalid_argument&) { return; }
    throw std::logic_error("Invalid input accepted");
}
Column profile(int n,double vapor=25,double pressure=100000) {
    Column c;
    for (int i=0;i<n;++i) {
        const double bot=1.-double(i)/n,top=1.-double(i+1)/n,mid=(bot+top)/2;
        c.push_back({mid*pressure,std::max(217.,288.*std::pow(mid,.19)),pressure/9.81/n,
                     vapor*(std::pow(bot,4)-std::pow(top,4)),0});
    }
    return c;
}

void limits() {
    const double black=f::sigma*std::pow(288.,4),cool=f::sigma*std::pow(220.,4);
    near(a::longwave({},288,gas).up.at(0),black);
    Column x{{90000,220,5000,0,0}};
    const auto transparent=a::longwave(x,288,{},.75);
    near(transparent.down.front(),0);
    near(transparent.up.back(),.75*black);
    for (double tau:{0.,1e-12,.3,2.,1000.}) {
        x[0].cloudLW=tau;
        const double t=std::exp(-tau),down=(1-t)*cool;
        auto y=a::longwave(x,288,{},.75);
        near(y.down.front(),down);
        near(y.up.back(),t*(.75*black+.25*down)+down);
        auto layer=x[0];
        layer.cloudLW/=8;
        auto split=a::longwave(Column(8,layer),288,{},.75);
        near(y.up.back(),split.up.back());
        near(y.down.front(),split.down.front());
    }
    auto iso=profile(64);
    for (auto& s:iso) s.temperatureK=288;
    auto uniform=a::longwave(iso,288,gas);
    for (double u:uniform.up) near(u,black);
    x[0].cloudLW=0;
    for (double t:{0.,150.,200.,288.,320.,500.}) {
        auto b=a::lw::source(t);
        near(std::accumulate(b.begin(),b.end(),0.),f::sigma*std::pow(t,4));
        for (double value:b) if (!(value>=0)) throw std::logic_error("Negative band");
    }
    reject([&]{ a::longwave(x,-1,gas); });
    reject([&]{ a::longwave(x,288,gas,1.1); });
    reject([&]{ a::longwave(x,288,{1e6,1}); });
    reject([&]{ a::longwave(x,288,{400,0,0,-1}); });
    reject([&]{ a::longwave(x,288,{400,0,std::numeric_limits<double>::quiet_NaN()}); });
    reject([&]{ a::longwave({{-1,250,10,0,0}},288,gas); });
    reject([&]{ a::longwave({{1,250,10,-1,0}},288,gas); });
    reject([&]{ a::longwave({{1,250,10,0,-1}},288,gas); });
}

// Independent direct sum over all source layers and attenuating paths.
// Includes non-black surface reflection of the downwelling radiation.
void checkPaths(const Column& c,const a::Flux& flux,double eps) {
    const auto n=c.size();
    std::vector<double> up(n+1),down(n+1),heating(n);
    for (int b=0;b<4;++b) {
        std::vector<double> depth{0},emission,absorptance;
        for (const auto& layer:c) {
            double tau=a::lw::depth(layer,gas)[b];
            depth.push_back(depth.back()+tau);
            absorptance.push_back(1-std::exp(-tau));
            emission.push_back(absorptance.back()*a::lw::source(layer.temperatureK)[b]);
        }
        double bottom=0;
        for (std::size_t k=0;k<=n;++k) {
            double d=0;
            for (auto j=k;j<n;++j) d+=emission[j]*std::exp(depth[k]-depth[j]);
            if (!k) bottom=eps*a::lw::source(288)[b]+(1-eps)*d;
            double u=bottom*std::exp(-depth[k]);
            for (std::size_t j=0;j<k;++j) u+=emission[j]*std::exp(depth[j+1]-depth[k]);
            up[k]+=u;
            down[k]+=d;
            if (k<n) heating[k]+=absorptance[k]*u-2*emission[k];
            if (k>0) heating[k-1]+=absorptance[k-1]*d;
        }
    }
    for (std::size_t k=0;k<=n;++k) {
        near(up[k],flux.up.at(k));
        near(down[k],flux.down.at(k));
        if (k<n) near(heating[k],flux.up[k]-flux.up[k+1]+flux.down[k+1]-flux.down[k]);
    }
    near(std::accumulate(heating.begin(),heating.end(),flux.down[0]-flux.up[0]),-flux.up[n]);
}

int main() {
    limits();
    auto c=profile(32);
    c[10].cloudLW=1.5;
    checkPaths(c,a::longwave(c,288,gas,.93),.93);
    c[10].cloudLW=0;
    checkPaths(c,a::longwave(c,288,gas),1);
    const double baseline=a::longwave(c,288,gas).up.back();
    auto run=[&](std::string_view label,const Column& column,a::Gases gases) {
        auto r=a::longwave(column,288,gases);
        std::cout<<label<<','<<column.size()<<','<<r.up.back()<<','<<r.down.front()
                 <<','<<r.up.back()-baseline<<'\n';
        return r.up.back();
    };
    std::cout<<std::fixed<<std::setprecision(6)<<"trial,layers,olr_Wm2,down_surface_Wm2,delta_olr_Wm2\n";
    run("reference",c,gas);
    for (int n:{8,16,64,128,256,512}) run("grid",profile(n),gas);
    auto noCO2=gas; noCO2.co2ppm=0;
    auto twice=gas; twice.co2ppm*=2;
    const auto dry=profile(32,0);
    const double co2=run("no_co2",c,noCO2)-baseline;
    const double dryBase=run("no_water",dry,gas);
    near(run("no_co2_or_water",dry,noCO2)-dryBase,co2); // disjoint bands
    if (!(run("twice_co2",c,twice)<baseline && co2>0 && dryBase>baseline))
        throw std::logic_error("Wrong sign on lapse profile");
    auto g=gas; g.ch4ppm=0; near(run("no_ch4",c,g),baseline);
    g=gas; g.n2oppm=0; near(run("no_n2o",c,g),baseline);
    g=gas; g.h2ppm=10000; near(run("h2_1pct",c,g),baseline);
    g=gas; g.o3ppm=0; run("no_o3",c,g);
    run("water_x2",profile(32,50),gas);
    run("dry_pressure_x2",profile(32,25,200000),gas);
    for (auto& layer:c) layer.pPa*=2;
    near(run("pressure_labels_x2",c,gas),baseline);
    c=profile(32);
    c[10].cloudLW=1.5;
    const double cloud=run("cloud",c,gas);
    if (!(run("cloud_no_co2",c,noCO2)-cloud<co2))
        throw std::logic_error("Missing cloud overlap");
}
