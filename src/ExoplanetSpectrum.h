#pragma once
// The transit spectrum of a rocky planet: how large it looks at each wavelength
// while it crosses its star, because its air is opaque where gases absorb
// (docs/spectrum.md).
//
//   geometry    straight rays through spherical layers in hydrostatic balance; rays
//               that the air bends past the star's edge are lost (Betremieux &
//               Kaltenegger 2014)
//   gases       H2O, CO2, O3, N2O, CO, CH4, O2: k-distributions in 166 bands,
//               0.6-5.3 um at R = 60 and to 17 um at R = 30, from HITRAN 2012 lines;
//               gases overlap at random
//   pairs       N2-N2, O2-O2, O2-N2, CO2-CO2 collisions
//   scattering  Rayleigh; a cloud deck is opaque below its top
//
// Not here: haze, the water continuum, lines broadened by CO2 instead of air,
// sulfur and chlorine gases, NO2, HNO3, star spots.
#include "DetMath.h"
#include "ExoplanetSpectrumTables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace aiverse::genesis::exoplanet::spectrum {
using dmath::exp;
using dmath::log;
using dmath::pow;
using table::bands;
using table::edgeUm;
using table::Gas;
using table::gases;
inline constexpr double pi=3.14159265358979323846;
inline constexpr double kB=1.380649e-23, amu=1.66053907e-27;

inline double middleUm(int b) { return 0.5*(edgeUm[b]+edgeUm[b+1]); }

struct Air {
    double gravity=9.81, radiusM=6.371e6;                 // at the ground
    double starRadiusM=6.957e8, orbitM=1.496e11;
    double cloudPa=0;                                     // top of an opaque cloud deck; 0: clear
    std::vector<double> pressurePa, temperatureK;         // layer centres, equal steps in ln p, bottom to top
    std::array<std::vector<double>,gases> mix;            // mole fractions; what is missing to 1 is nitrogen
};
struct Spectrum {
    std::array<double,bands> heightM{};                   // effective height of the opaque disc above the ground
    std::array<double,bands> depth{};                     // share of the star's light blocked
    double topM=0, edgeM=0;                               // heights of the uppermost layer and of the lowest ray that gets through
};

namespace detail {
struct Cell { int p, t; double wp, wt; };
inline Cell cell(double P,double T) {
    using namespace table;
    // Below 1 Pa only the Doppler width counts, so k stays; above 1 bar the slope of the last decade goes on.
    const double x=std::max(log(P)/2.302585092994046,0.0);
    const int p=std::min(int(x),pressures-2);
    const double c=std::clamp(T,110.0,340.0);
    int t=0;
    while (t<temperatures-2 && c>temperatureK[t+1]) ++t;
    return {p,t,std::min(x-p,2.0),(c-temperatureK[t])/(temperatureK[t+1]-temperatureK[t])};
}
// Cross section of one gas at quadrature point g, cm2 per molecule.
inline double cross(int row,int g,const Cell& c) {
    using namespace table;
    auto at=[&](int p,int t) { return double(k[row][(p*temperatures+t)*points+g]); };
    const double low=at(c.p,c.t)*(1-c.wt)+at(c.p,c.t+1)*c.wt, high=at(c.p+1,c.t)*(1-c.wt)+at(c.p+1,c.t+1)*c.wt;
    return exp(((low+(high-low)*c.wp)/100-25)*2.302585092994046);
}
// Rayleigh cross section of N2 (cm2; Sneep & Ubachs 2005, a fit good to 3 % beyond 0.4 um)
// and the other gases by their polarisability.
inline double rayleigh(double um) { return 4.02e-28/pow(um,4.0)*(1+0.013/(um*um)); }
inline constexpr double scatter[gases]={0.72,2.6,3,2.8,1.25,2.2,0.87};
// Refractivity at 2.687e19 per cm3 against N2's 2.95e-4.
inline constexpr double refract[gases]={0.86,1.5,1.7,1.7,1.13,1.47,0.91};
} // namespace detail

