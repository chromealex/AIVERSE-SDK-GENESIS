#pragma once
// The lift of the Death Star: a round cabin with two windows on its shaft and a board of buttons, one for every level. The same on all levels, which only leave a doorway for it.
//   LiftField::cabin(q), leaves(q)     the field, one text for the processor and the card; q: metres from the middle of the cabin's floor, x out of its door
//   kLiftLook                     what it is made of and its light, for DeckLayer.h
//   lift::board(eye, way)         the button a ray meets, -1: none
//   lift::Trip                    the ride: doors, speed, which button is lit
// The board stands opposite the door, so one who flies in has it before the eyes. Its words are a picture the page paints (kWords rows, in the language of the page), nothing here knows them.
#include "InsideField.h"

namespace genesis::world::deck {
using inside::vec3; using inside::vec4; using inside::floor; using inside::abs; using inside::sqrt; using inside::min; using inside::max; using inside::clamp; using uint=std::uint32_t;
inline float atan(float y, float x) { return std::atan2(y,x); }
inline float cos(float x) { return std::cos(x); }

/// dPanel: how many buttons, metres from one to the next, which is held down or -1, how far down, 0..1.
struct Given { vec4 dPlan, dRoom, dPanel{8,.118f,-1,0}; };

GENESIS_BOTH(LiftField,kLiftGlsl,
    float pill(float u, float v, float w, float h) { v=v-clamp(v,-h,h); return sqrt(u*u+v*v)-w; }
    // The button nearest to a height, from the top, and the height of its middle.
    float button(float y) { return clamp(floor(dPanel.x*.5f-(y-1.54f)/dPanel.y),0.f,dPanel.x-1.f); }
    float buttonAt(float i) { return 1.54f+(dPanel.x*.5f-.5f-i)*dPanel.y; }
    // dRoom.x: how far the door is open, 0..1.
    float cabin(vec3 q) {
        float x=q.x+.15f; float z=abs(q.z); float r=sqrt(x*x+z*z); float d=min(1.5f-r,min(q.y,2.6f-q.y));
        if (r<1.9f) {
            float a=atan(z,x); d=max(d,min(1.64f-r,-pill((a-1.85f)*1.5f,q.y-1.45f,.20f,.50f)));      // the windows
            float e=min(min(abs(a-1.00f),abs(a-1.52f)),min(abs(a-2.18f),abs(a-2.72f)))*1.44f; d=min(d,max(e-.040f,1.43f-r)*.95f);      // ribs
            d=min(d,max(max(abs(q.y-.37f)-.18f,1.462f-r),max(.13f-e,(1.00f-a)*1.4f))); d=min(d,max(q.y-.11f,1.46f-r)); d=min(d,max(2.47f-q.y,1.38f-r));                    // plinth and cornice
            float u=r-1.37f; float v=q.y-.98f; d=min(d,max(sqrt(u*u+v*v)-.022f,(1.00f-a)*1.4f));                    // a rail to hold on to
            float h=dPanel.x*dPanel.y*.5f; float i=button(q.y); float dy=abs(q.y-buttonAt(i)); float down=abs(i-dPanel.z)<.5f?dPanel.w*.013f:0.f;      // the board, its frame, its buttons
            d=min(d,max(max(q.x+1.40f,abs(q.y-1.54f)-h-.06f),z-.40f)); d=min(d,max(max(q.x+1.372f,max(abs(q.y-1.54f)-h-.06f,z-.40f)),min(.345f-z,h+.012f-abs(q.y-1.54f))));
            d=min(d,max(max(q.x+1.382f+down,dy-dPanel.y*.5f+.008f),z-.325f));
            d=min(d,max(max(1.15f-q.x,abs(q.y-2.37f)-.095f),z-.52f)); }                               // the screen over the door
        return max(d,min(min(q.x-.4f,3.2f-q.x),min(min(q.y,2.25f-q.y),.86f-z))); }
    // Its two doors: metres to them.
    float leaves(vec3 q) { return max(max(abs(q.x-1.36f)-.05f,.90f*dRoom.x-abs(q.z)),max(q.y-2.3f,abs(q.z)-1.8f)); }
)

namespace lift {
inline constexpr int kWords=14, kWide=640, kHigh=96;      // rows of the picture with the words, its width and the height of a row in pixels
/// Metres from button to button: as wide as a finger likes, closer where there are many.
inline float pitch(int buttons) { return std::min(.118f,1.40f/float(std::max(buttons,1))); }
struct Point { double x=0, y=0, z=0; };
/// The button a ray from the eye meets; both in the axes of the cabin. open: how far the door is.
inline int board(Point e, Point d, int buttons, double open) {
    if (e.x<-1.35 || e.x>3.4 || std::fabs(e.z)>1.4 || (e.x>1.25 && (open<.9 || std::fabs(e.z)>.85)) || d.x>-1e-3) return -1;
    const double t=(-1.382-e.x)/d.x, y=e.y+d.y*t, z=e.z+d.z*t; if (std::fabs(z)>.335) return -1;
    if (e.x>1.4) { const double u=(1.4-e.x)/d.x; if (std::fabs(e.z+d.z*u)>.85 || e.y+d.y*u>2.2) return -1; }
    const double p=pitch(buttons), i=std::floor(buttons*.5-(y-1.54)/p); return i>=0 && i<buttons ? int(i) : -1;
}

/// A ride from one button's level to another's. Rows count from the top of the board.
class Trip {
public:
    static constexpr double kLong=6.4, kChange=3.0;      // seconds, and when the level behind the doors changes: they are shut then
    bool on() const { return t_>0; }
    int to() const { return to_; }                       // the row that is lit, -1: none
    /// again: another goal in the middle of a ride; the lamp goes on to it, the doors stay shut.
    void go(int from, int to) { from_=from; to_=to; t_=1e-6; where_=from; }
    void push(int row) { held_=row; since_=0; }
    bool still() const { return t_>=kChange; }
    /// One frame. held: what the lift goes to is not ready, it runs on. True when the level changes in this frame.
    bool step(double dt, bool held) {
        if (held_>=0 && (since_+=dt)>.42) held_=-1;
        if (t_<=0) return false;
        const double was=t_; if (!(held && t_<kChange && t_+dt>=kChange)) t_+=dt;
        speed_=std::max(ease(std::min((t_-.95)/.9,(kLong-1.5-t_)/.8)),0.); const double up=from_>=to_ ? 1 : -1, v=speed_*up*15; jolt_+=((v-pace_)/std::max(dt,1e-3)*-.0011-jolt_)*(1-std::exp(-dt*7)); pace_=v;
        run_=std::fmod(run_+v*dt,960.); where_=from_+(to_-from_)*ease((t_-1)/(kLong-2.6)); return was<kChange && t_>=kChange;
    }
    bool done() { if (t_<kLong) return false; t_=speed_=pace_=0; where_=to_; to_=-1; return true; }
    bool open() const { return t_<=0 || t_>kLong-1.1; }
    double seconds() const { return t_; }
    double speed() const { return speed_; }              // 0..1
    double run() const { return run_; }                  // metres of shaft gone by, up is more
    double where() const { return where_; }              // the row it passes
    void at(int row) { if (t_<=0) where_=row; }
    int held() const { return held_; }
    double down() const { return held_<0 ? 0 : std::min({1.,since_/.07,(.42-since_)/.14}); }
    double jolt() const { return t_>0 ? jolt_ : 0; }     // metres the eye is off its place: the knees give when it starts and stops
private:
    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }
    double t_=0, speed_=0, pace_=0, run_=0, where_=0, since_=0, jolt_=0; int from_=0, to_=-1, held_=-1;
};
} // namespace lift

