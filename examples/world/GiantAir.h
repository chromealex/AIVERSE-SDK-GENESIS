#pragma once
// The air of a giant planet as numbers: pressure, temperature and light against height. No renderer here.
// Down to the depth of `measuredTo` the profile is the one spacecraft measured (examples/solar/dive.json, with its sources);
// deeper it is a dry adiabat of hydrogen and helium. Heights count from the level of 1 bar.
#include "../planet/Tile.h"
#include "engine/data/Json.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace genesis::world {

class GiantAir {
public:
    static constexpr double kGas=8.314462;
    static constexpr int kRows=1024;
    enum Kind { Haze, Cumulus, Tower, Cirrus };
    struct Deck { std::string name; Kind kind=Haze; double low=0, high=0, tau=0, cover=1, drawn=1; double tint[3]{1,1,1}, absorb[3]{0,0,0}; bool lightning=false, measured=false; };
    struct At { double bar=0, kelvin=0; };
    struct Reading { double bar=0, kelvin=0, wind=0, light=0; int deck=-1; bool measured=false; };

    /// One planet of dive.json; sunlight: how much brighter or dimmer the Sun is there than at the Earth. All heights come out in
    /// lengths of `unit` metres: air that is hot and light stands so much higher than Jupiter's, and is drawn as Jupiter's seen by a giant.
    bool open(const aiverse::Json& d, double sunlight, double unit=1) {
        rows_.clear(); decks_.clear(); wind_.clear(); unit_=unit;
        std::vector<std::pair<double,double>> known;
        for (const auto& p:d["profile"].items()) known.push_back({p[std::size_t(0)].toDouble(),p[std::size_t(1)].toDouble()});
        mu_=d["mu"].toDouble(); g_=d["gravity"].toDouble(); measured_=d["measuredTo"].toDouble(); const double end=d["endBar"].toDouble(), he=d["helium"].toDouble();
        if (known.size()<2 || !(mu_>0) || !(g_>0) || !(end>known.back().first)) return false;
        for (const auto& w:d["wind"].items()) wind_.push_back({w[std::size_t(0)].toDouble(),w[std::size_t(1)].toDouble()});
        const int n=1400; const double l0=std::log(known.front().first), step=(std::log(end)-l0)/(n-1), last=std::log(known.back().first); double T=known.front().second;
        for (int i=0;i<n;++i) {
            const double l=l0+i*step;
            if (l<=last || !i) { std::size_t k=1; while (k+1<known.size() && std::log(known[k].first)<l) ++k; const double a=std::log(known[k-1].first), b=std::log(known[k].first), t=std::clamp((l-a)/(b-a),0.,1.); T=std::exp(std::lerp(std::log(known[k-1].second),std::log(known[k].second),t)); }
            else T*=std::exp(step/((1-he)*hydrogen(T)+he*2.5));
            rows_.push_back({0,l,T});
        }
        for (std::size_t i=1;i<rows_.size();++i) rows_[i].z=rows_[i-1].z-kGas*(rows_[i].K+rows_[i-1].K)*.5/(mu_*1e-3*g_*unit_)*step;
        const double zero=height(1); for (auto& r:rows_) r.z-=zero;
        for (const auto& q:d["layers"].items()) {
            Deck k; k.name=q["name"].str(); const auto kind=q["kind"].str(); k.kind=kind=="cumulus" ? Cumulus : kind=="tower" ? Tower : kind=="cirrus" ? Cirrus : Haze;
            k.low=height(q["baseBar"].toDouble()); k.high=height(q["topBar"].toDouble()); k.tau=q["tau"].toDouble(); k.cover=q.has("cover") ? q["cover"].toDouble() : 1;
            for (std::size_t c=0;c<3;++c) { k.tint[c]=q["tint"][c].toDouble(); k.absorb[c]=q["absorb"][c].toDouble(); }
            k.drawn=q["drawn"].toDouble(1); k.lightning=q["lightning"].boolean(); k.measured=q["basis"].str()=="measured"; decks_.push_back(k);
        }
        if (decks_.size()<2 || decks_.size()>5) return false;
        in_={}; if (d.has("inside")) { const auto& q=d["inside"]; for (const auto& r:q["rows"].items()) in_.rows.push_back({r[std::size_t(0)].toDouble(),r[std::size_t(1)].toDouble(),r[std::size_t(2)].toDouble()}); for (const auto& l:q["layers"].items()) in_.to.push_back(l["to"].toDouble()); in_.metal=q["metal"].toDouble(); in_.core=q["core"].toDouble(); in_.ice=q["ice"].boolean(); in_.windEnds=q["windEndsKm"].toDouble(3000)*1000; }
        light(d.has("methane") ? d["methane"].toDouble() : .003,sunlight); return true;
    }

