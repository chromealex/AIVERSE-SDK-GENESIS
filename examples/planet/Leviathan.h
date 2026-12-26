#pragma once
// Giants of the deep of worlds the model gives sea animals to (docs/leviathans.md): who they are there and how one comes by. No renderer here.
//
//   auto kinds=Leviathan::of({.gravity=9.1,.middleC=12,.seed=7});     what lives in these seas, the same for the same planet
//   LeviathanWay way; way.call(kind,{0,-600,0},heading,60,luck);      one sets out for whoever is at that place
//   way.step(dt,eye,bed);  way.spine(out)                             it swims; its middle line from the nose back
//
// Invented by us: their shapes, their light, how they behave. Taken from the planet: length by the cold of the water, fins by its gravity, colours by its number.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

namespace genesis::planet {

struct Leviathan {
    /// Grazer: an old lizard of the sea that strains the water through long teeth, with four flippers and plates along its back. Ribbon: a hunter as long as a street, one fin all along it. Bell: a drifting dome with a curtain of threads.
    enum Plan { Grazer, Ribbon, Bell };
    struct Sea { double gravity=9.81, middleC=15; std::uint32_t seed=1; };
    struct Kind {
        Plan plan=Grazer; double length=100, speed=3, beat=9;          // metres, metres a second, seconds of one stroke
        double fins=1, stout=1;                                        // against the plain drawing of LeviathanBody.h
        std::array<float,3> skin{}, belly{}, glow{}, accent{};         // linear
        double wide() const { return length*(plan==Grazer ? .105*stout : plan==Ribbon ? .030*stout : .17*stout); }     // half of it, without fins
        /// How far from whoever looks its middle line goes by.
        double berth() const { return plan==Ribbon ? wide()+length*.10+16 : plan==Grazer ? wide()+length*.16*fins+18 : wide()+24; }
    };
    /// Where they live: a bed at least so deep, and the eye so far under the waves.
    static constexpr double kBed=350, kDepth=220;

    static double part(std::uint32_t seed, std::uint32_t salt) { std::uint32_t h=seed*0x9E3779B1u^salt*0x85EBCA77u; h=(h^h>>15)*0x2C1B3C6Du; h=(h^h>>12)*0x297A2D39u; h^=h>>15; return h/4294967296.; }
    static double mix(double a, double b, double t) { return a+(b-a)*t; }
    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }

    static std::vector<Kind> of(const Sea& sea) {
        // Large bodies keep warm and go long without food, so in cold seas they are larger. In water nobody carries his weight; but a heavy planet sinks what is not
        // held up by fins, so those are wider there.
        const double cold=std::clamp(1.18-.014*sea.middleC,.72,1.3), g=std::clamp(sea.gravity/9.81,.2,3.), fins=std::clamp(.78+.22*g,.8,1.4);
        static constexpr std::array<std::array<float,3>,5> skins{{{.030f,.045f,.060f},{.070f,.022f,.026f},{.050f,.042f,.075f},{.026f,.055f,.050f},{.085f,.060f,.045f}}};
        static constexpr std::array<std::array<float,3>,5> glows{{{.06f,.75f,1.f},{.10f,1.f,.62f},{.34f,.66f,1.35f},{.05f,.92f,.88f},{.72f,.50f,1.45f}}}, warm{{{1.f,.46f,.10f},{1.f,.22f,.34f},{1.f,.70f,.22f},{.86f,.28f,.95f},{.55f,1.f,.35f}}};
        const auto pick=[&](std::uint32_t salt) { return std::size_t(part(sea.seed,salt)*4.999); };
        std::vector<Kind> all; const std::size_t hue=pick(1), tint=pick(2), hot=pick(3);
        for (int i=0;i<3;++i) {
            // The filterer needs the rich water of cold seas, the drifting dome lives on little in warm ones; the hunter is wherever they are.
            if (i==Grazer && sea.middleC>26) continue;
            if (i==Bell && sea.middleC<2) continue;
            const auto luck=[&](std::uint32_t salt) { return part(sea.seed,salt+std::uint32_t(i)*16); };
            Kind k; k.plan=Plan(i); const double base=i==Grazer ? 118 : i==Ribbon ? 205 : 150;
            k.length=std::round(base*cold*mix(.86,1.18,luck(20))); k.stout=mix(.88,1.14,luck(21)); k.fins=fins*mix(.92,1.1,luck(22));
            k.speed=i==Grazer ? mix(2.6,3.4,luck(23)) : i==Ribbon ? mix(4.2,5.6,luck(23)) : mix(.8,1.1,luck(23));
            // A body moves some fifth of its length a stroke, the dome a fifteenth.
            k.beat=i==Bell ? 9*std::sqrt(k.length/150) : k.length*(i==Grazer ? .24 : .17)/k.speed;
            const auto& s=skins[(tint+std::size_t(i)*2)%5]; k.skin=s; for (std::size_t c=0;c<3;++c) k.belly[c]=float(std::min(1.,s[c]*2.1+.05));
            k.glow=glows[(hue+std::size_t(i))%5]; k.accent=warm[(hot+std::size_t(i)*3)%5]; all.push_back(k);
        }
        return all;
    }
};

