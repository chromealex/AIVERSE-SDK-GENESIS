#pragma once
// Walking inside the warship (ShipRooms.h): in by the opening of the main hangar, on foot from room to room, by lift from level to level. The walls that hold one off are
// the field that is drawn. No graphics here: ShipLayer.h draws where this one stands, tests walk it without a card.
//
//   crew.enter(eye, look);   each frame: crew.step(dt, able);   crew.eye(), crew.axes(): the camera, axes of the ship (x bow, y up, z starboard)
//
// able(room) says whether a room can be drawn; it asks for it, too. A door stays shut until what is behind it can be, and so does the lift.
#include "Deck.h"
#include "ShipRooms.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>

namespace genesis::world::ship {
using planet::Vec;
class Crew {
public:
    static constexpr double kEye=1.7, kOff=.34;      // metres from the floor to the eye; as near as it comes to a wall
    static constexpr int kOut=0, kRoom=1, kLift=kRoom+kRoomCount;      // stops: out, a room of kRooms, the lift of this level
    using Turn=deck::Way::Turn; using Able=std::function<bool(int)>;
    /// How one stands in a kind of room first: place, heading and pitch in its axes, metres a second on foot.
    struct Stand { double x, y, z, heading, pitch, pace; };
    static const Stand& stand(int kind) {
        static constexpr double H=planet::kPi/2; static constexpr Stand k[kKinds]={{20.5,1.7,.5,H+.05,-.08,4},{7.2,1.7,.6,H+.12,-.10,4},{4.6,1.7,0,-H,-.02,4},{305,27.7,20,1.02,-.06,11},{6,21.7,3,-H+.28,.04,11},{76,1.7,.3,H+.18,.03,9},{268,1.7,-30,H-.22,.20,11},{5,1.7,1.2,-H-.05,.10,8},
            {4.2,1.7,0,-H,-.02,4},{3.4,1.7,.4,-H,-.08,3.5},{2.9,1.7,1.2,-H-.10,-.03,3.5},{3.6,1.7,0,-H,-.05,3.5},{2.7,1.7,.5,-H-.05,-.08,3.5},{2.5,1.7,.3,-H-.05,-.12,3},{2.6,1.7,1.1,-H-.12,-.08,3.5},{2.6,1.7,1.4,-H-.16,-.06,3.5}}; return k[kind];
    }
    static int levelOf(int room) { for (int l=0;l<kLevelCount;++l) { if (kLevels[l].corridor==room) return l; for (int k=0;k<kLevels[l].doors;++k) if (kLevels[l].door[k].room==room) return l; } return 0; }
    /// The middle of the opening one comes in by.
    static Vec mouth() { const Place& r=kRooms[Hangar]; return {r.at[0]+r.start+r.tall/2,r.at[1],r.at[2]}; }

    bool on() const { return on_; }
    int room() const { return room_; }                   // -1: in the opening or before it
    int level() const { return levelOf(std::max(room_,0)); }
    Vec eye() const { return room_<0 ? glide_ : world(room_,at_); }
    double jolt() const { return trip_.jolt(); }
    double light() const { return 1-dark_; }             // below 1 while one goes from place to place at once
    double speed() const { return speed_; }
    double heading() const { return heading_; }          // of the ship: 0 looks to port, a quarter to the stern
    double pitch() const { return look_; }
    Turn axes() const { const double a=std::cos(heading_), b=std::sin(heading_), c=std::cos(look_), d=std::sin(look_); return {{a,0,-b},{b*d,c,a*d},{b*c,-d,a*c}}; }
    const float (*doors() const)[6] { return open_; }
    float door() const { return float(door_); }          // of the lift
    const deck::lift::Trip& trip() const { return trip_; }
    deck::vec4 panel() const { return {float(kLevelCount),float(deck::lift::pitch(kLevelCount)),float(trip_.held()),float(trip_.down())}; }
    deck::vec4 lamps() const { return {float(trip_.where()),float(trip_.on() ? trip_.to() : -1),float(hover_),float(trip_.run())}; }
    int stop() const { return room_<0 ? kOut : kRoom+room_; }
    int goal() const { return goal_; }                   // -1: none
    bool out() const { return on_ && gone_; }
    bool own() const { return own_; }                    // the visitor turned the view on this flight
    bool moving() const { return on_ && (room_<0 || goal_>=0 || dark_>0 || trip_.on() || trip_.held()>=0 || reach_!=0 || planet::length(way_)>1e-3 || planet::length(push_)>0 || stirs_); }