// dRoom.z: how fast it goes. dLift: the row it passes, the row that is lit, the one under the pointer, metres of shaft gone by. dCab: the eye in the axes of the cabin. tex0: the words.
inline constexpr const char* kLiftLook=R"(
uniform sampler2D tex0;
float word(float row,vec2 uv,float px){ if(max(abs(uv.x-.5),abs(uv.y-.5))>.5) return 0.; return textureLod(tex0,vec2(uv.x,(row+clamp(uv.y,.02,.98))/14.),max(log2(px*1060.),0.)).r; }
// What goes by behind the windows: a round shaft of plates, girders and lamps, looked at from the glass.
vec3 shaftBy(vec3 q,vec3 d){ vec2 o_=q.xz+vec2(.15,0.); float a=dot(d.xz,d.xz)+1e-5, b=dot(o_,d.xz), t=(-b+sqrt(max(b*b-a*(dot(o_,o_)-9.6),0.)))/a; vec3 h=q+d*t; float y=h.y+dLift.w, g=atan(h.z,h.x+.15)*3.1, blur=.02+t*dSize.x+dRoom.z*.22;
  vec2 c=vec2(floor(g/.9),floor(y/2.4)); float l=dLuck(int(c.x),int(c.y),301); vec3 L=vec3(.050,.055,.064)*(.45+1.1*l)*(1.-.6*mark(.45-abs(every(g-.45,.9)),.02,.02)); L*=1.-.5*mark(abs(every(y,2.4)),.03,blur);
  float beam=mark(abs(every(y-1.,6.)),.20,blur); L=mix(L,vec3(.19,.20,.225),beam); L+=COOL*mark(abs(every(y-1.42,6.)),.06,blur)*3.;      // a girder every six metres, a line of light over it
  float s=every(g-.55,1.8), v=every(y+.6*c.x,2.); L+=COOL*mark(abs(s),.055,.02)*mark(max(abs(v)-.62,0.),.05,blur)*2.2;      // rods of light
  float r=every(g-1.45,1.8); L=mix(L,vec3(.055,.06,.068)*(1.2-abs(r)*4.),mark(abs(r),.16,.02)); return L*exp(-t*.10); }
