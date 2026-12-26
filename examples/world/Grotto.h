#pragma once
// The way of the camera through a place under the ground of an own planet (GrottoForm.h: the form, GrottoLayer.h: the picture). Only numbers, no renderer.
//
//   grotto::Way way;  way.enter(spec);  way.to(grotto::Water);     // by itself, one movement; a hand on the keys or the wheel takes over
//   way.stroke(ahead,aside,up,fast);  way.look(dx,dy);  way.wheel(-.16);      each frame: way.step(dt)
//   way.eye(), way.axes();  way.out(): the camera is at the mouth again and leaves
//
// Metres; x east, y north, z up, as in GrottoForm.h. Headings from the north by the east, radians.
#include "GrottoForm.h"
#include "Reach.h"
#include <memory>

namespace genesis::world::grotto {
using planet::Vec;
enum Stop { Away, Hall, Water, Nook };

class Way {
public:
    struct Turn { Vec right, up, back; };
    static constexpr double kBody=.5;       // nearer to a wall nothing comes
    bool on() const { return on_; }
    const Spec& spec() const { return field_->spec(); }
    const Field& field() const { return *field_; }
    void enter(const Spec& s) { ready(s); on_=true; since_=0; eye_=track(0); const auto [h,p]=toward(track(8)-eye_); heading_=h; look_=std::clamp(p,-1.2,1.); }
    void leave() { on_=false; }
    void set(const Spec& s, Stop t) { ready(s); on_=true; at_=stopAt(t); eye_=track(at_); const auto [h,p]=gazeAt(t); heading_=h; look_=p; goal_=t; since_=9; settle(); }
    void put(const Spec& s, Vec eye, double heading, double look) { ready(s); on_=true; since_=9; eye_=eye; heading_=heading; look_=look; keep(); at_=nearest(eye_); }
    void to(Stop s) { goal_=s; going_=true; gone_=pace_=0; own_=round_=false; at_=nearest(eye_); off_=eye_-track(at_); push_={}; reach_.left=0; }
    bool going() const { return going_; }
    Stop goal() const { return goal_; }
    /// The stop one is nearest to.
    Stop stop() const { const double at=nearest(eye_); return at>(stopAt(Water)+stopAt(Nook))/2 ? Nook : at>(stopAt(Hall)+stopAt(Water))/2 ? Water : Hall; }
    bool out() const { return on_ && since_>1 && ((going_ && goal_==Away && at_<.6) || (!going_ && (flooded() ? eye_.z>nodes_[0].z-1.2 : eye_.x<nodes_[0].x+.8))); }
    /// How dark it is while one comes in out of the daylight, 0..1.
    double dark() const { return 1-ease(float(since_/1.1)); }
    bool flooded() const { return wet(spec().kind); }