    /// Takes the camera over before the opening: eye and the way it looks, axes of the ship. It goes in by itself.
    void enter(Vec eye, Vec look, int stop=kRoom+Hangar) {
        *this={}; on_=true; glide_=eye; heading_=std::atan2(-look.x,-look.z); look_=std::asin(std::clamp(look.y,-1.,1.)); const Stand& s=stand(Hangar); path(false); after_=stop==kRoom+Hangar ? -1 : stop; to_=s.heading; tilt_=s.pitch;
    }
    void leave() { on_=false; }
    /// To a stop: out by the opening, otherwise at once, through the dark.
    void to(int stop) { if (!on_ || trip_.on() || stop<0 || stop>kLift) return; if (room_<0) { if (stop==kOut && !leaving_) { leaving_=true; path(true); } else after_=stop; return; } if (stop!=this->stop()) { goal_=stop; push_=way_={}; reach_=0; } }

    void look(double dx, double dy) { heading_-=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.5607,1.5607); own_=true; }
    void stroke(double ahead, double aside, double, bool fast) { const double l=std::max(1.,std::hypot(ahead,aside)); push_={aside/l,0,ahead/l}; fast_=fast; if (planet::length(push_)>0) reach_=0; }
    void wheel(double f) { if (room_>=0) reach_=std::clamp(reach_-f*3,-12.,12.); }

    void step(double dt, const Able& able) {
        if (!on_) return; const Vec was=eye(); const int before=room_; stirs_=false; dt=std::min(dt,.1);
        if (goal_>=0) { const bool there=goal_==kOut || goal_==kLift || able(goal_-kRoom); if (dark_>=1 || there) dark_=std::min(1.,dark_+dt/.35); else if (goal_!=kOut) able(goal_-kRoom); if (dark_>=1 && there) arrive(able); }
        else if (dark_>0) dark_=std::max(0.,dark_-dt/.45);
        if (room_<0) fly(dt); else { if (trip_.held()>=0 || trip_.on()) ride(dt,able); else { trip_.step(dt,false); trip_.at(level()); } hinges(dt,able); if (goal_<0) walk(dt); }
        speed_=dt>0 && before==room_ && dark_<1 ? planet::length(eye()-was)/dt : 0;
    }

    /// The rooms that can be in the picture, the farthest first.
    std::vector<int> seen() const {
        if (room_<0) { const Vec e=glide_; auto all=ship::seen({e.x,e.y,e.z},open_,1e-4); return all; }
        std::vector<int> out{room_}; for (std::size_t k=0;k<out.size();++k) for (int l=0;l<kLevelCount;++l) for (int i=0;i<kLevels[l].doors;++i) { if (open_[l][i]<=0) continue; const int a=kLevels[l].corridor, b=kLevels[l].door[i].room, other=out[k]==a ? b : out[k]==b ? a : -1; if (other>=0 && std::find(out.begin(),out.end(),other)==out.end()) out.push_back(other); }
        std::reverse(out.begin(),out.end()); return out;
    }
    /// Nothing outside the ship can be in the picture: none of these rooms has an opening.
    static bool whole(const std::vector<int>& rooms) { return !rooms.empty() && std::none_of(rooms.begin(),rooms.end(),[](int i) { return kRooms[i].gate!=0; }); }

