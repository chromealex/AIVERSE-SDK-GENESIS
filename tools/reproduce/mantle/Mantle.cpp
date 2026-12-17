// GPU-TWIN: exempt — optional offline reference calculation.
#include "Flow.h"
#include <iostream>
#include <iomanip>
using namespace mantle;
void verify() {
    check(std::abs(depression(160./.84,2)-12.19)<1e-10,"liquidus anchor");
    check(depression(0,1)==0 && depression(35,1)<depression(35,2),"brine order");
    check(loss(1,1,1,10)>loss(1,1e6,1,10) && loss(1,0,1,10)==0,"relaxation");
    Path a,b,z;
    a.advance(50000,1e5,1000,1,1,true);
    for(int i=0;i<2;++i) b.advance(25000,1e5,1000,1,1,true);
    check(std::abs(a.out/b.out-1)<1e-9 && a.direct==0 && a.watts>0,"transit time");
    z.advance(50000,1e5,1000,1,1,false);
    check(z.watts==0,"impermeable");
    z.advance(50000,0,1,4,.5,true);
    check(z.watts==15000,"carbon cap");
    z.advance(50000,0,0,4,.5,true);
    check(z.watts==0,"dry");
}
int main(int argc,char** argv) try {
    verify(); flowTest();
    if(argc==2 && string_view(argv[1])=="--verify") return 0;
    if(argc==2 && string_view(argv[1])=="--volume") {
        std::cout<<std::setprecision(10);
        volume(std::cout);
        return 0;
    }
    Family family;
    if(argc==2 && string_view(argv[1])=="--flow") {
        std::cout<<std::setprecision(12);
        family.run({18,2,3.5,3e15,1e15},2,[&](const auto& s,const auto& cols){flows(std::cout,s,cols);});
        return 0;
    }
    std::cout<<std::setprecision(15)<<"case,n,body,section,salt,io_eta,eta,start_w,loss,tidal_w,radio_w,rock_w,ice_m,liquid_m,deep_m,water_k,g_per_kg_water,separated_max,wet_yr,delivered_mol,stored_mol,rate_mol_s,metabolic_cap_w,chemical_j,active_yr,sulfate_mol_s,methane_mol_s,unused_h2_mol_s,mixed_j,error\n";
    auto run=[&](Case c) {
        for(int n:{1,2}) family.run(c,n,[&](const orbit::State& s,const auto& cols){
            for(int i=0;i<5;++i){
                const auto& w=cols[i]; const auto& a=w.water; const auto& p=w.path;
                std::cout<<c.id<<','<<n<<','<<names[i]<<','<<c.section<<','<<c.salt<<','<<c.ioEta<<','<<c.eta
                         <<','<<w.initial<<','<<w.k<<','<<s.bodies[i].tidalW<<','<<w.radio<<','<<w.rockW
                         <<','<<a.iceM<<','<<a.liquidM<<','<<a.deepIceM<<','<<a.waterK<<','<<a.salinity
                         <<','<<w.maxSeparated<<','<<w.wetYears<<','<<p.out<<','<<p.stock<<','<<p.direct+p.through
                         <<','<<p.watts<<','<<p.energy<<','<<p.active<<','<<p.sulfate<<','<<p.methane<<','<<p.unused<<','<<p.mixedJ<<','
                         <<std::max({s.energyError,s.angularError,s.partitionError,w.heatError,p.error})<<'\n';
            }
        });
    };
    int id=0;
    for(double io:{1e15,3e15,1e16}) for(double eta:{1e14,1e15,1e16})
        for(int sec:{1,2}) for(double salt:{3.5,15.}) run({id++,sec,salt,io,eta});
    Case base{36,2,3.5,3e15,1e15};
    for(int j=36;j<=42;++j) {
        auto c=base;c.id=j;
        if(j==36 || j==42)c.fixed=true;
        if(j==37 || j==42)c.section=0;
        if(j==38)c.salt=0;
        if(j==39)c.lock=false;
        if(j==40)c.transfer=false;
        if(j==41)c.donor=false;
        run(c);
    }
    return 0;
} catch(const std::exception& e){ std::cerr<<e.what()<<'\n';return 1; }
