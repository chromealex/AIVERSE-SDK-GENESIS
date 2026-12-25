// GPU-TWIN: exempt — optional offline reference calculation.
// Science S22. Protocol in protocol.json, methods in docs/core.md.
#include "Interior.h"
#include <charconv>
#include <iostream>

namespace core {
inline Interior interior(const Forcing& f,const ocean::Table& water,bool rigid,Complex mu) {
    const double rc=f.radius-water.geometry.b.waterDepth, kg=water.geometry.b.rockKg;
    return {f.radius,rc,kg/(4*pi/3*rc*rc*rc),kg,f.wattsPerLoss,rigid,mu};
}

// Planetary k2/Q at each member frequency, one sigma.
struct Dissipation { double central,sigma; };
constexpr Dissipation jupiter{1.102e-5,.203e-5}, merged{15.9e-5,7.4e-5};
constexpr Dissipation enceladus{20.70e-5,19.91e-5}, dione{16.02e-5,12.72e-5};

// Steady chain excess sum (n_i - nbar) tau_i at setup, with each member's
// torque rescaled from the S19 planetary k2/Q to its own value.
inline double excess(const orbit::detail::Chain& c,const std::array<double,3>& k2q) {
    const double nbar=c.binding/c.lambda, host=orbit::detail::planets[c.host].k;
    double sum=0;
    for(int j=0;j<c.count;++j) sum+=(c.m[j].n0-nbar)*c.m[j].torque*k2q[j]/host;
    return sum;
}

void torque(const orbit::State& s) {
    const auto& laplace=s.chains[0];
    const auto& pair=s.chains[4];
    check(std::abs(excess(laplace,{jupiter.central,jupiter.central,jupiter.central})/
                   orbit::detail::derivative(laplace,laplace.orbit).available-1)<1e-12 &&
          std::abs(excess(pair,{merged.central,merged.central,0})/
                   orbit::detail::derivative(pair,pair.orbit).available-1)<1e-12,"S19 chain excess");
    std::cout<<"chain,scenario,inner_k2q,outer_k2q,third_k2q,excess_gw\n";
    const auto row=[&](const char* chain,const char* name,const orbit::detail::Chain& c,
                       std::array<double,3> k) {
        for(auto& x:k) x=std::max(0.,x);
        std::cout<<chain<<','<<name<<','<<k[0]<<','<<k[1]<<','<<k[2]<<','
                 <<excess(c,k)/1e9<<'\n';
    };
    for(double z:{-2.,-1.,0.,1.,2.}) {
        const double k=jupiter.central+z*jupiter.sigma;
        const std::string name=z==0 ? "central" : (z>0 ? "plus" : "minus")+std::to_string(int(std::abs(z)))+"sigma";
        row("io-europa-ganymede",name.c_str(),laplace,{k,k,k});
    }
    for(double z:{-2.,-1.,0.,1.,2.}) {
        const double k=merged.central+z*merged.sigma;
        const std::string name=z==0 ? "merged_central" : std::string("merged_")+(z>0 ? "plus" : "minus")+
                                std::to_string(int(std::abs(z)))+"sigma";
        row("enceladus-dione",name.c_str(),pair,{k,k,0});
    }
    row("enceladus-dione","members_central",pair,{enceladus.central,dione.central,0});
    for(double z:{1.,2.}) {
        const std::string tag=std::to_string(int(z))+"sigma";
        row("enceladus-dione",("enceladus_plus"+tag).c_str(),pair,
            {enceladus.central+z*enceladus.sigma,dione.central,0});
        row("enceladus-dione",("dione_minus"+tag).c_str(),pair,
            {enceladus.central,dione.central-z*dione.sigma,0});
        row("enceladus-dione",("both_"+tag).c_str(),pair,
            {enceladus.central+z*enceladus.sigma,dione.central-z*dione.sigma,0});
    }
}

// Diagnostic chosen after seeing the grid: how much can a Maxwell rock
// dissipate at each rigidity if its viscosity is free? Never pooled
// with the protocol grid.
void ceiling(const orbit::State& s) {
    std::cout<<"body,km,rock_mu,rock_eta,rock_gw,ice_gw,missing_gw,need_gw,chain_gw,valid\n";
    for(int i:{1,4}) {
        const Forcing f(s,i);
        const double t=i==1 ? 100 : 75;
        const ocean::Table water(f.radius,s.bodies[i].massKg,t,3.5,true,1024,depression,1);
        const double radio=radioactive(water.geometry.b.rockKg);
        for(double km:(i==1 ? std::array{19.,29.,39.} : std::array{14.,20.,26.}))
        for(double mu:{1e7,1e8,1e9,1e10,6e10}) {
            const double d=1000*km, bottom=water.sample(d,0).waterK;
            Result best;
            double bestEta=0;
            for(int k=0;k<=40;++k) {
                const double eta=std::pow(10.,10+k*.25);
                const auto a=solve(interior(f,water,false,maxwell(mu,eta,f.frequency)),f.frequency,d,t,bottom,1e16,64);
                check(a.identity<1e-6,"energy identity");
                if(a.rockW>best.rockW) { best=a; bestEta=eta; }
            }
            const double missing=best.baseW-radio-best.rockW;
            std::cout<<names[i]<<','<<km<<','<<mu<<','<<bestEta<<','<<best.rockW/1e9<<','<<best.iceW/1e9<<','
                     <<missing/1e9<<','<<(best.iceW+best.rockW+std::max(0.,missing))/1e9<<','
                     <<f.chainW/1e9<<','<<best.valid<<'\n';
        }
    }
}

void verify() {
    const auto s=orbit::setup();
    // Analytic columns satisfy the radial equations.
    for(double r:{2e5,1e6}) for(Complex mu:{Complex(4e10,3e9),Complex(1e7,2e6)}) {
        const double rho=3000, gam=4*pi*ice::G*rho/3, h=r*1e-5;
        const auto lo=rock(r-h,rho,mu), hi=rock(r+h,rho,mu), at=rock(r,rho,mu);
        for(int k=0;k<3;++k) {
            const auto f=rhs(r,at[k],rho,mu,gam*r,gam);
            double scale=0;
            for(int i=0;i<6;++i) scale=std::max(scale,std::abs(f[i])+std::abs(at[k][i])/r);
            for(int i=0;i<6;++i) check(std::abs((hi[k][i]-lo[k][i])/(2*h)-f[i])<1e-7*scale,"rock columns");
        }
    }
    for(Complex mu:{Complex(1e9),Complex(4e10,3e9),Complex(1e6)}) {
        const double R=1.5e6, rho=3000, g=4*pi*ice::G*rho*R/3;
        check(std::abs(sphere(R,rho,mu)-1.5/(1.+19.*mu/(2*rho*g*R)))<1e-12,"homogeneous sphere");
    }
    const Forcing f(s,4);
    const ocean::Table water(f.radius,s.bodies[4].massKg,75,3.5,true,1024,depression,1);
    auto b=interior(f,water,true,0);
    const double xi=.6*ice::water/f.density;
    check(std::abs(respond(b,1e-3,{Complex(1e-6)}).love-xi/(1-xi))<1e-12,"rigid fluid limit");
    b.rigid=false;
    b.rockMu=1e30;
    check(std::abs(respond(b,1e-3,{Complex(1e-6)}).love-xi/(1-xi))<1e-10,"stiff rock limit");
    auto same=b;
    same.rockRho=ice::water;
    same.rockKg=ice::water*4*pi/3*std::pow(same.rockRadius,3);
    same.rockMu=1e-8;
    check(std::abs(respond(same,1e-3,{Complex(1e-6)}).love-1.5)<1e-10,"fluid sphere");
    // Thin elastic shell over rigid rock approaches the S21 membrane.
    b.rigid=true;
    double last=1;
    for(double d:{20000.,5000.,1000.}) {
        const Complex mu(3.5e9,1e8);
        const auto k=respond(b,d,std::vector<Complex>(16,mu)).love;
        const double err=std::abs(k/membrane(f,d,mu)-1.);
        check(err<last && err<.1,"membrane limit");
        last=err;
    }
    check(last<.002,"membrane limit");
    // Energy identity, zero excitation and step doubling.
    b.rigid=false;
    for(Complex mu:{maxwell(1e9,1e14,f.frequency),maxwell(1e7,1e13,f.frequency)}) {
        b.rockMu=mu;
        std::vector<Complex> cells;
        for(int j=0;j<32;++j) cells.push_back(maxwell(shear,1e14*(1+.1*j),f.frequency));
        const auto x=respond(b,20000,cells), y=respond(b,20000,cells,8);
        check(x.identity<1e-8 && std::abs(x.love-y.love)<1e-9*std::abs(x.love),"energy identity");
    }
    b.wattsPerLoss=0;
    const auto off=solve(b,f.frequency,20000,75,270,1e14,64);
    check(off.valid && off.iceW==0 && off.rockW==0 && off.iterations==1 && off.surfaceW==off.coldW,
          "zero excitation");
}

void budgets(const orbit::State& s,bool fine,int probe=-1) {
    int row=0;
    if(probe<0) std::cout<<"body,km,salt,section,eta,rock_mu,rock_eta,n,base_k,real,loss,ice_gw,rock_gw,base_gw,out_gw,"
                "radio_gw,missing_gw,freeze_mm_yr,chain_gw,slope_gw_km,iterations,residual_k,balance,identity,"
                "valid,status,thinner,thicker,chain_ratio,screen_nu\n";
    struct Rock { double mu,eta; };
    std::vector<Rock> rocks{{0,0}};
    for(double mu:{1e7,1e8,1e9,1e10,6e10}) for(double eta:{1e12,1e14,1e16,1e20}) rocks.push_back({mu,eta});
    for(int i:{1,4}) for(double salt:{3.5,35.}) for(int section:{1,2}) {
        const Forcing f(s,i);
        const double t=i==1 ? 100 : 75;
        const ocean::Table water(f.radius,s.bodies[i].massKg,t,salt,true,1024,depression,section);
        const double radio=radioactive(water.geometry.b.rockKg);
        for(double km:(i==1 ? std::array{19.,29.,39.} : std::array{14.,20.,26.}))
        for(double eta:{1e13,1e14,1e15,1e16}) for(const auto& rk:rocks) {
            for(int n:fine ? std::array{64,256} : std::array{128,0}) if(n) {
                if(fine && rk.mu!=0 && !(rk.mu==1e7 && rk.eta==1e12) && !(rk.mu==1e9 && rk.eta==1e14)) continue;
                if(probe>=0 && row++!=probe) continue;
                const double d=1000*km;
                const auto temp=[&](double z) {
                    const auto a=water.sample(z,0);
                    check(a.liquidM>0,"dry base");
                    return a.waterK;
                };
                const auto b=interior(f,water,rk.mu==0,rk.mu==0 ? Complex(0) : maxwell(rk.mu,rk.eta,f.frequency));
                if(probe>=0) {
                    std::vector<double> trace;
                    solve(b,f.frequency,d,t,temp(d),eta,n,4,&trace);
                    for(double residual:trace) std::cout<<residual<<'\n';
                    return;
                }
                const auto run=[&](double z){return solve(b,f.frequency,z,t,temp(z),eta,n);};
                const auto a=run(d),lo=run(d-100),hi=run(d+100);
                const double need=a.baseW-radio-a.rockW, radius=f.radius-d;
                const double speed=need*year*1000/(4*pi*radius*radius*ice::water*ice::latent);
                ocean::rock::Options opts{};
                opts.eta270*=viscosityAt(eta,temp(d))/ocean::rock::viscosity(temp(d),opts);
                const auto screen=ocean::rock::iceFlow(d,t,temp(d),f.gravity,opts);
                const double slope=(hi.baseW-lo.baseW)/.2e9;
                const double identity=std::max({a.identity,lo.identity,hi.identity});
                check(identity<1e-6,"energy identity");
                std::cout<<names[i]<<','<<km<<','<<salt<<','<<section<<','<<eta<<','<<rk.mu<<','<<rk.eta<<','
                         <<n<<','<<temp(d)<<','<<a.love.real()<<','<<-a.love.imag()<<','<<a.iceW/1e9<<','
                         <<a.rockW/1e9<<','<<a.baseW/1e9<<','<<a.surfaceW/1e9<<','<<radio/1e9<<','
                         <<need/1e9<<','<<speed<<','<<f.chainW/1e9<<','<<slope<<','<<a.iterations<<','
                         <<a.residualK<<','<<a.balance<<','<<identity<<','<<(a.valid && lo.valid && hi.valid)<<','
                         <<a.status<<','<<lo.status<<','<<hi.status<<','
                         <<(a.iceW+a.rockW+std::max(0.,need))/f.chainW<<','<<screen.nu<<'\n';
            }
        }
    }
    check(probe<0,"probe outside grid");
}
}

int main(int argc,char** argv) try {
    core::verify();
    std::cout<<std::setprecision(13);
    const std::string_view mode=argc==2 ? argv[1] : "";
    if(argc==1) core::budgets(abyss::orbit::setup(),false);
    else if(argc==4 && std::string_view(argv[1])=="--probe") {
        const std::string_view table=argv[2];
        const std::string_view index=argv[3];
        int row=0;
        const auto end=index.data()+index.size();
        const auto parsed=std::from_chars(index.data(),end,row);
        if(parsed.ec!=std::errc{} || parsed.ptr!=end || index.front()=='-' ||
           (table!="interior" && table!="resolution")) return 2;
        core::budgets(abyss::orbit::setup(),table=="resolution",row);
    }
    else if(mode=="--resolution") core::budgets(abyss::orbit::setup(),true);
    else if(mode=="--ceiling") core::ceiling(abyss::orbit::setup());
    else if(mode=="--torque") core::torque(abyss::orbit::setup());
    else if(mode!="--verify") return 2;
    return 0;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
