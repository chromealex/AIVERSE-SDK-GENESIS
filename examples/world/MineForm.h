#pragma once
// What a people has at a small body it takes metal from (src/Skymetal.h says what that is made of, how much of it there is and by which phenomena it works): the
// rock, what holds it, what gathers the light, where the metal is cast. The same hand as its ships: HullForm.h, RocketForm.h. Metres; the middle of the rock is
// the origin, +z looks to the star. ASSUMED: the shape of the rock, how much of it is left, the frame round a winding and how the pieces stand to each other.
//
//   const Mesh m=rocket::mined(taste, mine, folkTall);      rocket::gathered(taste, mine)      // how far out it reaches
#include "HullForm.h"

namespace genesis::world::rocket {
/// kind: 0 rubble that never melted, 1 stone, 2 a shard of an iron heart; wide, m; light: m2 of what gathers it; plant: kg of what moves and casts the metal; skin, loop: is there one;
/// leaf: what gathers it is alive; drinks: the light is not thrown on the rock but feeds the loops; far: it stays on its own way round the star, else it was brought to the planet; from: the year they begin, 0 is now.
struct Mine { bool can=false; int kind=2; double wide=100, light=1e6, plant=1e7; bool skin=false, loop=false, drinks=false, leaf=false, far=false; double from=0; };

namespace mine_ {
inline double lump(V p, unsigned salt) { const V i{std::floor(p.x),std::floor(p.y),std::floor(p.z)}; const auto e=[](double x) { return x*x*(3-2*x); }; const double x=e(p.x-i.x), y=e(p.y-i.y), z=e(p.z-i.z); double o=0;
    for (int k=0;k<8;++k) { const int a=k&1, b=k>>1&1, c=k>>2; o+=(a ? x : 1-x)*(b ? y : 1-y)*(c ? z : 1-z)*dice(salt+unsigned(int(i.x)+a+64)*73u+unsigned(int(i.y)+b+64)*179u+unsigned(int(i.z)+c+64)*283u,71); } return o*2-1; }
/// How far its skin lies from its middle: lumps, bowls of old blows, and the side the light falls on eaten away.
struct Boulder {
    double a; unsigned salt; bool eaten; std::array<std::array<double,4>,46> bowls{};
    Boulder(double wide, unsigned s, bool eat) : a(wide/2), salt(s), eaten(eat) { for (int i=0;i<46;++i) { const double z=dice(s+unsigned(i),81)*2-1, w=dice(s+unsigned(i),82)*2*kPi, q=std::sqrt(1-z*z); bowls[std::size_t(i)]={q*std::cos(w),q*std::sin(w),z,.06+.34*std::pow(dice(s+unsigned(i),83),3.)}; } }
    double pool(V d) const { return eaten ? ramp(.70,.86,-d.z+.05*lump(d*5.,salt+9)) : 0; }
    double at(V d) const { double r=.86+.16*lump(d*1.3,salt)+.07*lump(d*2.9,salt+1)+.030*lump(d*7.,salt+2)+.012*lump(d*17.,salt+3); for (const auto& b:bowls) { const double q=std::acos(std::clamp(d.x*b[0]+d.y*b[1]+d.z*b[2],-1.,1.))/b[3]; if (q<1.5) r+=b[3]*(q<1 ? -.30*(1-q*q) : 0)+b[3]*.07*std::exp(-std::pow((q-1)*5,2.)); }
        const double k=eaten ? ramp(.58,.80,-d.z) : 0; return a*(r*(1-k)+std::min(r,.60/std::max(-d.z,.3))*k); }
};
inline V round_(double a, double k) { const double w=2*kPi*a, b=kPi*(1-k); return {std::sin(b)*std::cos(w),std::sin(b)*std::sin(w),std::cos(b)}; }
/// A winding in its frame, open rods between hoops of it: round `at`, about `axis`.
inline void winding(Mesh& m, const Taste& t, V at, V axis, double r, double thick) {
    V x, y; frame(axis,x,y); axis=unit(axis); m.lit(1,0,.05,0); hide(m,220,14,0,[&](double a, double k) { const double w=2*kPi*a, b=-2*kPi*k, q=thick*(1+.22*std::exp(-std::pow((fold(a*24)-.5)*9,2.)))*(1+.5*(section(t,k,fold(a*8),1)-1)); return at+(x*std::cos(w)+y*std::sin(w))*(r+q*std::cos(b))+axis*(q*1.3*std::sin(b)); },
        [&](double a, double k) { return std::fabs(fold(a*24)-.5)<.09 ? t.accent : paint(t,k,fold(a*6),2); },t.stuff(),2*kPi*r,2*kPi*thick);
    m.lit(1,0,0,0); for (int i=0;i<24;++i) { const double a=2*kPi*(i+.5)/24; const V d=x*std::cos(a)+y*std::sin(a); m.block(at+d*(r+thick*1.05),{thick*.12,thick*.5,thick*.12},t.glow,as(kLamp),d,cross(axis,d),0); }
}
} // namespace mine_

/// Half the width of what gathers the light, how far behind the rock it stands.
struct Bowl { double r=0, back=0; int petals=6; };
inline Bowl bowl(const Taste& t, const Mine& q) {
    Bowl o; switch (t.craft) { case Craft::Grown: case Craft::Reef: o.r=std::sqrt(q.light/o.petals)*2.05; o.back=std::max(q.drinks ? o.r*.30 : o.r*1.2,q.wide*2); break; case Craft::Spun: o.r=std::sqrt(q.light/(6*.5*std::sin(kPi/3)*.82)); o.back=q.drinks ? std::max(o.r*.5,q.wide*2) : o.r*2.5; break; default: o.r=std::sqrt(q.light/kPi); o.back=q.drinks ? std::max(o.r*.45,q.wide*2) : o.r/.64; } return o;      // a bowl gathers its light where the rock is
}
inline double gathered(const Taste& t, const Mine& q) { const auto b=bowl(t,q); return std::sqrt(b.r*b.r+b.back*b.back); }

inline Mesh mined(const Taste& t, const Mine& q, double folk) {
    using namespace mine_; using namespace built_; Mesh m; if (!q.can) return m; const V X{1,0,0}, Y{0,1,0}, Z{0,0,1}; const double a=q.wide/2; const unsigned salt=t.seed*977u+13; const Boulder rock(q.wide,salt,!q.drinks); const auto dish=bowl(t,q);
    static constexpr Colour ores[3]{{.10,.090,.080,.15},{.24,.19,.15,.15},{.30,.275,.25,.55}}; const Colour ore=ores[std::clamp(q.kind,0,2)], melt{1,.36,.07,1}; m.lit(1,0,0,.5);
    hide(m,320,200,0,[&](double u, double k) { const V d=round_(u,k); return d*rock.at(d); },[&](double u, double k) { const V d=round_(u,k); const double w=rock.pool(d), e=.5+.5*lump(d*4.,salt+5); return mix(mix(ore,ore*.55,e),{.05,.035,.03,.3},ramp(.02,.4,w)); },kRock,2*kPi*a,kPi*a);
    // Where the light falls the metal runs: a pool, and drops that let go of it.
    if (!q.drinks) { hide(m,140,30,0,[&](double u, double k) { const double w=-2*kPi*u, b=.72*k; const V d{std::sin(b)*std::cos(w),std::sin(b)*std::sin(w),-std::cos(b)}; const double p=rock.pool(d); return d*(rock.at(d)+a*(.022*ramp(.35,.9,p)-.05*(1-ramp(.1,.6,p)))); },[&](double, double k) { return mix(melt,{.62,.12,.02,1},ramp(.45,.95,k)); },kMelt,2*kPi*a*.6,a*.7); }
    const double r=std::cbrt(q.plant/700/5.7), out=a*(q.skin ? 1.34 : 1.85)+r; const V side=X, home=side*(out+r*1.3);
    // Drops on their way to where they are cast; loops hold them, or the skin.
    if (q.loop) for (int i=0;i<6;++i) { const double k=(i+.5)/6, s=a*(.035+.055*dice(salt+unsigned(i),91)); const V p=q.drinks ? side*(a*(1.04+.74*k))+Y*(a*.10*(dice(salt+unsigned(i),92)-.5))+Z*(a*.12*(dice(salt+unsigned(i),93)-.5)) : Z*(-a*(.78+.26*std::sin(kPi*k)))+side*((out)*k)+Y*(a*.10*(dice(salt+unsigned(i),92)-.5)); m.turned(p-Z*s,Z,[&] { std::vector<std::array<double,2>> l; for (int j=0;j<=14;++j) { const double b=kPi*j/14; l.push_back({s*std::sin(b),s*(1-std::cos(b))}); } return l; }(),28,mix(melt,{1,.50,.14,1},.4),as(kMelt)); }
    if (q.loop) { const double thick=q.wide*.016; for (double x:{-.66,0.,.66}) winding(m,t,side*(a*x),side,a*std::sqrt(1.62-x*x*1.1),thick); m.lit(1,0,.05,0);
        for (int i=0;i<6;++i) { const double w=2*kPi*(i+.25)/6; const V d=Y*std::cos(w)+Z*std::sin(w); limb(m,t,[&](double k) { const double x=-.72+k*(out/a+.72-r/a*.2); return side*(a*x)+d*(a*(x<.66 ? std::sqrt(std::max(1.62-x*x*1.1,.1)) : std::sqrt(1.14)+(r*.62/a-std::sqrt(1.14))*ramp(.66,out/a,x))); },[&](double) { return thick*.62; },side,60,12,.8); } }
    if (q.skin) { // fields of cloth laced round it, open where the light comes in
        constexpr int f=10; const double shut=.80, R=a*1.24; const auto at=[&](double u, double k) { const double w=2*kPi*u, b=kPi*shut*k, sag=std::fabs(std::sin(kPi*u*f)); const V d{std::sin(b)*std::cos(w),std::sin(b)*std::sin(w),std::cos(b)}; const double lip=ramp(.90,1,k); return d*(R*(1-.075*sag*std::sin(kPi*std::min(k*1.1,1.))+.05*lip)); };
        for (int g:{0,1}) hide(m,f*18,70,0,[&](double u, double k) { return at(g ? u : -u,k)*(g ? .992 : 1.); },[&](double u, double k) { const double e=fold(k*9+.5*(int(std::floor(fold(g ? u : -u)*f))%2)); return g ? mix(t.second,{.05,.04,.03,.2},.6) : e<.10 ? t.accent : mix(t.hull,t.second,.25*ramp(.5,1,e)); },kWeave,2*kPi*R,kPi*R);
        for (int i=0;i<f;++i) for (int j=0;j<26;++j) cord(m,at(double(i)/f,j/26.)*1.006,at(double(i)/f,(j+1)/26.)*1.006,R*.013,t.second,kWeave);
        for (double k:{.16,.34,.52,.70,.88,1.}) for (int i=0;i<f*8;++i) cord(m,at(i/(f*8.),k)*1.004,at((i+1)/(f*8.),k)*1.004,R*(k==1 ? .018 : .006),k==1 ? t.accent : t.second,kWeave);
        for (int i=0;i<7;++i) { const double w=2*kPi*(i+.5)/7; const V d=Y*std::cos(w)+Z*std::sin(w); cord(m,side*(R*.72)+d*(R*.72),side*(out-r*.1)+d*(r*.80),R*.010,t.accent,kWeave); } }
    // Where it is cast, and those who see to it. What is ready waits in stacks.
    dwelling(m,t,home,side,r*2.6,r,folk,salt+7); { const V foot=home+side*(r*1.5); limb(m,t,[&](double k) { return foot+side*(r*3.4*k); },[&](double) { return r*.09; },Y,30,12,.8); m.lit(1,0,0,0); for (int j=0;j<5;++j) for (int i=0;i<6;++i) { const double w=2*kPi*i/6; const V d=Y*std::cos(w)+Z*std::sin(w); if (dice(salt+unsigned(j*6+i),95)<.2) continue; m.block(foot+side*(r*(.35+.62*j))+d*(r*.34),{r*.25,r*.13,r*.17},mix({.52,.50,.47,.85},t.accent,.06+.14*(i%3==0)),as(kIngot),side,cross(d,side)); } }
    // What gathers the light, behind the rock and open to the star.
    const V heart=Z*-dish.back; const bool cloth=t.craft==Craft::Spun; if (t.craft==Craft::Grown || t.craft==Craft::Reef) { for (int i=0;i<dish.petals;++i) { const double w=2*kPi*(i+.5)/dish.petals, lean=.24; const V d=X*std::cos(w)+Y*std::sin(w), way=unit(d*std::cos(lean)+Z*std::sin(lean)); bough(m,t,heart+d*(dish.r*.03),way,unit(cross(Z,d)),q.light/dish.petals,0); } body(m,t,{heart-Z*(r*1.2),Z,r*2.4,r*1.1,1,kPod,4,70,40}); }
    else if (cloth) web(m,t,heart,X,Y,q.light,!q.drinks); else { const Colour green{.045,.13,.055,.45}; hoop(m,t,heart,X,Y,dish.r,!q.drinks,60,15,q.leaf ? &green : nullptr); }
    // The stays between it and the rest: past the rock, not through it.
    if (t.craft==Craft::Grown || t.craft==Craft::Reef) limb(m,t,[&](double k) { return heart*(1-k)+home*k-Z*(r*.9*k)+side*(r*2*std::sin(kPi*k)); },[&](double k) { return r*(.34-.16*k); },Y,70,16,1); else { const int n=cloth ? 6 : 10; for (int i=0;i<n;++i) { const double w=2*kPi*i/n, k=cloth ? 1. : .93; const V d=X*std::cos(w)+Y*std::sin(w); if (d.x<-.35) continue; const V rim=heart+d*(dish.r*k)+Z*(dish.r*(cloth ? .10 : q.drinks ? 0 : .16)*k*k); const V to=home-side*(r*.2)+unit(d-side*dot(d,side)+Y*1e-6)*(r*.8); if (cloth) cord(m,rim,to,std::max(dish.r*.0016,.5),t.accent,kWeave); else limb(m,t,[&](double e) { return rim*(1-e)+to*e; },[&](double) { return dish.r*.0026; },Y,40,8,.6); } }
    return m;
}
} // namespace genesis::world::rocket
