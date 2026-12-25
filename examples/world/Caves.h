#pragma once
// The way of the camera through the caves under the towers of M6-117, and the flock inside them (CaveForm.h: the form, CaveLayer.h: the picture). Only numbers, no renderer.
//
//   cave::Way way(seed);  way.enter(eye,heading,pitch);  way.to(cave::Hall);     // by itself, one movement; a hand on the keys or the wheel takes over
//   way.stroke(ahead,aside,up,fast);  way.look(dx,dy);  way.wheel(-.16);      each frame: way.step(dt)
//   way.eye(), way.axes();  way.below(): only the caves are seen;  way.out(): the camera is over a tower again
//
// Metres; x east, y north, z up, as in CaveForm.h. Headings from the north by the east, radians.
#include "CaveForm.h"
#include "Reach.h"

namespace genesis::world::cave {
using planet::Vec;
enum Stop { Away, Hall, Nest };

class Way {
public:
    struct Turn { Vec right, up, back; };
    static constexpr double kBody=.5, kSwap=11, kOver=9;       // nearer to a wall nothing comes; above this height one is in a tower of the scene outside; so far over its mouth the way ends
    explicit Way(std::uint32_t seed=7) : field_(seed) {
        const auto& t=field_.towers()[0]; const auto on=[&](double z) { const auto a=t.axis(float(z)); nodes_.push_back({a[0],a[1],z}); }; for (const double z:{t.tall+kOver,t.tall+1.,t.tall*.75,t.tall*.5,t.tall*.25,0.}) on(z);
        const auto& s=field_.shafts()[0]; const double deep=s.out; for (const double z:{-3.,-6.,deep,deep-4}) { const double bend=std::min(-z-1,12.)*.05; nodes_.push_back({s.x+bend*std::sin(z*.35),s.y+bend*std::cos(z*.3),z}); }
        for (const Vec& v:{Vec{1.5,-1.5,-20},Vec{7,-2.5,-25}}) nodes_.push_back(v);
        hall_=nodes_.size(); nodes_.push_back({15.5,-5.5,-26.4});
        for (const Vec& v:{Vec{12.6,-10.5,-27},Vec{20,-17,-32.4},Vec{23.8,-27,-38.4},Vec{17,-35,-44.8},Vec{9.6,-33.5,-50.2}}) nodes_.push_back(v);
        nest_=nodes_.size(); nodes_.push_back({-3,-34,-50.4});
    }
    const Field& field() const { return field_; }
    bool on() const { return on_; }
    /// From where the camera is, in the axes of the place; the tower whose shaft it is in or over, by hand (`free`) or on the way that to() leads.
    void enter(Vec eye, double heading, double pitch, int tower=0) { on_=true; since_=0; tower_=tower; eye_=eye; heading_=heading; look_=pitch; going_=own_=rising_=falls_=false; push_=way_=off_={}; reach_.left=pace_=gone_=speed_=0; goal_=Hall; at_=nearest(eye); }
    void leave() { on_=false; }
    /// Down the shaft one is in, whichever tower it belongs to, to where it ends in the vault; from there on by hand.
    void fall() { falls_=true; pace_=0; }
    void to(Stop s) { if (s==Away && eye_.z>kSwap) { rising_=true; return; } rising_=falls_=false; goal_=s; going_=true; own_=false; gone_=pace_=0; at_=nearest(eye_); off_=eye_-track(at_); push_={}; reach_.left=0; }
    bool going() const { return going_ || rising_ || falls_; }
    Stop goal() const { return goal_; }
    Stop stop() const { return eye_.z>-9 ? Away : eye_.z<-41 ? Nest : Hall; }
    /// Nothing but the caves is in the picture; higher up it is the scene with the camera in or over a tower.
    bool below() const { return on_ && eye_.z<swap(); }
    bool out() const { return on_ && eye_.z>=top()+kOver-.3 && (rising_ || (going_ && goal_==Away)); }
    /// How dark it is in the middle of a shaft, 0..1, where one picture takes over from the other.
    double dark() const { if (eye_.z<swap()) return std::max(double(1-ease(float((swap()-eye_.z)/6))),1-double(ease(float(since_/.7)))*1.); return ease(float((swap()+8-eye_.z)/6)); }
    double since() const { return since_; }
    int tower() const { return tower_; }