    void look(double dx, double dy) { heading_+=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.55,1.55); own_=true; arm_=0; }
    /// A drag. Whoever was led to a stop goes round what it shows, as round an animal the camera goes along with; the keys and a step past it let it go. Elsewhere one looks round.
    void turn(double dx, double dy) {
        if (going_ || !round_) return look(dx,dy); if (arm_<=0) { if (!place(planet::dot(middle_-eye_,ahead()))) { round_=false; return look(dx,dy); } }
        // A wall behind brings it nearer, and it goes back by and by.
        heading_-=dx*.0032; look_=std::clamp(look_-dy*.0032,-1.45,1.45); const Vec d=ahead(); const double most=std::min(arm_,planet::length(middle_-eye_)+.3); double l=std::min(most,kNear*.5); while (l<most && room(middle_-d*(l+.15))>=kBody) l=std::min(most,l+.15); eye_=middle_-d*l; keep(); reach_.left=0; way_={}; at_=nearest(eye_);
    }
    /// What it goes round, if it does.
    const Vec* middle() const { return round_ && !going_ ? &middle_ : nullptr; }
    void stroke(double ahead, double aside, double up, bool fast) { const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); push_={aside/l,ahead/l,up/l}; fast_=fast; if (pushed()) { going_=round_=false; reach_.left=0; } }
    bool pushed() const { return push_.x!=0 || push_.y!=0 || push_.z!=0; }
    /// by: the look through the pointer, right, up and ahead.
    void wheel(double f, Vec by={0,0,1}) { going_=false; arm_=0; const Turn t=axes(); reach_.wheel(f,eye_,planet::normalize(t.right*by.x+t.up*by.y+t.back*-by.z),kBody,[this](Vec p) { return room(p); }); }
    bool moving() const { return on_ && (going_ || reach_.left!=0 || planet::length(way_)>1e-3); }
    void step(double dt) { if (!on_) return; dt=std::min(dt,.1); since_+=dt; const Vec was=eye_; if (going_) travel(dt); else { fly(dt); at_=nearest(eye_); } speed_=dt>0 ? planet::length(eye_-was)/dt : 0; }

    Vec eye() const { return eye_; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    double speed() const { return speed_; }
    Turn axes() const { const Vec a{std::sin(heading_)*std::cos(look_),std::cos(heading_)*std::cos(look_),std::sin(look_)}, right{std::cos(heading_),-std::sin(heading_),0}, back=a*-1.; return {right,planet::cross(back,right),back}; }
    double room(Vec p) const { return field_->room({float(p.x),float(p.y),float(p.z)}); }
    Vec track(double s) const { Vec sum{}; const double w=std::min({2.2,std::max(s,0.)+.2,std::max(length()-s,0.)+.2}); for (int i=-3;i<=3;++i) sum=sum+corner(s+w*i/3); return sum*(1./7); }
    double stopAt(Stop s) const { const std::size_t n=s==Away ? 0 : s==Hall ? field_->hall() : s==Water ? field_->water() : field_->nook(); double l=0; for (std::size_t i=0;i<n;++i) l+=planet::length(nodes_[i+1]-nodes_[i]); return l; }
    double length() const { return stopAt(Nook); }

private:
    bool on_=false, going_=false, fast_=false, own_=false, round_=false; Stop goal_=Hall; double since_=9; Reach reach_; std::shared_ptr<const Field> field_; std::vector<Vec> nodes_; Vec eye_{}, way_{}, push_{}, off_{}; double heading_=0, look_=0, gone_=0, speed_=0, pace_=0, at_=0, arm_=0; Vec middle_{};
    void ready(const Spec& s) { auto f=field_ && field_->spec()==s ? field_ : std::make_shared<const Field>(s); *this=Way{}; field_=std::move(f); for (const P3& p:field_->way()) nodes_.push_back({p.x,p.y,p.z}); }
    Vec corner(double s) const { for (std::size_t i=0;i+1<nodes_.size();++i) { const Vec a=nodes_[i], d=nodes_[i+1]-a; const double l=planet::length(d); if (s<=l || i+2==nodes_.size()) return a+d*std::clamp(s/l,0.,1.); s-=l; } return {}; }
    double nearest(Vec p) const { double best=0, far=1e18, l=0; for (std::size_t i=0;i+1<nodes_.size();++i) { const Vec a=nodes_[i], d=nodes_[i+1]-a; const double n=planet::length(d), t=std::clamp(planet::dot(p-a,d)/(n*n),0.,1.), q=planet::length(p-a-d*t); if (q<far) { far=q; best=l+t*n; } l+=n; } return best; }
    static constexpr double kNear=1.6, kFar=16;
    Vec ahead() const { return axes().back*-1.; }
    /// The middle to go round: two thirds of the way to the wall one looks at, in the free.
    void settle() { const Vec d=ahead(); double l=0; while (l<kFar*1.5 && room(eye_+d*(l+.2))>=kBody) l+=.2; round_=place(std::min(l*.67,kFar)); }
    /// With so much free about it that the camera has a place beside it on every side.
    bool place(double l) { const Vec d=ahead(); while (l>=kNear && room(eye_+d*l)<kNear*.5+kBody) l-=.2; middle_=eye_+d*l; arm_=l; return l>=kNear; }
    static std::pair<double,double> toward(Vec d) { return {std::atan2(d.x,d.y),std::atan2(d.z,std::hypot(d.x,d.y))}; }
    /// What each stop looks at: the beam over the water, the beam from below, the nook from its door.
    std::pair<double,double> gazeAt(Stop s) const {
        const auto& f=*field_; if (atSea(spec().kind)) return openGaze(s); const auto& h=f.holes()[0]; const double k=(f.top()*(s==Water ? .40 : .30)-f.roof())/f.sun().z; const Vec beam{h.x+f.sun().x*k,h.y+f.sun().y*k,f.top()*(s==Water ? .40 : .30)}; const auto& n=f.chamber();
        if (s==Away) return flooded() ? std::pair{heading_,1.} : toward(nodes_[0]-eye_); if (s==Nook) return toward(Vec{n.at.x+n.at.x*.12,n.at.y+n.at.y*.12,n.at.z+2.6}-eye_); if (s==Hall) return toward(Vec{beam.x*.7+4,beam.y*.7,beam.z}-eye_); auto g=toward(beam-eye_); g.second=std::min(g.second,.30); return g;
    }
    /// In open water: over the place, past what stands highest, down the wall.
    std::pair<double,double> openGaze(Stop s) const {
        const auto at=[&](std::size_t i) { return nodes_[std::min(i,nodes_.size()-1)]; }; const int kind=spec().kind; if (s==Away) return {heading_,1.}; if (kind==Abyss) return s==Hall ? toward(at(4)+Vec{12,2,-3}-eye_) : s==Water ? toward(at(6)+Vec{10,26,2}-eye_) : toward(Vec{eye_.x-14,eye_.y+26,eye_.z+7}-eye_);
        const Vec n{field_->chamber().at.x,field_->chamber().at.y,field_->chamber().at.z}; if (s==Hall) { auto g=toward(at(4)+Vec{8,0,kind==Kelp ? 3. : kind==Garden ? 4. : 2.}-eye_); return g; } if (s==Water) return kind==Kelp ? std::pair{toward(n-eye_).first,.62} : toward(n+Vec{0,0,3}-eye_); return toward(at(4)+Vec{0,0,5}-eye_);
    }
    static double turnTo(double from, double to) { return std::remainder(to-from,2*planet::kPi); }
    void travel(double dt) {
        const double goal=stopAt(goal_), side=goal>at_ ? 1 : -1, left=std::fabs(goal-at_), want=std::min({(gone_+2)*.8,left*.5+.15,at_<stopAt(Hall)*.75 ? 6.5 : 3.8});
        const double v=pace_=pace_<want ? std::min(want,pace_+(want*.7+1)*dt) : std::max(want,pace_-(pace_*.9+1)*dt), go=std::min(v*dt,left); gone_+=go; at_+=side*go; off_=off_*std::exp(-dt*1.1); eye_=track(at_)+off_; if (planet::length(off_)>.05) keep();
        if (!own_) {
            const double near=std::exp(-left/8); Vec d=track(at_+side*std::clamp(v*.9,2.5,7.))-track(at_); if (planet::length(d)<1e-6) d={0,side,0}; const auto [h0,p0]=toward(d); const auto [h1,p1]=gazeAt(goal_); const double flat=std::hypot(d.x,d.y)>.3*std::fabs(d.z) ? 1 : 0;      // straight up or down there is no heading to turn to
            const double h=heading_+turnTo(heading_,h0)*(1-near)*flat+turnTo(heading_,h1)*near, p=std::max(p0,-1.1)*(1-near)*.6+p1*near, k=1-std::exp(-dt*1.6); heading_+=std::clamp(turnTo(heading_,h)*k,-.9*dt,.9*dt); look_=std::clamp(look_+std::clamp((p-look_)*k,-.7*dt,.7*dt),-1.55,1.55);
        }
        if (left-go<.02 && goal_!=Away) { going_=false; way_={}; pace_=0; settle(); }
    }
    void fly(double dt) {
        const double full=std::clamp(std::max(room(eye_),.6)*(fast_ ? 3.2 : 1.3),fast_ ? 4. : 1.6,fast_ ? 16. : 6.); const Turn t=axes(); const Vec want=t.right*(push_.x*full)+t.back*(-push_.y*full)+Vec{0,0,1}*(push_.z*full); way_=way_+(want-way_)*(1-std::exp(-dt*(flooded() ? 1.8 : 4))); if (!pushed() && planet::length(way_)<1e-3) way_={};
        const Vec go=way_*dt+reach_.step(dt); const double l=planet::length(go); if (l<1e-7) return; const int n=std::clamp(int(std::ceil(l/.3)),1,60); for (int i=0;i<n;++i) { eye_=eye_+go*(1./n); keep(); } if (!flooded()) eye_.z=std::min(eye_.z,double(field_->top()));
    }
    // Out of the wall along its normal: one slides, nobody sticks.
    void keep() {
        for (int i=0;i<8;++i) { const double d=room(eye_), e=.15; if (d>=kBody) return; const Vec n{room(eye_+Vec{e,0,0})-room(eye_-Vec{e,0,0}),room(eye_+Vec{0,e,0})-room(eye_-Vec{0,e,0}),room(eye_+Vec{0,0,e})-room(eye_-Vec{0,0,e})}; const double l=planet::length(n); if (l<1e-9) break; eye_=eye_+n*((kBody-d+.01)/l); }
        if (room(eye_)<.3) eye_=track(nearest(eye_));
    }
};
} // namespace genesis::world::grotto
