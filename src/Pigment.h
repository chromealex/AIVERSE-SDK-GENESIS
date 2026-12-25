#pragma once
// GENESIS leaf pigments from the light that reaches the leaf.
//
// A leaf's colour is what its pigments leave over. Pigments are tuned to the
// light at the plant, not at the top of the air (Kiang et al. 2007a, b):
//
//   1. starlight     a Planck spectrum at the star's temperature (photons per nm)
//   2. the air       Rayleigh scattering (two-stream: scattered light still
//                    reaches the ground as sky light), ozone (Chappuis band at
//                    603 nm; the column grows with oxygen, Segura et al. 2003,
//                    and with the star's 200-240 nm ultraviolet that makes it),
//                    water vapour bands (720, 820, 940, 1135 nm; the column
//                    follows the saturation pressure of the surface air), the
//                    oxygen A band (762 nm)
//   3. water         for aquatic plants, the pure-water absorption of the path
//                    down to the fronds (Pope & Fry 1997; near infrared from
//                    Kou et al. 1993)
//
// From that surface photon spectrum, Kiang's three rules place the pigments:
//
//   peak       the light-harvesting antenna absorbs at the peak of the surface
//              photon flux (Earth: ~685 nm; F star: blue; M star: at the far
//              red end of what the photosystem can use)
//   core       the reaction centre sits at the long end of the usable window
//              (energy funnels downhill to it; Earth: P680/P700)
//   accessory  carotenoid-like pigments sit at the short end of the window
//              (they pass energy up by resonance transfer and screen it)
//
// The usable window ends at the photosynthesis edge: 750 nm for oxygenic
// photosynthesis as on Earth (chlorophyll f), up to 1100 nm for imagined
// pigments that split water with two or three near-infrared photons
// (`photosynthesisEdgeNm`). Where the usable photons are scarce (a red dwarf
// under a 750 nm edge) the antenna broadens over all the light there is
// (Arp et al. 2020: absorb where the light is), so leaves darken toward black.
// Dim light thickens the pigment. Beyond the core the leaf reflects strongly
// (the red edge: cell walls scatter what no pigment takes).
//
// The colour is the leaf's reflectance seen under daylight (D65 as a 6504 K
// Planck curve) through the CIE 1931 observer (Wyman, Sloan & Shirley 2013
// fit), in linear sRGB. The scene lights it with the star's own colour.
// Autumn: the main and core pigments break down, the accessory stays (yellow on
// Earth); after cold nights a screening pigment (anthocyanin-like) is added at
// the peak of the energy flux at least 120 nm short of the antenna (red on Earth).
//
// Doubles with dmath exp/log/pow only and integer results, so the same planet
// gives the same colours on every platform and in both numeric modes.
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <tuple>