    /// Where one can go from here: a stop, a place on the way there, axes of the ship.
    struct Sign { int stop; Vec at; };
    std::vector<Sign> signs() const {
        std::vector<Sign> all; if (!on_ || room_<0 || trip_.on() || goal_>=0) return all; const Level& l=kLevels[level()]; const auto add=[&](int stop, Vec p) { if (planet::length(p-at_)>2.5 && clear(p)) all.push_back({stop,world(room_,p)}); };
        if (room_==l.corridor) { for (int k=0;k<l.doors;++k) add(kRoom+l.door[k].room,{l.door[k].at,kEye,l.door[k].side*2.2}); add(kLift,{.6,kEye,0}); }
        else { const Door& d=kDoors[kRooms[room_].kind]; add(kRoom+l.corridor,{d.x+2.4*d.side,d.high+kEye,0}); if (room_==Hangar) { const Place& r=kRooms[Hangar]; add(kOut,{r.start+r.tall-12,2,at_.z*.3}); } }
        return all;
    }

    // ---- the lift: its cabin has the axes of the corridor
    bool aboard() const { return room_>=kFirstCorridor && room_<kFirstCorridor+kLevelCount && at_.x<1.25; }
    bool beside() const { return room_>=kFirstCorridor && room_<kFirstCorridor+kLevelCount && at_.x<3.4; }
    int buttonAt(Vec to) const { if (!on_ || !beside() || trip_.on() || goal_>=0) return -1; const Vec d=turned(kRooms[room_].turn,to); return deck::lift::board({at_.x,at_.y,at_.z},{d.x,d.y,d.z},kLevelCount,door_); }
    void hover(int button) { hover_=button; }
    int hovered() const { return hover_; }
    bool press(int button) { if (!on_ || !beside() || trip_.on() || button<0 || button>=kLevelCount) return false; trip_.push(button); if (button!=level()) { trip_.go(level(),button); push_=way_={}; reach_=0; } return true; }

