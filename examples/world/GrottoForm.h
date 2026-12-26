#pragma once
// Beautiful places of the planets somebody has put together («Собрать свою систему»): halls under the ground that the camera can go into. Their form, what grows in them and the light
// at every corner, from numbers alone and without a video card: Worker.cpp works a place out once (grow()), GrottoLayer.h draws it, Grotto.h leads the camera. docs/own-system.md, «Места».
//   Glow: a cave with a lake under a hole in the vault; where the planet is alive, fungi and threads shine in it.   Ice: a grotto in a glacier, day comes through its walls.
//   Deep: a flooded hall under the bed of a sea, entered from above through the hole.                                Crystal: a hollow of a dry or hot world, full of prisms.
// And open water without a vault, one belt of the sea under the other; the water itself hides where the form ends:
//   Kelp: a forest of weed thirty metres high in the light of the star.     Garden: a canyon in the dusk where everything shines.
//   Vents: hot springs on black rock, no day at all.                        Abyss: the edge of a wall that falls into the dark, with a wide free space before it (Field::gulf()).
// The same planet and seed give the same place. How high a vault can stand and how tall things grow follow from the gravity. All of it is imagined, nothing is measured.
// Metres; x east, y north, z up; zero on the water in the middle of the hall. The way in comes from the west.
#include "CaveForm.h"

