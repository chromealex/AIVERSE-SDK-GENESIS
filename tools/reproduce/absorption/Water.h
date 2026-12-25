// GPU-TWIN: exempt — optional offline reference calculation.
// Science S6. Pure liquid water, unpolarized light and a flat free surface.
// Sources, sampling and limits in docs/absorption-water.md.
#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <stdexcept>

namespace absorption::water {
struct Result {
    double transmittance; // relative to the flux just below the interface
    bool supported;
    double reflectance; // fraction reflected at the interface
};

namespace detail {
struct Point { double nm,value; };
// Real part of the index of refraction. Selected Segelstein (1981)
// data via refractiveindex.info (CC0), wavelength converted to nm.
inline constexpr Point index[]={
    {100,1.476628},{102.09395,1.493473},{103.99202,1.506677},{105.92537,1.516305},
    {107.89467,1.523589},{109.90058,1.528933},{111.94379,1.535363},{114.02498,1.543211},
    {115.87774,1.54807},{118.03206,1.553435},{119.94993,1.56087},{121.89896,1.570304},
    {123.87966,1.584638},{125.89254,1.606068},{127.93813,1.626822},{130.01696,1.633849},
    {132.12956,1.61942},{133.96767,1.586268},{136.14447,1.536403},{138.03843,1.496271},
    {139.95873,1.471129},{141.90575,1.461485},{143.87986,1.460977},{145.88143,1.469275},
    {147.91084,1.489551},{149.96848,1.521276},{152.05475,1.559942},{154.17005,1.596861},
    {155.95525,1.620422},{158.1248,1.641473},{159.9558,1.650184},{162.18101,1.652917},
    {164.05898,1.6531},{165.95869,1.647245},{167.8804,1.635062},{169.82436,1.605555},
    {172.18686,1.568183},{184.92686,1.491881},{205.11622,1.442296},{224.90546,1.415921},
    {244.90632,1.398535},{264.85001,1.386239},{285.10183,1.376902},{304.7895,1.369839},
    {325.0873,1.36399},{345.14374,1.359231},{364.75394,1.35537},{384.59178,1.352046},
    {404.5759,1.349159},{424.61956,1.346636},{444.63127,1.344418},{464.51528,1.342455},
    {485.2885,1.34062},{504.6613,1.339073},{524.80747,1.337607},{544.50267,1.336292},
    {564.93696,1.335035},{584.79009,1.333902},{605.34087,1.332813},{625.1727,1.331826},
    {645.65424,1.330877},{665.27314,1.330052},{685.48821,1.329278},{704.69308,1.328603},
};

// Bulk absorption coefficients in inverse metres, no scattering.
inline constexpr Point absorption[]={
    // Vacuum UV: 4 pi kappa / lambda from the same Segelstein data.
    {100,68233870},{102.09395,63826350},{103.99202,59566210},{105.92537,55847020},
    {107.89467,52239620},{109.90058,49203960},{111.94379,46558610},{114.02498,43954160},
    {115.87774,41495400},{118.03206,39445730},{119.94993,37670380},{121.89896,35974930},
    {123.87966,34355790},{125.89254,32136610},{127.93813,28248800},{130.01696,23120650},
    {132.12956,17782790},{133.96767,13963680},{136.14447,12302690},{138.03843,12941960},
    {139.95873,15066070},{141.90575,17060820},{143.87986,18923440},{145.88143,20749130},
    {147.91084,22438820},{149.96848,23227370},{152.05475,22908680},{154.17005,21037780},
    {155.95525,18836490},{158.1248,16069410},{159.9558,13122000},{162.18101,10471290},
    {164.05898,7961594},{165.95869,5482770},{167.8804,2992265},{169.82436,295801.3},
    // Fewell & von Trojan (2019), Table 1, 171–245 nm.
    {171,255000},{173,93000},{175,38900},{177.5,13000},{180,4600},{181,2530},
    {183,885},{185,360},{187,146.4},{188,84.3},{190,34.3},{192,12.9},
    {194.5,3.84},{196,2.68},{198,1.15},{200,.602},{205,.234},{210,.160},
    {215,.137},{220,.101},{225,.075},{230,.070},{235,.065},{240,.057},{245,.042},
    // Mason, Cone & Fry (2016), Table 2, tabulated numbers divided by 1000.
    {250,.05871},{260,.0515},{270,.04357},{280,.02230},{290,.00939},{300,.00467},
    {310,.00236},{320,.00147},{330,.00107},{340,.00085},{344,.00081},{350,.00089},
    {360,.00106},{370,.00124},{380,.00143},{390,.00170},{400,.00222},{410,.00266},
    {418,.00300},{422,.00322},{430,.00376},{440,.00522},{450,.00808},{460,.00909},
    {470,.01030},{480,.01214},{490,.01460},
    // Pope & Fry (1997), selected visible measurements.
    {500,.0204},{505,.0256},{510,.0325},{515,.0396},{520,.0409},{530,.0434},
    {540,.0474},{550,.0565},{560,.0619},{570,.0695},{575,.0772},{580,.0896},
    {585,.110},{590,.1351},{595,.1672},{600,.2224},{605,.2577},{610,.2644},
    {620,.2755},{630,.2916},{640,.3108},{650,.340},{660,.410},{670,.439},
    {680,.465},{690,.516},
    {700,.624}, // Fewell & von Trojan (2019), Table 1.
};

template<std::size_t N> inline double interpolate(const Point (&data)[N],double nm,bool logarithmic) {
    const auto* b=std::lower_bound(std::begin(data),std::end(data),nm,
                                   [](Point p,double x){ return p.nm<x; });
    if (b==std::end(data) || nm<data[0].nm) throw std::runtime_error("water: no data");
    if (nm==b->nm) return b->value;
    const auto& a=b[-1];
    const double t=(nm-a.nm)/(b->nm-a.nm);
    return logarithmic ? a.value*std::exp(t*std::log(b->value/a.value))
                       : a.value+t*(b->value-a.value);
}
} // namespace detail

// mu is the zenith cosine in air, depthM the vertical distance in water.
inline Result evaluate(double wavelengthNm,double depthM,double mu) {
    if (!(mu>0 && mu<=1 && depthM>=0 && std::isfinite(depthM)))
        throw std::invalid_argument("water: invalid angle or depth");
    if (!(wavelengthNm>=100 && wavelengthNm<=700)) {
        constexpr double missing=std::numeric_limits<double>::quiet_NaN();
        return {missing,false,missing};
    }
    const double n=detail::interpolate(detail::index,wavelengthNm,false);
    const double alpha=detail::interpolate(detail::absorption,wavelengthNm,true);
    constexpr double fourPi=12.56637061435917295;
    const std::complex<double> N(n,alpha*wavelengthNm*1e-9/fourPi);
    const auto q=std::sqrt(N*N-(1-mu*mu)); // k_z / k_vac, decaying branch
    const auto rs=(mu-q)/(mu+q), rp=(N*N*mu-q)/(N*N*mu+q);
    // Im(q)=n Im(N)/Re(q), so no subtraction of nearly equal numbers.
    return {std::exp(-alpha*depthM*n/q.real()),true,.5*(std::norm(rs)+std::norm(rp))};
}

inline void verify() {
    const auto check=[](bool valid) {
        if (!valid) throw std::runtime_error("water: interface or absorption invariant");
    };
    for (double nm : {99.99,700.01}) {
        const auto missing=evaluate(nm,1,1);
        check(!missing.supported && std::isnan(missing.reflectance) &&
              std::isnan(missing.transmittance));
    }
    for (double nm=100;nm<=700;nm+=.5) {
        const auto normal=evaluate(nm,1,1);
        for (double mu : {.001,.5,1.}) {
            const auto top=evaluate(nm,0,mu), m=evaluate(nm,1,mu), deep=evaluate(nm,10,mu);
            check(top.supported && top.transmittance==1 && top.reflectance>=0 &&
                  top.reflectance<1 && deep.reflectance==top.reflectance &&
                  deep.transmittance>=0 && deep.transmittance<=m.transmittance &&
                  m.transmittance<=normal.transmittance+1e-14 &&
                  std::abs(std::pow(m.transmittance,10)-deep.transmittance)<1e-13);
        }
    }
    check(std::abs(evaluate(344,100,1).transmittance-std::exp(-.081))<1e-14 &&
          std::abs(evaluate(200,1,1).transmittance-std::exp(-.602))<1e-14 &&
          std::abs(evaluate(600,10,1).transmittance-std::exp(-2.224))<1e-14);
    // Independent normal-incidence Fresnel check including strong UV loss.
    const double k2=.54298789*.54298789;
    check(std::abs(evaluate(100,0,1).reflectance-(.476628*.476628+k2)/
                   (2.476628*2.476628+k2))<1e-7);
    // At 550 nm the weak-loss result is indistinguishable from Snell.
    const double n=detail::interpolate(detail::index,550,false);
    check(std::abs(evaluate(550,10,.5).transmittance-
                   std::exp(-.565/std::sqrt(1-.75/(n*n))))<1e-14);
}

} // namespace absorption::water