    /// Metres to the nearest wall for a body in a room: its head and its chest.
    double free(Vec p) const { return std::min(wall(p),wall({p.x,p.y-.75,p.z})); }
    Vec at() const { return at_; }
    /// Puts one down in a room, for tests.
    void put(int room, Vec p) { on_=true; room_=room; at_=p; way_=push_={}; reach_=0; goal_=-1; dark_=0; settle(true,0); }

private:
    static Vec turned(int turn, Vec v) { switch (turn) { case 0: return v; case 1: return {v.z,v.y,-v.x}; case 2: return {-v.x,v.y,-v.z}; default: return {-v.z,v.y,v.x}; } }
    static Vec world(int i, Vec p) { const Point s=inShip(i,{p.x,p.y,p.z}); return {s.x,s.y,s.z}; }
    static Vec local(int i, Vec p) { const Point s=inRoom(i,{p.x,p.y,p.z}); return {s.x,s.y,s.z}; }
    State state(int room) const { const int l=levelOf(room); if (kRooms[room].kind==Corridor) return stateOf(l,float(door_),open_[l]); State s; for (int k=0;k<kLevels[l].doors;++k) if (kLevels[l].door[k].room==room) s.room.x=open_[l][k]; return s; }
    double wall(Vec p) const { return field(room_,vec3(float(p.x),float(p.y),float(p.z)),state(room_)); }
    bool clear(Vec to) const { const Vec d=to-at_; const double far=planet::length(d); double t=.2; for (int i=0;i<90 && t<far-.6;++i) { const double r=wall(at_+d*(t/far)); if (r<.02) return false; t+=std::max(r,.05); } return t>=far-.6; }
    /// The floor under a place, below -1e8: none within four metres.
    double floor(Vec p) const { double y=p.y; for (int k=0;k<60;++k) { const double r=wall({p.x,y,p.z}); if (r<.015) return y; y-=r*.9; if (p.y-y>4) break; } return -1e9; }
    void settle(bool once, double dt) { const double g=floor(at_); if (g<-1e8) return; const double y=g+kEye; at_.y=once ? y : at_.y+std::clamp(y-at_.y,-4*dt,4*dt); }
    bool inside(Vec p) const { const Place& r=kRooms[room_]; return p.x>r.low[0] && p.x<r.high[0] && p.z>r.low[2] && p.z<r.high[2]; }
    /// Through the middle of a door one is in the other room.
    bool cross() {
        const int l=level(); const Level& v=kLevels[l]; int to=-1;
        if (v.corridor==room_) { if (std::fabs(at_.z)>kPlane) { double best=1e9; for (int k=0;k<v.doors;++k) if (v.door[k].side*at_.z>0) if (const double d=std::fabs(v.door[k].at-at_.x);d<best) { best=d; to=v.door[k].room; } } }
        else { const Door& d=kDoors[kRooms[room_].kind]; if ((at_.x-d.x)*d.side<1.6) to=v.corridor; }
        if (to<0) return false; at_=local(to,world(room_,at_)); room_=to; return true;
    }
    void shift(Vec d) {
        const int n=std::max(1,int(std::ceil(std::hypot(d.x,d.z)/.12)));
        for (int k=0;k<n;++k) for (const Vec s:{Vec{d.x/n,0,0},Vec{0,0,d.z/n}}) {
            const Vec q=at_+s; if (!inside(q)) continue; const double now=free(at_), next=free(q); if (next<kOff && next<=now) continue;
            const double g=floor(q); if (g<-1e8 || std::fabs(g+kEye-q.y)>.75) continue; at_=q; if (cross()) return;
        }
    }
    void walk(double dt) {
        const double pace=stand(kRooms[room_].kind).pace*(fast_ ? 2.2 : 1); Vec want=push_*pace; if (reach_!=0) { const double s=std::clamp(reach_/.35,-pace,pace); want={0,0,s}; reach_-=s*dt; if (std::fabs(reach_)<.02) reach_=0; }
        way_=way_+(want-way_)*(1-std::exp(-dt*9)); if (planet::length(want)<=0 && planet::length(way_)<.01) way_={};
        if (planet::length(way_)>0) { const double a=std::cos(heading_), b=std::sin(heading_); shift(turned(kRooms[room_].turn,Vec{a*way_.x-b*way_.z,0,-b*way_.x-a*way_.z}*dt)); } settle(false,dt);
    }
    void hinges(double dt, const Able& able) {
        const int here=level(); const Level& l=kLevels[here]; const Vec e=local(l.corridor,world(room_,at_)); const bool both=able(room_) && able(l.corridor);
        for (int n=0;n<kLevelCount;++n) for (int k=0;k<6;++k) if (n!=here) open_[n][k]=0;
        const auto move=[&](double v, bool want, double pace) { const double to=std::clamp(v+(want ? dt : -dt)*pace,0.,1.); if (to!=v) stirs_=true; return to; };
        for (int k=0;k<l.doors;++k) { const Way& d=l.door[k]; const bool ready=both && able(d.room), near=!trip_.on() && std::hypot(e.x-d.at,e.z-d.side*kPlane)<3.9 && std::fabs(e.y-kEye)<1.2; open_[here][k]=float(move(open_[here][k],near && ready,1.5)); }
        door_=move(door_,trip_.on() ? trip_.open() : room_==l.corridor && std::hypot(e.x,e.z)<5.5,1.4);
    }
    void ride(double dt, const Able& able) {
        const bool rides=trip_.on(); const int to=rides ? trip_.to() : level(); const bool ready=!rides || able(kLevels[to].corridor);
        if (trip_.step(dt,!ready)) room_=kLevels[to].corridor; if (rides) { at_.x=std::min(at_.x,.95); trip_.done(); }
    }
    void arrive(const Able& able) {
        const int stop=goal_; goal_=-1; trip_={}; for (auto& l:open_) for (float& d:l) d=0;
        if (stop==kOut) { const Vec p=route(1).back(); room_=-1; glide_=p; leaving_=true; path(true); return; }
        const int level=levelOf(room_); room_=stop==kLift ? kLevels[level].corridor : stop-kRoom; door_=kRooms[room_].kind==Corridor ? 1 : 0; able(room_);
        const Stand& s=stand(kRooms[room_].kind); at_={s.x,s.y,s.z}; heading_=s.heading; look_=s.pitch; if (stop==kLift) { at_={.6,kEye,0}; heading_=planet::kPi/2; look_=-.10; }      // the whole board above the buttons of the page
        heading_-=kRooms[room_].turn*planet::kPi/2; settle(true,0);
    }