    void look(double dx, double dy) { heading_+=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.5607,1.5607); own_=true; }
    void stroke(double ahead, double aside, double up, bool fast) { const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); push_={aside/l,ahead/l,up/l}; fast_=fast; if (pushed()) { going_=false; reach_.left=0; } }
    bool pushed() const { return push_.x!=0 || push_.y!=0 || push_.z!=0; }
    /// by: the look through the pointer, right, up and ahead.
    void wheel(double f, Vec by={0,0,1}) { going_=false; const Turn t=axes(); reach_.wheel(f,eye_,planet::normalize(t.right*by.x+t.up*by.y+t.back*-by.z),kBody,[this](Vec p) { return room(p); }); }
    bool moving() const { return on_ && (going() || reach_.left!=0 || planet::length(way_)>1e-3); }
    void step(double dt) {
        if (!on_) return;
        dt=std::min(dt,.1); since_+=dt; const Vec was=eye_;
        // In the upper half of a shaft there is only up and out, whoever leads.
        if (!going_ && !rising_ && !falls_ && eye_.z>=swap()) { rising_=true; for (std::size_t i=0;i<field_.shafts().size();++i) { const auto& s=field_.shafts()[i]; const auto a=field_.towers()[std::size_t(s.tower)].axis(float(eye_.z)); if (std::hypot(a[0]-eye_.x,a[1]-eye_.y)<2) tower_=s.tower; } }
        if (falls_) {
            pace_=std::min(pace_+6*dt,9.); eye_.z-=pace_*dt; const auto& t=field_.towers()[std::size_t(tower_)]; double x=eye_.x, y=eye_.y, end=-12; for (const auto& s:field_.shafts()) if (s.tower==tower_) { const double bend=std::min(std::max(-eye_.z-1,0.),12.)*.05; x=s.x+bend*std::sin(eye_.z*.35); y=s.y+bend*std::cos(eye_.z*.3); end=s.out-1.5; } if (eye_.z>0) { const auto a=t.axis(float(eye_.z)); x=a[0]; y=a[1]; }
            const double k=1-std::exp(-dt*5); eye_.x+=(x-eye_.x)*k; eye_.y+=(y-eye_.y)*k; if (!own_) look_+=(-1.2-look_)*(1-std::exp(-dt*1.2)); if (eye_.z<=end) { falls_=false; way_={0,0,-pace_}; } }
        else if (rising_) { pace_=std::min(pace_+9*dt,11.); eye_.z=std::min(eye_.z+pace_*dt,top()+kOver); const auto a=field_.towers()[std::size_t(tower_)].axis(float(std::min(eye_.z,top()))); const double k=1-std::exp(-dt*3); eye_.x+=(a[0]-eye_.x)*k; eye_.y+=(a[1]-eye_.y)*k; if (!own_) look_+=(.2-look_)*(1-std::exp(-dt*.9)); }
        else if (going_) travel(dt); else { fly(dt); at_=nearest(eye_); }
        speed_=dt>0 ? planet::length(eye_-was)/dt : 0;
    }
    Vec eye() const { return eye_; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    double speed() const { return speed_; }
    Turn axes() const { const Vec a{std::sin(heading_)*std::cos(look_),std::cos(heading_)*std::cos(look_),std::sin(look_)}, right{std::cos(heading_),-std::sin(heading_),0}, back=a*-1.; return {right,planet::cross(back,right),back}; }
    /// Metres to the nearest wall; a shaft goes on upwards.
    double room(Vec p) const { return field_.air({float(p.x),float(p.y),float(p.z)}); }
    Vec track(double s) const { Vec sum{}; const double w=std::min({2.2,std::max(s,0.)+.2,std::max(length()-s,0.)+.2}); for (int i=-3;i<=3;++i) sum=sum+corner(s+w*i/3); return sum*(1./7); }
    double stopAt(Stop s) const { const std::size_t n=s==Away ? 0 : s==Hall ? hall_ : nest_; double l=0; for (std::size_t i=0;i<n;++i) l+=planet::length(nodes_[i+1]-nodes_[i]); return l; }
    double length() const { return stopAt(Nest); }

private:
    Field field_; std::vector<Vec> nodes_; std::size_t hall_=0, nest_=0; bool on_=false, going_=false, rising_=false, falls_=false, fast_=false, own_=false; Stop goal_=Hall; int tower_=0;
    Vec eye_{}, way_{}, push_{}, off_{}; Reach reach_; double heading_=0, look_=0, speed_=0, pace_=0, gone_=0, at_=0, since_=9;

    double top() const { return field_.towers()[std::size_t(tower_)].tall; }
    double swap() const { return std::min(kSwap,top()-2); }
    Vec corner(double s) const { for (std::size_t i=0;i+1<nodes_.size();++i) { const Vec a=nodes_[i], d=nodes_[i+1]-a; const double l=planet::length(d); if (s<=l || i+2==nodes_.size()) return a+d*std::clamp(s/l,0.,1.); s-=l; } return {}; }
    double nearest(Vec p) const { double best=0, far=1e18, l=0; for (std::size_t i=0;i+1<nodes_.size();++i) { const Vec a=nodes_[i], d=nodes_[i+1]-a; const double n=planet::length(d), t=std::clamp(planet::dot(p-a,d)/(n*n),0.,1.), q=planet::length(p-a-d*t); if (q<far) { far=q; best=l+t*n; } l+=n; } return best; }
    static std::pair<double,double> toward(Vec d) { return {std::atan2(d.x,d.y),std::atan2(d.z,std::hypot(d.x,d.y))}; }
    std::pair<double,double> gazeAt(Stop s) const { static constexpr Vec at[]={{0,60,20},{-9,3,-22.5},{12,-22,-47.5}}; return toward(at[s]-eye_); }
    static double turnTo(double from, double to) { return std::remainder(to-from,2*planet::kPi); }
    void travel(double dt) {
        const double goal=stopAt(goal_), side=goal>at_ ? 1 : -1, left=std::fabs(goal-at_), z=eye_.z, most=z>top()+1 ? 8 : z>-8 ? 9.5 : z>-15 ? 6 : 4.6, want=std::min({(gone_+2.5)*.9,left*.55+.15,most});
        const double v=pace_=pace_<want ? std::min(want,pace_+(want*.7+1)*dt) : std::max(want,pace_-(pace_*.9+1)*dt), go=std::min(v*dt,left); gone_+=go; at_+=side*go; off_=off_*std::exp(-dt*1.1); eye_=track(at_)+off_; if (eye_.z<swap() && planet::length(off_)>.05) keep();
        if (!own_) {
            const double near=std::exp(-left/6); Vec d=track(at_+side*std::clamp(v*.9,2.5,7.))-track(at_); if (planet::length(d)<1e-6) d={0,side,0}; const auto [h0,p0]=toward(d); const auto [h1,p1]=gazeAt(goal_); const double flat=std::hypot(d.x,d.y);
            double h=heading_; if (flat>.25*std::fabs(d.z)) h+=turnTo(h,h0)*(1-near); h+=turnTo(h,h1)*near; const double p=std::max(p0,goal_==Away ? -.6 : -1.45)*(1-near)+p1*near, k=1-std::exp(-dt*1.7); heading_+=std::clamp(turnTo(heading_,h)*k,-1.*dt,1.*dt); look_=std::clamp(look_+std::clamp((p-look_)*k,-.9*dt,.9*dt),-1.56,1.56);
        }
        if (left-go<.02 && goal_!=Away) { going_=false; way_={}; pace_=0; }
    }
    void fly(double dt) {
        const double full=std::clamp(std::max(room(eye_),.6)*(fast_ ? 3.2 : 1.3),fast_ ? 4. : 1.6,fast_ ? 16. : 6.); const Turn t=axes(); const Vec want=t.right*(push_.x*full)+t.back*(-push_.y*full)+Vec{0,0,1}*(push_.z*full); way_=way_+(want-way_)*(1-std::exp(-dt*4)); if (!pushed() && planet::length(way_)<1e-3) way_={};
        const Vec go=way_*dt+reach_.step(dt); const double l=planet::length(go); if (l<1e-7) return;
        const int n=std::clamp(int(std::ceil(l/.35)),1,60); for (int i=0;i<n;++i) { eye_=eye_+go*(1./n); keep(); }
    }
    // Out of the wall along its normal: one slides, nobody sticks.
    void keep() {
        for (int i=0;i<6;++i) { const double d=room(eye_), e=.15; if (d>=kBody) return; const Vec n{room(eye_+Vec{e,0,0})-room(eye_-Vec{e,0,0}),room(eye_+Vec{0,e,0})-room(eye_-Vec{0,e,0}),room(eye_+Vec{0,0,e})-room(eye_-Vec{0,0,e})}; const double l=planet::length(n); if (l<1e-9) { eye_=track(nearest(eye_)); return; } eye_=eye_+n*((kBody-d+.01)/l); }
    }
};