/// One of them on its way past an eye. Places: metres east, over the sea, north of a point of the sea near by.
class LeviathanWay {
public:
    using V3=std::array<double,3>;
    using Bed=std::function<double(double, double)>;        // height of the bed over the sea there
    enum State { Away, Comes, Rounds, Leaves };
    static constexpr int kSpine=40;

    State state() const { return state_; }
    const Leviathan::Kind& kind() const { return kind_; }
    const V3& nose() const { return at_; }
    double turns() const { return stroke_; }               // strokes since it set out
    double clock() const { return clock_; }

    /// It sets out for an eye, from `far` metres before it, `heading` (radians from north to the east) off the look. False: the bed leaves no room for it.
    bool call(const Leviathan::Kind& k, V3 eye, double heading, double far, double luck, const Bed& bed) {
        kind_=k; const double side=luck<.5 ? -1 : 1, deep=clear(k);
        side_=side; luck_=luck; clock_=stroke_=left_=went_=turn_=0; pass_=0; const V3 to{std::sin(heading),0,std::cos(heading)}, right{to[2],0,-to[0]};
        if (k.plan==Leviathan::Bell) {        // it rises out of the dark, a little to the side
            const double off=k.berth()+far*.12; at_={eye[0]+to[0]*off+right[0]*side*off*.35,eye[1]-far*.8,eye[2]+to[2]*off+right[2]*side*off*.35}; at_[1]=std::max(at_[1],bed(at_[0],at_[2])+k.length*.9); yaw_=heading; climb_=1;
            if (at_[1]>eye[1]-5) return false; way_={0,1,0};
        } else {
            at_={eye[0]+to[0]*far-right[0]*side*far*.30,eye[1]+(luck-.5)*14,eye[2]+to[2]*far-right[2]*side*far*.30};      // on the far side of the look, so that it crosses the whole of it
            // From below into the room between the bed and the eye's own depth; never over water too shallow for it.
            const double floor=bed(at_[0],at_[2])+deep; if (floor>eye[1]+far*.25) return false; at_[1]=std::max(at_[1],floor);
            yaw_=std::atan2(eye[0]-at_[0],eye[2]-at_[2]); climb_=0; way_={std::sin(yaw_),0,std::cos(yaw_)};
        }
        state_=Comes; trail_.clear(); for (int i=0;i<=points();++i) trail_.push_back(back(at_,way_,i*kStep)); return true;
    }
    void drop() { state_=Away; trail_.clear(); watched_=held_=false; }
    /// The eye goes along with it: it swims its round about the place where that began, and stays until it is left.
    void watch(bool on) { watched_=on; if (!on) held_=false; }

    /// Seconds go by. eye: where the diver is now. The way is worked out in steps of its own, so it does not hang on the pace of the pictures.
    void step(double dt, V3 eye, const Bed& bed) { if (state_==Away) return; left_+=std::min(dt,.5); while (left_>=kTick) { left_-=kTick; tick(eye,bed); if (state_==Away) return; } }

