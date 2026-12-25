#pragma once
// A glacier that fills a valley and breaks over a step in its bed (an icefall): a Surface over the ground of a cold planet. Ice bends slowly
// and tears when it is pulled faster than that: cracks open across the flow where the bed steepens, a second set along it cuts the ribs
// into towers (seracs), and below the step, where the ice is pressed together again, the cracks close to waves. The model is a drawing after
// the outlet glaciers of Norway, its sizes are chosen: nothing here is computed from the flow. No renderer here.
//
// "icefall": [latitude, longitude, heading, metres of the fall] among the numbers of a planet: where the ice ends, which way the valley climbs.
#include "Noise.h"
#include "Tile.h"
#include <algorithm>
#include <memory>
#include <utility>

namespace genesis::planet {

class Icefall final : public Surface {
public:
    static constexpr double kFront=120, kFoot=900, kHead=2900, kEnd=16000, kWide=1500;      // metres up the valley from the snout: end of its bulge, foot and head of the fall, end of the ice; half its width
    Icefall(std::unique_ptr<Surface> land, double lat, double lon, double heading, double tall, std::uint32_t seed) : land_(std::move(land)), R_(land_->radius()), tall_(tall), seed_(seed), at_(direction(lat,lon)) {
        const Vec east=normalize(cross({0,1,0},at_)), north=cross(at_,east); const double a=heading*kPi/180;
        up_=north*std::cos(a)+east*std::sin(a); side_=cross(up_,at_);
        floor_=1e18; for (int i=-4;i<=4;++i) floor_=std::min(floor_,land_->height(place(0,i*60.),30));
    }
    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double sea() const override { return land_->sea(); }
    /// The place x metres up the valley and y to its side.
    Vec place(double x, double y) const { return normalize(at_+up_*(x/R_)+side_*(y/R_)); }
    double floor() const { return floor_; }
    double height(Vec d, double step) const override { const double h=land_->height(d,step); double x, y; return near(d,x,y) ? meet(h,ice(d,x,y,step).top,step).first : h; }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        land_->heights(d,step,h); double x, y; for (std::size_t i=0;i<8;++i) if (near(d[i],x,y)) h[i]=meet(h[i],ice(d[i],x,y,step).top,step).first;
    }
    void fill(const Tile& t, int n, double* height, Cover* cover) const override {
        land_->fill(t,n,height,cover);
        const int w=n+3; const double step=t.side(R_)/n; double x, y;
        const Vec mid=t.at(.5,.5); if (length(mid-at_)*R_>kEnd+2*kWide+t.side(R_)) return;
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
            const Vec d=t.at(double(i-1)/n,double(j-1)/n); if (!near(d,x,y)) continue;
            const Ice s=ice(d,x,y,step); double& h=height[j*w+i]; const auto [top,share]=meet(h,s.top,step); if (share<=0) continue;
            const double own=ease((share-.35)/.65); h=top;      // the drift in the corner is snow, as the ground is
            static constexpr double firn[3]={.80,.85,.90}, clear[3]={.09,.33,.50};
            Cover& c=cover[j*w+i];
            for (int e=0;e<3;++e) { const double was=c.color[e]/255., all=firn[e]+(clear[e]-firn[e])*s.blue; c.color[e]=byte(std::sqrt(was*was+(all-was*was)*own)); }
            const auto to=[&](std::uint8_t& a, double b) { a=byte(a/255.+(b-a/255.)*own); };
            const double lies=(1-s.blue)*(1-.48*s.torn); to(c.snow,lies); to(c.ice,1-lies); to(c.rock,0); to(c.sand,0); to(c.soil,0); if (own>.5) c.clear=255;      // under deep snow the shader takes a wall for rock: torn ice says it is ice
        }
    }

