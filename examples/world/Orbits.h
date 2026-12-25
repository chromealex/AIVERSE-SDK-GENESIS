#pragma once
// Where the satellites, the station and the ships of an invented people are at a date. No renderer: Spaceport.h draws them, tests ask here. Everything is a function of
// the seed and of the date, so time may run at any speed and back. Metres, seconds, days; axes of space as in Space.h. docs/spaceflight.md.
#include "../../src/Rocketry.h"
#include "HamletKit.h"
#include "Space.h"
#include <functional>
#include <vector>

namespace genesis::world::orbits {
namespace flight=aiverse::genesis::rocketry;

/// How far a people has come. targets: numbers of the bodies its ships go to, moons and planets of its own system.
struct Reach { int satellites=0; bool station=false; std::vector<int> targets; };
/// Round its planet, p and q across each other in axes of space.
struct Circle { Vec p, q; double r=0, phase=0, rate=0; Vec at(double days) const { const double a=std::remainder(phase+rate*std::remainder(days*86400,2*kPi/rate),2*kPi); return (p*std::cos(a)+q*std::sin(a))*r; } Vec way(double days) const { const double a=std::remainder(phase+rate*std::remainder(days*86400,2*kPi/rate),2*kPi); return q*std::cos(a)-p*std::sin(a); } };
inline Circle circle(double mu, double r, Vec pole, double incline, double node, double phase) {
    const Vec x=normalize(cross(std::fabs(pole.z)<.9 ? Vec{0,0,1} : Vec{1,0,0},pole)), y=cross(pole,x), n=x*std::cos(node)+y*std::sin(node), m=y*std::cos(node)-x*std::sin(node); return {n,m*std::cos(incline)+pole*std::sin(incline),r,phase,std::sqrt(mu/(r*r*r))};
}
/// What the scene says of its bodies. from(a,b,jd): b seen from a. mu: m3/s2. low: radius of a low orbit about it.
struct Sky { std::function<Vec(int,int,double)> from; std::function<double(int)> mu, low; int star=-1; };

/// The satellites: most low and slanted, some over the poles, some that stand over one place where the planet turns fast enough.
inline std::vector<Circle> satellites(unsigned seed, int count, double mu, double low, double day, Vec pole) {
    std::vector<Circle> o; const auto d=[&](int i, unsigned k) { return hamlet::dice(seed*31u+unsigned(i),2000+k); }; const double stay=day>0 ? std::cbrt(mu*day*day/(4*kPi*kPi)) : 0;
    for (int i=0;i<count;++i) { const double k=d(i,0); if (k>.88 && stay>low*1.3) o.push_back(circle(mu,stay,pole,0,d(i,1)*2*kPi,d(i,2)*2*kPi)); else o.push_back(circle(mu,low*(1.01+.22*d(i,3)*d(i,3)),pole,k<.3 ? kPi*(.52+.03*d(i,4)) : (.15+.75*d(i,4)),d(i,1)*2*kPi,d(i,2)*2*kPi)); }
    return o;
}

/// A ship that goes to and fro between two low orbits, on half an ellipse each way: the cheapest one.
struct Voyage {
    enum Part { Waits, Out, There, Home }; int home=0, target=0; bool planet=false; double from=0, stay=0; flight::Trip trip; Vec pole{0,0,1};      // from: the first start, days
    /// about: the body it is told from; at: metres from it; nose: where it flies; burns: 0..1, its engine; part: of the present leg.
    struct Where { int about=0; Vec at, nose; double burns=0, share=0, speed=0; Part part=Waits; };