/// The flock inside: it hangs from the vaults while a sun shines above. When the light goes it lets go of them bunch by bunch, streams through the halls to the shafts and up;
/// when the light is back it comes down the same way. A few are never still. The clock is that of spire::Flock, so what leaves here comes out above.
class Colony {
public:
    static constexpr float kLast=20, kFast=11; static constexpr int kIdle=260;          // seconds until the last lets go; metres a second; one in so many flies about by day
    void set(const Cave& c, const Field& f, int count) {
        shafts_=c.shafts; own_.clear(); ways_.clear(); out_=0; for (std::size_t i=0;i<shafts_.size();++i) if (std::hypot(shafts_[i].x-6,shafts_[i].y+13)<std::hypot(shafts_[out_].x-6,shafts_[out_].y+13)) out_=i; for (const auto& s:shafts_) ways_.push_back({P3{s.x,s.y,s.out-2.5f},P3{s.x,s.y,s.out+1}});
        const int step=std::max(1,int(c.roosts.size())/std::max(count,1)); for (std::size_t i=0;i<c.roosts.size();i+=std::size_t(step)) { const auto& r=c.roosts[i]; const auto d=[&](std::uint32_t n) { return dice(std::uint32_t(i)*31u+91u,n); }; if (r.shaft!=kNest && std::size_t(r.shaft)>=ways_.size()) continue;
            Own o; o.home=r.at; o.way=r.shaft==kNest ? kDeep : std::uint16_t(r.shaft); o.hall=0; for (int k=1;k<3;++k) if (r.shaft!=kNest && std::hypot(shafts_[std::size_t(r.shaft)].x-kRooms[k].x,shafts_[std::size_t(r.shaft)].y-kRooms[k].y)<kRooms[k].wide) o.hall=k; if (const auto& q=kRooms[r.shaft==kNest ? 3 : o.hall];std::hypot((r.at.x-q.x)/q.wide,(r.at.y-q.y)/q.deep)>1.12f) continue; o.wide=std::min(kRooms[o.hall].wide,kRooms[o.hall].deep)*(.14f+.24f*d(6)); o.round=2.2f+4.5f*d(7); const float far=o.way==kDeep ? 12 : cave::length(ways_[o.way][0]-o.home); o.delay=1.5f+(kLast-1.5f)*std::pow(d(0),.8f)*std::min(.45f+far/22,1.f); o.size=.85f+.75f*d(1)*d(1); o.phase=d(2); o.rate=4.6f+1.8f*d(3); o.turn=d(4)*6.2832f; o.ring=std::min(.25f+.5f*d(5),.7f)*shafts_[o.way==kDeep ? out_ : o.way].r; own_.push_back(o); }
        (void)f; at_.assign(own_.size(),{}); for (std::size_t i=0;i<own_.size();++i) at_[i]=own_[i].home; dir_.assign(own_.size(),{0,0,-1}); state_.assign(own_.size(),0); still_=false;
    }
    int count() const { return int(own_.size()); }
    float time() const { return time_; }
    void clock(float seconds) { time_=std::clamp(seconds,0.f,kEnd); still_=false; }
    /// Nobody moved in the last step but those that are never still.
    bool still() const { return still_; }
    int flying() const { return flying_; }
    static constexpr float kEnd=spire::Flock::kPour+spire::Flock::kRise;
    void step(float dt, double now, bool dark) {
        const float was=time_; time_=std::clamp(time_+(dark ? dt : -1.6f*dt),0.f,kEnd); still_=still_ && was==time_ && (time_<=0 || time_>=kEnd); const bool all=!still_; still_=was==time_; flying_=0; const float t=float(std::fmod(now,3600.));
        for (std::size_t i=0;i<own_.size();++i) { const Own& o=own_[i]; const bool idle=i%kIdle==0 && time_<o.delay; if (!all && !idle) { flying_+=state_[i]==1; continue; }
            P3 p; int state=1; if (idle) p=about(o,t); else if (time_<=o.delay) { p=o.home; state=0; } else { p=along(o,time_-o.delay); if (const float in=(time_-o.delay)/4;i%kIdle==0 && in<1) { const P3 q=about(o,t); p=q+(p-q)*ease(in); } if (p.z>kTop+2) state=2; } flying_+=state==1;
            if (state==1 && dt>1e-4f) { const P3 v=p-at_[i]; const float l=cave::length(v); if (l>.002f && l<dt*60) dir_[i]=unit(dir_[i]+(v*(1/l)-dir_[i])*(1-std::exp(-dt*9))); } at_[i]=p; state_[i]=std::uint8_t(state); }
    }
    /// What the picture needs of one; false: it is outside. A beat below zero: it hangs, and the rest of the number is its phase.
    bool bird(std::size_t i, double now, spire::Bird& b) const { if (state_[i]==2) return false; const Own& o=own_[i]; const bool hangs=state_[i]==0; const P3 p=at_[i], d=dir_[i]; b={{p.x,p.y,p.z},o.size,{d.x,d.y,d.z},hangs ? -1-o.phase : float(std::fmod(now*o.rate+o.phase,1000.))}; if (hangs) { b.dir[0]=std::cos(o.turn); b.dir[1]=std::sin(o.turn); b.dir[2]=0; } return true; }
    bool hangs(std::size_t i) const { return state_[i]==0; }
    P3 place(std::size_t i) const { return at_[i]; }
private:
    struct Own { P3 home; int hall; float wide, round, delay, size, phase, rate, turn, ring; std::uint16_t way; };
    /// Lets go, falls a little, joins the wheel of all the others that turns under the vault, and leaves it by its shaft.
    P3 along(const Own& o, float a) const {
        if (o.way==kDeep) return passage(o,a);
        const auto& w=ways_[o.way]; const Room& q=kRooms[o.hall]; const float X=o.home.x-q.x, Y=o.home.y-q.y, far=std::hypot(X,Y), wide=std::min(o.wide,std::max(far,1.f)), in=.9f+(far-wide)/9, u=std::max(a-in*.8f,0.f), turn=std::atan2(Y,X)+(o.hall==1 ? -1.f : 1.f)*kFast/std::max(wide,3.f)*u*u/(u+1.6f);
        const float k=ease(a/in), rad=far+(wide-far)*k, high=q.floor+q.up*(.34f+.26f*o.phase)+std::sin(a*1.7f+o.turn)*.5f; P3 p{q.x+std::cos(turn)*rad,q.y+std::sin(turn)*rad,o.home.z+(high-o.home.z)*k-1.2f*std::min(a*1.6f,1.f)*(1-k)};
        const float left=a-in-o.round; if (left<=0) return p; const float spin=o.turn+a*2.3f; const P3 to{w[0].x+std::cos(spin)*o.ring,w[0].y+std::sin(spin)*o.ring,w[0].z}; const float lasts=std::clamp(.9f+(std::hypot(w[0].x-q.x,w[0].y-q.y)+std::fabs(w[0].z-q.floor-.45f*q.up))/9,1.5f,3.2f); p=p+(to-p)*ease(left/lasts);
        if (const float up=left-lasts+.3f;up>0) { p.z+=up<.8f ? kFast*up*up/1.6f : kFast*(up-.4f); if (p.z>w[1].z) { const float bend=std::min(std::max(-p.z-1,0.f),12.f)*.05f; p.x+=bend*std::sin(p.z*.35f); p.y+=bend*std::cos(p.z*.3f); } } return p;
    }
    /// From the nest through the passage into the great hall, and out by the shaft that is nearest to it.
    P3 passage(const Own& o, float a) const {
        const auto& t=shafts_[out_]; const P3 way[]{o.home,{8,-31,-50.4f},{17,-35,-44.2f},{24,-27,-37.6f},{20,-17,-31.6f},{12.4f,-12.4f,-26.6f},{t.x,t.y,t.out-3},{t.x,t.y,kTop+4}}; const float s=std::max(a<1.6f ? kFast*a*a/3.2f : kFast*(a-.8f),0.f); P3 sum{}; float side=0;
        for (int i=-2;i<=2;++i) { float left=std::max(s+i*std::min(.8f,s*.4f),0.f); std::size_t k=0; for (;k+2<std::size(way);++k) { const float l=cave::length(way[k+1]-way[k]); if (left<l) break; left-=l; } const P3 d=way[k+1]-way[k]; const float l=std::max(cave::length(d),1e-3f); sum=sum+(way[k]+d*std::min(left/l,1.f))*.2f; side+=(k==0 ? left/l : k<6 ? 1.f : .55f)*.2f; }
        const float spin=o.turn+a*1.3f, wide=side*std::min(.3f+o.ring*1.5f,1.25f); return sum+P3{std::cos(spin)*wide,std::sin(spin)*wide,std::sin(spin*.7f+o.phase*6)*wide*.6f};
    }
    /// By day: wide rounds through the light of the shafts.
    P3 about(const Own& o, float t) const { const Room* q=&kRooms[o.hall]; const float a=(o.phase>.5f ? 1 : -1)*t*(.42f+.2f*o.phase)+o.turn, r=.13f+.17f*std::sin(t*.19f+o.turn*3)*std::sin(t*.07f)+.06f; return {q->x+std::cos(a)*r*q->wide,q->y+std::sin(a)*r*q->deep,q->floor+q->up*(.42f+.08f*std::sin(t*.33f+o.turn))}; }
    std::vector<Shaft> shafts_; std::vector<std::array<P3,2>> ways_; std::vector<Own> own_; std::vector<P3> at_, dir_; std::vector<std::uint8_t> state_; static constexpr std::uint16_t kDeep=65535; std::size_t out_=0; float time_=0; int flying_=0; bool still_=false;
};

} // namespace genesis::world::cave
