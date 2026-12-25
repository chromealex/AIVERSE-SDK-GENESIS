// GPU-TWIN: exempt — optional offline reference calculation.
#pragma once
#include "../mantle/Model.h"
#include <complex>

namespace shell {
using namespace mantle;
using Complex = std::complex<double>;
namespace ice = ocean::ice;
constexpr double shear = 3.5e9;

struct Forcing {
    double radius, gravity, density, frequency, wattsPerLoss, chainW;
    Forcing(const orbit::State& s,int i) {
        const auto& body=s.bodies.at(i);
        const auto& chain=s.chains.at(i>=4 ? 4 : 0);
        radius=body.radiusM;
        gravity=ice::G*body.massKg/(radius*radius);
        density=.75*body.massKg/(pi*radius*radius*radius);
        frequency=chain.m.at(i-chain.first).n0;
        wattsPerLoss=body.tidalW/.01;
        chainW=orbit::detail::derivative(chain,chain.orbit).available;
    }
};

// Convention exp(i omega t). Positive Im(mu) produces negative Im(k2).
inline double viscosityAt(double eta260,double t) {
    return eta260*std::exp(60000./8.314*(1./t-1./260));
}
inline Complex maxwell(double mu,double eta,double n) {
    const Complex z(0,n*eta/mu);
    return mu*z/(1.+z);
}
inline Complex solid(const Forcing& f,Complex modulus) {
    return 1.5/(1.+9.5*modulus/(f.density*f.gravity*f.radius));
}
inline Complex membrane(const Forcing& f,double d,Complex average) {
    const double xi=.6*ice::water/f.density;
    const auto spring=(24./11)*average*d/(ice::water*f.gravity*f.radius*f.radius);
    return xi/(1.-xi+spring);
}

struct Result {
    Complex love{};
    double baseW{},surfaceW{},generatedW{},coldW{},residualK{},balance{};
    bool valid{};
    const char* status="limit";
    int iterations{};
};

// The cell-centred sources are integrated from the base outwards.
// Resistances are for log(T) so spherical conduction is exact between
// sources. No ice source ever passes through the lower boundary.
inline Result solve(const Forcing& f,double d,double surface,double bottom,
                    double viscosity,int n) {
    check(n>=2 && n<=512 && d>0 && d<f.radius && surface>0 && bottom>surface &&
          viscosity>0 && f.wattsPerLoss>=0,"invalid shell parameters");
    const double r0=f.radius-d, dr=d/n, coeff=4*pi*ice::conductivity;
    const double resistance=d/(coeff*r0*f.radius);
    const double contrast=std::log(bottom/surface);
    std::vector<double> temp(n),source(n),outer(n);
    for(int j=0;j<n;++j) {
        const double z=(n-j-.5)*dr;
        outer[j]=z/(coeff*(f.radius-z)*f.radius);
        temp[j]=surface*std::exp(contrast*outer[j]/resistance);
    }
    Result a;
    a.coldW=contrast/resistance;
    for(int it=1;it<=1200;++it) {
        Complex sum{};
        for(int j=0;j<n;++j) {
            const double eta=viscosityAt(viscosity,temp[j]);
            const auto mod=maxwell(shear,eta,f.frequency);
            sum+=mod;
            source[j]=mod.imag();
        }
        a.love=membrane(f,d,sum/double(n));
        a.generatedW=-a.love.imag()*f.wattsPerLoss;
        double drop=0, total=0;
        for(int j=0;j<n;++j) {
            source[j]*=a.generatedW/sum.imag();
            total+=source[j];
            drop+=source[j]*outer[j];
        }
        a.baseW=(contrast-drop)/resistance;
        a.surfaceW=a.baseW+total;
        a.balance=std::max(std::abs(a.surfaceW-a.baseW-a.generatedW)/a.coldW,
                           std::abs(contrast-drop-resistance*a.baseW));
        a.iterations=it;
        a.residualK=0;
        double logT=0, flow=a.surfaceW, previous=0;
        bool physical=a.baseW>=0;
        for(int j=n-1;j>=0;--j) {
            logT+=flow*(outer[j]-previous);
            previous=outer[j];
            flow-=source[j];
            const double target=surface*std::exp(logT);
            if(!std::isfinite(target) || target>bottom+1e-8) physical=false;
            a.residualK=std::max(a.residualK,std::abs(target-temp[j]));
            temp[j]=.5*(temp[j]+target);
        }
        if(!physical) {
            a.status="inverted";
            return a;
        }
        if(a.residualK<1e-9) {
            a.valid=true;
            a.status="ok";
            return a;
        }
    }
    return a;
}

inline double radioactive(double mass) {
    ice::Interior b{};
    b.rockKg=mass;
    return ice::radioactive(b,4500);
}

inline void verify() {
    const auto s=orbit::setup();
    Forcing f(s,1);
    const auto gr=f.density*f.gravity*f.radius;
    for(double eta:{1e12,1e15,1e18}) {
        auto k=solid(f,maxwell(shear,eta,f.frequency));
        check(std::abs(-k.imag()/loss(shear,eta,f.frequency,gr)-1)<1e-12,"S20 response");
    }
    const double xi=.6*ice::water/f.density;
    const auto fluid=membrane(f,0,shear);
    const auto elastic=membrane(f,29000,shear);
    check(std::abs(fluid.real()-xi/(1.-xi))<1e-14 &&
          elastic.imag()==0 && elastic.real()<fluid.real(),"elastic response");
    const auto warm=solve(f,29000,100,270,1e14,128);
    f.wattsPerLoss=0;
    const auto off=solve(f,29000,100,270,1e14,128);
    check(off.valid && off.generatedW==0 && off.surfaceW==off.coldW &&
          off.iterations==1,"zero excitation");
    check(warm.valid && warm.baseW<off.baseW && warm.surfaceW>off.surfaceW &&
          warm.balance<1e-12,"deposition");
    f.wattsPerLoss=1e23;
    check(!solve(f,29000,100,270,1e14,128).valid,"overheated shell");
}
}
