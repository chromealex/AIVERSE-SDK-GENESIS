// The surface out of cells (AbodeMass.h): a house of thin boards has thin walls, whole edges and no hole; a stair of cells is a slope. No renderer.
#include "AbodeMass.h"
#include <cstdio>
#include <map>

using namespace genesis::world; using K=aiverse::genesis::fabric::Kind;
static int bad=0; static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
static std::uint8_t of(K k) { return std::uint8_t(int(k)+1); }
int main() {
    const double c=.4; const int f=2, n=14, low=2; const auto fresh=[&] { mass::Mass m; m.make(c/f,-n*c/2,-n*c/2,-low*c,n*f,n*f,(10+low)*f); return m; }; const auto put=[&](mass::Mass& m, int X, int Y, int Z, K k, int fill) { for (int q=0;q<f*f*f;++q) { auto& e=m.cells[m.at(X*f+q%f,Y*f+q/f%f,(Z+low)*f+q/(f*f))]; e.stuff=of(k); e.fill=std::uint8_t(fill); e.laid=1; } };
    // Walls half a cell thick, a roof a fifth of one.
    { auto m=fresh(); for (int Z=0;Z<5;++Z) for (int Y=2;Y<12;++Y) for (int X=2;X<12;++X) if (Z==4) put(m,X,Y,Z,K::Timber,51); else if (X==2 || Y==2 || X==11 || Y==11) put(m,X,Y,Z,K::Timber,128); const auto s=abode::surface(m); double far=0, high=0, in=9; for (const auto& p:s.p) { far=std::max({far,std::fabs(p.x),std::fabs(p.y)}); high=std::max(high,p.z); if (p.z>.7 && p.z<1.3) in=std::min(in,std::max(std::fabs(p.x),std::fabs(p.y))); }
      check(std::fabs(far-1.9)<.02,"walls stand elsewhere",far,1.9); check(std::fabs(far-in-.2)<.03,"walls as thick as their cells",far-in,.2); check(high>1.8 && high<1.9,"the roof lies elsewhere",high); int corner=0; for (const auto& p:s.p) corner+=std::fabs(std::fabs(p.x)-1.9)<.01 && std::fabs(std::fabs(p.y)-1.9)<.01 && std::fabs(p.z-high)<.01; check(corner==4,"corners are rubbed off",corner);
      std::map<std::pair<unsigned,unsigned>,int> on; for (const auto& t:s.face) for (int k=0;k<3;++k) ++on[{std::min(t.v[k],t.v[(k+1)%3]),std::max(t.v[k],t.v[(k+1)%3])}]; int holes=0; for (const auto& [e,many]:on) holes+=many==1 && s.p[e.first].z>.05; check(holes==0,"holes in the skin",holes);
      auto less=s; abode::detail::thin(less,1500,9); int lifted=0; std::map<std::pair<unsigned,unsigned>,int> rim; for (const auto& t:less.face) for (int k=0;k<3;++k) ++rim[{std::min(t.v[k],t.v[(k+1)%3]),std::max(t.v[k],t.v[(k+1)%3])}]; for (const auto& [e,many]:rim) lifted+=many==1 && less.p[e.first].z>.05; check(less.face.size()<s.face.size() && lifted==0,"from afar it lifts off the ground",lifted,double(less.face.size())); }
    // Skins far thinner than a cell are not lost.
    { auto m=fresh(); for (int Z=0;Z<3;++Z) for (int X=2;X<12;++X) put(m,X,6,Z,K::Woven,14); check(abode::surface(m).face.size()>200,"a thin wall is lost",double(abode::surface(m).face.size())); }
    // A bank with steps of a cell each: the skin between its ends is flat within a seventh of a cell.
    for (K k:{K::Ashlar,K::Cob}) { auto m=fresh(); for (int Z=0;Z<8;++Z) for (int Y=2;Y<12;++Y) for (int X=2;X<11-Z;++X) put(m,X,Y,Z,k,255); const auto s=abode::surface(m); double lo=9, hi=-9; for (std::size_t i=0;i<s.p.size();++i) { const auto& p=s.p[i]; if (s.n[i].x>.5 && s.n[i].z>.5 && std::fabs(p.y)<1.2 && p.z>.8 && p.z<2.4) { lo=std::min(lo,(p.x+p.z)/1.414); hi=std::max(hi,(p.x+p.z)/1.414); } } check(hi>lo && hi-lo<.15*c,"a slope is still a stair",hi-lo,c); }
    if (!bad) std::puts("skin: walls as thick as they are, edges whole, slopes even"); return bad ? 1 : 0;
}
