#pragma once
// The customs of a people: when they sleep, how they speak, in what figure they come together. Nothing here is taken from our own villages; it follows from the length
// of the day, the star, the heat and the bodies (docs/town-life.md). No renderer. Dwellers.h lives by it.
//
// Sleep. A body keeps a round of its own, longer in large bodies. Where the day is much longer they sleep several times in it, light or dark; where it is much shorter a
// part of them sleeps in each night and the rest goes on by lamplight; where the star never moves there is no common night at all and a third is always asleep; where noon
// burns they sleep at noon and live in the two twilights.
// Speech. Light under the skin, a hand on the living ground, a hum one feels, knocks, or calls (nation::Talk). It decides how far apart they stand and which way they look.
// The meeting. Once in every round all who are awake come together before they part for the night: a spiral, rings, rows that look at the star, or an open crescent.
#include "../../src/Nation.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace genesis::world {

using Speech=aiverse::genesis::nation::Talk;
enum class Figure : std::uint8_t { Spiral, Rings, Rows, Crescent };
enum class Aim : std::uint8_t { Sleep, Work, Meal, Meet, Rest, Shelter, Flee, Defend };

struct Customs {
    int rounds=1, share=1;              // sleeps in one day of the planet; share: one in so many sleeps in a night, the others wake
    bool relay=false, noon=false, night=false, both=false;      // both: from noon into the small hours; relay: a third is always asleep; noon: they sleep when the star is highest; night: they live in the dark
    Speech speech=Speech::Call; Figure figure=Figure::Rings; std::array<double,3> light{.35,.75,1};      // light: of those who speak with it
    double apart=1;                     // metres between two who speak, for a body like ours

    static double dice(std::uint64_t a, std::uint64_t b) { std::uint64_t z=a+0x9e3779b97f4a7c15ull*(b+1); z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return double((z^z>>31)>>11)*0x1p-53; }
    static Customs of(const aiverse::genesis::kindred::Traits& t, const aiverse::genesis::nation::Ways& ways, double dayHours, bool locked) {
        Customs c; const std::uint64_t s=t.seed^0xc057ull; const double own=std::clamp(24*std::pow(std::max(t.massKg,5.)/66,.16),14.,36.);
        if (locked || dayHours>400) c.relay=true; else if (dayHours>own*1.6) c.rounds=std::max(2,int(std::lround(dayHours/own))); else if (dayHours<own*.62) c.share=std::clamp(int(std::lround(own/std::max(dayHours,1.))),2,4);
        c.both=t.both(); c.night=!t.day && !c.both; c.noon=!c.relay && c.rounds==1 && c.share==1 && !c.night && t.warmC>24;
        c.speech=ways.talk;
        c.apart=c.speech==Speech::Flash ? 2.6 : c.speech==Speech::Roots ? 1.5 : c.speech==Speech::Thrum ? .72 : 1.25; using Shape=aiverse::genesis::nation::Shape; const double f=dice(s,2);      // as their towns lie, mostly
        c.figure=c.relay || ways.shape==Shape::Terraces ? (f<.6 ? Figure::Rows : Figure::Crescent) : ways.shape==Shape::Spiral ? Figure::Spiral : ways.shape==Shape::Pit || ways.shape==Shape::Web ? Figure::Rings : f<.45 ? Figure::Spiral : f<.65 ? Figure::Rings : Figure::Crescent;
        const double hue=6*dice(s,3); for (int i=0;i<3;++i) c.light[std::size_t(i)]=.12+.88*std::clamp(std::fabs(std::remainder(hue-2*i,6.))-1,0.,1.); return c;
    }
    /// What one is about. hour: 0..24 of the planet's day, 12 with the star highest; day: which day; who: the number of the person; early: hours before the others.
    Aim aim(double hour, std::int64_t day, std::uint32_t who, double early=0, bool young=false) const {
        double h=hour*rounds; h=std::fmod(h+early+(night ? 12 : both ? 18 : 0)+(relay ? 8.*(who%3) : 0)+96,24.); const bool wake=share>1 && (std::uint64_t(day+(hour>12))+who/3)%std::uint64_t(share)!=0;
        if (noon) { if (h<3.4 || (h>=10.6 && h<15.4)) return Aim::Sleep; if (h<4.6 || (h>=15.4 && h<16)) return Aim::Meal; if (h<10.6) return Aim::Work; if (h<20) return young && h>18.5 ? Aim::Rest : Aim::Work; return h<21.6 ? Aim::Meet : young ? Aim::Sleep : Aim::Rest; }
        if (share>1 && !wake && (h<9 || h>=19)) return Aim::Sleep;      // who sleeps this night sleeps long
        if (h<5.6 || h>=(young ? 20.4 : 21.6)) return wake && !young ? (h>23 || h<4 ? Aim::Work : Aim::Rest) : Aim::Sleep; if (h<6.6 || (h>=12 && h<13)) return Aim::Meal; if (h<17.4) return Aim::Work; return h<19 ? Aim::Meet : Aim::Rest;
    }
    struct Seat { double x=0, z=0, face=0, order=0; };      // metres from the middle; order: 0..1, when a wave that runs through the figure reaches it
    /// Seat i of the figure of `n`, for bodies like ours. toStar: radians from north to east.
    Seat seat(int i, int n, double toStar) const {
        constexpr double pi=3.14159265358979323846; n=std::max(n,1); const double gap=1.02; Seat o;
        switch (figure) {
        case Figure::Spiral: { const double grow=1.62/(2*pi), r0=2.9, L=i*gap, r=std::sqrt(r0*r0+2*grow*L), a=(r-r0)/grow; o={r*std::sin(a),r*std::cos(a),a+pi,double(i)/n}; break; }      // it winds out from the middle, all look inwards
        case Figure::Rings: { int k=0, left=i; double r=2.7; for (;;++k,r+=1.55) { const int m=int(2*pi*r/gap); if (left<m) { const double a=2*pi*(left+.5*(k%2))/m; o={r*std::sin(a),r*std::cos(a),a+pi,(r-2.7)/std::max(1.,std::sqrt(n*gap*1.55/pi))}; break; } left-=m; } break; }
        case Figure::Rows: { const int wide=std::clamp(int(std::sqrt(n*2.2)),4,17), k=i/wide; const double u=((i%wide)-(wide-1)*.5)*gap+(k%2 ? gap*.5 : 0), v=-2.4-k*1.4-.022*u*u, s=std::sin(toStar), c=std::cos(toStar); o={v*s+u*c,v*c-u*s,toStar,double(k)*wide/n}; break; }      // before the fire, bent a little, all look at the star
        case Figure::Crescent: { int k=0, left=i; double r=2.9; for (;;++k,r+=1.5) { const int m=int(1.25*pi*r/gap); if (left<m) { const double a=toStar+pi+((left+.5)/m-.5)*1.25*pi; o={r*std::sin(a),r*std::cos(a),a+pi,(left+.5)/m}; break; } left-=m; } break; }
        }
        return o;
    }
    static const char* name(Speech s) { static constexpr const char* n[]{"flash","roots","thrum","knock","call"}; return n[int(s)]; }
    static const char* name(Figure f) { static constexpr const char* n[]{"spiral","rings","rows","crescent"}; return n[int(f)]; }
};

} // namespace genesis::world
