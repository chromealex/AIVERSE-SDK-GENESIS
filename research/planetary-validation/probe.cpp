// Offline callers of unmodified SDK functions. No stateful biosphere or Earth chronologies.
#include "Genesis.h"
#include "AtmosphericColumn.h"
#include "SeasonalClimate.h"
#include "Solvents.h"
#include "Stellar.h"
#include "PlanetHistory.h"
#include "planetary/interior/HeatBudget.h"
#include "planetary/ocean/WaterBudget.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>

using namespace aiverse::genesis;

void orbit(double lum, double axis, double e, double bond, double tilt) {
    forcing::Orbit o{lum,axis,e};
    // When e is unavailable only the explicitly e-independent axis term is used.
    if (e < 0) {
        o.eccentricity=0;
        std::cout << o.fluxAtAxisWm2() << '\n';
        return;
    }
    std::cout << o.fluxAtAxisWm2() << ' ' << o.meanWm2();
    if (bond>=0) {
        auto b=forcing::budget(o,bond);
        std::cout << ' ' << b.reflectedWm2 << ' ' << b.absorbedWm2 << ' ' << b.effectiveK;
    } else std::cout << " NA NA NA";
    // Substellar equatorial patch at zero declination, simultaneous antipode.
    std::cout << ' ' << o.patchWm2(0,0,0,0,0) << ' ' << o.patchWm2(0,forcing::pi,0,0,0);
    Planet p;
    p.wide=true;
    p.orbitMilliAU=int(std::lround(1000*axis));
    p.eccentricityPermille=int(std::lround(1000*e));
    const auto micro=std::round(1e6*lum/(axis*axis));
    if (micro<=1e8 && p.orbitMilliAU>0 && p.orbitMilliAU<=100000) {
        p.fluxMicroEarth=int(micro);
        if (p.valid()) std::cout << ' ' << orbitalFlux(p).toDouble();
        else std::cout << " NA";
    } else std::cout << " NA";
    // Probe the orbit bound only. No solar prescription is applied to other stars.
    if (lum==1) {
        try {
            stellar_detail::validate(1,p.orbitMilliAU,1000,0,0);
            std::cout << " yes";
        } catch (const std::invalid_argument&) { std::cout << " no"; }
    } else std::cout << " NA";
    if (tilt>=0 && e<=.9) {
        season::Inputs s;
        s.luminositySolar=lum; s.semimajorAU=axis; s.eccentricity=e;
        s.tiltDeg=tilt; s.periapsisDeg=0; // phase convention for geometry test only
        double err=0, mean=0, low=1e30, high=0;
        for (int i=0;i<360;++i) {
            double phase=(i+.5)/360;
            auto f=season::daily(s,phase);
            double global=std::accumulate(f.begin(),f.end(),0.)/32;
            mean+=global/360;
            low=std::min(low,f.front()); high=std::max(high,f.front());
            // Newton in eccentric anomaly, independent of the seasonal bisection.
            double m=2*forcing::pi*phase, a=m;
            for (int k=0;k<15;++k) a-=(a-e*std::sin(a)-m)/(1-e*std::cos(a));
            err=std::max(err,std::abs(global-o.fluxAtAxisWm2()/(4*std::pow(1-e*std::cos(a),2))));
        }
        std::cout << ' ' << mean << ' ' << err << ' ' << low << ' ' << high;
    } else std::cout << " NA NA NA NA";
    std::cout << '\n';
}

void phase(int i, int t) {
    int lo=0, hi=10000001;
    while (hi-lo>1) {
        int p=(lo+hi)/2;
        if (liquidInventory(t,p,{1000,1000,1000}).at(i)) hi=p;
        else lo=p;
    }
    if (hi>10000000) std::cout << "NA\n";
    else std::cout << hi << '\n';
}

int main() {
    std::cout << std::setprecision(17);
    std::string op;
    while (std::cin >> op) {
        if (op=="orbit") {
            double l,a,e,b,t;
            if (!(std::cin>>l>>a>>e>>b>>t)) return 2;
            orbit(l,a,e,b,t);
        } else if (op=="phase") {
            int i,t;
            if (!(std::cin>>i>>t)) return 2;
            phase(i,t);
        } else if (op=="column") {
            ColumnInputs x{};
            if (!(std::cin>>x.areaM2>>x.gravityMS2>>x.co2Mmol>>x.otherDryMmol
                          >>x.otherDryMolarG>>x.waterMmol)) return 2;
            const auto c=atmosphericColumn(x);
            std::cout << c.pressurePa << ' ' << c.co2Pa << ' ' << c.waterPa << ' '
                      << c.otherDryPa << ' ' << c.co2Ppm << ' ' << c.status << ' '
                      << bool(c.forcingWm2) << '\n';
        } else if (op=="scale") {
            int k;
            if (!(std::cin>>k) || (k!=1 && k!=10)) return 4;
            ColumnInputs x{.001*k,10.,10000.*k,90000.*k,28.};
            auto c=atmosphericColumn(x);
            PlanetHistory h{};
            h.star.pressurePa=int(std::lround(c.pressurePa));
            h.star.fluxPermille=1000;
            int t=history_detail::climate(h,0,10000*k,0,0,0,0,0);
            std::cout << c.pressurePa << ' ' << c.co2Ppm << ' ' << h.emissionMilliK
                      << ' ' << h.greenhouseMilliK << ' ' << t << '\n';
        } else if (op=="freeze") {
            double s,p;
            if (!(std::cin>>s>>p)) return 2;
            try { std::cout << planetary::ocean::freezingK(s,p) << '\n'; }
            catch (const std::domain_error&) { std::cout << "NA\n"; }
        } else if (op=="latent") {
            using namespace planetary::ocean;
            WaterBudget b({1000000},0);
            auto first=b.transfer(Pool::ocean,Pool::seaIce,1000000);
            auto last=b.transfer(Pool::seaIce,Pool::ocean,1000000);
            std::cout << first << ' ' << last << ' ' << b.latentMicroJ() << '\n';
        } else if (op=="sun") {
            double age;
            if (!(std::cin>>age)) return 2;
            try {
                auto s=forcing::sun(age);
                std::cout << s.luminositySolar << ' ' << s.xuvWm2AtAU << ' ' << s.lymanAlphaWm2AtAU;
                if (s.windMassLossRatio) std::cout << ' ' << *s.windMassLossRatio;
                else std::cout << " NA";
                std::cout << '\n';
            } catch (const std::invalid_argument&) { std::cout << "NA NA NA NA\n"; }
        } else return 3;
    }
}