namespace aiverse::genesis::pigment {
using I=std::int64_t;

struct Light {
    double starK=5772;
    double pressurePa=101325;
    double gravityG=1;
    double oxygen=0.21;          // dry fraction
    double temperatureC=15;
    double ocean=0.71;           // share of the surface under water (drives the vapour column)
    double flux=1;               // stellar flux, Earth 1
    double edgeNm=750;           // longest wavelength the photosystem can use
    double depthM=0;             // water above the leaf (aquatic plants)
    double guard=0;              // 0..1: more light than the leaf can use (drought, cold): a thinner antenna behind a screen (Foliage.h)
};

struct Result {
    I peakNm=0, coreNm=0, accessoryNm=0, screenNm=0, redEdgeNm=0;
    I ozoneDu=0, vapourMm=0;           // columns used
    I usablePermille=1000;            // usable photons per unit of starlight energy, Earth's leaf (or Earth's kelp) 1000
    I absorbPermille=0;               // mean absorptance over 400-700 nm
    I broadPermille=0;                // weight of the broadened antenna (0: Earth-like)
    std::array<I,3> leaf{}, autumn{}, chill{};   // linear RGB, thousandths
    std::array<I,16> reflectance{};   // permille at 400, 450, ... 1150 nm (last ones beyond the grid read the plateau)
};

namespace detail {
inline constexpr int kLo=350, kStep=5, kN=151;   // 350..1100 nm
inline constexpr double c2=0.014387769, solarK=5772;
inline double nm(int i) { return kLo+kStep*i; }
inline double exp(double x) { return dmath::exp(x); }
inline double pow(double x,double y) { return dmath::pow(x,y); }
inline double planck(double l,double T,bool photons) {
    const double m=l*1e-9;
    const double e=1/(m*m*m*m*m)/(exp(c2/(m*T))-1);
    return photons ? e*l : e;
}
// Split Gaussian (sigma left, sigma right).
inline double lobe(double l,double mu,double a,double b) {
    const double s=l<mu ? a : b, t=(l-mu)/s;
    return exp(-0.5*t*t);
}
// CIE 1931 2-degree observer, multi-lobe fit (Wyman, Sloan & Shirley 2013).
inline std::array<double,3> cie(double l) {
    return {1.056*lobe(l,599.8,37.9,31.0)+0.362*lobe(l,442.0,16.0,26.7)-0.065*lobe(l,501.1,20.4,26.2),
            0.821*lobe(l,568.8,46.9,40.5)+0.286*lobe(l,530.9,16.3,31.1),
            1.217*lobe(l,437.0,11.8,36.0)+0.681*lobe(l,459.0,26.0,13.8)};
}
// Pure water absorption, 1/m (Pope & Fry 1997 to 700 nm, Kou et al. 1993 beyond).
inline double water(double l) {
    static constexpr double w[16]={350,400,450,500,550,600,650,700,750,800,850,900,950,1000,1050,1100};
    static constexpr double a[16]={0.012,0.0066,0.0092,0.0257,0.0565,0.2224,0.34,0.65,2.47,2.07,4.3,6.8,39,36,15,20};
    if (l<=w[0]) return a[0];
    for (int i=0;i<15;++i) if (l<=w[i+1]) return a[i]+(a[i+1]-a[i])*(l-w[i])/(w[i+1]-w[i]);
    return a[15];
}
// The star's 200-240 nm photons per unit of bolometric flux, relative to the Sun's.
inline double ultraviolet(double T) {
    auto f=[](double t) { double s=0; for (int l=200;l<=240;++l) s+=planck(l,t,true); return s/(t*t*t*t); };
    static const double sun=f(solarK);
    return f(T)/sun;
}
// Ozone column (Dobson units): 300 at Earth's oxygen around the Sun. Weakly
// dependent on oxygen (Segura et al. 2003: about half at 1 % of today's O2);
// thicker around stars with more ozone-making ultraviolet (their F2V planet),
// as the square root, between half and three times Earth's.
inline double ozone(double oxygen,double T) {
    if (oxygen<1e-5) return 0;
    const double pal=std::min(oxygen/0.21,10.0);
    return 300*pow(pal,0.15)*std::clamp(std::sqrt(ultraviolet(T)),0.5,3.0);
}
inline double smooth(const std::array<double,kN>& v,int i) {
    double s=0; int n=0;
    for (int k=i-2;k<=i+2;++k) if (k>=0 && k<kN) { s+=v[std::size_t(k)]; ++n; }
    return s/n;
}
inline I permille(double x) { return I(std::llround(std::clamp(x,0.0,1.0)*1000)); }
inline std::array<I,3> rgb(const std::array<double,kN>& R) {
    double xyz[3]={0,0,0}, w[3]={0,0,0};
    for (int i=0;i<kN;++i) {
        const double l=nm(i);
        if (l>780) break;
        const double d=planck(l,6504,false);
        const auto c=cie(l);
        for (int k=0;k<3;++k) { xyz[k]+=R[std::size_t(i)]*d*c[std::size_t(k)]; w[k]+=d*c[std::size_t(k)]; }
    }
    static constexpr double M[3][3]={{3.2406,-1.5372,-0.4986},{-0.9689,1.8758,0.0415},{0.0557,-0.2040,1.0570}};
    std::array<I,3> out{};
    for (int r=0;r<3;++r) {
        double a=0, b=0;
        for (int k=0;k<3;++k) { a+=M[r][k]*xyz[k]; b+=M[r][k]*w[k]; }
        out[std::size_t(r)]=I(std::llround(std::clamp(a/b,0.0,1.0)*1000));
    }
    return out;
}

struct Spectrum { std::array<double,kN> photons{}, energy{}; double du=0, vapourCm=0; };
inline Spectrum surface(const Light& in) {
    Spectrum s;
    const double column=std::clamp(in.pressurePa,0.0,2e7)/101325/std::clamp(in.gravityG,0.05,10.0);
    s.du=ozone(in.oxygen,in.starK);
    // Precipitable water: ~2 cm on Earth, +6.4 % per K, less on dry worlds; none without air.
    s.vapourCm=column>0.002 ? std::min(2.0*std::sqrt(std::clamp(in.ocean/0.71,0.0,1.0))*exp(0.064*(std::clamp(in.temperatureC,-80.0,80.0)-15)),15.0) : 0;
    const double am=1.5;   // mean slant path of daylight
    const double o2col=std::sqrt(std::max(in.oxygen/0.21*column,0.0));
    const double wv=std::sqrt(s.vapourCm);
    for (int i=0;i<kN;++i) {
        const double l=nm(i);
        const double rayleigh=0.0088*pow(l/1000,-4.05)*column;
        // Ozone: Chappuis band, and the Huggins tail of the Hartley band below 350 nm.
        const double sigma=5.2e-21*lobe(l,603,58,58)+1e-19*exp(-(l-310)/9.0);
        double tau=s.du*2.687e16*sigma;
        static constexpr double bands[4][3]={{725,12,0.25},{820,12,0.2},{940,22,0.9},{1135,30,1.6}};
        for (const auto& b:bands) tau+=b[2]*wv*lobe(l,b[0],b[1],b[1]);
        tau+=1.5*o2col*lobe(l,762,5,5);
        double t=exp(-am*tau)/(1+0.75*rayleigh);
        if (in.depthM>0) t*=exp(-water(l)*in.depthM*1.2);
        s.photons[std::size_t(i)]=planck(l,in.starK,true)*t;
        s.energy[std::size_t(i)]=planck(l,in.starK,false)*t;
    }
    return s;
}
// Photons in 400 nm .. edge per unit of the star's bolometric output (Planck shape).
inline double usable(const Spectrum& s,double T,double edge) {
    double n=0;
    for (int i=0;i<kN;++i) if (nm(i)>=400 && nm(i)<=edge) n+=s.photons[std::size_t(i)];
    return n/(T*T*T*T);
}

inline Result compute(const Light& in) {
    Result r;
    const double edge=std::clamp(in.edgeNm,600.0,1100.0);
    const auto s=surface(in);
    r.ozoneDu=I(std::llround(s.du));
    r.vapourMm=I(std::llround(s.vapourCm*10));
    auto inWindow=[&](int i) { return nm(i)>=400 && nm(i)<=edge; };
    // The antenna sits where a band of its shape catches most usable photons
    // (a matched filter: the peak of the flux, robust to narrow gas lines).
    int peak=-1; double top=0, best=0;
    for (int i=0;i<kN;++i) if (inWindow(i)) top=std::max(top,smooth(s.photons,i));
    for (int i=0;i<kN;++i) if (inWindow(i) && nm(i)<=edge-10) {
        double v=0;
        for (int j=0;j<kN;++j) if (inWindow(j)) v+=s.photons[std::size_t(j)]*lobe(nm(j),nm(i),35,14);
        if (v>best) { best=v; peak=i; }
    }
    if (peak<0 || top<=0) {
        // No light: bare reflectance (only reached by an empty spectrum).
        r.leaf=r.autumn=r.chill={100,100,100};
        return r;
    }
    double lp=std::min(nm(peak),edge-10);
    // The window: where the smoothed flux is at least 35 % of its peak.
    double longest=400, shortest=edge;
    for (int i=0;i<kN;++i) if (inWindow(i) && smooth(s.photons,i)>=0.35*top) { longest=std::max(longest,nm(i)); shortest=std::min(shortest,nm(i)); }
    const double lc=std::min(longest,edge)-50, la=shortest+10;
    // Screening pigment: the energy-flux peak short of the antenna.
    int screen=-1; double etop=0;
    for (int i=0;i<kN;++i) if (inWindow(i) && nm(i)<=std::max(lp-120,420.0)) { const double v=smooth(s.energy,i); if (v>etop) { etop=v; screen=i; } }
    const double le=screen>=0 ? nm(screen) : 420;
    // Usable photons against Earth's leaf (or kelp at the same depth) under the Sun.
    Light earth;
    earth.depthM=in.depthM;
    static std::map<double,double> earthUsable;
    static std::mutex lock;
    double ref;
    {
        std::lock_guard<std::mutex> g(lock);
        auto it=earthUsable.find(in.depthM);
        if (it==earthUsable.end()) it=earthUsable.emplace(in.depthM,usable(surface(earth),solarK,750)).first;
        ref=it->second;
    }
    const double u=usable(s,in.starK,edge)/ref;
    r.usablePermille=I(std::llround(std::clamp(u,0.0,50.0)*1000));
    const double broad=0.12*pow(std::min(1/std::max(u,0.05),3.0),3);
    r.broadPermille=I(std::llround(broad*1000));
    const double dens=std::min(pow(std::max(in.flux,0.05),-0.25),1.6);
    const double guard=std::clamp(in.guard,0.0,1.0), kept=1-0.72*guard;
    std::array<double,kN> base{}, R{}, A{}, C{};
    double absorb=0; int nAbs=0;
    for (int i=0;i<kN;++i) {
        const double l=nm(i);
        // Visible light scatters out of a leaf ~11 %; past the red edge the mesophyll reflects ~half.
        base[std::size_t(i)]=0.11+0.40/(1+exp(-(l-(lc+20))/12));
        const double acc=0.5*lobe(l,la,15,45);
        double a=lobe(l,lp,35,14)+0.3*lobe(l,lp*0.91,12,12)+0.8*lobe(l,lc,14,10)+acc;
        if (lp*0.635>=370) a+=0.9*lobe(l,lp*0.635,18,18);                         // Soret-like band
        if (lc*0.635>=370 && std::fabs(lc-lp)>15) a+=0.6*lobe(l,lc*0.635,18,18);
        if (inWindow(i)) a+=broad*s.photons[std::size_t(i)]/top;
        const double absorbed=1-exp(-2.6*dens*(guard>0 ? (a-acc)*kept+acc+0.8*guard*lobe(l,le,35,35) : a));
        // A leaf with less antenna scatters more of what is left.
        R[std::size_t(i)]=(1-absorbed)*(base[std::size_t(i)]+0.10*guard);
        // Senescent leaves scatter more (~35 % in the visible once the antenna is gone).
        const double old=0.35+0.15/(1+exp(-(l-(lc+20))/12));
        A[std::size_t(i)]=exp(-2.6*dens*acc)*old;
        C[std::size_t(i)]=exp(-2.6*dens*(acc+2.0*lobe(l,le,35,35)))*old;
        if (l>=400 && l<=700) { absorb+=absorbed; ++nAbs; }
    }
    r.peakNm=I(std::llround(lp)); r.coreNm=I(std::llround(lc)); r.accessoryNm=I(std::llround(la));
    r.screenNm=I(std::llround(le)); r.redEdgeNm=I(std::llround(lc+20));
    r.absorbPermille=permille(absorb/std::max(nAbs,1));
    r.leaf=rgb(R); r.autumn=rgb(A); r.chill=rgb(C);
    for (int k=0;k<16;++k) {
        const int i=std::min((400+50*k-kLo)/kStep,kN-1);
        r.reflectance[std::size_t(k)]=permille(R[std::size_t(i)]);
    }
    return r;
}

// The same light gives the same pigments: plans ask for them per layer and biome.
inline Result of(const Light& in) {
    using Key=std::tuple<double,double,double,double,double,double,double,double,double,double>;
    static std::map<Key,Result> cache;
    static std::mutex lock;
    const Key k{in.starK,in.pressurePa,in.gravityG,in.oxygen,in.temperatureC,in.ocean,in.flux,in.edgeNm,in.depthM,in.guard};
    {
        std::lock_guard<std::mutex> g(lock);
        if (auto it=cache.find(k); it!=cache.end()) return it->second;
    }
    const auto r=compute(in);
    std::lock_guard<std::mutex> g(lock);
    if (cache.size()>4096) cache.clear();
    cache.emplace(k,r);
    return r;
}

// Star temperature from the models' red share (500 = the Sun): the inverse of
// exoplanet::detail::redShare, scaled the same way, by bisection.
inline double redShare(double T) {
    double red=0, all=0;
    for (int l=380;l<=780;++l) { const double e=planck(l,T,false); all+=e; if (l>=565) red+=e; }
    return red/all;
}
inline double starKelvin(I redPermille) {
    static const double sun=redShare(solarK);
    const double want=std::clamp(double(redPermille),1.0,999.0)/1000*2*sun;
    double lo=1500, hi=60000;
    if (redShare(hi)>=want) return hi;
    if (redShare(lo)<=want) return lo;
    for (int k=0;k<40;++k) { const double mid=0.5*(lo+hi); if (redShare(mid)>want) lo=mid; else hi=mid; }
    return std::round(0.5*(lo+hi));
}
} // namespace detail

// Plain words for a linear-RGB colour (thousandths): lightness, then hue.
inline std::string words(const std::array<I,3>& c) {
    const double r=double(c[0])/1000, g=double(c[1])/1000, b=double(c[2])/1000;
    const double mx=std::max({r,g,b}), mn=std::min({r,g,b});
    const double y=0.2126*r+0.7152*g+0.0722*b;
    std::string light=y<0.012 ? "near-black " : y<0.04 ? "dark " : y>0.25 ? "pale " : "";
    if (mx<=0 || (mx-mn)/mx<0.25) return y<0.012 ? "near-black" : light+"grey";
    // Hue in degrees, on linear values (enough to name it).
    double h=0;
    if (mx==r) h=60*std::fmod((g-b)/(mx-mn)+6,6.0);
    else if (mx==g) h=60*((b-r)/(mx-mn)+2);
    else h=60*((r-g)/(mx-mn)+4);
    const char* hue=h<15 ? "red" : h<35 ? "orange-red" : h<50 ? "orange" : h<65 ? "yellow" : h<85 ? "yellow-green" :
                    h<150 ? "green" : h<190 ? "teal" : h<250 ? "blue" : h<290 ? "violet" : h<335 ? "purple" : "red";
    if (std::string(light)=="dark " && (std::string(hue)=="orange" || std::string(hue)=="orange-red" || std::string(hue)=="yellow")) return "brown";
    return light+hue;
}

// The light of a planet given by the models' integer keys (bodyplan::Environment).
inline Light light(I redPermille,I pressurePa,I gravityMg,I oxygenPermille,I temperatureC,I oceanPermille,I lightPermille,I edgeNm,double depthM=0) {
    Light l;
    l.starK=detail::starKelvin(redPermille);
    l.pressurePa=double(std::clamp<I>(pressurePa,0,20000000));
    l.gravityG=double(std::clamp<I>(gravityMg,50,10000))/1000;
    l.oxygen=double(std::clamp<I>(oxygenPermille,0,1000))/1000;
    l.temperatureC=double(std::clamp<I>(temperatureC,-80,80));
    l.ocean=double(std::clamp<I>(oceanPermille,0,1000))/1000;
    l.flux=double(std::clamp<I>(lightPermille,10,5000))/1000;
    l.edgeNm=double(std::clamp<I>(edgeNm,600,1100));
    l.depthM=depthM;
    return l;
}

using detail::compute;
using detail::of;
using detail::starKelvin;
} // namespace aiverse::genesis::pigment