    double top() const { return rows_.front().z; }
    double end() const { return rows_.back().z; }          // the last height, far below: end() < 0
    const std::vector<Deck>& decks() const { return decks_; }
    double height(double bar) const {
        const double l=std::log(bar); std::size_t k=1; while (k+1<rows_.size() && rows_[k].l<l) ++k;
        const auto &a=rows_[k-1], &b=rows_[k]; return std::lerp(a.z,b.z,std::clamp((l-a.l)/(b.l-a.l),0.,1.));
    }
    At at(double z) const {
        std::size_t a=0, b=rows_.size()-1; while (b-a>1) { const auto m=(a+b)/2; (rows_[m].z>z ? a : b)=m; }
        const auto &p=rows_[a], &q=rows_[b]; const double t=std::clamp((p.z-z)/(p.z-q.z),0.,1.); return {std::exp(std::lerp(p.l,q.l,t)),std::lerp(p.K,q.K,t)};
    }
    /// How far up the pressure falls e times at 1 bar, m: clouds are as high as this lets them.
    double scale() const { return kGas*at(0).kelvin/(mu_*1e-3*g_*unit_); }
    double wind(double bar) const {
        if (wind_.empty()) return 0; if (wind_.size()<2) return wind_[0].second;
        std::size_t k=1; while (k+1<wind_.size() && wind_[k].first<bar) ++k;
        const auto &a=wind_[k-1], &b=wind_[k]; return std::lerp(a.second,b.second,std::clamp((bar-a.first)/(b.first-a.first),0.,1.));
    }
    Reading reading(double z) const {
        const auto a=at(std::min(z,top())); Reading r{a.bar,a.kelvin,wind(a.bar),read(0,z)[1],-1,a.bar<=measured_};
        for (std::size_t i=0;i<decks_.size();++i) if (z<=decks_[i].high && z>=decks_[i].low) { r.deck=int(i); break; }
        return r;
    }
    /// From where the profile ends down to the middle: published models of the structure, no spacecraft has been there. R: metres (in lengths of unit) from the centre to 1 bar.
    struct Inside { std::vector<std::array<double,3>> rows; std::vector<double> to; double metal=0, core=0, windEnds=3e6; bool ice=false; };
    const Inside& inside() const { return in_; }
    double floor(double R) const { return in_.rows.empty() ? end() : -R*.96; }
    Reading reading(double z, double R) const {
        if (z>=end() || in_.rows.empty()) return reading(z);
        const double r=std::max(1+z/R,0.); std::array<double,3> a{1+end()/R,std::exp(rows_.back().l),rows_.back().K}, b=a; for (const auto& q:in_.rows) if (q[0]<a[0]) { b=q; if (b[0]<=r) break; a=q; }
        const double t=a[0]>b[0] ? std::clamp((a[0]-r)/(a[0]-b[0]),0.,1.) : 1.; Reading o{std::exp(std::lerp(std::log(a[1]),std::log(b[1]),t)),std::exp(std::lerp(std::log(a[2]),std::log(b[2]),t)),0,0,-1,false};
        o.wind=wind(o.bar)*(1-smooth(.5,1,-z*unit_/in_.windEnds)); for (std::size_t i=0;i<in_.to.size() && o.deck<0;++i) if (r>=in_.to[i]) o.deck=int(decks_.size()+i);
        return o;
    }
    /// Three rows of kRows points from the top down, RGBA. 0: light that comes down and optical depth above; 1: light that comes up and
    /// what clear gas scatters a metre; 2: the glow of hot gas and what haze scatters a metre. Unit: a white cloud in full sun here.
    const std::vector<float>& table() const { return table_; }
    std::array<double,4> read(int row, double z) const {
        const double x=std::clamp((top()-z)/(top()-end()),0.,1.)*(kRows-1); const int i=std::min(kRows-2,int(x)); const double f=x-i; std::array<double,4> o{};
        for (int c=0;c<4;++c) { const auto at=std::size_t((row*kRows+i)*4+c); o[std::size_t(c)]=std::lerp(double(table_[at]),double(table_[at+4]),f); }
        return o;
    }

private:
    struct Row { double z, l, K; };                         // height, logarithm of the pressure in bars, temperature
    Inside in_; std::vector<Row> rows_; std::vector<Deck> decks_; std::vector<std::pair<double,double>> wind_; std::vector<float> table_;
    double mu_=2.2, g_=10, measured_=1, unit_=1;