namespace genesis::world::grotto {
using cave::P3; using cave::dot; using cave::ease; using cave::length; using cave::unit; using cave::operator+; using cave::operator-; using cave::operator*; using cave::dice; using cave::noise;

inline constexpr float kPi=3.14159265f;
enum Kind { Glow, Ice, Deep, Crystal, Kelp, Garden, Vents, Abyss, kKinds };
inline constexpr bool atSea(int kind) { return kind>=Kelp; }
inline constexpr bool wet(int kind) { return kind==Deep || atSea(kind); }
struct Spec {
    int kind=Glow; std::uint32_t seed=1; float pull=1; bool life=true;       // pull: gravity in that of the Earth; life: something may shine and grow
    bool operator==(const Spec&) const=default;
    /// As the page hands it to a worker, beside the seed, and back.
    int code() const { return kind|int(life)<<3|std::clamp(int(std::lround(pull*100)),1,4000)<<4; }
    static Spec of(std::uint32_t seed, int code) { return {std::clamp(code&7,0,int(kKinds)-1),seed,float(code>>4)/100,(code&8)!=0}; }
};
inline P3 cross(P3 a, P3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline P3 lerp(P3 a, P3 b, float t) { return a+(b-a)*t; }

/// A hole in the vault, slanted to the sun, so that a whole beam comes through it. x, y: its middle at the height Field::roof().
struct Hole { float x, y, r, phase; };
struct Lobe { P3 at; float wide, deep, up; };                 // half sizes on the ground, height of the vault
struct Column { float x, y, r; };

class Field {
public:
    explicit Field(const Spec& s) : s_(s) {
        if (atSea(s.kind)) { water(s); return; }
        std::uint32_t n=0; const auto d=[&](float a=0, float b=1) { return a+(b-a)*dice(s.seed*7u+3u,n++); };
        const float wide=d(23,29), deep=d(19,24); up_=std::clamp(19/std::sqrt(std::max(s.pull,.05f)),13.f,30.f)*d(.92f,1.1f);
        lobes_.push_back({{0,0,0},wide,deep,up_}); const float side=d()<.5f ? 1.f : -1.f;
        lobes_.push_back({{wide*d(.25f,.45f),side*deep*d(.45f,.6f),0},wide*d(.55f,.7f),deep*d(.55f,.7f),up_*d(.66f,.85f)}); lobes_.push_back({{-wide*d(.35f,.5f),-side*deep*d(.3f,.5f),0},wide*d(.5f,.62f),deep*d(.5f,.7f),up_*d(.55f,.75f)});
        lake_={d(-2,4),side*d(-3,3),0}; lakeWide_=s.kind==Crystal ? d(6,8) : d(11.5f,15); lakeDeep_=s.kind==Crystal ? d(5,7) : d(10,13);
        // To the star; the hole stands over the water or just beside it.
        const float a=d(0,2*kPi), lean=d(.28f,.46f); sun_=unit({std::cos(a)*lean,std::sin(a)*lean,1}); roof_=up_*.92f;
        const float r0=s.kind==Deep ? d(4,4.8f) : s.kind==Ice ? d(2.8f,3.6f) : d(3.2f,4.4f); const P3 spot=lake_+P3{d(-3,6),side*d(2,7),0}, at=spot+sun_*(roof_/sun_.z); holes_.push_back({at.x*.75f,at.y*.75f,r0,d(0,6)});
        if (s.kind==Deep) for (int i=0;i<2;++i) { const auto& l=lobes_[std::size_t(i+1)]; holes_.push_back({l.at.x*1.1f+d(-2,2),l.at.y*1.1f+d(-2,2),d(1.5f,2.3f),d(0,6)}); }
        // The nook: a small chamber behind a passage in the far wall.
        const float b=side*d(-.75f,-.35f), far=wide+d(17,20); nook_={{std::cos(b)*far,std::sin(b)*far,d(-.5f,1.5f)},d(9.5f,11.5f),d(8.5f,10.5f),up_*d(.42f,.52f)};
        const P3 in{std::cos(b)*wide*.62f,std::sin(b)*deep*.62f,0}; P3 mid=lerp(in,nook_.at,.55f)+P3{-std::sin(b),std::cos(b),0}*d(-3,3); mid.z=nook_.at.z+d(.4f,1.2f);
        const auto over=[&](P3 p, float h) { p.z=std::max(ground(p.x,p.y),s.kind==Deep ? -9.f : 0.f)+h; return p; };
        // The way of the camera; what stands in it is left out of the form.
        const float w=wide; const P3 hall=over({-w*.66f,d(-3,3),0},3), water=lake_+P3{-2.5f,-side*3.5f,s.kind==Deep ? up_*.30f : 1.7f};
        if (s.kind==Deep) { const auto axis=[&](float z) { const auto& h=holes_[0]; return P3{h.x+sun_.x*(z-roof_)/sun_.z,h.y+sun_.y*(z-roof_)/sun_.z,z}; }; way_={axis(up_+11),axis(up_+4),axis(up_*.78f)}; const P3 e=over({-w*.52f,-side*deep*.12f,0},up_*.36f); way_.push_back(lerp(way_[2],e,.55f)+P3{0,0,1.5f}); way_.push_back(e); hall_=4; }
        else { way_={{-w-46,d(-9,9),d(4,6)},{-w-33,d(-7,7),d(3.4f,4.4f)},{-w-20,d(-6,6),d(2.6f,3.6f)},{-w-7,d(-3,3),2.9f},hall}; hall_=4; for (std::size_t i=0;i+1<4;++i) tunnel_.push_back({way_[i]-P3{0,0,.4f},way_[i+1]-P3{0,0,.4f},d(2.6f,3.3f)}); tunnel_.push_back({way_[3]-P3{0,0,.3f},hall-P3{4,0,.2f},3.4f}); }
        way_.push_back(lerp(way_.back(),water,.5f)+P3{0,0,s.kind==Deep ? .5f : .3f}); water_=way_.size(); way_.push_back(water);
        const P3 mouth=over(in,2.6f); way_.push_back(lerp(water,mouth,.55f)+P3{0,0,1.2f}); way_.push_back(mouth); way_.push_back(mid+P3{0,0,2.2f}); nookAt_=way_.size(); way_.push_back(nook_.at+P3{-std::cos(b)*3.4f,-std::sin(b)*3.4f,2.6f});
        tunnel_.push_back({mouth,mid+P3{0,0,2},d(2.6f,3.2f)}); tunnel_.push_back({mid+P3{0,0,2},nook_.at+P3{-std::cos(b)*5,-std::sin(b)*5,2.4f},d(2.6f,3.2f)});
        const auto clear=[&](float x, float y, float gap) { for (const auto& h:holes_) if (std::hypot(h.x-x,h.y-y)<h.r+gap) return false; for (std::size_t i=0;i+1<way_.size();++i) { const P3 e=way_[i+1]-way_[i]; const float t=std::clamp(((x-way_[i].x)*e.x+(y-way_[i].y)*e.y)/std::max(e.x*e.x+e.y*e.y,1e-3f),0.f,1.f); if (std::hypot(way_[i].x+e.x*t-x,way_[i].y+e.y*t-y)<gap+1.6f) return false; } return true; };
        for (int tries=0;tries<90 && columns_.size()<(s.kind==Ice ? 2u : 5u);++tries) { const float t=d(0,2*kPi), q=d(.45f,.85f); const Column c{std::cos(t)*q*wide,std::sin(t)*q*deep,d(.7f,1.7f)}; bool alone=clear(c.x,c.y,c.r+1.5f); for (const auto& o:columns_) alone&=std::hypot(o.x-c.x,o.y-c.y)>7; if (alone) columns_.push_back(c); }
        // A natural bridge from wall to wall over the water, across the look of somebody who comes in.
        { const float x=d(3,9), skew=d(-6,6), z=up_*d(.30f,.40f); span_[0]={x-skew,-deep-5,z-1}; span_[2]={x+skew,deep+5,z+d(-1,2)}; span_[1]={x+d(-3,3),0,z+up_*d(.22f,.30f)}; bridge_=s.kind==Deep || d()<.65f; spanWide_=d(1.2f,1.7f); }
        low_={-wide-52,-deep-14,-9}; high_={nook_.at.x+nook_.wide+8,deep+14,up_+13}; if (s.kind==Deep) low_.x=-wide-10; for (const auto& l:lobes_) { low_.y=std::min(low_.y,l.at.y-l.deep-5); high_.y=std::max(high_.y,l.at.y+l.deep+5); low_.x=std::min(low_.x,l.at.x-l.wide-5); high_.x=std::max(high_.x,l.at.x+l.wide+5); } low_.y=std::min(low_.y,nook_.at.y-nook_.deep-6); high_.y=std::max(high_.y,nook_.at.y+nook_.deep+6);
    }
    const Spec& spec() const { return s_; }
    /// Open water: how far from the middle there is ground, and how far the camera may go.
    float reach() const { return reach_; }
    float leash() const { return leash_; }
    /// The free space of the abyss: its middle and half its size. Whoever is large enough may swim there.
    std::pair<P3,P3> gulf() const { return {{90,0,-42},{44,150,49}}; }
    /// Mouths of the hot springs.
    const std::vector<P3>& vents() const { return vents_; }
    const std::vector<Hole>& holes() const { return holes_; }
    const std::vector<P3>& way() const { return way_; }
    std::size_t hall() const { return hall_; }          // numbers of the stops on the way
    std::size_t water() const { return water_; }
    std::size_t nook() const { return nookAt_; }
    const Lobe& chamber() const { return nook_; }
    P3 lake() const { return lake_; }
    float lakeReach() const { return std::max(lakeWide_,lakeDeep_)*1.5f; }      // no water farther from its middle
    P3 sun() const { return sun_; }
    float roof() const { return roof_; }
    float top() const { return up_; }
    P3 low() const { return low_; }
    P3 high() const { return high_; }
    /// The ground under everything: the bowl of the lake, its shore, a rise to the walls.
    float ground(float x, float y) const {
        if (atSea(s_.kind)) return bed(x,y);
        const float q=std::hypot((x-lake_.x)/lakeWide_,(y-lake_.y)/lakeDeep_)*(1+.16f*noise(x*.11f+3,y*.11f,s_.seed*.37f)), bumps=.55f*noise(x*.16f,y*.16f,7)+.25f*noise(x*.4f,y*.4f,3), low=s_.kind==Deep ? 2.2f : s_.kind==Crystal ? 1.4f : 3.6f;
        float z=-low*(1-ease(q/1.12f))+(s_.kind==Deep ? .3f : .75f)*ease((q-.92f)/.35f)+2.3f*ease((q-1.25f)/1.5f)+bumps*(.25f+.75f*ease(std::fabs(q-1)*2.5f)); if (s_.kind==Deep) z+=1.1f*noise(x*.09f+5,y*.09f,1);
        // Snow and stones that fell through the hole lie in a heap under it.
        if (s_.kind!=Deep) { const auto& h=holes_[0]; const float r=std::hypot(x-h.x,y-h.y); if (q>1 || s_.kind==Ice) z+=(s_.kind==Ice ? 2.6f : 1.1f)*std::exp(-r*r/(h.r*h.r*(s_.kind==Ice ? 1.7f : 1.1f)))*ease((q-.8f)/.4f+(s_.kind==Ice ? .8f : 0.f)); }
        const float k=ease(1.5f-std::hypot((x-nook_.at.x)/nook_.wide,(y-nook_.at.y)/nook_.deep)); return z+(nook_.at.z+.5f*bumps-z)*k;
    }
    /// Metres inside a hole, below zero beside it.
    float through(const Hole& h, P3 p) const { const float k=(p.z-roof_)/sun_.z, x=p.x-h.x-sun_.x*k, y=p.y-h.y-sun_.y*k, a=std::atan2(y,x); return h.r*(1+.16f*std::sin(3*a+h.phase)+.09f*std::sin(5*a+h.phase*2))-std::hypot(x,y); }
    float beam(P3 p) const { float d=-99; for (const auto& h:holes_) d=std::max(d,through(h,p)); return d; }
    /// Metres to the nearest wall, below zero in the rock. Where the sky closes a hole the wall is smooth: its edge is a line, not a tear.
    float air(P3 p) const { const float d=raw(p); return std::fabs(d)>3.5f ? d : std::max(d+rough(p)*(atSea(s_.kind) ? 1.f : ease((high_.z-1.4f-p.z)/2.2f)),free(p)); }
    float raw(P3 p) const {
        if (atSea(s_.kind)) return std::max(sea(p),free(p));
        float d=-1e3f; for (const auto& l:lobes_) d=join(d,vault(l,p),2.6f); d=join(d,vault(nook_,p),1.2f); const float floor=ground(p.x,p.y); d=least(d,p.z-floor,.9f);
        for (const auto& c:columns_) { const float u=(p.z-up_*.42f)/(up_*.5f); d=least(d,std::hypot(p.x-c.x-.7f*std::sin(p.z*.23f+c.x),p.y-c.y-.5f*std::sin(p.z*.19f+c.y))-c.r*(.62f+1.15f*u*u+.10f*std::sin(p.z*1.9f+c.x)),1.5f); }
        if (bridge_) { float near=99; P3 a=span_[0]; for (int i=1;i<=10;++i) { const float t=i/10.f; const P3 b=span_[0]*((1-t)*(1-t))+span_[1]*(2*t*(1-t))+span_[2]*(t*t), e=b-a, q=p-a; const float k=std::clamp(dot(q,e)/dot(e,e),0.f,1.f), w=std::fabs((t-.05f)*2-1); P3 o=q-e*k; o.z*=1.25f; near=std::min(near,length(o)-spanWide_*(1+1.3f*w*w)); a=b; } d=least(d,near,1.3f); }
        if (d<6) d=drips(p,floor,d);
        for (const auto& l:tunnel_) { const P3 e=l.b-l.a, a=p-l.a; const float t=std::clamp(dot(a,e)/dot(e,e),0.f,1.f), r=l.r*(1+.14f*std::sin(p.x*.37f+p.y*.29f)); d=join(d,least(r-length(a-e*t),p.z-(l.a.z+e.z*t-.62f*r),.9f),1.3f); }
        if (p.z>up_*.55f) d=join(d,std::min(beam(p),high_.z-1-p.z),1.f);
        return std::max(d,free(p));
    }
    /// Lumps, beds and hollows; in ice the shells that warm wind blows out of it.
    float rough(P3 p) const {
        if (atSea(s_.kind)) { const float k=noise(p.x*.31f+9,p.y*.31f,p.z*.26f), big=noise(p.x*.11f+2,p.y*.11f,p.z*.15f), steep=ease((p.z-bed(p.x,p.y)-.5f)/3); return steep*(.55f*k+.9f*big+.22f*std::sin(p.z*(s_.kind==Abyss ? .9f : 1.7f)+3*big))+.16f*noise(p.x*.8f,p.y*.8f,p.z*.7f); }
        const float low=.3f+.7f*ease((p.z-ground(p.x,p.y)-.4f)/2.2f), wide=1.1f*noise(p.x*.15f,p.y*.15f,p.z*.13f);
        if (s_.kind==Ice) { const float a=noise(p.x*.42f+wide,p.y*.42f,p.z*.34f), b=noise(p.x*.95f+7,p.y*.95f,p.z*.8f); return low*(wide*.8f+.62f*(1-2.2f*std::fabs(a))*.6f+.20f*(1-2*std::fabs(b))); }
        const float bed=std::sin(p.z*1.9f+3.2f*noise(p.x*.12f,p.y*.12f,p.z*.2f)); return low*(wide+.62f*noise(p.x*.41f+9,p.y*.41f,p.z*.29f)+.24f*noise(p.x*1.05f,p.y*1.05f+5,p.z*.85f)+(s_.kind==Crystal ? .10f : .22f)*bed);
    }
    /// The same for the camera, which stays over the water.
    float room(P3 p) const { if (atSea(s_.kind)) return std::min({air(p),leash_-std::hypot(p.x,p.y),up_+9-p.z}); return s_.kind==Deep ? air(p) : std::min(air(p),p.z+.1f); }

private:
    // ----- open water ------------------------------------------------------------------------------------------------------------------------------------------------
    float reach_=70, leash_=34, turn_=0; std::vector<P3> vents_; std::vector<std::array<float,5>> stacks_;       // x, y, foot, height, radius of a chimney or a spire
    float bed(float x, float y) const {
        const float k=s_.seed*.0137f, hills=noise(x*.045f+k,y*.045f,k), small=noise(x*.17f,y*.17f+k,3);
        if (s_.kind==Kelp) return 3.2f*hills+.7f*small; if (s_.kind==Vents) return 3.6f*hills+1.1f*small+5*ease((std::hypot(x,y)-34)/36);
        if (s_.kind==Garden) { const float c=std::cos(turn_), n=std::sin(turn_), u=x*c+y*n, v=-x*n+y*c-9*std::sin(u*.052f+k), w=std::fabs(v)+4*noise(u*.07f,v*.07f,k), wide=15+4*noise(u*.03f+k,2,1); return 1.6f*hills+.8f*small+11*ease((w-wide)/5)+12*ease((w-wide-12)/6)+7*ease((w-wide-26)/9); }
        // The abyss: a shelf, a lip, and then nothing.
        const float edge=6+7*noise(y*.035f,k,2)+2.5f*noise(y*.13f,k,5), far=x-edge; return 1.8f*hills+.8f*small-104*ease(far/20+.04f)*(1+.05f*noise(y*.05f,k,8))+(far>0 ? 0 : 6*ease((-far-22)/26));
    }
    float sea(P3 p) const {
        const float floor=bed(p.x,p.y); float d=p.z-floor; if (s_.kind==Garden || s_.kind==Abyss) d*=.55f;       // steep walls: no farther than it is
        for (const auto& c:stacks_) { const float h=(p.z-c[2])/c[3], x=p.x-c[0]-.9f*std::sin(p.z*.35f+c[0]), y=p.y-c[1]-.7f*std::sin(p.z*.29f+c[1]); if (h>1.6f) continue; const float w=s_.kind==Vents ? c[4]*(1.55f-.95f*std::clamp(h,0.f,1.f)+.22f*std::sin(p.z*2.1f+c[0])) : c[4]*(1.25f-.65f*std::clamp(h,0.f,1.f)*std::clamp(h,0.f,1.f)), top=c[2]+c[3]; d=least(d,std::max(std::hypot(x,y)-w,(p.z-top)*.8f),1.4f); if (s_.kind==Vents) d=std::max(d,std::min(w*.45f-std::hypot(x,y),p.z-top+1.6f)); }
        if (bridge_) { P3 a=span_[0]; float near=99; for (int i=1;i<=10;++i) { const float t=i/10.f; const P3 b=span_[0]*((1-t)*(1-t))+span_[1]*(2*t*(1-t))+span_[2]*(t*t), e=b-a, q=p-a; const float k=std::clamp(dot(q,e)/dot(e,e),0.f,1.f), w=std::fabs(t*2-1); P3 o=q-e*k; o.z*=1.2f; near=std::min(near,length(o)-spanWide_*(1+.8f*w*w)); a=b; } d=least(d,near,2.f); }
        if (s_.kind==Abyss && p.z<-4 && p.x<44) d=least(d,d+2.6f*noise(p.x*.06f,p.y*.06f,p.z*.11f)+1.4f,1.f);       // ledges and hollows in the wall
        return d;
    }
    void water(const Spec& s) {
        std::uint32_t n=0; const auto d=[&](float a=0, float b=1) { return a+(b-a)*dice(s.seed*11u+7u,n++); }; turn_=d(-.5f,.5f); lake_={0,0,0}; lakeWide_=lakeDeep_=1; const float slim=std::clamp(1/std::sqrt(s.pull),.7f,1.5f), a=d(0,2*kPi), lean=d(.25f,.45f); sun_=unit({std::cos(a)*lean,std::sin(a)*lean,1});
        up_=s.kind==Kelp ? 34 : s.kind==Garden ? 36 : s.kind==Vents ? 30 : 26; roof_=up_; reach_=s.kind==Abyss ? 125 : s.kind==Garden ? 72 : 68; leash_=s.kind==Abyss ? 62 : 36;
        const auto over=[&](float x, float y, float h) { return P3{x,y,bed(x,y)+h}; };
        if (s.kind==Garden) { const float c=std::cos(turn_), q=std::sin(turn_), k=s.seed*.0137f; const auto along=[&](float u, float v, float h) { v+=9*std::sin(u*.052f+k); return over(u*c-v*q,u*q+v*c,h); };
            const P3 e=along(-27,3,8.5f), w=along(-3,-4,5), f=along(25,3,6.5f); way_={e+P3{-6,2,30},e+P3{-4,1,17},e,lerp(e,w,.5f)+P3{0,0,1.5f},w,along(12,1,6.f),f}; hall_=2; water_=4; nookAt_=6;
            const P3 l=along(7,-24,20), m=along(8,0,31), r=along(9,24,18); span_={l,{m.x,m.y,std::max(l.z,r.z)+7},r}; spanWide_=2.1f; bridge_=true; for (int i=0;i<4;++i) { const P3 b=along(d(-34,42),(i&1 ? 1 : -1)*d(8.5f,12),0); stacks_.push_back({b.x,b.y,b.z-1,d(8,17)*slim,d(1.3f,2.3f)}); } nook_={f,12,12,16}; }
        else if (s.kind==Abyss) { const float e0=-15, y0=d(-20,-12); const P3 e=over(e0,y0,5.5f); way_={e+P3{-4,0,27},e+P3{-2,0,14},e}; const float e1=6+7*noise((y0+16)*.035f,s.seed*.0137f,2); way_.push_back({e1-3,y0+9,e.z+1.5f}); way_.push_back({e1+13,y0+17,3}); way_.push_back({e1+22,y0+25,-14}); way_.push_back({e1+26,y0+33,-34}); hall_=2; water_=4; nookAt_=6; nook_={{e1+20,y0+30,-40},16,16,20}; for (int i=0;i<3;++i) { const float x=d(-24,-6), y=d(-40,40); stacks_.push_back({x,y,bed(x,y)-1,d(6,12)*slim,d(1.2f,2.2f)}); } }
        else {
            const P3 e=over(-26,d(-8,8),s.kind==Kelp ? 7 : 8.f), w=over(d(-4,2),d(-5,5),s.kind==Kelp ? 11 : 5.f), f=over(23,d(-10,10),s.kind==Kelp ? 4.5f : 5.f); way_={e+P3{-5,1,24},e+P3{-3,0,12},e,lerp(e,w,.5f)+P3{0,3,.8f},w,lerp(w,f,.5f)+P3{0,-3,1},f}; hall_=2; water_=4; nookAt_=6; nook_={f+P3{9,0,-3},12,12,14};
            if (s.kind==Vents) for (int tries=0;tries<200 && stacks_.size()<11;++tries) { const bool hero=stacks_.size()<3; const float x=hero ? 5+9.f*stacks_.size()+d(-2,2) : d(-30,42), y=hero ? w.y+(stacks_.size()&1 ? -1 : 1)*d(8,11) : d(-34,34), r=hero ? d(1.7f,2.4f) : d(.8f,1.7f); bool clear=away({x,y,0},true)>r*1.6f+2.6f; for (const auto& c:stacks_) clear&=std::hypot(c[0]-x,c[1]-y)>c[4]*1.6f+r*1.6f+1.5f; if (clear) stacks_.push_back({x,y,bed(x,y)-1,(hero ? d(11,17) : d(4,10))*slim,r}); }
            else for (int i=0;i<6;++i) { const float x=d(-34,40), y=d(-36,36), r=d(1.5f,3.2f); if (away({x,y,0},true)>r*1.4f+3) stacks_.push_back({x,y,bed(x,y)-2,d(4,10),r}); }
        }
        if (s.kind==Vents) for (const auto& c:stacks_) { const float z=c[2]+c[3]; vents_.push_back({c[0]+.9f*std::sin(z*.35f+c[0]),c[1]+.7f*std::sin(z*.29f+c[1]),z-.4f}); }
        low_={-reach_,-reach_,s.kind==Abyss ? -112.f : -9.f}; high_={reach_,reach_,up_+(s.kind==Kelp ? 1.f : 6.f)}; if (s.kind==Abyss) low_.x=-70;
    }
public:
    /// Metres to the way of the camera; flat: seen from above.
    float away(P3 p, bool flat=false) const { float d=1e9f; for (std::size_t i=0;i+1<way_.size();++i) { P3 e=way_[i+1]-way_[i], a=p-way_[i]; if (flat) e.z=a.z=0; d=std::min(d,length(a-e*std::clamp(dot(a,e)/std::max(dot(e,e),1e-6f),0.f,1.f))); } return d; }
private:
    struct Leg { P3 a, b; float r; };
    Spec s_; float up_=20, roof_=18, lakeWide_=12, lakeDeep_=11, spanWide_=1.4f; P3 lake_{}, sun_{0,0,1}, low_{}, high_{}; bool bridge_=false; std::array<P3,3> span_{}; Lobe nook_{}; std::vector<Lobe> lobes_; std::vector<Hole> holes_; std::vector<Column> columns_; std::vector<Leg> tunnel_; std::vector<P3> way_; std::size_t hall_=0, water_=0, nookAt_=0;
    static float join(float a, float b, float k) { const float h=std::max(k-std::fabs(a-b),0.f)/k; return std::max(a,b)+h*h*k*.25f; }
    static float least(float a, float b, float k) { return -join(-a,-b,k); }
    static float vault(const Lobe& l, P3 p) {      // half an egg over its floor
        const float mid=l.at.z+.18f*l.up, rz=.82f*l.up, a=(p.x-l.at.x)/l.wide, b=(p.y-l.at.y)/l.deep, c=std::max(p.z-mid,0.f)/rz, k0=std::max(std::sqrt(a*a+b*b+c*c),1e-3f); if (k0>1.7f) return -(k0-1)*std::min({l.wide,l.deep,rz});
        const float k1=std::sqrt(a*a/(l.wide*l.wide)+b*b/(l.deep*l.deep)+c*c/(rz*rz)); const float d=std::min(k0*(1-k0)/std::max(k1,1e-5f),12.f); return k0<.5f ? std::max(d,.4f*std::min(rz,l.deep)) : d;
    }
    /// The way stays open whatever hangs or stands about.
    float free(P3 p) const { float d=99; for (std::size_t i=0;i+1<way_.size();++i) { const P3 e=way_[i+1]-way_[i], a=p-way_[i]; const float t=std::clamp(dot(a,e)/dot(e,e),0.f,1.f); d=std::min(d,length(a-e*t)); } return 1.75f-d; }
    /// What water has built in ages: cones that hang and cones that stand under them. A weaker pull lets them grow longer.
    float drips(P3 p, float floor, float d) const {
        if (s_.kind==Crystal) return d; const float cell=s_.kind==Ice ? 2.6f : 3.4f, share=s_.kind==Ice ? .5f : s_.kind==Deep ? .45f : .62f, tallest=5.4f*std::clamp(1/std::sqrt(s_.pull),.7f,1.5f), i=std::floor(p.x/cell), j=std::floor(p.y/cell);
        for (int v=-1;v<=1;++v) for (int u=-1;u<=1;++u) {
            const std::uint32_t n=std::uint32_t(int(i)+u+500)*911u+std::uint32_t(int(j)+v+500)*37u, S=s_.seed+77; if (dice(S,n*4)>share) continue;
            const float x=(i+u+.2f+.6f*dice(S,n*4+1))*cell, y=(j+v+.2f+.6f*dice(S,n*4+2))*cell, k=dice(S,n*4+3); float top=-9; for (const auto& l:lobes_) { const float a=(x-l.at.x)/l.wide, b=(y-l.at.y)/l.deep, q=1-a*a-b*b; if (q>.05f) top=std::max(top,.18f*l.up+.82f*l.up*std::sqrt(q)); } if (top<4) continue;
            bool under=false; for (const auto& h:holes_) under|=std::hypot(x-h.x,y-h.y)<h.r+1.3f; if (under) continue; const float r=std::hypot(p.x-x,p.y-y), tall=.8f+tallest*k*k, o=p.z-(top-tall), wide=s_.kind==Ice ? .6f : 1.f;
            if (p.z>floor+2) { const float w=o>0 ? .08f+.23f*wide*tall*std::pow(std::min(o/tall,1.3f),1.7f) : .08f; d=least(d,o>0 ? (r-w)*.9f : std::hypot(r-std::min(r,.08f),o),.45f); }
            if (s_.kind!=Ice && floor>.35f && p.z<floor+5) { const float h=tall*.62f, q=p.z-ground(x,y), e=1-std::clamp(q/h,0.f,1.f); d=least(d,q<h ? (r-(.09f+.24f*h*std::pow(e,1.25f)))*.85f : std::hypot(r-std::min(r,.09f),q-h),.4f); }
        }
        return d;
    }
};

/// What a corner belongs to; the shader of GrottoLayer.h draws each. Fringe: soft things of the sea and the ferns, seen from both sides.
enum Stuff : std::uint8_t { kRock, kCap, kFringe, kCoral, kPrism, kJelly, kClear, kSky, kFish };
/// n: normal and stuff; c: colour, square roots of linear light; l: light of day and of living things there (square roots), how freely the star gets there, how open the place is;
/// own: its own light, how far it sways, its phase, which of the two tones of the place it shines in.
struct Point { float at[3]; std::uint8_t n[4], c[4], l[4], own[4]; };
static_assert(sizeof(Point)==28);
struct Lamp { P3 at; float power, tone; };
/// A thread that hangs from the vault, with drops of light on it.
struct Thread { P3 a; float tall, wide, seed; };
/// A ring in open water round which a shoal goes, metres.
struct Shoal { P3 at; float wide; };
struct Place { Spec spec; std::vector<Point> points; std::vector<std::uint32_t> index; std::vector<Lamp> lamps; std::vector<Thread> threads; std::vector<P3> motes, vents; std::vector<Shoal> shoals; };
inline constexpr float kDayMost=2, kGlowMost=2;

// ----- things ------------------------------------------------------------------------------------------------------------------------------------------------------
class Things {
public:
    struct Now { Stuff stuff=kRock; P3 colour{.2f,.2f,.2f}; float shine=0, sway=0, phase=0, tone=0; std::uint8_t day=0, glow=0, sun=0, open=255; } now;
    std::vector<Point> points; std::vector<std::uint32_t> index;
    static std::uint8_t byte(float v) { return std::uint8_t(std::lround(std::clamp(v,0.f,1.f)*255)); }
    static std::uint8_t root(float v, float most) { return byte(std::sqrt(std::max(v,0.f)/most)); }
    std::uint32_t point(P3 p, P3 n, float shine=1, float sway=1) {
        const auto& w=now; points.push_back({{p.x,p.y,p.z},{byte(n.x*.5f+.5f),byte(n.y*.5f+.5f),byte(n.z*.5f+.5f),w.stuff},{root(w.colour.x,1),root(w.colour.y,1),root(w.colour.z,1),255},{w.day,w.glow,w.sun,w.open},{byte(w.shine*shine),byte(w.sway*sway),byte(w.phase),byte(w.tone)}}); return std::uint32_t(points.size()-1);
    }
    void tri(std::uint32_t a, std::uint32_t b, std::uint32_t c) { index.insert(index.end(),{a,b,c}); }
    static std::pair<P3,P3> across(P3 d) { const P3 x=unit(cross(std::fabs(d.z)<.9f ? P3{0,0,1} : P3{1,0,0},d)); return {x,cross(d,x)}; }
    /// A round tube along a line; radius(t), shine(t), t along it.
    template<class R, class S> void tube(const std::vector<P3>& line, int sides, const R& radius, const S& shine) {
        std::uint32_t last=0; const int m=int(line.size()); P3 x{}, y{}; for (int i=0;i<m;++i) { const P3 d=unit(line[std::size_t(std::min(i+1,m-1))]-line[std::size_t(std::max(i-1,0))]); if (!i) std::tie(x,y)=across(d); else { y=unit(cross(d,x)); x=cross(y,d); } const float t=float(i)/(m-1), r=radius(t); const auto base=std::uint32_t(points.size());
            for (int k=0;k<sides;++k) { const float a=2*kPi*k/sides; const P3 o=x*std::cos(a)+y*std::sin(a); point(line[std::size_t(i)]+o*r,o,shine(t),t); } if (i) for (int k=0;k<sides;++k) { const auto a=std::uint32_t(k), b=std::uint32_t((k+1)%sides); tri(last+a,last+b,base+b); tri(last+a,base+b,base+a); } last=base; }
    }
    /// A shape turned round an axis: pairs of a radius and a height along it. bend: how far its rim waves.
    void turned(P3 at, P3 axis, const std::vector<std::array<float,3>>& line, int sides, float wave=0) {      // the third: how much of its own light
        const auto [x,y]=across(axis); std::uint32_t last=0; for (std::size_t i=0;i<line.size();++i) { const auto& p=line[i]; const auto& a=line[i ? i-1 : 0]; const auto& b=line[std::min(i+1,line.size()-1)]; float nr=b[1]-a[1], nz=a[0]-b[0]; const float l=std::max(std::hypot(nr,nz),1e-6f); nr/=l; nz/=l; const auto base=std::uint32_t(points.size());
            for (int k=0;k<sides;++k) { const float t=2*kPi*k/sides, r=p[0]*(1+wave*std::sin(3*t+now.phase*40)+wave*.6f*std::sin(7*t)); const P3 o=x*std::cos(t)+y*std::sin(t); point(at+o*r+axis*p[1],unit(o*nr+axis*nz),p[2],0); } if (i) for (int k=0;k<sides;++k) { const auto u=std::uint32_t(k), v=std::uint32_t((k+1)%sides); tri(last+u,last+v,base+v); tri(last+u,base+v,base+u); } last=base; }
    }
    /// A flat blade along a line, `side` across it.
    void ribbon(const std::vector<P3>& line, P3 side, float wide, float shine=1) { const int m=int(line.size()); std::uint32_t last=0; for (int i=0;i<m;++i) { const float t=float(i)/(m-1), w=wide*std::sqrt(std::max(std::sin(kPi*(.08f+.90f*t)),0.f)); const P3 d=line[std::size_t(std::min(i+1,m-1))]-line[std::size_t(std::max(i-1,0))], n=unit(cross(side,d)); const auto a=point(line[std::size_t(i)]-side*w,n,shine*t,t); point(line[std::size_t(i)]+side*w,n,shine*t,t); if (i) { tri(last,last+1,a+1); tri(last,a+1,a); } last=a; } }
    /// A crystal: six sides, each with corners of its own, and a slanted head.
    void prism(P3 at, P3 axis, float r, float tall, float turn, float flat=1) {
        const auto [x,y]=across(axis); const float neck=tall-r*1.5f; const P3 tip=at+axis*tall+x*(r*.25f*std::cos(turn*5)); for (int k=0;k<6;++k) { const auto rim=[&](int i) { const float a=turn+kPi/3*i; return x*(std::cos(a)*r)+y*(std::sin(a)*r*flat); }; const P3 a=rim(k), b=rim(k+1), n=unit(a+b); const P3 up=axis*(neck*(1-.05f*std::sin(k*2.1f+turn))); const auto i0=point(at+a,n,.1f), i1=point(at+b,n,.1f), i2=point(at+b*.93f+up,n,.7f), i3=point(at+a*.93f+up,n,.7f); tri(i0,i1,i2); tri(i0,i2,i3); const P3 m=unit(cross(b*.93f-a*.93f,tip-(at+a*.93f+up))); const auto j0=point(at+a*.93f+up,m,.8f), j1=point(at+b*.93f+up,m,.8f), j2=point(tip,m,1); tri(j0,j1,j2); }
    }
};

/// step: metres between the corners of the net; rich: how much grows there, 1 on a computer.
inline Place grow(const Field& f, float step, float rich=1) {
    Place c; const Spec s=f.spec(); c.spec=s; if (s.kind==Abyss) step*=1.4f;       // its wall is wide and stands far off
    const P3 lo=f.low(), hi=f.high(); const int nx=int((hi.x-lo.x)/step)+2, ny=int((hi.y-lo.y)/step)+2, nz=int((hi.z-lo.z)/step)+2;
    const auto id=[&](int i, int j, int k) { return (std::size_t(k)*std::size_t(ny)+std::size_t(j))*std::size_t(nx)+std::size_t(i); }; const auto at=[&](int i, int j, int k) { return P3{lo.x+i*step,lo.y+j*step,lo.z+k*step}; };
    std::vector<std::int8_t> grid(std::size_t(nx)*std::size_t(ny)*std::size_t(nz)); constexpr float kUnit=16;
    // Blocks far from every wall are filled in one go; the rest corner by corner.
    constexpr int B=8; for (int k=0;k<nz;k+=B) for (int j=0;j<ny;j+=B) for (int i=0;i<nx;i+=B) {
        const float half=(B-1)*step*.5f, mid=f.raw(at(i,j,k)+P3{half,half,half}); const bool far=mid<-half*1.7321f*1.7f-3.f || (atSea(s.kind) && mid>half*1.7321f*2+6); const auto flat=std::int8_t(std::clamp(mid*kUnit,-127.f,127.f));
        for (int w=k;w<std::min(k+B,nz);++w) for (int v=j;v<std::min(j+B,ny);++v) for (int u=i;u<std::min(i+B,nx);++u) grid[id(u,v,w)]=far ? flat : std::int8_t(std::clamp(std::round((!atSea(s.kind) && (u==0 || v==0 || w==0 || u==nx-1 || v==ny-1 || w==nz-1) ? -1 : f.air(at(u,v,w)))*kUnit),-127.f,127.f)); }
    const auto free=[&](P3 p) { const int i=int((p.x-lo.x)/step+.5f), j=int((p.y-lo.y)/step+.5f), k=int((p.z-lo.z)/step+.5f); return i<0 || j<0 || k<0 || i>=nx || j>=ny || k>=nz ? (atSea(s.kind) ? (p.z>lo.z ? 8.f : -8.f) : -8.f) : grid[id(i,j,k)]/kUnit; };
    const auto sees=[&](P3 a, P3 b, float from=.7f, float to=.5f) { const P3 d=b-a; const float l=length(d); for (float t=from;t<l-to;) { const float r=free(a+d*(t/l)); if (r<-.03f) return false; t+=std::max(r*.9f,step*.8f); } return true; };
    // The net: one corner in every cell the wall goes through, in the middle of where it cuts the edges.
    std::vector<P3> place, normal; { std::vector<std::int32_t> last(std::size_t(nx*ny),-1), now(last.size(),-1);
        for (int k=0;k+1<nz;++k) { std::fill(now.begin(),now.end(),-1);
            for (int j=0;j+1<ny;++j) for (int i=0;i+1<nx;++i) { float v[8]; int in=0; for (int q=0;q<8;++q) { v[q]=float(grid[id(i+(q&1),j+(q>>1&1),k+(q>>2))])+.5f; in+=v[q]>0; } if (!in || in==8) continue; P3 sum{}; int cuts=0; for (int q=0;q<8;++q) for (int b=1;b<8;b<<=1) if (!(q&b) && (v[q]>0)!=(v[q|b]>0)) { const float t=v[q]/(v[q]-v[q|b]); P3 e{float(q&1),float(q>>1&1),float(q>>2)}; (b==1 ? e.x : b==2 ? e.y : e.z)=t; sum=sum+e; ++cuts; } now[std::size_t(j*nx+i)]=std::int32_t(place.size()); place.push_back(at(i,j,k)+sum*(step/cuts)); }
            for (int j=1;j+1<ny;++j) for (int i=1;i+1<nx;++i) { const bool here=grid[id(i,j,k)]>=0; const auto quad=[&](std::int32_t a, std::int32_t b, std::int32_t d, std::int32_t e, bool turn) { if (a<0 || b<0 || d<0 || e<0) return; const auto A=std::uint32_t(a), Q=std::uint32_t(b), D=std::uint32_t(d), E=std::uint32_t(e); if (turn) c.index.insert(c.index.end(),{A,Q,D,A,D,E}); else c.index.insert(c.index.end(),{A,D,Q,A,E,D}); }; const auto N=[&](int u, int v) { return now[std::size_t(v*nx+u)]; }; const auto L=[&](int u, int v) { return last[std::size_t(v*nx+u)]; };
                if (here!=(grid[id(i,j,k+1)]>=0)) quad(N(i-1,j-1),N(i,j-1),N(i,j),N(i-1,j),!here);
                if (k>0 && here!=(grid[id(i+1,j,k)]>=0)) quad(L(i,j-1),L(i,j),N(i,j),N(i,j-1),!here);
                if (k>0 && here!=(grid[id(i,j+1,k)]>=0)) quad(L(i-1,j),N(i-1,j),N(i,j),L(i,j),!here); }
            last.swap(now); } }
    const std::size_t count=place.size(); normal.resize(count); std::vector<float> open(count); for (std::size_t q=0;q<count;++q) { const P3 p=place[q]; const float e=.12f; const P3 n=normal[q]=unit({f.air(p+P3{e,0,0})-f.air(p-P3{e,0,0}),f.air(p+P3{0,e,0})-f.air(p-P3{0,e,0}),f.air(p+P3{0,0,e})-f.air(p-P3{0,0,e})}); float o=0; for (const float r:{.6f,1.3f,2.6f}) o+=std::clamp(free(p+n*r)/r,0.f,1.f)/3; open[q]=o; }

    // Light of day: out of each hole, and thrown back from where its beam falls. n.x>8: for a thing that has no side.
    struct Day { P3 out, spot; float power; }; std::vector<Day> days; const P3 sun=f.sun(); for (const auto& h:f.holes()) { const P3 out{h.x,h.y,f.roof()-.5f}; P3 q=out; for (int i=0;i<300 && free(q)>.1f && (s.kind==Deep || q.z>.1f);++i) q=q-sun*.25f; days.push_back({out,q+sun*1.4f,h.r*h.r}); }
    const auto dayAt=[&](P3 p, P3 n) { const bool any=n.x>8; float sum=0; if (atSea(s.kind)) { if (s.kind==Vents) return 0.f; const float up=any ? .6f : .32f+.68f*std::max(n.z*.5f+.5f,0.f); float free_=0; for (const P3 q:{P3{0,0,1},P3{.6f,0,.8f},P3{-.6f,0,.8f},P3{0,.6f,.8f},P3{0,-.6f,.8f}}) free_+=sees(p+(any ? P3{} : n*.4f),p+q*14.f,.8f,.5f) ? .2f : .04f; return up*free_*(s.kind==Kelp ? .85f : s.kind==Garden ? .8f : .8f*std::exp(std::min(p.z,0.f)*.018f)); } for (const auto& d:days) {
        P3 e=d.out-p; float l=length(e); const float down=std::fabs(e.z)/std::max(l,.1f); if (p.z>d.out.z-1 && std::hypot(e.x,e.y)<9) sum+=.55f*ease((f.through(f.holes()[std::size_t(&d-days.data())],p)+2.5f)/2); else { const float k=7.5f*d.power*std::pow(down,1.5f)*(any ? .5f : std::max(dot(n,e)/l,0.f))/(l*l+6); if (k>.004f && sees(p+(any ? P3{} : n*.35f),d.out)) sum+=k; }
        e=d.spot-p; l=length(e); const float k=4.2f*d.power*(any ? .5f : std::max(dot(n,e)/std::max(l,.1f)*.85f+.15f,0.f))/(l*l+14); if (k>.004f && sees(p+(any ? P3{} : n*.35f),d.spot,.7f,1.2f)) sum+=k*(s.kind==Ice ? 1.3f : .8f); } return sum; };
    const auto sunAt=[&](P3 p, P3 n) { if (atSea(s.kind)) return s.kind==Kelp && sees(p+n*.4f,p+sun*16.f,.8f,.5f) ? 1.f : 0.f; return f.beam(p)>-1.2f && sees(p+n*.4f,p+sun*((f.high().z-2-p.z)/sun.z),.8f,.5f) ? 1.f : 0.f; };
    std::vector<float> day(count); for (std::size_t q=0;q<count;++q) day[q]=dayAt(place[q],normal[q]);

    // ----- what grows and what has settled ------------------------------------------------------------------------------------------------------------------------
    Things t; std::uint32_t roll=0; const auto d=[&](float a=0, float b=1) { return a+(b-a)*dice(s.seed*13u+5u,roll++); }; const float slim=std::clamp(1/std::sqrt(s.pull),.65f,1.8f); const P3 mid=f.lake();
    const auto any=[&] { return std::min(std::size_t(d()*float(count)),count-1); }; const auto inside=[&](P3 p) { return atSea(s.kind) ? std::hypot(p.x,p.y)<f.reach()-6 : p.z<f.top()+1 && (s.kind==Deep || p.x>-46); };
    const auto lit=[&](P3 p) { const P3 no{9,0,0}; t.now.day=Things::root(dayAt(p,no),kDayMost); t.now.sun=Things::byte(sunAt(p,{0,0,.5f})); }; const auto away=[&](P3 p) { float r=99; for (std::size_t i=0;i+1<f.way().size();++i) { const P3 e=f.way()[i+1]-f.way()[i], a=p-f.way()[i]; r=std::min(r,length(a-e*std::clamp(dot(a,e)/dot(e,e),0.f,1.f))); } return r; };
    const auto shine=[](float) { return 1.f; }; const P3 den=f.chamber().at; std::vector<std::size_t> denned; for (std::size_t q=0;q<count;++q) if (place[q].z>den.z-14 && std::hypot((place[q].x-den.x)/f.chamber().wide,(place[q].y-den.y)/f.chamber().deep)<1.12f && place[q].z<den.z+f.chamber().up*1.1f) denned.push_back(q); const auto within=[&] { return denned[std::min(std::size_t(d()*float(denned.size())),denned.size()-1)]; }; const auto slope=[&](std::size_t q) { return unit(normal[q]+P3{0,0,.6f}); }; const auto many=[&](float n) { return int(n*rich); };
    const auto nearby=[&](P3 p, float r, const auto& each) { for (std::size_t q=0;q<count;++q) if (const float l=length(place[q]-p);l<r) each(q,l); };

    const auto mushroom=[&](P3 foot, P3 up, P3 lean, float tall, float r, float stem, float tone) {
            t.now.tone=tone; t.now.stuff=kCap; t.now.colour={.42f,.40f,.36f}; t.now.sway=0; t.now.shine=.22f; std::vector<P3> line; for (int i=0;i<=5;++i) line.push_back(lerp(foot+up*(tall*i/5),foot+lean*(tall*i/5),i/5.f)); t.tube(line,9,[&](float u) { return stem*(1.35f-.55f*u); },[](float u) { return .3f+.7f*u; });
            const P3 head=line.back(); t.now.shine=.75f; t.now.colour={.33f,.30f,.27f}; const float h=r*d(.45f,.85f); t.turned(head-lean*(h*.22f),lean,{{0,h*.98f,.12f},{r*.22f,h*.965f,.12f},{r*.42f,h*.90f,.14f},{r*.62f,h*.77f,.18f},{r*.78f,h*.58f,.24f},{r*.91f,h*.36f,.34f},{r*.98f,h*.18f,.5f},{r,h*.0f,.9f},{r*.93f,-h*.03f,1},{r*.55f,h*.12f,1},{stem,h*.24f,.8f}},tall>1.2f ? 28 : 16,.03f); };
    if (s.kind==Glow && s.life) {
        // Fungi in troops, on the shore, on ledges and in the nook.
        std::vector<P3> troops; const int garden=many(16); for (int i=0;i<6000 && int(troops.size())<many(58)+garden;++i) { const auto q=int(troops.size())<garden && i<2500 ? within() : any(); const P3 p=place[q], n=normal[q]; if (!inside(p) || p.z<.25f || n.z<.35f || open[q]<.35f || p.z>12 || away(p)<1.9f) continue; bool alone=true; for (const P3& o:troops) alone&=length(o-p)>3.2f; if (alone) troops.push_back(p); }
        // Trees of them in the nook: what one comes there for.
        std::vector<P3> trees; for (int i=0;i<3000 && trees.size()<6;++i) { const auto q=within(); const P3 p=place[q]; const float tall=d(2.4f,4.6f)*std::min(slim,1.3f), r=tall*d(.34f,.48f); if (normal[q].z<.6f || away(p)<2.f+r || free(p+P3{0,0,tall})<.6f) continue; bool alone=true; for (const P3& o:trees) alone&=length(o-p)>3.4f; if (!alone) continue; trees.push_back(p); lit(p+P3{0,0,tall*.6f}); const float tone=trees.size()%2 ? .1f : .9f; mushroom(p-P3{0,0,.15f},{0,0,1},unit(P3{d(-.2f,.2f),d(-.2f,.2f),1}),tall,r,r*.10f+.05f,tone); c.lamps.push_back({p+P3{0,0,tall*.72f},3.2f,tone}); }
        for (const P3& o:troops) { const float tone=d(), big=std::pow(d(),2.2f), r0=1.1f+1.6f*big; lit(o+P3{0,0,.7f}); int left=5+int(9*d()); std::vector<std::size_t> spots; nearby(o,r0,[&](std::size_t q, float) { if (normal[q].z>.3f && place[q].z>.12f) spots.push_back(q); }); if (spots.empty()) continue;
            for (;left>0;--left) { const auto q=spots[std::size_t(d()*float(spots.size()-1))]; const float tall=(.18f+(.5f+1.9f*big)*std::pow(d(),1.6f))*slim, r=tall*d(.28f,.52f), stem=r*.16f+.012f; if (away(place[q])<2.1f+r+.9f*tall) continue; const P3 foot=place[q]-normal[q]*.08f, up=slope(q), lean=unit(up+P3{d(-.3f,.3f),d(-.3f,.3f),.4f}); t.now.phase=d(); t.now.tone=std::clamp(tone+d(-.15f,.15f),0.f,1.f);
                mushroom(foot,up,lean,tall,r,stem,t.now.tone); }
            c.lamps.push_back({o+P3{0,0,.5f+.5f*big},.55f+1.5f*big,tone}); }
        for (int i=0,left=many(1100);i<40000 && left>0;++i) { const auto q=left<many(220) ? within() : any(); const P3 p=place[q]; if (normal[q].z>-.45f || p.z<5 || !inside(p) || day[q]>.5f || p.x<-f.high().x) continue; if (noise(p.x*.13f+4,p.y*.13f,s.seed*.7f)<-.05f) continue; c.threads.push_back({p,d(.5f,3.2f)*slim*(.4f+.6f*open[q]),.012f,d()}); --left; }
        std::vector<P3> skies; for (int i=0;i<c.threads.size() && skies.size()<14;i+=7) { const P3 p=c.threads[std::size_t(i)].a; bool alone=true; for (const P3& o:skies) alone&=length(o-p)>8; if (alone) skies.push_back(p); } for (const P3& p:skies) c.lamps.push_back({p-P3{0,0,1.7f},1.6f,.12f});
    }
    if (s.kind==Glow && s.life) {      // ferns where day comes to
        std::vector<std::size_t> spots; for (std::size_t q=0;q<count;++q) if (normal[q].z>.5f && place[q].z>.25f && day[q]>.22f && inside(place[q]) && open[q]>.4f) spots.push_back(q);
        for (int i=many(130);i>0 && !spots.empty();--i) { const auto q=spots[std::size_t(d()*float(spots.size()-1))]; const P3 p=place[q]; if (away(p)<1.9f) continue; lit(p+P3{0,0,.5f}); t.now.stuff=kFringe; t.now.shine=0; t.now.sway=.35f; const float size=(.35f+.85f*d())*slim, k=.75f+.5f*d(); t.now.colour={.07f*k,.16f*k,.035f*k}; const int fronds=6+int(5*d());
            for (int j=0;j<fronds;++j) { const float a=2*kPi*(j+d(-.3f,.3f))/fronds; const P3 out{std::cos(a),std::sin(a),0}, side{-out.y,out.x,0}; t.now.phase=d(); std::vector<P3> line; for (int e=0;e<=9;++e) { const float u=e/9.f; line.push_back(p+out*(size*u)+P3{0,0,size*(1.05f*u-.95f*u*u*u)}); } t.ribbon(line,side,.012f*size,0); for (int e=2;e<=8;++e) for (int w=-1;w<=1;w+=2) { const float u=e/9.f, l=size*.30f*std::sin(kPi*(.12f+.85f*u)); const P3 b=line[std::size_t(e)], tip=b+side*(w*l)+out*(l*.35f)-P3{0,0,l*.22f}; t.ribbon({b,lerp(b,tip,.5f)+P3{0,0,l*.06f},tip},out,l*.17f,0); } } }
    }
    if (s.kind==Ice) {      // icicles in rows, blades of hoarfrost
        for (int i=0,left=many(420);i<30000 && left>0;++i) { const auto q=any(); const P3 p=place[q]; if (normal[q].z>-.35f || p.z<3 || !inside(p) || open[q]<.3f || f.beam(p)>-.6f) continue; const float tall=(.25f+2.6f*std::pow(d(),2.4f))*slim; if (away(p-P3{0,0,tall})<1.5f || free(p-P3{0,0,tall*.8f+.4f})<.1f) continue; lit(p-P3{0,0,tall*.5f+.3f}); t.now.stuff=kClear; t.now.colour={.75f,.88f,.95f}; t.now.sway=0; const float r=.035f+.055f*tall, w=d(0,6); std::vector<P3> line; for (int e=0;e<=7;++e) { const float u=e/7.f; line.push_back(p+P3{.03f*std::sin(u*5+w),.03f*std::cos(u*4+w),.15f-(tall+.15f)*u}); } t.tube(line,7,[&](float u) { return r*(1.02f-u)*(1+.10f*std::sin(u*tall*21)); },shine); --left; }
        for (int i=0,left=16;i<4000 && left>0;++i) { const auto q=within(); const P3 p=place[q], n=normal[q]; const float size=d(1.2f,4.2f)*std::min(slim,1.4f); if (open[q]<.35f || away(p)<size*.6f+1.8f) continue; lit(p+n*1.2f); t.now.stuff=kClear; t.now.colour={.55f,.80f,.95f}; t.now.sway=0; for (int e=5+int(6*d());e>0;--e) { const P3 a=unit(n+P3{d(-.8f,.8f),d(-.8f,.8f),d(-.2f,.7f)}); const float tall=size*d(.35f,1), w=tall*d(.05f,.10f); if (away(p+a*tall)<1.7f+w) continue; t.prism(p-a*(w*2.6f+.1f*tall),a,w,tall*1.1f+w*2.6f,d(0,6)); } --left; }      // the nook: ice that grew as crystals
        for (int i=0,left=many(300);i<30000 && left>0;++i) { const auto q=any(); const P3 p=place[q], n=normal[q]; if (n.z>.2f || !inside(p) || p.z<1 || open[q]<.45f || noise(p.x*.3f,p.y*.3f,p.z*.3f)<.18f || away(p)<1.4f) continue; lit(p+n*.4f); t.now.stuff=kClear; t.now.colour={.80f,.90f,.96f}; for (int e=0;e<5;++e) t.prism(p-n*.05f,unit(n+P3{d(-.8f,.8f),d(-.8f,.8f),d(-.8f,.8f)}),d(.02f,.05f),d(.12f,.5f),d(0,6),.25f); --left; }
    }
    if (s.kind==Crystal) {
        std::vector<P3> nests; const auto grown=[&](float size, int least, int most, bool floor, bool deep=false) { for (int i=0;i<4000;++i) { const auto q=deep ? within() : any(); const P3 p=place[q], n=normal[q]; if (!inside(p) || (floor ? n.z<.1f : n.z<-.92f) || open[q]<.4f || f.beam(p)>0 || away(p)<size*.35f+1.6f) continue; bool alone=true; for (const P3& o:nests) alone&=length(o-p)>size*.65f; if (!alone) continue; nests.push_back(p);
                lit(p+n*1.2f); const float tone=d(), shone=std::pow(d(),2.f); t.now.stuff=kPrism; t.now.tone=tone; t.now.sway=0; t.now.shine=deep ? .95f : .45f+.5f*shone; for (int e=least+int((most-least+1)*d());e>0;--e) { const float tall=size*(.35f+.65f*d())*slim, r=tall*d(.045f,.095f); P3 a=unit(n+P3{d(-.75f,.75f),d(-.75f,.75f),d(-.4f,.6f)}); P3 tip=p+a*tall; if (away(tip)<r+1.6f || away(lerp(p,tip,.6f))<r+1.6f) continue; t.now.phase=d(); t.now.colour=P3{.55f,.52f,.58f}*d(.8f,1.1f); const float root=r*2.6f+.12f*tall; if (free(p-a*root)>-r*.9f) continue; t.prism(p-a*root,a,r,tall+root,d(0,6)); } c.lamps.push_back({p+n*(size*.4f),.25f+1.5f*(deep ? 1.f : shone)*std::min(size/4,1.f),tone}); return; } };
        for (int i=0;i<7;++i) grown(d(4.5f,8),4,7,i%2!=0,true); for (int i=many(24);i>0;--i) grown(d(.6f,1.8f),7,13,false,true);      // the nook is a druse
        for (int i=0;i<12;++i) grown(d(8,13),2,4,i%3!=0); for (int i=many(26);i>0;--i) grown(d(2.5f,5),4,8,false); for (int i=many(110);i>0;--i) grown(d(.6f,1.5f),7,13,false); if (c.lamps.size()>70) { std::sort(c.lamps.begin(),c.lamps.end(),[](const Lamp& a, const Lamp& b) { return a.power>b.power; }); c.lamps.resize(70); }
    }
    if (wet(s.kind)) {
        const auto pick=[&](auto good) { for (int i=0;i<3000;++i) { const auto q=any(); if (inside(place[q]) && open[q]>.35f && good(place[q],normal[q],day[q])) return std::int64_t(q); } return std::int64_t(-1); };
        const auto warm=[&](float k) { const P3 of[]{{.55f,.10f,.07f},{.60f,.27f,.05f},{.42f,.09f,.32f},{.62f,.47f,.22f},{.12f,.30f,.36f},{.52f,.18f,.24f}}; return of[std::size_t(d()*5.99f)]*k; };
        const auto spray=[&](P3 at, P3 up, int blades, float tall, float wide, float lean, float sway) { for (int e=0;e<blades;++e) { const float a=d(0,2*kPi), h=tall*d(.6f,1.15f), l=lean*d(.4f,1.2f); const P3 out{std::cos(a),std::sin(a),0}; t.now.phase=d(); t.now.sway=sway; t.ribbon({at-up*.05f,at+up*(h*.4f)+out*(h*l*.18f),at+up*(h*.75f)+out*(h*l*.5f),at+up*h+out*(h*l)},{-out.y,out.x,0},wide); } };
        // What only one belt of the sea has.
        const auto depths=[&] {
            if (s.kind==Kelp) {
                // The weed: a stalk from the bed to the surface, blades with a float at the foot of each.
                for (int i=0,left=many(210);i<9000 && left>0;++i) { const auto q=any(); const P3 p=place[q]; if (normal[q].z<.55f || !inside(p) || f.away(p,true)<2.8f || noise(p.x*.06f+3,p.y*.06f,s.seed*.31f)<-.16f) continue; const float tall=std::min(f.top()-1-p.z,d(20,37)), a=d(0,6), b=d(0,6), bend=d(.5f,1.6f); t.now.sun=255; t.now.stuff=kFringe; t.now.shine=0; t.now.tone=d(); const float k=d(.75f,1.25f); t.now.colour=P3{.21f,.17f,.030f}*k; t.now.phase=d(); std::vector<P3> line; for (int e=0;e<=16;++e) { const float u=e/16.f; line.push_back(p+P3{bend*std::sin(u*5+a),bend*std::cos(u*4+b),tall*u-.15f}); } const float phase=t.now.phase; t.now.sway=1; t.now.day=150; t.tube(line,4,[&](float u) { return .05f*(1.2f-.6f*u); },shine);
                    if (left%4==0) for (float z=3+2*d();z<tall-3;z+=d(1.1f,2.6f)) { const float v=z/tall*16; const int j=std::min(int(v),15); const float g=d(0,6), e=d(.09f,.19f); const auto from=t.points.size(); const float shone=t.now.shine; t.now.stuff=kCoral; t.now.shine=.8f; const P3 o=lerp(line[std::size_t(j)],line[std::size_t(j+1)],v-j)+P3{std::cos(g),std::sin(g),0}*(e+.04f); t.turned(o-P3{0,0,e},{0,0,1},{{0,0,1},{e*.8f,e*.5f,1},{e,e,1},{e*.7f,e*1.6f,1},{0,e*2,1}},6); t.now.shine=shone; t.now.stuff=kFringe; for (auto i=from;i<t.points.size();++i) t.points[i].own[1]=Things::byte(z/tall); if (c.lamps.size()<90 && d()<.3f) c.lamps.push_back({o,.6f,t.now.tone}); }
                    const int blades=int(tall*2.1f); for (int e=2;e<blades;++e) { const float u=float(e)/blades, v=u*16; const int j=std::min(int(v),15); const P3 at=lerp(line[std::size_t(j)],line[std::size_t(j+1)],v-j); const float g=a+e*2.4f, l=d(1.1f,2.5f)*(1.1f-.45f*u); const P3 out{std::cos(g),std::sin(g),0}; const auto from=t.points.size(); t.now.day=Things::root((.35f+.75f*u*u),kDayMost); t.now.colour=P3{.25f,.21f,.032f}*(k*(.7f+.6f*u)); t.ribbon({at,at+out*(l*.35f)+P3{0,0,l*.10f},at+out*(l*.7f)-P3{0,0,l*.05f},at+out*l-P3{0,0,l*.32f}},{-out.y,out.x,0},.11f+.05f*l); for (auto o=from;o<t.points.size();++o) t.points[o].own[1]=Things::byte(u); } t.now.phase=phase; --left; }
                for (int i=many(2600);i>0;--i) { const auto q=any(); const P3 p=place[q]; if (normal[q].z<.6f || !inside(p) || noise(p.x*.14f,p.y*.14f,8)<-.05f) continue; lit(p+P3{0,0,.4f}); t.now.stuff=kFringe; t.now.shine=0; t.now.tone=d(); t.now.colour=(d()<.75f ? P3{.10f,.19f,.045f} : P3{.30f,.07f,.055f})*d(.6f,1.3f); spray(p,slope(q),4,d(.35f,1.1f),.022f,.5f,.35f); }
            }
            if (s.kind==Garden) {
                // Trees that shine, veils under their hoods; tulips and grass of light on every shelf.
                std::vector<P3> trees; for (int i=0;i<9000 && int(trees.size())<many(34);++i) { const auto q=any(); const P3 p=place[q]; const float tall=d(3.5f,12.5f)*std::min(slim,1.35f), r=tall*d(.20f,.34f); if (normal[q].z<.62f || !inside(p) || f.away(p,true)<r+2.4f || p.z>24 || free(p+P3{0,0,tall})<1.2f) continue; bool alone=true; for (const P3& o:trees) alone&=length(o-p)>r+3.2f; if (!alone) continue; trees.push_back(p); lit(p+P3{0,0,tall*.7f}); const float tone=noise(p.x*.05f,p.y*.05f,s.seed*.7f)>0 ? d(0,.25f) : d(.75f,1); const P3 lean=unit(P3{d(-.22f,.22f),d(-.22f,.22f),1}); mushroom(p-P3{0,0,.3f},{0,0,1},lean,tall,r,r*.09f+.08f,tone);
                    const P3 head=p+lean*(tall-.3f); t.now.stuff=kFringe; for (int e=0;e<16;++e) { const float a=2*kPi*e/16, w=e&1 ? .92f : .55f, l=tall*d(.22f,.5f); const P3 out{std::cos(a),std::sin(a),0}; std::vector<P3> line; for (int g=0;g<=6;++g) { const float u=g/6.f; line.push_back(head+out*(r*w*(1-.12f*u))+P3{.08f*std::sin(u*6+e),.08f*std::cos(u*5+e),-l*u-.05f*r}); } t.now.colour={.10f,.12f,.16f}; t.now.shine=.8f; t.now.sway=.7f; t.now.phase=d(); t.ribbon(line,{-out.y,out.x,0},e&1 ? .025f : .07f); } if (c.lamps.size()<100) c.lamps.push_back({p+P3{0,0,tall*.72f},2.4f+.55f*tall,tone}); }
                for (int i=many(520);i>0;--i) { const auto q=any(); const P3 p=place[q]; if (normal[q].z<.5f || !inside(p) || away(p)<1.8f || noise(p.x*.13f,p.y*.13f,4)<-.1f) continue; lit(p+P3{0,0,.6f}); t.now.stuff=kCoral; t.now.sway=0; t.now.shine=d(.5f,1); t.now.tone=noise(p.x*.06f,p.y*.06f,9)>0 ? d(0,.3f) : d(.7f,1); t.now.phase=d(); t.now.colour=warm(.5f); const float h=d(.35f,1.5f)*slim, r=h*d(.10f,.2f); t.turned(p-P3{0,0,.1f},slope(q),{{r*.35f,0,.03f},{r*.3f,h*.5f,.08f},{r*.8f,h*.72f,.35f},{r*1.15f,h,1},{r*.8f,h*.9f,.9f},{0,h*.7f,.6f}},9,.06f); if (h>1.2f && c.lamps.size()<120) c.lamps.push_back({p+P3{0,0,h},.5f,t.now.tone}); }
                for (int i=many(2400);i>0;--i) { const auto q=any(); const P3 p=place[q]; if (normal[q].z<.55f || !inside(p) || noise(p.x*.10f+5,p.y*.10f,2)<0) continue; lit(p+P3{0,0,.3f}); t.now.stuff=kFringe; t.now.shine=d(.25f,.6f); t.now.tone=noise(p.x*.06f,p.y*.06f,9)>0 ? .1f : .9f; t.now.colour={.03f,.07f,.09f}; spray(p,slope(q),4,d(.25f,.8f),.016f,.6f,.3f); }
                for (int i=0,left=many(260);i<20000 && left>0;++i) { const auto q=any(); const P3 p=place[q]; if (normal[q].z>-.3f || p.z<9 || !inside(p)) continue; c.threads.push_back({p,d(2,8),.016f,d()}); --left; }
            }
            if (s.kind==Vents) {
                for (const P3& v:f.vents()) for (int e=many(26);e>0;--e) { const float a=d(0,2*kPi), g=d(1.6f,5.5f); const float x=v.x+std::cos(a)*g, y=v.y+std::sin(a)*g; const P3 p{x,y,f.ground(x,y)}; if (away(p)<1.6f || free(p+P3{0,0,.7f})<.2f) continue; t.now.day=0; t.now.sun=0; t.now.sway=0; const float h0=d(.5f,1.9f)*slim; for (int k=4+int(6*d());k>0;--k) { const float h=h0*d(.6f,1.1f), r=.035f+.02f*h; const P3 foot=p+P3{d(-.35f,.35f),d(-.35f,.35f),-.1f}, up=unit(P3{d(-.35f,.35f),d(-.35f,.35f),1}); t.now.phase=d(); t.now.tone=.2f; t.now.shine=0; t.now.stuff=kCoral; t.now.colour={.62f,.60f,.54f}; t.turned(foot,up,{{r,0,0},{r*1.1f,h*.5f,0},{r*1.25f,h,0}},7); t.now.stuff=kFringe; t.now.shine=.35f; t.now.sway=.5f; t.now.colour={.62f,.035f,.03f}; spray(foot+up*h,up,5,h*.34f+.12f,.028f,.7f,.3f); t.now.sway=0; } }
                for (int i=many(1100);i>0;--i) { const auto q=any(); const P3 p=place[q]; if (normal[q].z<.4f || !inside(p) || noise(p.x*.12f+2,p.y*.12f,6)<.05f) continue; t.now.day=0; t.now.sun=0; t.now.stuff=kFringe; t.now.shine=d(.3f,.8f); t.now.tone=d(0,.35f); t.now.colour={.05f,.08f,.09f}; spray(p,slope(q),4,d(.2f,.6f),.014f,.6f,.3f); }
            }
            if (s.kind==Abyss) {
                // Whips and fans along the lip, chains of light that hang in the open water.
                for (int i=many(800);i>0;--i) { const auto q=any(); const P3 p=place[q], n=normal[q]; if (n.z<-.2f || !inside(p) || p.x>58 || p.z<-80 || away(p)<1.9f || (p.x<-26 && d()<.8f)) continue; lit(p+n*.6f); t.now.stuff=kFringe; t.now.shine=d(.35f,.9f); t.now.tone=p.z<-8 ? d(.6f,1) : d(0,.4f); t.now.colour={.10f,.05f,.07f}; t.now.sway=.8f; t.now.phase=d(); const float h=d(1.2f,5.5f)*slim, a=d(0,6); const P3 up=unit(n*.8f+P3{0,0,.8f}); std::vector<P3> line; for (int e=0;e<=9;++e) { const float u=e/9.f; line.push_back(p+up*(h*u)+P3{std::sin(u*5+a),std::cos(u*4+a),0}*(.16f*h*u)); } t.ribbon(line,unit(cross(up,P3{std::cos(a),std::sin(a),.1f})),.03f+.008f*h); if (h>3 && c.lamps.size()<150) c.lamps.push_back({p+up*(h*.6f),2.6f,t.now.tone}); }
                for (int i=many(46);i>0;--i) { const P3 p{d(16,84),d(-70,80),d(-34,22)}; const float l=d(12,42); if (free(p)<4 || free(p-P3{0,0,l})<3 || f.away(p)<3) continue; c.threads.push_back({p,l,.055f,d()}); }
            }
            // Shoals: the shader leads each fish round by the two bytes that name it.
            if (s.kind!=Vents) for (int g=0;g<(s.kind==Abyss ? 8 : 12);++g) {
                // A ring of open water for each shoal; without one the shoal stays away.
                Shoal h{}; for (int e=0;e<120 && h.wide==0;++e) { const float wide=d(3,s.kind==Abyss ? 13 : 7.5f); P3 p{d(-30,36),d(-32,32),d(3,f.top()-7)}; if (s.kind==Abyss) p={d(-14,52),d(-34,50),d(-46,14)}; bool clear=free(p)>.8f; for (int a=0;a<12 && clear;++a) clear=free(p+P3{std::cos(a*kPi/6),std::sin(a*kPi/6),0}*wide)>1.5f; if (clear) h={p,wide}; }
                if (h.wide==0) continue; const auto id=c.shoals.size(); c.shoals.push_back(h); for (int i=many(20+5*h.wide);i>0;--i) { t.now.stuff=kFish; t.now.sway=0; t.now.day=Things::root(s.kind==Kelp ? .9f : .5f,kDayMost); t.now.glow=0; t.now.sun=s.kind==Kelp ? 200 : 0; t.now.tone=(id+.5f)/255; t.now.phase=(i+.5f)/255; t.now.shine=s.kind==Kelp ? 0 : .8f; const float l=.13f+.10f*dice(s.seed,900u+g); const P3 tint_[]{{.55f,.42f,.12f},{.30f,.45f,.55f},{.60f,.24f,.12f},{.45f,.47f,.50f}}; t.now.colour=tint_[g%4]; const auto a=t.point({l,0,0},{0,0,1},.2f), b=t.point({0,l*.16f,l*.05f},{0,1,.3f},.6f), e=t.point({0,-l*.16f,l*.05f},{0,-1,.3f},.6f), h=t.point({.1f*l,0,l*.36f},{0,0,1},.3f), k=t.point({.1f*l,0,-l*.30f},{0,0,-1},.3f), m=t.point({-l*.75f,0,0},{0,0,1},1), u=t.point({-l*1.25f,0,l*.33f},{0,1,0},1), v=t.point({-l*1.25f,0,-l*.33f},{0,1,0},1); for (const auto& q:{std::array{a,b,h},std::array{a,h,e},std::array{a,k,b},std::array{a,e,k},std::array{m,h,b},std::array{m,e,h},std::array{m,b,k},std::array{m,k,e},std::array{m,u,v}}) t.tri(q[0],q[1],q[2]); } }
        };
        if (s.life) {
            // Corals: bushes, fans, tubes, cushions; the farther from the day the more of them shine by themselves.
            for (int i=many(s.kind==Vents ? 90 : s.kind==Garden ? 420 : s.kind==Kelp ? 300 : s.kind==Abyss ? 420 : 260),garden=many(s.kind==Vents ? 20 : 60);i>0;--i) { const bool in=i<=garden; const auto q0=in ? [&] { for (int e=0;e<400;++e) { const auto q=within(); if (normal[q].z>-.1f && away(place[q])>2.2f) return std::int64_t(q); } return std::int64_t(-1); }() : pick([&](P3 p, P3 n, float) { return n.z>-.1f && p.z<f.top()*.7f && (s.kind!=Abyss || (p.z>-70 && p.x<60)) && noise(p.x*.12f,p.y*.12f,p.z*.12f+5)>-.12f && away(p)>2; }); if (q0<0) break; const auto q=std::size_t(q0); const P3 p=place[q], n=slope(q); lit(p+n*.8f); const float dark=1-ease(day[q]*3), what=d(); t.now.stuff=kCoral; t.now.colour=warm(d(.7f,1.1f)); t.now.phase=d(); t.now.tone=d(); t.now.shine=(d()<(s.kind==Kelp ? .08f : s.kind==Garden ? .85f : .35f+.4f*dark) ? .75f : .06f); t.now.sway=0; const float size=(.5f+1.5f*std::pow(d(),1.8f))*std::min(slim,1.3f); if (in && s.kind!=Kelp) t.now.shine=.85f; if (t.now.shine>.5f && c.lamps.size()<(in ? 90u : 60u)) { bool alone=true; for (const auto& l:c.lamps) alone&=length(l.at-p)>4; if (alone) c.lamps.push_back({p+n*size*.8f,.5f+.4f*size,t.now.tone}); }
                if (what<.42f) { struct Bough { P3 at, to; float r, tall; int left; }; std::vector<Bough> list; for (int e=3+int(3*d());e>0;--e) list.push_back({p-n*.05f,unit(n+P3{d(-.8f,.8f),d(-.8f,.8f),d(0,.6f)}),size*.065f,size*d(.35f,.55f),3}); while (!list.empty()) { const Bough b=list.back(); list.pop_back(); const P3 end=b.at+b.to*b.tall, m=lerp(b.at,end,.5f)+P3{d(-.06f,.06f),d(-.06f,.06f),.05f}*b.tall; const int left=b.left; t.tube({b.at,m,end},6,[&](float u) { return b.r*(1-.32f*u)*(left ? 1 : 1-.5f*u*u); },[&](float u) { return left ? .08f : .15f+.85f*u*u; }); if (left) for (int e=0;e<2;++e) list.push_back({end,unit(b.to+P3{d(-.75f,.75f),d(-.75f,.75f),d(-.1f,.6f)}),b.r*.72f,b.tall*d(.6f,.85f),left-1}); } }
                else if (what<.62f) { const float a=d(0,kPi); const P3 side{std::cos(a),std::sin(a),0}, face=unit(cross(side,n)); t.now.stuff=kFringe; t.now.sway=.25f; t.now.shine*=.5f; for (int e=-7;e<=7;++e) { const float b=e*.155f; std::vector<P3> line; const float l=size*1.25f*(1-.018f*e*e); for (int g=0;g<=7;++g) { const float u=g/7.f, h=b*(.35f+.65f*u); line.push_back(p+n*(l*u*std::cos(h))+side*(l*u*std::sin(h))+face*(.05f*size*std::sin(u*6+e))); } t.ribbon(line,side,size*.055f); } }
                else if (what<.82f) for (int e=3+int(5*d());e>0;--e) { const P3 o=p+P3{d(-.4f,.4f),d(-.4f,.4f),0}*size, a=unit(n+P3{d(-.3f,.3f),d(-.3f,.3f),.3f}); const float h=size*d(.4f,1.1f), r=h*d(.12f,.18f); t.turned(o-a*.15f,a,{{r*.7f,0,.05f},{r*.95f,h*.4f,.1f},{r*1.12f,h*.85f,.35f},{r*1.05f,h,1},{r*.8f,h*.99f,1},{r*.6f,h*.7f,.5f},{0,h*.5f,.2f}},12,.05f); }
                else { const float r=size*.55f; t.turned(p-n*(r*.3f),n,{{r*.95f,0,.05f},{r,r*.35f,.1f},{r*.86f,r*.72f,.2f},{r*.5f,r*.98f,.35f},{0,r*1.08f,.4f}},20,.04f); } }
            for (int i=s.kind==Deep ? many(170) : 0;i>0;--i) { const auto q0=pick([&](P3 p, P3 n, float k) { return n.z>.55f && k>.10f && away(p)>1.6f && noise(p.x*.2f+9,p.y*.2f,3)>-.05f; }); if (q0<0) break; const P3 p=place[std::size_t(q0)]; lit(p+P3{0,0,1.5f}); t.now.stuff=kFringe; t.now.shine=.06f; t.now.sway=1; t.now.phase=d(); t.now.tone=d(); t.now.colour=P3{.13f,.17f,.035f}*d(.7f,1.3f); const float tall=std::min(d(1.5f,6.5f),std::max(free(p+P3{0,0,1.5f})*3,1.5f)), a=d(0,kPi); const P3 side{std::cos(a),std::sin(a),0}; std::vector<P3> line; for (int e=0;e<=12;++e) { const float u=e/12.f; line.push_back(p+P3{.16f*std::sin(u*7+a),.16f*std::cos(u*6+a),tall*u-.1f}); } t.ribbon(line,side,.035f+.006f*tall); for (int e=2;e<=11;++e) { const P3 b=line[std::size_t(e)]; const float l=.45f*std::sin(kPi*e/13.f)+.15f, g=a+e*1.9f; const P3 out{std::cos(g),std::sin(g),0}; const auto from=t.points.size(); t.ribbon({b,b+out*(l*.6f)+P3{0,0,l*.25f},b+out*l-P3{0,0,l*.05f}},{-out.y,out.x,0},.075f); for (auto j=from;j<t.points.size();++j) t.points[j].own[1]=Things::byte(e/12.f); } }
            depths();
            // Jellies: bells that beat; the shader carries each as a whole by its phase.
            for (int i=many(s.kind==Kelp ? 16 : s.kind==Vents ? 10 : s.kind==Deep ? 34 : 54);i>0;--i) { P3 p{}; bool good=false; const bool wide=atSea(s.kind); for (int e=0;e<80 && !good;++e) { p={i<=many(9) ? den.x+d(-7,8) : d(f.low().x+6,den.x),i<=many(9) ? den.y+d(-7,7) : d(-24,24),d(2.5f,f.top()*.72f)}; if (wide) { p={d(-46,52),d(-46,46),d(2.5f,26)}; if (s.kind==Abyss) { p.x=d(-8,74); p.z=d(-70,16); } } good=free(p)>2.6f && away(p)>1.4f; } if (!good) continue; lit(p); t.now.stuff=kJelly; t.now.sway=0; t.now.shine=d(.5f,1); t.now.tone=d(); t.now.phase=d(); t.now.colour={.5f,.55f,.62f}; const float r=(.16f+.55f*std::pow(d(),2.f))*(s.kind==Garden || s.kind==Abyss ? (i%6==0 ? 3.6f : 1.5f) : 1.f); t.turned(p,{0,0,1},{{0,r*.85f,.5f},{r*.45f,r*.77f,.35f},{r*.82f,r*.45f,.35f},{r,r*.05f,.8f},{r*.9f,-r*.12f,1},{r*.62f,r*.18f,.5f},{0,r*.45f,.9f}},18,.03f); for (int e=0;e<9;++e) { const float a=2*kPi*e/9, w=e%3==0 ? .35f : .8f; std::vector<P3> line; const float l=r*d(2.2f,4.6f); for (int g=0;g<=8;++g) { const float u=g/8.f; line.push_back(p+P3{std::cos(a)*r*w*(1-.3f*u)+.10f*r*std::sin(u*9+e),std::sin(a)*r*w*(1-.3f*u)+.10f*r*std::cos(u*8+e),-l*u}); } t.now.sway=.6f; t.ribbon(line,{-std::sin(a),std::cos(a),0},e%3==0 ? r*.10f : r*.018f,1); t.now.sway=0; } if (c.lamps.size()<105 && r>.3f) c.lamps.push_back({p,.35f,t.now.tone}); }
        }
        for (const P3& v:f.vents()) { c.lamps.push_back({v+P3{0,0,1.4f},60,1}); for (int e=0;e<5;++e) { const float a=e*1.257f+v.x; const P3 q{v.x+4.2f*std::cos(a),v.y+4.2f*std::sin(a),0}; c.lamps.push_back({{q.x,q.y,f.ground(q.x,q.y)+1.2f},7,1}); } } c.vents=f.vents();
    }

    // ----- light of what shines, and everything into one list ----------------------------------------------------------------------------------------------------
    const auto glowAt=[&](P3 p, P3 n) { const bool any=n.x>8; float sum=0, tone=0; for (const auto& l:c.lamps) { const P3 e=l.at-p; const float r=length(e); if (r>13) continue; const float k=l.power*(any ? .6f : std::max((dot(n,e)/std::max(r,.05f)+.3f)/1.3f,0.f))/(r*r+.7f)*ease((13-r)/4); if (k<.0025f || (r>1.6f && !sees(p+(any ? P3{} : n*.3f),l.at,.5f,.5f))) continue; sum+=k; tone+=k*l.tone; } return std::pair{sum,sum>0 ? tone/sum : .5f}; };
    c.points.reserve(count+t.points.size()); for (std::size_t q=0;q<count;++q) { const P3 p=place[q], n=normal[q]; const bool sky=!atSea(s.kind) && n.z<-.5f && p.z>hi.z-1-step*1.6f; const auto [glow,tone]=glowAt(p,n); c.points.push_back({{p.x,p.y,p.z},{Things::byte(n.x*.5f+.5f),Things::byte(n.y*.5f+.5f),Things::byte(n.z*.5f+.5f),std::uint8_t(sky ? kSky : kRock)},{Things::byte(.5f+.5f*noise(p.x*.10f,p.y*.10f,p.z*.10f)),Things::byte(ease((p.z-f.ground(p.x,p.y)-.1f)/1.1f)),0,255},{Things::root(day[q],kDayMost),Things::root(glow,kGlowMost),Things::byte(sunAt(p,n)),Things::byte(open[q])},{0,0,0,Things::byte(tone)}}); }
    { P3 last{1e9f,0,0}; std::uint8_t glow=0; for (auto& p:t.points) { const P3 q{p.at[0],p.at[1],p.at[2]}; if (p.n[3]==kFish) { p.l[1]=0; continue; } if (length(q-last)>.7f) { last=q; glow=Things::root(glowAt(q,{9,0,0}).first,kGlowMost); } p.l[1]=glow; } }
    if (s.kind==Kelp) { const float z=f.top(), e=f.reach()/12; const auto b=std::uint32_t(c.points.size()); for (int j=0;j<=24;++j) for (int i=0;i<=24;++i) c.points.push_back({{(i-12)*e,(j-12)*e,z},{128,128,0,kSky},{0,0,0,255},{255,0,255,255},{0,0,0,0}}); for (std::uint32_t j=0;j<24;++j) for (std::uint32_t i=0;i<24;++i) for (const auto k:{0u,1u,26u,0u,26u,25u}) c.index.push_back(b+j*25+i+k); }      // the surface from below
    const auto base=std::uint32_t(c.points.size()); c.points.insert(c.points.end(),t.points.begin(),t.points.end()); for (const auto i:t.index) c.index.push_back(base+i);
    for (int i=0,left=many(atSea(s.kind) ? 3600 : s.kind==Deep ? 2600 : 1300);i<60000 && left>0;++i) { P3 p{d(lo.x+4,hi.x-3),d(lo.y+3,hi.y-3),d(s.kind==Deep ? -2.f : .3f,f.top())}; if (atSea(s.kind)) { p.x=d(-44,s.kind==Abyss ? 62 : 44); p.y=d(-44,44); if (s.kind==Abyss) p.z=d(-56,24); } if (free(p)<.4f) continue; if (!wet(s.kind) && f.beam(p)<-2 && d()<.6f) continue; c.motes.push_back(p); --left; }
    return c;
}

/// As bytes from the worker to the page.
inline void pack(const Place& c, std::vector<std::uint8_t>& out) {
    const std::uint32_t n[9]{std::uint32_t(c.points.size()),std::uint32_t(c.index.size()),std::uint32_t(c.lamps.size()),std::uint32_t(c.threads.size()),std::uint32_t(c.motes.size()),c.spec.seed,std::uint32_t(c.spec.code()),std::uint32_t(c.vents.size()),std::uint32_t(c.shoals.size())}; const auto put=[&](const void* p, std::size_t size) { if (!size) return; const std::size_t at=out.size(); out.resize(at+size); std::memcpy(out.data()+at,p,size); };
    put(n,sizeof n); put(c.points.data(),c.points.size()*sizeof(Point)); put(c.index.data(),c.index.size()*4); put(c.lamps.data(),c.lamps.size()*sizeof(Lamp)); put(c.threads.data(),c.threads.size()*sizeof(Thread)); put(c.motes.data(),c.motes.size()*sizeof(P3)); put(c.vents.data(),c.vents.size()*sizeof(P3)); put(c.shoals.data(),c.shoals.size()*sizeof(Shoal));
}
inline bool unpack(const std::uint8_t* p, std::size_t size, Place& c) {
    std::uint32_t n[9]; if (size<sizeof n) return false; std::memcpy(n,p,sizeof n); if (sizeof n+std::size_t(n[0])*sizeof(Point)+std::size_t(n[1])*4+std::size_t(n[2])*sizeof(Lamp)+std::size_t(n[3])*sizeof(Thread)+(std::size_t(n[4])+n[7])*sizeof(P3)+std::size_t(n[8])*sizeof(Shoal)!=size) return false; p+=sizeof n; c.spec=Spec::of(n[5],int(n[6]));
    const auto get=[&](auto& list, std::size_t count) { list.resize(count); const std::size_t s=count*sizeof(list[0]); if (s) std::memcpy(static_cast<void*>(list.data()),p,s); p+=s; }; get(c.points,n[0]); get(c.index,n[1]); get(c.lamps,n[2]); get(c.threads,n[3]); get(c.motes,n[4]); get(c.vents,n[7]); get(c.shoals,n[8]); return true;
}
} // namespace genesis::world::grotto
