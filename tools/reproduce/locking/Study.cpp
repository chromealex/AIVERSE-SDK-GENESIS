// GPU-TWIN: exempt — optional offline reference calculation.
// Science S23. Protocol in protocol.json, methods in docs/locking.md.
#include "../core/Interior.h"
#include <iostream>
#include <string>

namespace locking {
using namespace core;
using orbit::detail::Chain;
constexpr double gyr=1e9*year;
constexpr double saturnK2=.382;

struct Pair {
    double nbar,spin,host;
    std::array<double,2> n,j,unit;  // unit: torque per unit k2/Q
    explicit Pair(const Chain& c) {
        nbar=c.binding/c.lambda;
        const auto& p=orbit::detail::planets[c.host];
        spin=2*pi/p.period;
        host=p.k;
        for(int i=0;i<2;++i) {
            n[i]=c.m[i].n0;
            j[i]=c.m[i].lambda0;
            unit[i]=c.m[i].torque/host;
        }
    }
    double excess(double tauE,double tauD) const { return (n[0]-nbar)*tauE+(n[1]-nbar)*tauD; }
};

struct Row {
    std::string migration,split;
    double ttide,share,tauE,tauD,k2qE,k2qD,excess,dissipation;
};

// Torque on Enceladus as a share of the pair total for a k2/Q ratio.
inline double share(const Pair& p,double ratio) {
    const double e=p.unit[0], d=p.unit[1]*ratio;
    return e/(e+d);
}

inline Row lock(const Pair& p,std::string migration,std::string split,double ttide,double f) {
    check(ttide>0 && f>=0 && f<=1,"locking input");
    const double total=(p.j[0]+p.j[1])/(2*ttide);
    Row r{migration,split,ttide/gyr,f,f*total,(1-f)*total,0,0,0,0};
    r.k2qE=r.tauE/p.unit[0];
    r.k2qD=r.tauD/p.unit[1];
    r.excess=p.excess(r.tauE,r.tauD);
    // Power taken from Saturn's spin: torque times (spin - mean motion).
    r.dissipation=r.tauE*(p.spin-p.n[0])+r.tauD*(p.spin-p.n[1]);
    return r;
}
inline Row fixed(const Pair& p,std::string split,double kE,double kD) {
    Row r{"astrometric",split,0,0,kE*p.unit[0],kD*p.unit[1],kE,kD,0,0};
    r.share=r.tauE/(r.tauE+r.tauD);
    r.ttide=(p.j[0]+p.j[1])/(2*(r.tauE+r.tauD))/gyr;
    r.excess=p.excess(r.tauE,r.tauD);
    r.dissipation=r.tauE*(p.spin-p.n[0])+r.tauD*(p.spin-p.n[1]);
    return r;
}

std::vector<Row> study() {
    const auto s=orbit::setup();
    const Pair p(s.chains[4]);
    // Fuller et al. 2016 Eq. 12 with t_p infinite, at the Enceladus frequency.
    const double gravity=1.5*50*gyr/(p.spin/p.n[0]-1);
    const double ratioS19=1, ratio3=3.9/3.1, ratio55=2.3/13.0;
    std::vector<Row> rows;
    const auto add=[&](std::string name,double t) {
        rows.push_back(lock(p,name,"enceladus_only",t,1));
        rows.push_back(lock(p,name,"equal_k2q",t,share(p,ratioS19)));
        rows.push_back(lock(p,name,"lainey2020_3gw",t,share(p,ratio3)));
        rows.push_back(lock(p,name,"lainey2020_55gw",t,share(p,ratio55)));
    };
    add("observed_5gyr",5*gyr);
    add("observed_10gyr",10*gyr);
    add("observed_20gyr",20*gyr);
    add("inertial_tp6",1.5*6*gyr);
    add("gravity_talpha50",gravity);
    rows.push_back(fixed(p,"s19_merged",15.9e-5,15.9e-5));
    rows.push_back(fixed(p,"lainey2020_3gw",saturnK2*3.1e-4,saturnK2*3.9e-4));
    rows.push_back(fixed(p,"lainey2020_55gw",saturnK2*13.0e-4,saturnK2*2.3e-4));
    return rows;
}

void verify() {
    const auto s=orbit::setup();
    const auto& c=s.chains[4];
    const Pair p(c);
    const auto merged=fixed(p,"s19_merged",15.9e-5,15.9e-5);
    check(std::abs(merged.excess/orbit::detail::derivative(c,c.orbit).available-1)<1e-12,"S19 excess");
    // Eq. 2 per moon equals the S19 torque law.
    for(int i=0;i<2;++i) {
        const double t=10*gyr, k=p.j[i]/(2*t)/p.unit[i];
        const auto& b=s.bodies[4+i];
        const double gm=orbit::detail::planets[1].gm, R=orbit::detail::planets[1].radius, a=c.m[i].a0;
        const double q=3*(b.massKg*orbit::detail::G/gm)*std::pow(R/a,5)*p.n[i]*t;
        check(std::abs(k*q-1)<1e-12,"Fuller Eq. 2");
    }
    // All torque on Enceladus: Eq. 13 Q reduced by 1/(1 + J_D/J_E), Eq. 19.
    const double talpha=50*gyr, ttide=1.5*talpha/(p.spin/p.n[0]-1);
    const auto all=lock(p,"check","enceladus_only",ttide,1);
    const auto& b=s.bodies[4];
    const double gm=orbit::detail::planets[1].gm, R=orbit::detail::planets[1].radius, a=c.m[0].a0;
    const double q13=4.5*(b.massKg*orbit::detail::G/gm)*std::pow(R/a,5)*p.n[0]*p.n[0]*talpha/(p.spin-p.n[0]);
    check(std::abs(all.k2qE*q13/(1+p.j[1]/p.j[0])-1)<1e-12,"Fuller Eq. 19");
    // Linear in 1/t_tide.
    const auto x=lock(p,"check","equal_k2q",5*gyr,.7), y=lock(p,"check","equal_k2q",10*gyr,.7);
    check(std::abs(x.excess/y.excess-2)<1e-12 && std::abs(share(p,1)-merged.share)<1e-12,"linearity");
}
}

int main(int argc,char** argv) try {
    locking::verify();
    if(argc==2 && std::string_view(argv[1])=="--verify") return 0;
    if(argc!=1) return 2;
    std::cout<<std::setprecision(13)
             <<"migration,split,t_tide_gyr,enceladus_share,torque_e_nm,torque_d_nm,k2q_e,k2q_d,excess_gw,saturn_tw\n";
    for(const auto& r:locking::study())
        std::cout<<r.migration<<','<<r.split<<','<<r.ttide<<','<<r.share<<','<<r.tauE<<','<<r.tauD<<','
                 <<r.k2qE<<','<<r.k2qD<<','<<r.excess/1e9<<','<<r.dissipation/1e12<<'\n';
    return 0;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
