// Scalar research adapter only. No ECS state, no radiative transfer.
#include "PlanetHistory.h"
#include "AtmosphericColumn.h"
#include "MarineLedger.h"
#include "planetary/ocean/WaterBudget.h"
#include <iostream>
#include <iomanip>
#include <numeric>
#include <limits>
#include <cmath>

using namespace aiverse::genesis;

using I = std::int64_t;
void ensure(bool ok) {
    if (!ok) throw std::logic_error("probe invariant");
}

// Only for the synthetic reference footprint in PROTOCOL.md.
// Area quanta are 10^-9 m². Preserve the real inventory outside the old response.
int equivalentMmol(int stock, I area, I referenceArea) {
    if (stock < 0 || area <= 0 || referenceArea <= 0 ||
        referenceArea > (std::numeric_limits<I>::max()-area/2)/std::max(stock,1))
        throw std::invalid_argument("missing footprint or overflow");
    I demand = (stock*referenceArea + area/2)/area;
    if (demand > std::numeric_limits<int>::max()-100000)
        throw std::invalid_argument("outside legacy arithmetic");
    return static_cast<int>(demand);
}

PlanetHistory climate(int gas, int p) {
    PlanetHistory h{};
    h.star.pressurePa=p;
    h.star.fluxPermille=1000;
    int t=history_detail::climate(h,0,gas,0,0,0,0,0);
    ensure(!h.clipped && t==h.climateMilliK);
    return h;
}

void column(I a,int c,int d,int w) {
    auto x=atmosphericColumn({a/1e9,10.,double(c),double(d),28.,double(w)});
    ensure(!x.forcingWm2 && std::string(x.status)=="profile_unspecified");
    int p=int(std::lround(x.pressurePa)), eq=equivalentMmol(c,a,1000000);
    auto h=climate(c,p), b=climate(eq,p);
    ensure(h.albedoUsed==290 && b.albedoUsed==290 && h.absorbedPermille==b.absorbedPermille &&
           h.emissionMilliK==b.emissionMilliK);
    std::cout << x.massKg << ' ' << x.pressurePa << ' ' << x.dryPressurePa << ' '
              << x.co2Pa << ' ' << x.otherDryPa << ' ' << x.waterPa << ' ' << x.co2Ppm
              << ' ' << p << ' ' << h.absorbedPermille << ' ' << h.emissionMilliK << ' '
              << h.greenhouseMilliK << ' ' << h.climateMilliK << ' ' << eq << ' '
              << b.greenhouseMilliK << ' ' << b.climateMilliK << '\n';
}

void water(I a,int open) {
    using namespace planetary::ocean;
    const double area=a/1e9, lake=area*.5, exposed=lake*open/1000., volume=lake*2;
    const double kg=1000*volume, capacity=4000*kg;
    const I total=std::llround(kg*1e6), salt=std::llround(kg*32000);
    const I evap=std::llround((32./(.0005*3600))*exposed*3600); // 32 mg per 0.0005 m² per hour
    WaterBudget b({total-salt},salt);
    const double sp=b.practicalSalinity();
    const auto latent=b.transfer(Pool::ocean,Pool::vapour,evap);
    ensure(b.waterMg()[0]+b.waterMg()[1]+b.saltMg()==total && b.waterMg()[1]==evap &&
           latent==b.latentMicroJ());
    const double heat=32*exposed*3600, dt=(heat-latent*1e-6)/capacity;
    const auto reverse=b.transfer(Pool::vapour,Pool::ocean,evap);
    ensure(reverse+latent==0 && !b.latentMicroJ() && b.waterMg()[0]==total-salt);
    std::cout << lake << ' ' << exposed << ' ' << volume << ' ' << total-salt << ' '
              << salt << ' ' << sp << ' ' << capacity << ' ' << heat << ' ' << evap << ' '
              << latent << ' ' << dt << ' ' << (32*area*3600-latent*1e-6)/capacity << '\n';
}