bool lift(vec3 q,vec3 n,float px,inout Look m){
  if(q.x>2.05||q.x<-1.9||abs(q.z)>(q.x>1.2?1.3:1.75)) return false; vec3 a=abs(n); m.bend=vec2(0.); m.sheen=.22; m.sharp=60.; m.gloss=0.; m.shine=vec3(0.); float x=q.x+.15, r=length(vec2(x,q.z)), g=atan(abs(q.z),x), go=dRoom.z;
  if(q.x>1.24){ if(abs(q.x-1.36)<.09&&a.x>.6){ vec2 z=vec2(abs(q.z)-.90*dRoom.x,q.y); m.color=vec3(.26,.27,.285)*(1.-.8*mark(abs(z.x),.012,px)); float e=max(abs(z.x-.44)-.29,abs(q.y-1.16)-.76); m.color*=(1.-.45*mark(abs(e),.010,px))*(e<0.?.82:1.); m.shine=COOL*mark(max(abs(q.y-2.12)-.02,z.x-.75),.012,px)*1.1;
      if(n.x<0.){ float w=pill(z.x-.44,q.y-1.28,.17,.42); m.color*=1.-.6*mark(abs(w),.010,px); if(w<-.012){ m.color=vec3(.01); m.sheen=.5; m.sharp=300.; m.shine=shaftBy(q,normalize(q-dCab.xyz)); } } }      // a window in each leaf: floors go by
    else { m.color=vec3(.17,.18,.19); if(n.y>.7){ m.color=vec3(.03); m.gloss=.5; } m.shine=COOL*mark(max(abs(q.x-1.72)-.025,abs(q.y-1.2)-.85),.012,px)*step(.6,a.z)*1.6; } return true; }
  if(q.x>1.1&&abs(q.y-2.37)<.10&&abs(q.z)<.53){                                 // ---- the screen over the door: a lamp a level, the one it passes is lit, and where it goes
    m.color=vec3(.05); if(n.x>-.6) return true; float k=max(abs(q.y-2.37)-.075,abs(q.z)-.50); m.color=vec3(.012); m.shine=vec3(.006,.010,.016); if(k>0.){ m.color=vec3(.20,.21,.22); m.shine=vec3(0.); return true; }
    float w=.94/dPanel.x, i=clamp(floor((q.z+.47)/w),0.,dPanel.x-1.), c=q.z+.47-(i+.5)*w, on=clamp(1.2-abs(dPanel.x-1.-i-dLift.x),0.,1.); m.shine+=mix(vec3(.05,.07,.09),COOL*2.2,on)*mark(max(abs(c)-w*.5+.012,abs(q.y-2.317)-.008),.003,px);
    float row=dLift.y>-.5?dLift.y:floor(dLift.x+.5); m.shine+=mix(vec3(.55,.80,1.),vec3(1.,.52,.16),step(-.5,dLift.y))*1.3*word(row,vec2(.5+q.z/.70,.5-(q.y-2.385)/.105),px*.86); return true; }
  if(n.y>.7&&q.y<.02){ float e=abs(r-1.12); m.color=vec3(.022); m.gloss=.55; m.color=mix(m.color,vec3(.12),mark(e,.012,px)); m.color*=1.-.4*mark(abs(q.z),.004,px); return true; }
  if(n.y<-.7&&q.y>2.44){ m.color=vec3(.13); if(q.y>2.55) m.shine=COOL*(mark(abs(r-.86),.045,px)*2.2+mark(abs(r-.40),.03,px)*1.4); else m.shine=COOL*mark(abs(r-1.44),.018,px)*1.4; return true; }
  if(q.x<-1.30&&abs(q.z)<.42){                                                  // ---- the board
    float h=dPanel.x*dPanel.y*.5; if(abs(q.y-1.54)<h+.075){ if(n.x<.6){ m.color=vec3(.10); m.sheen=.4; return true; }
      if(q.x>-1.376){ m.color=vec3(.24,.25,.26); m.sheen=.4; return true; }          // its frame
      float i=button(q.y), y=q.y-buttonAt(i), e=max(abs(y)-dPanel.y*.5+.008,abs(q.z)-.325); m.color=vec3(.012); if(e>.001) return true;
      float lit=step(abs(i-dLift.y),.5), hot=step(abs(i-dLift.z),.5), here=step(abs(i-dLift.x),.5)*step(dLift.y,-.5), t=word(i,vec2(.5-q.z/.60,.5-y/.090),px); float rim=mark(abs(e+.006),.0022,px);
      vec3 ink=mix(vec3(.62,.74,.86),vec3(.45,.86,1.)*1.25,here)*(1.+.9*hot); m.color=vec3(.030,.033,.038); m.sheen=.3; m.shine=vec3(.010,.013,.017)*(1.+4.*hot)+mix(vec3(.05,.06,.07),vec3(.30,.60,.75),max(here,hot*.6))*rim;
      vec3 fire=vec3(1.,.40,.08); m.shine=mix(m.shine+ink*t,fire*max(1.15-1.18*t,.012)*(.92+.08*sin(dSize.z*7.)),lit); return true; } }
  if(r>1.52&&a.y<.7){ vec3 d=q-dCab.xyz; m.color=vec3(.01); m.sheen=.5; m.sharp=300.; if(r>1.60) m.shine=shaftBy(q,normalize(d)); else m.color=vec3(.20,.21,.22); return true; }      // a window
  float y=q.y-1.45, rib=min(min(abs(g-1.00),abs(g-1.52)),min(abs(g-2.18),abs(g-2.72)))*1.44; m.color=vec3(.235,.245,.26); if(r<1.41&&abs(q.y-.98)<.04){ m.color=vec3(.36,.37,.38); m.sheen=.7; return true; }
  if(q.y<.13||q.y>2.45){ m.color=vec3(.10,.105,.112); return true; } if(rib<.05){ m.color=vec3(.15,.157,.167); return true; }
  m.color*=(1.-.55*mark(abs(q.y-.585),.006,px))*(1.-.55*mark(abs(q.y-2.28),.006,px));
  if(g>1.52&&g<2.18){ float w=pill((g-1.85)*1.5,y,.20,.50); m.color=mix(m.color,vec3(.10,.106,.113),mark(abs(w-.03),.028,px)); return true; }
  // Slots of light in two rows; while it goes they run by, as the lamps of the shaft do.
  float c=g>1.8?2.45:1.26, u=abs((g-c)*1.46)-.062, v=every(q.y-.02,.37), k=pill(u,v,.027,.105); if(q.y>.61&&q.y<2.02){ float wave=smoothstep(.55,.95,.5+.5*cos((q.y+dLift.w)*2.0943951)); m.shine=COOL*mark(max(k,0.),.004,px)*mix(1.7,.35+2.6*wave,go); m.color*=1.-.5*mark(abs(k-.012),.006,px); }
  return true; }
vec3 liftLight(vec3 q,vec3 n){ vec3 v=vec3(-.15,2.5,0.)-q; v.xz+=normalize(q.xz+vec2(.15,1e-3))*.55; float d=length(v); gTo=v/max(d,.05); gLit=COOL*1.0; float r=length(q.xz+vec2(.15,0.)), run=.5+.5*cos((q.y+dLift.w)*2.0943951);
  vec3 L=COOL*(.26+.95*max(dot(n,gTo),0.)/(1.+.34*d*d))*mix(1.,.80,dRoom.z)+COOL*.34*run*dRoom.z*smoothstep(.3,1.5,r); if(dLift.y>-.5) L+=vec3(1.,.40,.08)*.10*max(dot(n,normalize(vec3(-1.36,buttonAt(dLift.y),0.)-q)),0.)/(.3+dot(q-vec3(-1.36,buttonAt(dLift.y),0.),q-vec3(-1.36,buttonAt(dLift.y),0.))); return L; }
)";
} // namespace genesis::world::deck
