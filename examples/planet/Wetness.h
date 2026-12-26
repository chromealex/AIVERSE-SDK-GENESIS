#pragma once
// How wet the scene is round the eye: one film of water (src/Wet.h) on each sort of thing, for every layer and for whoever asks. No renderer. docs/weather.md, "Роса, капли и высыхание".
//   Wetness w; w.step(body,dir,radius,{jd,hour,turns,ls},dt,now,before);    // now: the air at this moment; before(h): that of h hours ago, by the model of the planet
//   w.leaf(), w.stone(), w.roof(), w.hair(), w.soil()       // 0..1 of it under water; w.rime(): white frost on leaves; w.film(Wetness::Leaf): millimetres
// The clock of the scene dries things: at its true pace a wet leaf takes half an hour of sun. After a leap in time or place the films are worked out from the thirty hours before.
#include "../../src/Hours.h"
#include "../../src/Wet.h"
#include "Tile.h"
#include <array>
#include <functional>

namespace genesis::planet {

class Wetness {
public:
    using Air=aiverse::genesis::wet::Air; using Film=aiverse::genesis::wet::Film; using Before=std::function<Air(double)>; enum Kind { Leaf, Roof, Stone, Hair, Soil, kKinds };
    /// hour: of the place; turns: hours of it in one of ours; ls: longitude of the star. A hand on the sun or on the season moves these two and leaves jd alone.
    struct Moment { double jd=0, hour=12, turns=1, ls=0; };
    /// True: what is seen has changed since the last time it was true.
    bool step(int body, Vec dir, double radiusM, const Moment& at, double dt, const Air& now, const Before& before) {
        namespace w=aiverse::genesis::wet; double hours=(at.jd-was_.jd)*24; const double drawn=std::fabs(std::remainder(at.hour-was_.hour-moved_-hours*at.turns,24.));      // by a hand on the sun
        moved_+=hours*at.turns;
        if (body!=body_ || hours<-1e-6 || hours>1.5 || drawn>.75 || std::fabs(std::remainder(at.ls-was_.ls,360.))>5 || planet::length(dir-at_)*radiusM>2e4) {
            films_={}; rains_=0; if (before) for (double ago=30;ago>0;ago-=.5) all(before(ago),.5);
            if (now.rainMmh>.05) { for (int k=0;k<kKinds;++k) films_[std::size_t(k)].water=thing(k).holdsMm; rains_=1; }      // who comes in the middle of a rain finds all wet
            hours=0; moved_=0; was_=at; body_=body; at_=dir;
        }
        was_.jd=at.jd; all(now,std::max(hours,std::min(dt,1.)/3600)); if (now.rainMmh>0) rains_=1; else if (films_[Leaf].water<=0) rains_=0;
        const std::array<double,7> is{leaf(),roof(),stone(),hair(),soil(),rime(),frost()}; double off=0; bool ends=false; for (std::size_t k=0;k<is.size();++k) { off=std::max(off,std::fabs(is[k]-told_[k])); ends|=(is[k]>0)!=(told_[k]>0); }
        if (off<.006 && !ends) return false;
        told_=is; return true;
    }
    void clear() { *this={}; }
    const Film& film(Kind k) const { return films_[k]; }
    double leaf() const { return aiverse::genesis::wet::covers(films_[Leaf].water); }
    double roof() const { return aiverse::genesis::wet::covers(films_[Roof].water); }
    double stone() const { return aiverse::genesis::wet::covers(films_[Stone].water); }
    double hair() const { return aiverse::genesis::wet::covers(films_[Hair].water*.4); }
    double soil() const { return aiverse::genesis::wet::covers(films_[Soil].water*.25); }      // pores drink the first of it
    double rime() const { return aiverse::genesis::wet::covers(films_[Leaf].rime*.5); }
    double frost() const { return aiverse::genesis::wet::covers(films_[Roof].rime*.5); }
    /// Millimetres from drop to drop on a leaf: dew has many small ones, rain leaves few and large.
    double apart() const { return 1.1+1.7*rains_; }
    /// The air of an hour ago or of now by a day of the model. hour: of the place, 12 when the star stands highest; up: sine of the height of the star; cover: of the sky; stray: how much damper this day is than the mean one, a factor.
    static Air of(const aiverse::genesis::hours::Day& d, const aiverse::genesis::daily::Place& p, double hour, double up, double cover, double stray=1) {
        namespace h=aiverse::genesis::hours; const auto n=d.at(hour); Air a; a.airC=n.airC; a.dewC=d.vapourPa>0 ? std::min(h::dewOf(d.vapourPa*stray),n.airC) : -200; a.windMps=n.windMps; a.cover=cover; a.sunWm2=light(p.flux,p.airPa,cover,up);
        a.groundC=p.meanC; a.airPa=p.airPa; a.molar=p.molar; return a;
    }
    static double light(double flux, double airPa, double cover, double up) { return up<=0 ? 0 : 1361*flux*(1-.7*cover)*std::exp(-.2*std::sqrt(airPa/1e5)/std::max(up,.08))*up; }
private:
    static const aiverse::genesis::wet::Thing& thing(int k) { namespace w=aiverse::genesis::wet; static constexpr w::Thing all[]={w::kLeaf,w::kRoof,w::kStone,w::kHair,w::kSoil}; return all[k]; }
    void all(const Air& a, double hours) { for (int k=0;k<kKinds;++k) { auto& f=films_[std::size_t(k)]; if (a.rainMmh<=0 && f.water<=0 && f.rime<=0 && a.dewC<a.airC-9 && a.fogG<=0) continue; aiverse::genesis::wet::step(f,thing(k),a,hours); } }
    std::array<Film,kKinds> films_{}; std::array<double,7> told_{}; Moment was_; double moved_=0, rains_=0;      // was_.hour, was_.ls: when the films were worked out anew; moved_: hours that have gone by since
    int body_=-1; Vec at_{0,1,0};
};

} // namespace genesis::planet