void marine(int k,int n,int litres,int fixed,int wetValue) {
    MarineLedger ledger{};
    OceanInputs o{};
    o.marine=1;
    o.exchangePermille=1000;
    ledger.airMmol=10000*k;
    OceanBands area{},wet{},waterC{},vol{},bg{},temp{};
    for(int i=32;i<32+n;++i) {
        area[i]=1;
        wet[i]=wetValue;
        ledger.activity[i]=1000;
        waterC[i]=1600*k/n;
        vol[i]=litres*k/n;
        bg[i]=(fixed?1000000:90000*k)/n;
        temp[i]=290000;
    }
    exchangeCarbon(ledger,waterC,wet,area,vol,bg,temp,29601,1,0,false,o);
    ensure(std::accumulate(waterC.begin(),waterC.end(),ledger.airMmol)==11600*k);
    int target=0,p=-1;
    for(int i=32;i<32+n;++i) {
        ensure(ledger.airShare[i]==10000*k/n);
        AirSeaCarbon result;
        try {
            result=airSeaCarbon(temp[i],29601,35000,vol[i],ledger.airShare[i],1600*k/n,1000,bg[i]);
        } catch(const std::invalid_argument&) {
            ensure(vol[i]<1000 && !ledger.valid[i]);
            continue;
        }
        ensure(result.valid && ledger.valid[i]==bool(wetValue));
        p=result.pCO2Pa;
        if(wetValue) {
            ensure(ledger.target[i]==result.targetMmol && ledger.flux[i]==result.fluxMmol);
            target+=ledger.target[i];
        }
    }
    std::cout << ledger.activeInterfaces << ' ' << p << ' ' << target << ' '
              << 10000*k-ledger.airMmol << '\n';
}

void guards() {
    int rejected=0;
    for(int i=0;i<8;i++) {
        ColumnInputs x{1,10,1,1,28,0};
        switch(i) {
        case 0:x.areaM2=0;break;
        case 1:x.gravityMS2=0;break;
        case 2:x.co2Mmol=x.otherDryMmol=0;x.waterMmol=15;break;
        case 3:x.co2Mmol=-1;break;
        case 4:x.otherDryMolarG=0;break;
        case 5:x.waterMmol=-1;break;
        case 6:x.areaM2=std::numeric_limits<double>::quiet_NaN();break;
        case 7:x.otherDryMmol=std::numeric_limits<double>::infinity();break;
        }
        try { (void)atmosphericColumn(x); }
        catch(const std::invalid_argument&) { ++rejected; }
    }
    for (auto v : {0,-1}) {
        try { (void)equivalentMmol(10000,1000000,v); }
        catch(const std::invalid_argument&) { ++rejected; }
    }
    ensure(rejected==10);
    std::cout << rejected << '\n';
}

#include "extension.h"

int main() {
    std::cout << std::setprecision(17);
    std::string op;
    I a,dry;
    double x,y,z;
    int c,d,w,n,b;
    while(std::cin>>op) {
        if(op=="column" && std::cin>>a>>c>>d>>w) column(a,c,d,w);
        else if(op=="water" && std::cin>>a>>n) water(a,n);
        else if(op=="marine" && std::cin>>c>>n>>d>>b>>w) marine(c,n,d,b,w);
        else if(op=="split" && std::cin>>c>>n) {
            OceanBands weights{};
            std::fill_n(weights.begin(),n,1);
            const auto v=spatial_p_detail::split(c,weights,1);
            for(int i=0;i<n;i++) std::cout << v[i] << (i+1==n?'\n':' ');
        }
        else if(op=="guards") guards();
        else if(op=="uniform" && std::cin>>a>>c>>dry>>w) uniform(a,c,dry,w);
        else if(op=="mesh" && std::cin>>x>>y>>z>>n) mesh(x,y,z,n);
        else if(op=="freeze" && std::cin>>c) freezePoint(c);
        else if(op=="sea" && std::cin>>x>>y) std::cout<<planetary::ocean::freezingK(x,y)<<'\n';
        else if(op=="phase_guards") phaseGuards();
        else if(op=="wind" && std::cin>>x) wind(x);
        else if(op=="exchange" && std::cin>>c>>d>>w>>b) finiteExchange(c,d,w,b);
        else return 2;
    }
}