    /// The middle line, kSpine points from the nose to the tail, with the stroke of the body in it.
    void spine(std::array<V3,kSpine>& out) const {
        const double L=kind_.length, n=kSpine-1, ph=stroke_*2*kPi; const V3 s=right();
        for (int i=0;i<kSpine;++i) {
            const double t=i/n, d=t*L; V3 p=along(d); const V3 q=along(d+1), o=along(std::max(d-1,0.)); V3 r{-(o[2]-q[2]),0,o[0]-q[0]}; const double l=std::hypot(r[0],r[2]); if (l>1e-3) r={-r[0]/l,0,-r[2]/l}; else r=s;
            if (kind_.plan==Leviathan::Grazer) { const double a=L*(.002+.050*t*t)*std::sin(ph*.5-t*4.2); p[0]+=r[0]*a; p[2]+=r[2]*a; p[1]+=L*.004*std::sin(ph-1.); }      // the flippers drive it, the tail goes from side to side
            else if (kind_.plan==Leviathan::Ribbon) { const double a=L*(.004+.034*t)*std::sin(ph-t*11.5); p[0]+=r[0]*a; p[2]+=r[2]*a; p[1]+=L*.010*t*std::sin(ph*.43-t*6); }
            else { const double a=std::max(t-.16,0.); p[0]+=L*.055*a*std::sin(ph*.31-t*5); p[2]+=L*.055*a*std::cos(ph*.27-t*4.4); }
            out[std::size_t(i)]=p;
        }
    }
    /// To the right of the way at the nose.
    V3 right() const { return {std::cos(yaw_),0,-std::sin(yaw_)}; }
    /// Metres from a place to its skin, about; fins not counted.
    double gap(V3 p) const {
        if (state_==Away) return 1e9; double least=1e18; const double L=kind_.length;
        for (int i=0;i<=24;++i) { const double t=i/24.; const V3 q=along(t*L); const double w=kind_.plan==Leviathan::Bell ? kind_.wide()*(t<.2 ? 1 : .35) : kind_.wide()*(t<.6 ? 1 : 1.25-t); least=std::min(least,dist(p,q)-w); }
        return least;
    }
    static double dist(const V3& a, const V3& b) { return std::hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]); }

