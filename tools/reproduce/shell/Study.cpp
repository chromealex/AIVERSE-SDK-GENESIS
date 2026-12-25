// GPU-TWIN: exempt — optional offline reference calculation.
#include "Shell.h"
#include <iostream>

namespace shell {
void ioStudy(const orbit::State& s) {
    const Forcing f(s,0);
    const double radio=radioactive(s.bodies[0].massKg);
    std::cout<<"gpa,eta,real,loss,tidal_tw,total_tw,response_ok,heat_ok\n";
    for(double gpa:{20.,35.,50.,65.}) for(double m:{1.,2.,3.,5.,10.}) {
        const auto k=solid(f,maxwell(gpa*1e9,m*1e15,f.frequency));
        const double tide=-k.imag()*f.wattsPerLoss/1e12, heat=tide+radio/1e12;
        const bool ok=std::abs(k.real()-.125)<=.047 && std::abs(-k.imag()-.0109)<=.0054;
        std::cout<<gpa<<','<<m*1e15<<','<<k.real()<<','<<-k.imag()<<','<<tide<<','
                 <<heat<<','<<ok<<','<<(heat>=93 && heat<=117)<<'\n';
    }
}

// Diagnostic chosen after seeing the coarse grid. Never pool it with
// the independent predictions. k = 1.5 / (1 + 9.5 mu* / rho g R).
void inverse(const orbit::State& s) {
    const Forcing f(s,0);
    const double radio=radioactive(s.bodies[0].massKg);
    const double low=(93e12-radio)/f.wattsPerLoss, high=(117e12-radio)/f.wattsPerLoss;
    const double a=std::max(low,.0109-.0054), b=std::min(high,.0109+.0054);
    check(a<b,"empty loss interval");
    const Complex k(.125,-.5*(a+b));
    const auto mod=(1.5/k-1.)*(f.density*f.gravity*f.radius/9.5);
    const auto compliance=1./mod;
    const double mu=1./compliance.real(), eta=-1./(f.frequency*compliance.imag());
    const auto recovered=solid(f,maxwell(mu,eta,f.frequency));
    check(mu>0 && eta>0 && std::abs(recovered-k)<1e-14,"inverse response");
    std::cout<<"heat_low,heat_high,overlap_low,overlap_high,gpa,eta,real,loss,total_tw\n"
             <<low<<','<<high<<','<<a<<','<<b<<','<<mu/1e9<<','<<eta<<','
             <<recovered.real()<<','<<-recovered.imag()<<','
             <<(radio-recovered.imag()*f.wattsPerLoss)/1e12<<'\n';
}

void budgets(const orbit::State& s) {
    std::cout<<"body,km,salt,section,eta,n,base_k,real,loss,cold_gw,ice_gw,base_gw,out_gw,"
                "radio_gw,missing_gw,freeze_mm_yr,chain_gw,slope_gw_km,iterations,residual_k,balance,valid,status,thinner,thicker,chain_ratio,screen_nu\n";
    for(int i:{1,4}) for(double salt:{3.5,35.}) for(int section:{1,2}) {
        const Forcing f(s,i);
        const double t=i==1 ? 100 : 75;
        const ocean::Table water(f.radius,s.bodies[i].massKg,t,salt,true,1024,depression,section);
        const double radio=radioactive(water.geometry.b.rockKg);
        for(double km:(i==1 ? std::array{19.,29.,39.} : std::array{14.,20.,26.}))
        for(double eta:{1e13,1e14,1e15,1e16}) for(int n:{64,128,256}) {
            const double d=1000*km;
            const auto temp=[&](double z) {
                const auto a=water.sample(z,0);
                check(a.liquidM>0,"dry base");
                return a.waterK;
            };
            const auto run=[&](double z){return solve(f,z,t,temp(z),eta,n);};
            const auto a=run(d),lo=run(d-100),hi=run(d+100);
            const double need=a.baseW-radio, radius=f.radius-d;
            const double speed=need*year*1000/(4*pi*radius*radius*ice::water*ice::latent);
            // Match viscosity at the base exactly when testing whether
            // the older stagnant-lid closure would turn on convection.
            ocean::rock::Options opts{};
            opts.eta270*=viscosityAt(eta,temp(d))/ocean::rock::viscosity(temp(d),opts);
            const auto screen=ocean::rock::iceFlow(d,t,temp(d),f.gravity,opts);
            const double slope=(hi.baseW-lo.baseW)/.2e9;
            std::cout<<names[i]<<','<<km<<','<<salt<<','<<section<<','<<eta<<','<<n<<','
                     <<temp(d)<<','<<a.love.real()<<','<<-a.love.imag()<<','<<a.coldW/1e9<<','
                     <<a.generatedW/1e9<<','<<a.baseW/1e9<<','<<a.surfaceW/1e9<<','<<radio/1e9<<','
                     <<need/1e9<<','<<speed<<','<<f.chainW/1e9<<','<<slope<<','<<a.iterations<<','
                     <<a.residualK<<','<<a.balance<<','<<(a.valid && lo.valid && hi.valid)<<','
                     <<a.status<<','<<lo.status<<','<<hi.status<<','
                     <<(a.surfaceW-radio)/f.chainW<<','<<screen.nu<<'\n';
        }
    }
}
}
int main(int argc,char** argv) try {
    shell::verify();
    std::cout<<std::setprecision(13);
    if(argc==1) shell::budgets(abyss::orbit::setup());
    else if(argc==2 && std::string_view(argv[1])=="--io") shell::ioStudy(abyss::orbit::setup());
    else if(argc==2 && std::string_view(argv[1])=="--inverse") shell::inverse(abyss::orbit::setup());
    else if(argc!=2 || std::string_view(argv[1])!="--verify") return 2;
    return 0;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