    // ---- through the opening: a curve from the eye to the deck, or back
    static std::vector<Vec> route(int) { const Vec m=mouth(); const Stand& s=stand(Hangar); return {m+Vec{0,-190,0},m+Vec{10,-20,0},m+Vec{60,22,4},m+Vec{130,34,14},world(Hangar,{s.x,s.y,s.z})}; }
    /// The bend at a corner, never longer than the leg it is for: after a long way from outside it would throw the camera through the ceiling.
    static Vec bend(Vec along, Vec leg) { const double l=planet::length(along)*.5, most=planet::length(leg); return l>most && l>0 ? along*(.5*most/l) : along*.5; }
    void path(bool back) { std::vector<Vec> r=route(0); if (back) { std::reverse(r.begin(),r.end()); r.back()=r.back()+Vec{0,-140,0}; std::vector<Vec> k{glide_}; for (const Vec& p:r) if (k.size()>1 || p.y<glide_.y+30) k.push_back(p); r=k; } else r[0]=glide_; path_.clear();
        const int n=int(r.size()); const auto p=[&](int i) { return r[std::size_t(std::clamp(i,0,n-1))]; };
        for (int i=0;i+1<n;++i) for (int k=0;k<32;++k) { const double t=k/32.; const Vec a=p(i-1), b=p(i), c=p(i+1), d=p(i+2), u=bend(c-a,c-b), v=bend(d-b,c-b); path_.push_back(b*(2*t*t*t-3*t*t+1)+u*(t*t*t-2*t*t+t)+c*(3*t*t-2*t*t*t)+v*(t*t*t-t*t)); }
        path_.push_back(r.back()); far_={0}; for (std::size_t i=1;i<path_.size();++i) far_.push_back(far_.back()+planet::length(path_[i]-path_[i-1])); past_=0; long_=std::clamp(far_.back()/38,5.,14.); from_=heading_; rise_=look_; own_=false;
        // Out: below the hull the ship is in the picture, not the empty sky the visitor happened to face.
        if (back) { const Vec c=planet::normalize(r.back()*-1); to_=std::hypot(c.x,c.z)>.05 ? std::atan2(-c.x,-c.z) : heading_; tilt_=std::asin(std::clamp(c.y,-1.,1.)); } }
    void fly(double dt) {
        if (goal_>=0) return; past_+=dt; const double t=std::min(past_/long_,1.), k=t*t*t*(t*(t*6-15)+10), s=k*far_.back(); std::size_t i=1; while (i+1<far_.size() && far_[i]<s) ++i; const double l=far_[i]-far_[i-1]; glide_=path_[i-1]+(path_[i]-path_[i-1])*(l>0 ? (s-far_[i-1])/l : 1);
        if (!own_) { const double q=std::clamp((t-.25)/.75,0.,1.), e=q*q*(3-2*q); heading_=from_+std::remainder(to_-from_,2*planet::kPi)*e; look_=rise_+(tilt_-rise_)*e; }
        if (t<1) return; if (leaving_) { gone_=true; return; } room_=Hangar; at_=local(Hangar,glide_); settle(true,0); if (after_>=0) { goal_=after_; after_=-1; }
    }

    bool on_=false, fast_=false, own_=false, leaving_=false, gone_=false, stirs_=false; int room_=-1, goal_=-1, after_=-1, hover_=-1; Vec at_, glide_, way_, push_; float open_[kLevelCount][6]{};
    double heading_=0, look_=0, door_=0, dark_=0, speed_=0, reach_=0, past_=0, long_=1, from_=0, rise_=0, to_=0, tilt_=0; std::vector<Vec> path_; std::vector<double> far_; deck::lift::Trip trip_;
};
} // namespace genesis::world::ship
