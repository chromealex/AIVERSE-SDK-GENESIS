#include "planetary/forcing/Radiation.h"
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>

using namespace aiverse::genesis::forcing;

static void near(double actual, double expected, double tolerance=1e-10) {
    if (!(std::abs(actual-expected) <= tolerance))
        throw std::runtime_error("Numerical mismatch");
}

template<class F> void reject(F fn) {
    try { fn(); } catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("Invalid input accepted");
}

static void tests() {
    const Orbit circle{1,1,0};
    near(circle.meanWm2()*4,1361.166465,1e-6);
    near(budget(circle,1).effectiveK,0);
    near(budget({0,1,0},0).effectiveK,0);
    for (double e : {0.,0.0167,0.6}) {
        const Orbit o{1,1,e};
        for (double a : {0.,0.294,0.77,1.}) {
            const auto b = budget(o,a);
            near(b.absorbedWm2+b.reflectedWm2,b.incomingWm2);
            near(sigma*std::pow(b.effectiveK,4),b.absorbedWm2);
        }
        // Independent numerical integral over eccentric anomaly with time weights.
        double mean = 0;
        constexpr int count = 1024;
        for (int i=0; i<count; ++i) {
            double r = 1-e*std::cos(2*pi*(i+0.5)/count);
            mean += (referenceWm2/(4*r*r))*r/count;
        }
        near(o.meanWm2(),mean);
        near(o.patchWm2(0,0,0,0,0),referenceWm2/((1-e)*(1-e)));
        near(o.patchWm2(0,pi,0,0,0),0);
        near(o.patchWm2(pi/2,0,pi/2,pi/2,0),referenceWm2/((1-e)*(1-e)));
        near(o.patchWm2(-pi/2,pi,pi/2,pi/2,0),0);
    }
    for (int i=0; i<10; ++i) {
        const double phase = i*0.7;
        near(circle.patchWm2(0,phase,0,0,phase),referenceWm2);
    }
    near(bandAlbedo(2566,.5,.5),.5);
    // Quadrature independent of the analytic series.
    for (double T : {2000.,2566.,5772.,8000.}) {
        double integral = 0;
        const double upper = 1.438776877e-2/(700e-9*T);
        constexpr int count = 65536;
        for (int i=0; i<count; ++i) {
            const double x = (i+0.5)*upper/count;
            integral += x*x*x/std::expm1(x)*upper/count;
        }
        near(shortFraction(T),1-15*integral/std::pow(pi,4),1e-9);
    }
    near(sun(4.54).luminositySolar,1);
    near(sun(4.54).windMassLossRatio.value(),1);
    near(sun(1).xuvWm2AtAU,.0297);
    near(sun(1).lymanAlphaWm2AtAU,.0192);
    require(!sun(.7).windMassLossRatio.has_value());
    near(co2Ppm(400,999600),400);
    near(co2Ppm(23332,1e6),co2Ppm(11666,5e5));
    near(earthCO2Wm2(280,560,270),-earthCO2Wm2(560,280,270));
    near(earthCO2Wm2(280,280,270),0);
    near(earthCO2Wm2(280,560,270),3.80,.01);
    reject([]{ sun(.19); });
    reject([]{ sun(4.55); });
    reject([]{ co2Ppm(0,0); });
    reject([]{ earthCO2Wm2(280,co2Ppm(23332,1e6),270); });
    reject([]{ earthCO2Wm2(179,560,270); });
    reject([]{ earthCO2Wm2(280,560,530); });
    reject([]{ budget({1,1,1},.5); });
    reject([]{ budget({1,1,0},-.01); });
    reject([]{ shortFraction(std::numeric_limits<double>::quiet_NaN()); });
    reject([&]{ circle.patchWm2(pi,0,0,0,0); });
}

int main() {
    tests();
    std::cout << std::fixed << std::setprecision(8);
    std::string op;
    while (std::cin >> op) {
        double a,b,c,d,e;
        if (op=="orbit" && std::cin>>a>>b>>c>>d) {
            auto r = budget({a,b,c},d);
            std::cout << r.incomingWm2 << ',' << r.reflectedWm2 << ','
                      << r.absorbedWm2 << ',' << r.effectiveK;
        } else if (op=="sun" && std::cin>>a) {
            auto s = sun(a);
            std::cout << s.luminositySolar << ',' << s.xuvWm2AtAU << ','
                      << s.lymanAlphaWm2AtAU << ',';
            if (s.windMassLossRatio) std::cout << *s.windMassLossRatio;
        } else if (op=="spectrum" && std::cin>>a>>b>>c) {
            std::cout << shortFraction(a) << ',' << bandAlbedo(a,b,c);
        } else if (op=="patch" && std::cin>>a>>b>>c>>d>>e) {
            const double rad = pi/180;
            std::cout << Orbit{1,1,.0167}.patchWm2(a*rad,b*rad,c*rad,d*rad,e*rad);
        } else if (op=="carbon" && std::cin>>a>>b>>c) {
            std::cout << earthCO2Wm2(a,b,c);
        } else if (op=="mix" && std::cin>>a) {
            std::cout << co2Ppm(a,1e6);
        } else return 1;
        std::cout << '\n';
    }
}