// `without`: a gas taken out of the light's way (its mass stays), to see what it adds.
inline Spectrum transit(const Air& a,int without=-1) {
    using namespace detail;
    const int n=int(a.pressurePa.size());
    Spectrum out;
    if (n<2) return out;
    std::vector<double> z(n+1),mid(n),dens(n),n2(n),bend(n);
    std::array<std::vector<double>,gases> x;
    for (auto& v : x) v.assign(n,0.0);
    const double step=log(a.pressurePa[0]/a.pressurePa[1]);
    for (int i=0;i<n;++i) {
        double all=0, mass=0, bent=0;
        for (int q=0;q<gases;++q) if (!a.mix[q].empty()) all+=x[q][i]=std::max(a.mix[q][i],0.0);
        if (all>1) { for (auto& v : x) v[i]/=all; all=1; }
        static constexpr double molar[gases]={18.015,44.01,48,44.013,28.01,16.04,32};
        for (int q=0;q<gases;++q) { mass+=x[q][i]*molar[q]; bent+=x[q][i]*refract[q]; }
        n2[i]=1-all; mass+=28.013*n2[i]; bent+=n2[i];
        const double T=a.temperatureK[i], shrink=a.radiusM/(a.radiusM+z[i]);
        const double H=kB*T/(mass*amu*a.gravity*shrink*shrink);
        z[i+1]=z[i]+H*step; mid[i]=0.5*(z[i]+z[i+1]);
        dens[i]=a.pressurePa[i]/(kB*T)*1e-6;               // molecules / cm3
        bend[i]=2.95e-4*bent*dens[i]/2.687e19*std::sqrt(2*pi*(a.radiusM+mid[i])/H);
    }
    out.topM=z[n];
    // Rays pass above `edge`: where the air bends them by less than the star's angular
    // radius, and above the cloud deck. Below it the disc is opaque.
    const double limit=a.starRadiusM/a.orbitM;
    auto below=[&](auto value,double most) {              // height where a quantity falling with height reaches `most`
        if (value(0)<=most) return 0.0;
        for (int i=1;i<n;++i) if (value(i)<=most) {
            const double w=log(value(i-1)/most)/log(value(i-1)/value(i));
            return mid[i-1]+w*(mid[i]-mid[i-1]);
        }
        return z[n];
    };
    const double edge=std::max(below([&](int i) { return bend[i]; },limit),a.cloudPa>0 ? below([&](int i) { return a.pressurePa[i]; },a.cloudPa) : 0.0);
    out.edgeM=edge;
    int floor=0;
    while (floor<n-1 && z[floor+1]<=edge) ++floor;
    // Path through layer j of the ray that touches layer i (cm, both sides).
    std::vector<double> path(std::size_t(n)*n,0.0);
    for (int i=floor;i<n;++i) {
        const double r=a.radiusM+mid[i];
        double before=0;
        for (int j=i;j<n;++j) { const double r1=a.radiusM+z[j+1], s=std::sqrt((r1-r)*(r1+r)); path[std::size_t(i)*n+j]=200*(s-before); before=s; }
    }
    std::vector<Cell> cells(n);
    for (int i=0;i<n;++i) cells[i]=cell(a.pressurePa[i],a.temperatureK[i]);
    std::vector<double> pass(n),load(n);
    for (int b=0;b<bands;++b) {
        const double um=middleUm(b), ray=rayleigh(um);
        // Smooth across the band: collisions, scattering, visible ozone.
        for (int j=floor;j<n;++j) {
            const double w=std::clamp((a.temperatureK[j]-200)/96,0.0,1.0), d=dens[j];
            auto pair=[&](int k) { return table::pairs[k][0][b]*(1-w)+table::pairs[k][1][b]*w; };
            double s=n2[j];
            for (int q=0;q<gases;++q) s+=x[q][j]*scatter[q];
            double t=ray*s*d;
            const double o2=without==table::O2 ? 0 : x[table::O2][j], co2=without==table::CO2 ? 0 : x[table::CO2][j];
            t+=d*d*(pair(table::N2_N2)*n2[j]*n2[j]+pair(table::O2_O2)*o2*o2+pair(table::O2_N2)*o2*n2[j]+pair(table::CO2_CO2)*co2*co2);
            if (without!=table::O3) t+=d*x[table::O3][j]*table::ozoneVisible[b];
            load[j]=t;
        }
        for (int i=floor;i<n;++i) { double t=0; for (int j=i;j<n;++j) t+=load[j]*path[std::size_t(i)*n+j]; pass[i]=exp(-std::min(t,700.0)); }
        for (int q=0;q<gases;++q) {
            const int row=table::first[q][b];
            if (row<0 || q==without || a.mix[q].empty()) continue;
            std::vector<double> through(n,0.0);
            for (int g=0;g<table::points;++g) {
                for (int j=floor;j<n;++j) load[j]=x[q][j]>0 ? cross(row,g,cells[j])*x[q][j]*dens[j] : 0;
                for (int i=floor;i<n;++i) {
                    double t=0;
                    for (int j=i;j<n;++j) t+=load[j]*path[std::size_t(i)*n+j];
                    through[i]+=table::gw[g]*exp(-std::min(t,700.0));
                }
            }
            for (int i=floor;i<n;++i) pass[i]*=std::min(through[i],1.0);
        }
        double area=0;                                     // of the opaque ring, / 2 pi
        for (int i=0;i<n;++i) {
            const double cut=std::clamp((edge-z[i])/(z[i+1]-z[i]),0.0,1.0);
            area+=(cut+(1-cut)*(i<floor ? 0 : 1-pass[i]))*(a.radiusM+mid[i])*(z[i+1]-z[i]);
        }
        const double r2=a.radiusM*a.radiusM+2*area;
        out.heightM[b]=std::sqrt(r2)-a.radiusM;
        out.depth[b]=r2/(a.starRadiusM*a.starRadiusM);
    }
    return out;
}
} // namespace aiverse::genesis::exoplanet::spectrum