    Where when(const Sky& s, double jd) const {
        if (!(jd>=known_.base && jd<known_.end)) known_=round(s,jd); const auto [base,start,back,end]=known_; const double T=trip.time/86400, burn=std::min(420./86400,T*.02); const auto lit=[&](double t0) { return std::clamp((jd-t0)/(burn*.05),0.,1.)*std::clamp((t0+burn-jd)/(burn*.05),0.,1.); };
        const auto fly=[&](double t0, bool out) { auto w=leg(s,t0,jd,out); w.part=out ? Out : Home; w.share=(jd-t0)/T; w.burns=std::max(lit(t0),lit(t0+T-burn)); if (jd>t0+T-burn*6) w.nose=w.nose*-1.; return w; };      // it turns its engine forward before it brakes
        if (jd<start) return about(s,home,jd,base,{},start,leg(s,start,start,true).at,Waits); if (jd<start+T) return fly(start,true);
        if (jd<back) return about(s,target,jd,start+T,leg(s,start,start+T,true).at,back,leg(s,back,back,false).at,There); if (jd<back+T) return fly(back,false); return about(s,home,jd,back+T,leg(s,back,back+T,false).at,end,{},Waits);
    }
    /// When the ship comes into the low orbit of its target and when it leaves it, on the round of this date.
    struct Visit { double comes, leaves; }; Visit visit(const Sky& s, double jd) const { const auto r=round(s,jd); return {r.start+trip.time/86400,r.back}; }
    /// Upright of the plane of the ways and of both low orbits, axes of space.
    Vec upright(const Sky& s, double jd) const { return side(s,jd); }
    /// The start before or at the date, the start for home and the next start.
    struct Round { double base=0, start=0, back=0, end=0; };
    Round round(const Sky& s, double jd) const {
        const double T=trip.time/86400; if (!planet) { const double all=2*T+2*stay, n=std::floor((jd-from)/all), b=from+n*all; return {b,b+std::min(.2,stay*.3),b+T+stay+std::min(.2,stay*.3),b+all}; }
        // Between planets a start waits for the day when the other one will be where the way ends.
        const double year=2*kPi/std::sqrt(s.mu(s.star))/86400, a=year*std::pow(length(s.from(s.star,home,jd)),1.5), b=year*std::pow(length(s.from(s.star,target,jd)),1.5), again=std::fabs(a-b)<1e-6*a ? a : a*b/std::fabs(a-b);
        const auto due=[&](double t0, int x, int y) { double best=9, at=t0; const int N=180; const auto off=[&](double t) { return length(normalize(s.from(s.star,x,t))+normalize(s.from(s.star,y,t+T))); }; for (int i=0;i<N;++i) { const double t=t0+again*i/N, e=off(t); if (e<best-1e-9) { best=e; at=t; } } const double w=again/N; double lo=at-w, hi=at+w; for (int i=0;i<30;++i) { const double c=lo+(hi-lo)*.382, e=lo+(hi-lo)*.618; if (off(c)<off(e)) hi=e; else lo=c; } return (lo+hi)/2; };
        const double both=std::ceil((2*T+stay+2*again)/again+1e-9)*again, n=std::floor((jd-from)/both), base=from+n*both, start=due(base,home,target), back=due(start+T+stay,target,home); return {base,start,back,base+both};
    }
private:
    mutable Round known_;
    /// Round a body between two moments. Where it is at both is given by the ways that end and begin there (zero: a fixed place), so it goes round a trifle faster or slower.
    Where about(const Sky& s, int body, double jd, double t0, Vec a0, double t1, Vec a1, Part part) const {
        const double r=s.low(body)*1.02, mu=s.mu(body), w=std::sqrt(mu/(r*r*r)), span=(t1-t0)*86400; const Vec n=side(s,part==There ? (t0+t1)/2 : t0), x=normalize(cross(std::fabs(n.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},n)), y=cross(n,x); const auto turn=[&](Vec v) { return length(v)>0 ? std::atan2(dot(v,y),dot(v,x)) : 0; };
        const double from_=turn(a0), rest=turn(a1)-from_, all=rest+2*kPi*std::round((w*span-rest)/(2*kPi)), a=from_+all*std::clamp((jd-t0)*86400/std::max(span,1.),0.,1.); Where o; o.about=body; o.at=(x*std::cos(a)+y*std::sin(a))*r; o.nose=y*std::cos(a)-x*std::sin(a); o.speed=w*r; o.part=part; return o;
    }
    Vec side(const Sky& s, double t) const { const int mid=planet ? s.star : home; const int one=planet ? home : target; const Vec a=s.from(mid,one,t), b=s.from(mid,one,t+.01); const Vec n=cross(a,b); return length(n)>0 ? normalize(n) : pole; }
    /// out: from the near end of the ellipse to the far one (or in, to a planet nearer to the star).
    Where leg(const Sky& s, double t0, double jd, bool out) const {
        const double T=trip.time/86400, t1=t0+T; const int mid=planet ? s.star : home, a=out ? home : target, b=out ? target : home; const Vec n=side(s,t0);
        // Both ends, seen from what the way goes round: a low orbit on the side the ellipse touches.
        const auto end=[&](int body, double t) { return body==mid ? Vec{} : s.from(mid,body,t); }; const Vec A=end(a,t0), B=end(b,t1), dir=normalize(b==mid ? A*-1. : B), flat=normalize(dir-n*dot(dir,n)); const double ra=a==mid ? s.low(a)*1.02 : length(A)+(planet ? 0 : -s.low(a)*1.02), rb=b==mid ? s.low(b)*1.02 : length(B)+(planet ? 0 : -s.low(b)*1.02);
        const double big=std::max(ra,rb), least=std::min(ra,rb), half=(big+least)/2, e=(big-least)/(big+least), M=kPi*std::clamp((jd-t0)/T,0.,1.)+(ra>rb ? kPi : 0); double E=M; for (int i=0;i<30;++i) { const double q=(E-e*std::sin(E)-M)/(1-e*std::cos(E)); E-=std::clamp(q,-.6,.6); if (std::fabs(q)<1e-13) break; }
        const double r=half*(1-e*std::cos(E)), v=2*std::atan2(std::sqrt(1+e)*std::sin(E/2),std::sqrt(1-e)*std::cos(E/2)); const Vec peri=ra>rb ? flat : flat*-1., q=cross(n,peri); Vec p=(peri*std::cos(v)+q*std::sin(v))*r; const double h=std::sqrt(s.mu(mid)/(half*(1-e*e))); const Vec way=(peri*-std::sin(v)+q*(e+std::cos(v)))*h;
        // The plane of a moon's or a planet's way is not quite that of the ellipse: what is left at the ends goes in evenly.
        const double k=std::clamp((jd-t0)/T,0.,1.), z=k*k*(3-2*k); const Vec pa=(a==mid ? flat*-ra : A-(planet ? Vec{} : normalize(A)*(s.low(a)*1.02))), pb=(b==mid ? flat*rb : B-(planet ? Vec{} : normalize(B)*(s.low(b)*1.02))); p=p+(pa-flat*-ra)*(1-z)+(pb-flat*rb)*z;
        Where o; o.nose=normalize(way); o.speed=length(way);
        // Told from the nearer of its two ends, where metres count.
        const Vec ha=a==mid ? Vec{} : s.from(mid,a,jd), hb=b==mid ? Vec{} : s.from(mid,b,jd); const bool first=planet ? k<.5 : length(p-ha)/std::cbrt(s.mu(a))<length(p-hb)/std::cbrt(s.mu(b)); o.about=first ? a : b; o.at=p-(first ? ha : hb);
        if (planet) { const double low=s.low(o.about)*1.02, g=std::max(1-length(o.at)/(low*40),0.); o.at=o.at+flat*(low*g*(o.about==a ? -1 : 1)); }      // it leaves and comes past the planet, not out of its middle
        return o;
    }
};
inline Voyage voyage(const Sky& s, int home, int target, bool planet, unsigned seed, Vec pole) {
    Voyage v; v.home=home; v.target=target; v.planet=planet; v.pole=pole; const double jd=2461400; const double a=s.low(home)*1.02, b=s.low(target)*1.02; v.trip=planet ? flight::toPlanet(s.mu(s.star),length(s.from(s.star,home,jd)),length(s.from(s.star,target,jd)),s.mu(home),a,s.mu(target),b) : flight::toMoon(s.mu(home),a,length(s.from(home,target,jd)),s.mu(target),b);
    v.stay=planet ? 30 : std::max(.5,v.trip.time/86400*.6); v.from=2451545+hamlet::dice(seed,2100+unsigned(target))*(v.trip.time/86400*2+v.stay); return v;
}
} // namespace genesis::world::orbits
