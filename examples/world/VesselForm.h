#pragma once
// What ships have in common, whatever their form: windows in streets, a coil held by stays, a skin that light presses on. A people is known in them by its
// craft (RocketForm.h). No whole ship is drawn here: the forms come from src/Shipform.h. Metres, +z ahead.
#include "RocketForm.h"

namespace genesis::world::rocket {
/// Windows in streets round a body: k0..k1 along it, rows apart by `gap` metres, one lit of those that are there. Small as windows are, whatever the ship.
inline void streets(Mesh& m, const Taste& t, const Shape& s, double k0, double k1, double gap, double size, double lit, unsigned salt, std::size_t most=2600) {
    V x, y; const V z=unit(s.axis); frame(z,x,y); m.lit(1,0,0,0); const int rows=std::max(int(s.length*(k1-k0)/gap),1); double each=gap*.8; const double all=rows*2*kPi*s.r/each; if (all>double(most)) each*=all/double(most); 
    for (int j=0;j<rows;++j) { const double k=k0+(k1-k0)*(j+.5)/rows, r=s.r*outline(t,s.body,k); const int n=std::max(int(2*kPi*r/each),3); for (int i=0;i<n;++i) { if (dice(t.seed*31u+salt+unsigned(j*7919+i),5)>lit) continue; const double a=(i+.3*(j%2))/n; const V p=place(t,s,x,y,z,a,k), n0=unit(cross(place(t,s,x,y,z,a+.002,k)-place(t,s,x,y,z,a-.002,k),place(t,s,x,y,z,a,k+.004)-place(t,s,x,y,z,a,k-.004))); const V w=unit(cross(n0,z)); m.block(p+n0*(size*.10),{size*.18,size*(.6+1.2*dice(t.seed+salt,unsigned(j*31+i))),size*.42},t.glow,as(kLamp),n0,w,0); } }
}
/// A coil the wind of a star presses on: cords of cold metal in a sheath of the people's own make, held by stays.
inline void coil(Mesh& m, const Taste& t, double z, double radius, double thick, int stays, double from, double reach) {
    m.lit(1,0,0,0); const int cols=std::min(int(120+radius*.3),420); hide(m,cols,16,0,[&](double a, double k) { const double w=2*kPi*a, b=-2*kPi*k, q=thick*(1+.30*std::exp(-std::pow((fold(a*stays*3)-.5)*9,2.)))*(1+.12*(section(t,k,a*6,1)-1)*8*.3); return V{(radius+q*std::cos(b))*std::cos(w),(radius+q*std::cos(b))*std::sin(w),z+q*std::sin(b)*1.25}; },[&](double a, double k) { const double q=std::fabs(fold(a*stays*3)-.5); return q<.10 ? t.accent : paint(t,k,fold(a*6),2); },t.stuff(),2*kPi*radius,2*kPi*thick);
    for (int i=0;i<stays;++i) { const double a=2*kPi*(i+.5)/stays; const V x{std::cos(a),std::sin(a),0}; limb(m,t,[&](double k) { return x*(from*.25+(radius-from*.25)*k)+V{0,0,z-reach*(1-k)*(1-k)}; },[&](double k) { return thick*(.75-.35*std::sin(kPi*k)); },{-x.y,x.x,0},28,10,.8); }
    m.lit(1,0,0,0); for (int i=0;i<stays*6;++i) { const double a=2*kPi*(i+.5)/(stays*6); const V x{std::cos(a),std::sin(a),0}; m.block(V{0,0,z}+x*(radius-thick*1.02),{thick*.10,thick*.9,thick*.16},t.glow,as(kLamp),x,{-x.y,x.x,0},0); }
}
/// A great skin that light presses on, in petals or in a web, by the craft.
inline void skin(Mesh& m, const Taste& t, double z, double radius, double from) {
    const bool web=t.craft==Craft::Spun; const int n=web ? 24 : t.lobes; m.lit(1,0,0,0); for (int g:{0,1}) hide(m,n*10,16,0,[&](double a, double k) { const double w=2*kPi*(g ? -a : a), pet=web ? 1-.05*std::fabs(std::sin(w*n/2)) : .72+.28*std::pow(std::fabs(std::sin(w*n/2)),.6), q=from+(radius-from)*k*(1+(pet-1)*k); return V{q*std::cos(w),q*std::sin(w),z+radius*(.16*k*k+.012*std::sin(w*n)*k)+(g ? radius*.0006 : 0)}; },[&](double a, double k) { const double rib=std::pow(std::fabs(std::cos(kPi*a*n)),24.); return web ? (fold(k*9)<.10 || rib>.4 ? t.accent : mix(t.hull,{.8,.76,.66,.6},.6)) : mix(mix({.80,.72,.62,.8},t.accent,.35+.45*k),t.second,rib*.8); },web ? kWeave : kVeil,double(n),radius);
    for (int i=0;i<n;++i) { const double a=2*kPi*i/n; const V x{std::cos(a),std::sin(a),0}; limb(m,t,[&](double k) { return x*(from+(radius*(web ? .98 : .72)-from)*k)+V{0,0,z+radius*.155*k*k-radius*.004}; },[&](double k) { return radius*.008*(1.3-k); },{-x.y,x.x,0},20,6,.4); }
}
} // namespace genesis::world::rocket