    static double smooth(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    // Heat capacity of hydrogen over R.
    static double hydrogen(double T) {
        static constexpr double h[][2]={{60,2.7},{100,2.9},{150,3.1},{200,3.3},{300,3.47},{500,3.52},{800,3.55},{1000,3.63},{1500,3.85},{2000,4.1},{3000,4.5}};
        std::size_t k=1; while (k<10 && h[k][0]<T) ++k; return std::lerp(h[k-1][1],h[k][1],std::clamp((T-h[k-1][0])/(h[k][0]-h[k-1][0]),0.,1.));
    }
    static double shine(double T, int c, double sunlight) {
        constexpr double wave[3]={610e-9,550e-9,465e-9}; const double l=wave[c], k=1.19104e-16/std::pow(l,5);
        return k/(std::exp(.0143878/(l*T))-1)/(k/(std::exp(.0143878/(l*5772))-1)*2.1646e-5*sunlight);
    }
    // Two streams per colour: clouds and haze scatter, hydrogen scatters (Rayleigh), methane and coloured haze absorb.
    // Deep gas shines by itself as a black body.
    void light(double methane, double sunlight) {
        table_.assign(std::size_t(kRows)*3*4,0.f); const double dz=(top()-end())/(kRows-1), column=1e5/(mu_*1.66054e-27*g_); double F[3]{}, tau=0, soft=0;      // haze is drawn clearer than it is, by `drawn`, else no cloud under it would be seen; the light and its number keep the true one. Of the clouds a part counts: the rest is their own shadow, which is marched
        constexpr double ray[3]={6.1e-32,9.4e-32,18.7e-32}, ch4[3]={11,1.2,.1}, pairs[3]={.007,.010,.016};
        for (int i=0;i<kRows;++i) {
            const double z=top()-i*dz; const At a=at(z); const double H=kGas*a.kelvin/(mu_*1e-3*g_*unit_); double s=0, haze=0, seen=0, own[3]{};
            for (const auto& l:decks_) {
                const double u=(z-l.low)/(l.high-l.low); if (u<0 || u>1) continue;
                const double f=l.kind==Haze ? l.tau/(l.high-l.low)*1.62*smooth(0,.15,u)*std::pow(1-u,.55) : l.tau*l.cover/(l.high-l.low);
                s+=f; seen+=f*(l.kind==Haze ? l.drawn : .3); if (l.kind==Haze) haze+=f*l.drawn; for (int c=0;c<3;++c) own[c]+=f*l.absorb[c];
            }
            const double green=ray[1]*column*a.bar/H; tau+=(seen+green)*dz; soft+=(s*.2+green)*dz;
            const auto put=[&](int row, int c, double v) { table_[std::size_t((row*kRows+i)*4+c)]=float(v); };
            for (int c=0;c<3;++c) {
                const double ab=own[c]+(ch4[c]*methane+pairs[c])*a.bar/H, sc=s*.2+ray[c]*column*a.bar/H; F[c]+=std::sqrt(3*ab*(ab+sc))*dz;
                const double down=std::exp(-F[c])/(1+.62*soft); put(0,c,down); put(1,c,down*.72*(1-std::exp(-(top()-z)/6e4))); put(2,c,shine(a.kelvin,c,sunlight));
            }
            put(0,3,tau); put(1,3,green+1e-9); put(2,3,haze);
        }
    }
};

} // namespace genesis::world