private:
    struct Ice { double top, blue, torn; };
    std::unique_ptr<Surface> land_; double R_, tall_; std::uint32_t seed_; Vec at_, up_, side_; double floor_=0;

    /// Snow has drifted into the corner between ground and ice: the height there, and how much of it is ice. The corner is never finer than the grid, a sharp one comes out as a row of teeth.
    static std::pair<double,double> meet(double land, double ice, double step) { const double k=std::max(5.,step*4), t=std::clamp(.5+.5*(ice-land)/k,0.,1.); return {land+(ice-land)*t+k*t*(1-t),t}; }
    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }
    static std::uint8_t byte(double v) { return std::uint8_t(std::lround(std::clamp(v,0.,1.)*255)); }
    static std::uint32_t dice(std::int64_t a, std::int64_t b, std::uint32_t s) { std::uint64_t v=std::uint64_t(a)*0x9E3779B97F4A7C15ull^std::uint64_t(b)*0xC2B2AE3D27D4EB4Full^s; v^=v>>29; v*=0xBF58476D1CE4E5B9ull; v^=v>>32; return std::uint32_t(v); }
    static double chance(std::int64_t a, std::int64_t b, std::uint32_t s) { return dice(a,b,s)/4294967296.; }
    static double wave(double x, double y, double size, std::uint32_t s) {      // -1..1
        x/=size; y/=size; const double i=std::floor(x), j=std::floor(y), u=ease(x-i), v=ease(y-j); const auto a=std::int64_t(i), b=std::int64_t(j);
        const auto c=[&](int p, int q) { return chance(a+p,b+q,s)*2-1; };
        return (c(0,0)*(1-u)+c(1,0)*u)*(1-v)+(c(0,1)*(1-u)+c(1,1)*u)*v;
    }
    /// The same without the squares of its lattice: three turned ones over each other.
    static double cloud(double x, double y, double size, std::uint32_t s) { return .55*wave(x*.80+y*.60,y*.80-x*.60,size,s)+.38*wave(x*.28-y*.96,y*.28+x*.96,size*.57,s+31)+.22*wave(x*.94-y*.34,y*.94+x*.34,size*.29,s+57); }
    bool near(Vec d, double& x, double& y) const {
        if (dot(d,at_)<.9) return false;
        x=dot(d,up_)*R_; y=dot(d,side_)*R_; return x>-400 && x<kEnd && std::fabs(y)<kWide*1.4;
    }
    /// Level of the ice over the floor at its end, without cracks.
    double level(double x) const {
        const double snout=x<=0 ? -40+x*.8 : 75*std::sqrt(std::min(x/kFront,1.))-40*(1-ease(x/40)), climb=std::max(x-kFront,0.)*.045;
        return snout+climb+tall_*ease((x-kFoot)/(kHead-kFoot));
    }
    /// One set of cracks `apart` metres from each other, `wide` at the lip: how deep the ice is cut here, 0..1, and which rib it is.
    static double crack(double u, double apart, double wide, double step, std::uint32_t s, std::int64_t& rib) {
        const double i=std::floor(u/apart); double best=0; rib=std::int64_t(i);
        for (int k=0;k<2;++k) {
            const auto n=std::int64_t(i)+k; const double lip=n*apart+(chance(n,1,s)-.5)*apart*.5, w=wide*(.35+1.3*chance(n,2,s));
            if (u<lip && k==0) --rib; if (w>.05) { const double t=std::min(std::fabs(u-lip)/(w*.72),1.); best=std::max(best,(1-t*t)*(1-t*t)*ease((w*1.44/step-.8)/1.4)); }      // the lip is rounded: a height field has no upright walls; one narrower than the grid would come out as a row of dots
        }
        return best;
    }
    Ice ice(Vec, double x, double y, double step) const {
        x+=95*cloud(y,x*.4,620,seed_+15)+26*cloud(y,x,140,seed_+16)-y*y*.00012;       // the snout is an arc of lobes
        const double bend=140*cloud(x,y,900,seed_+1), bow=-y*y*.00022;      // the middle runs ahead of the sides: cracks bow down the valley
        const double fall=ease((x-kFoot+150)/500)*ease((kHead+350-x)/700), press=ease((x-300)/500)*ease((kFoot+500-x)/500);
        double top=floor_+level(x+cloud(x,y,520,seed_+2)*230*ease((x-300)/400))+(14*cloud(x,y,340,seed_+17)+9*fall*cloud(x,y,150,seed_+18))*ease(x/250)+3.2*wave(x,y,75,seed_+3)-18*std::pow(std::fabs(y)/kWide,2);
        if (std::fabs(y)>kWide*.9) top-=(std::fabs(y)-kWide*.9)*1.5;
        top+=press*4.5*(.6+.8*cloud(x,y,300,seed_+19))*std::sin((x+bend*.6-bow+34*cloud(x,y,210,seed_+20))/71*2*kPi)*ease((64/step-3)/4);          // waves under the fall
        const double pulled=std::max(fall,.30*ease(x/300)*ease((cloud(x,y,480,seed_+21)-.05)/.3)), seen=ease((34/step-3)/6); double blue=.10*fall;
        if (seen>0) {
            const double seenFine=ease((2.4/step-2)/4);
            const double u=x+bend*.35-bow+9*wave(x,y,58,seed_+4)+2.6*cloud(x,y,13,seed_+5)+.5*cloud(x,y,2.6,seed_+22)*seenFine, v=y+bend*.5+11*wave(x,y,70,seed_+6)+2.9*cloud(x,y,11,seed_+7)+.5*cloud(x,y,2.3,seed_+23)*seenFine;
            std::int64_t a, b; const double open=pulled*ease((cloud(x,y,330,seed_+8)+.62)/.75);
            const double across=crack(u,34,13*open,step,seed_+9,a), along=crack(v+(a%5)*7,41,10*std::max(0.,open-.35),step,seed_+10,b), cut=std::max(across,along);
            // A tower leans and sinks by itself, so that no two tops lie level.
            const double own=fall*open*seen; top+=own*((chance(a,b,seed_+11)-.6)*13+((u/34-std::floor(u/34))-.5)*(chance(a,b,seed_+12)-.5)*12);
            const double deep=(6+30*open)*seen; top-=cut*deep; blue=std::max(blue,ease(cut*2.4)*seen*(.55+.45*open));
        }
        if (step<4) top+=.35*wave(x,y,5.5,seed_+13)+(step<.6 ? .07*wave(x+y*.3,y*.35,.9,seed_+14) : 0);          // the wind's work on the snow
        // Clean ice at the snout, where no snow holds.
        blue=std::max(blue,.75*ease((150-x)/110));
        return {top,std::clamp(blue,0.,1.),std::max(pulled,ease((190-x)/110))};
    }
};
} // namespace genesis::planet
