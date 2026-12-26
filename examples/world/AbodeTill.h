#pragma once
// Two metres of a field, made out of the numbers its people came to (src/TillageWays.h, docs/tillage.md): the rows of one bed or a few rows, the earth they stand on heaped or left low as it is reckoned.
// Along x, metres; y goes across the rows and is 0 in the middle of the bed. The ground shader draws the same beds in the same places, for whoever is farther off (AbodesLook.inc).
#include "AbodeForm.h"
#include "../../src/TillageWays.h"

namespace genesis::world::abode {
inline constexpr double kSwathe=2;      // metres of one piece along the rows
/// From the middle of one piece to that of the next, across; how many rows stand on one.
inline double pitch(const tillage::Till& w) { return w.bed>0 ? double(w.bed)+w.path : w.row*std::max(1.,std::floor(1.4/w.row)); }
inline int rows(const tillage::Till& w) { return std::max(1,int(std::floor((w.bed>0 ? double(w.bed) : pitch(w))/w.row+1e-3))); }
// GIVEN(till-look): what stands there has five leaves that bend over, wider in the middle; fields are sown in three different weeks, the last stands half as high. By the food plants and the year of the planet.
inline Form swathe(const tillage::Till& w, const Land& l, int stage, unsigned seed) {
    Form f; f.roots=false; const double high=w.high*(stage==0 ? .5 : stage==1 ? .78 : 1), P=pitch(w), up=std::max(w.ridge,0.f), L=kSwathe/2; const int n=rows(w), many=std::clamp(int(std::lround(kSwathe/w.apart)),1,26); const double lift=w.ridge<0 ? 0 : up, leaf=std::sqrt(w.apart*w.row*w.cover);
    const Colour earth=tone({l.soil[0]*.38,l.soil[1]*.35,l.soil[2]*.32}), green=tone(times(l.leaf,1.7),.25);
    for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; m.lit(1,0,.3,.7);
        // Earth: a bed with sloping sides, or, dug down, the banks beside it.
        const auto bank=[&](double y, double half, double h) { const double foot=half+h*.5; const V a{-L,y-foot,-.03}, b{-L,y-half,h}, c{-L,y+half,h}, d{-L,y+foot,-.03}, X{2*L,0,0}; m.quad(a+X,a,b,b+X,earth,as(kEarth)); m.quad(b+X,b,c,c+X,earth,as(kEarth)); m.quad(c+X,c,d,d+X,earth,as(kEarth)); };
        if (w.bed>0) { if (w.ridge>0) bank(0,std::max(.05,w.bed*.5-up*.25),up); else if (w.ridge<0) bank(P/2,std::max(.04,w.path*.5+w.ridge*-.1),-w.ridge); } else if (w.ridge!=0) for (int i=0;i<n;++i) { const double y=(i+.5-n*.5)*w.row, h=std::min(std::fabs(double(w.ridge)),w.row*.6); bank(w.ridge>0 ? y : y+w.row*.5,w.row*.12,h); }
        const double base=w.bed>0 || w.ridge<=0 ? lift : std::min(lift,w.row*.6); m.lit(1,0,.15,.6);
        for (int i=0;i<n;++i) { const double y=(i+.5-n*.5)*w.row; if (far) { const double t=std::min(w.row*.45,leaf*.7), h=high*.8; const V X{2*L,0,0}, a{-L,y-t,base+h*.55}, b{-L,y,base+h}, c{-L,y+t,base+h*.55}; m.quad(a+X,a,b,b+X,green,as(kLeaf)); m.quad(b+X,b,c,c+X,green,as(kLeaf)); continue; }
            for (int k=0;k<many;++k) { const auto q=[&](unsigned j) { return chance(seed*977u+unsigned(i*41+k),j); }; const V at{-L+(k+.5+.4*(q(0)-.5))*2*L/many,y+.25*(q(1)-.5)*w.row,base-.01}; const double h=high*(.82+.36*q(2)); for (int j=0;j<5;++j) { const double a=2*kPi*(j/5.+q(3))+.5*q(unsigned(10+j)), out=leaf*(.55+.35*q(unsigned(20+j))), tall=h*(.62+.38*q(unsigned(30+j))), wide=std::min(.13*leaf,.09*h); const V X{std::cos(a),std::sin(a),0}, S{-X.y*wide,X.x*wide,0}, o=at, u=at+X*(out*.35)+V{0,0,tall*.72}, e=at+X*out+V{0,0,tall}; const Colour c=tone(times(l.leaf,1.45+.6*q(unsigned(40+j))),.1); m.quad(o-S*.35,o+S*.35,u+S,u-S,c,as(kLeaf)); m.quad(u-S,u+S,e,e,c,as(kLeaf)); } } } }
    f.high=high+up; f.until=20; return f;
}
} // namespace genesis::world::abode