private:
    static constexpr double kStep=2, kTick=1/30., kPi=3.14159265358979323846;
    static constexpr double kGone=330;                       // so far behind the haze it is let go
    Leviathan::Kind kind_; State state_=Away; V3 at_{}, way_{0,0,1}; std::vector<V3> trail_;       // the nose, then every kStep metres back
    double yaw_=0, climb_=0, clock_=0, stroke_=0, left_=0, side_=1, luck_=0, pass_=0, went_=0;

    int points() const { return int(kind_.length/kStep)+3; }
    static double clear(const Leviathan::Kind& k) { return k.plan==Leviathan::Bell ? 10 : k.wide()+k.length*.08; }
    static V3 back(const V3& p, const V3& d, double s) { return {p[0]-d[0]*s,p[1]-d[1]*s,p[2]-d[2]*s}; }
    /// So many metres behind the nose.
    V3 along(double d) const {
        d-=went_; if (d<=0 || trail_.empty()) return back(at_,way_,d+went_);
        const double x=std::min(d/kStep,double(trail_.size())-1.001); const auto i=std::size_t(x); const double f=x-double(i); const V3 &a=trail_[i], &b=trail_[i+1]; return {a[0]+(b[0]-a[0])*f,a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f};
    }
    void tick(const V3& diver, const Bed& bed) {
        if (watched_ && !held_) { held_=true; round_=diver; if (state_==Leaves && kind_.plan!=Leviathan::Bell) { state_=Rounds; pass_=0; } } const V3& eye=held_ ? round_ : diver;
        const auto& k=kind_; clock_+=kTick; const bool bell=k.plan==Leviathan::Bell; double pace=k.speed;
        const V3 to{eye[0]-at_[0],eye[1]-at_[1],eye[2]-at_[2]}; const double flat=std::hypot(to[0],to[2]), far=dist(eye,at_), berth=k.berth();
        if (bell) {
            // It pushes itself up with every beat, sinks a little between them; past the eye it goes on into the water above.
            const double beat=stroke_-std::floor(stroke_); pace*=.55+1.1*std::exp(-std::pow((beat-.30)/.16,2)); const double drift=.10; way_={drift*std::sin(yaw_),1,drift*std::cos(yaw_)}; const double l=std::hypot(drift,1.); for (double& v:way_) v/=l;
            if (state_==Comes && at_[1]>eye[1]+k.length*.25 && !held_) state_=Leaves; if (at_[1]>-60 || (held_ && at_[1]>eye[1]+k.length*.25)) pace*=.0; if (state_==Leaves && (at_[1]-k.length>eye[1]+90 || (at_[1]>-62 && (pass_+=kTick)>60) || far>kGone+k.length)) { drop(); return; }
        } else {
            double want=std::atan2(to[0],to[2]);
            if (state_==Comes) { if (flat<berth*1.25) state_=Rounds; else want-=side_*std::asin(std::min(berth/flat,1.)); }       // for the edge of a circle about the eye, not for the eye
            if (state_==Rounds) {        // beside it: along the circle, drawn in or out to its berth
                want-=side_*(kPi/2+std::clamp((berth-flat)/berth,-.9,.9)); pass_+=kTick*k.speed; const double most=k.length*(k.plan==Leviathan::Ribbon ? 1.7 : .75)+luck_*30; if (pass_>most && !held_) { state_=Leaves; away_=yaw_; }
            }
            if (state_==Leaves) { want=away_; if (flat<berth*1.1) want=std::atan2(-to[0],-to[2]); if (far>kGone+k.length) { drop(); return; } }
            // So long a body turns slowly: not in less than a circle of half its length.
            double d=std::remainder(want-yaw_,2*kPi); const double most=k.speed/(k.length*(k.plan==Leviathan::Ribbon ? .16 : .42))*kTick; turn_+=(std::clamp(d*.02,-most,most)-turn_)*.03; yaw_+=turn_;
            const double ahead=60, over=std::max({bed(at_[0],at_[2]),bed(at_[0]+way_[0]*ahead,at_[2]+way_[2]*ahead),bed(at_[0]-way_[0]*k.length*.6,at_[2]-way_[2]*k.length*.6)})+clear(k);
            double level=state_==Leaves ? at_[1]-20 : eye[1]+(luck_-.55)*berth*.5; level=std::clamp(std::max(level,over),-1e5,-70.); const double steep=std::clamp((level-at_[1])/90,-.28,.34); climb_+=(steep-climb_)*.012; if (at_[1]<over-clear(k)*.5) climb_=std::max(climb_,.3);
            const double c=std::sqrt(1-climb_*climb_); way_={std::sin(yaw_)*c,climb_,std::cos(yaw_)*c}; if (over>-75) { drop(); return; }
        }
        yield(diver);
        stroke_+=kTick/k.beat; const double go=pace*kTick; for (std::size_t c=0;c<3;++c) at_[c]+=way_[c]*go; went_+=go;
        while (went_>=kStep) { went_-=kStep; trail_.insert(trail_.begin(),back(at_,way_,went_)); if (int(trail_.size())>points()+1) trail_.pop_back(); }
    }
    /// Whoever swims at its side is made room for: the body bends away from him there, no faster than a man swims.
    void yield(const V3& eye) {
        const double keep=kind_.wide()+13; std::size_t near=0; double least=1e9; for (std::size_t i=0;i<trail_.size();++i) if (const double d=dist(trail_[i],eye);d<least) { least=d; near=i; }
        if (least>=keep) return; const V3& q=trail_[near]; double x=q[0]-eye[0], z=q[2]-eye[2]; const double l=std::hypot(x,z); if (l<1e-3) { x=std::cos(yaw_); z=-std::sin(yaw_); } else { x/=l; z/=l; }
        const double go=std::min((keep-least)*.8,2.6)*kTick, wide=kind_.length*.13/kStep; for (std::size_t i=0;i<trail_.size();++i) { const double e=(double(i)-double(near))/wide, w=std::exp(-e*e)*go; trail_[i][0]+=x*w; trail_[i][2]+=z*w; }
        const double e=double(near)/wide, w=std::exp(-e*e)*go; at_[0]+=x*w; at_[2]+=z*w;
        for (std::size_t i=1;i<trail_.size();++i) { const V3& b=trail_[i-1]; V3& c=trail_[i]; const double f=kStep/std::max(dist(b,c),1e-6); for (std::size_t j=0;j<3;++j) c[j]=b[j]+(c[j]-b[j])*f; }      // a body bends, it does not stretch
    }
    double away_=0, turn_=0; bool watched_=false, held_=false; V3 round_{};
};

}  // namespace genesis::planet
