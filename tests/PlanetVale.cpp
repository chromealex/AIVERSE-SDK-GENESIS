// The field of the triceratops (examples/planet/Vale.h): level where the animals stand, one tree on it, mountains in the west, and no seam anywhere.
#include "../examples/planet/Vale.h"
#include <cstdio>
#include <string>
#include <vector>

using namespace genesis::planet;

namespace {
int bad=0;
void check(bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what.c_str()); } }
/// A plain with a sea far away.
struct Plain final : Surface {
    Wood trees; Plain() { trees.kinds=Wood::bygone(67); trees.heightM=24; trees.crownM=15; }
    double radius() const override { return 6371000; }
    double height(Vec d, double) const override { return 300+100*d.y; }
    double sea() const override { return 0; }
    const Wood* wood() const override { return &trees; }
    void fill(const Tile& t, int n, double* h, Cover* c) const override {
        for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { h[j*(n+3)+i]=height(t.at(double(i-1)/n,double(j-1)/n),0); if (c) { c[j*(n+3)+i]={}; c[j*(n+3)+i].trees=200; } }
    }
};
}

int main() {
    constexpr double lat=53.703037, lon=-66.66825, R=6371000; const auto vale=Vale::over(std::make_unique<Plain>(),lat,lon); const Plain plain;
    const double la=lat*kPi/180, lo=lon*kPi/180; const Vec up=direction(lat,lon), east{-std::sin(lo),0,-std::cos(lo)}, north{-std::sin(la)*std::cos(lo),std::cos(la),std::sin(la)*std::sin(lo)};
    const auto at=[&](double x, double y) { return normalize(up*R+east*x+north*y); };
    const double base=vale->height(up,1); double low=1e9, high=-1e9, west=0, other=0;
    for (int a=0;a<360;a+=5)
        for (double r=10;r<400;r*=1.3) { const double h=vale->height(at(r*std::cos(a*kPi/180),r*std::sin(a*kPi/180)),1); low=std::min(low,h); high=std::max(high,h); }
    check(high-low<8,"the field is not level: "+std::to_string(high-low));
    for (int a=0;a<360;a+=2)
        for (double r=2e3;r<30e3;r*=1.05) { const double x=r*std::cos(a*kPi/180), y=r*std::sin(a*kPi/180), h=vale->height(at(x,y),30)-base; if (x<-.4*r) west=std::max(west,h); else if (x>.3*r) other=std::max(other,h); }
    check(west>1500,"no mountains in the west"); check(other<400,"mountains where only hills should be: "+std::to_string(other));

    // Seen from orbit it is no disc: how far it reaches differs from one bearing to the next.
    double least=1e9, most=0; for (int a=0;a<360;a+=5) { double r=100e3; while (r>10e3 && !(vale->water(at(r*std::cos(a*kPi/180),r*std::sin(a*kPi/180)),30)<0)) r-=500; least=std::min(least,r); most=std::max(most,r); }
    check(least>22e3 && most-least>15e3,"its edge is a circle: "+std::to_string(least)+" to "+std::to_string(most));
    for (const double x:{100e3,-120e3}) check(vale->height(at(x,0),30)==plain.height(at(x,0),30),"it changes land far away");

    // Tiles of one level meet, and eight at once say what one by one says.
    constexpr int n=16, w=n+3; for (const int level:{9,13,20}) {
        double a, b; const int face=faceOf(at(-9000,300),a,b); const double s=std::ldexp(1.0,level); const Tile t{face,level,int((a+1)/2*s),int((b+1)/2*s)}, right{face,level,t.x+1,t.y};
        std::vector<double> h(w*w), g(w*w); std::vector<Cover> c(w*w), k(w*w); vale->fill(t,n,h.data(),c.data()); vale->fill(right,n,g.data(),k.data()); bool same=true;
        for (int j=0;j<w;++j) same=same && h[std::size_t(j*w+n+1)]==g[std::size_t(j*w+1)]; check(same,"a seam between tiles of level "+std::to_string(level));
        std::array<Vec,8> d; std::array<double,8> e; for (int i=0;i<8;++i) d[std::size_t(i)]=at(-40e3+i*5e3,i*900.); vale->heights(d,t.side(R)/n,e); for (std::size_t i=0;i<8;++i) check(e[i]==vale->height(d[i],t.side(R)/n),"eight at once differ");
    }
    // A mesh twice as wide shows the same mountain.
    double worst=0;
    for (int i=0;i<400;++i) { const Vec d=at(-15e3-i*31.,-4e3+i*23.); worst=std::max(worst,std::fabs(vale->height(d,40)-vale->height(d,20))); } check(worst<40,"levels differ by "+std::to_string(worst));

    // One tree within the field; it stands on every level a viewer asks for.
    const Wood& wood=*vale->wood(); check(wood.alone.size()==1 && wood.kinds[std::size_t(wood.alone[0].kind)].model==std::string_view("elder"),"the tree is of another kind");
    for (int level=woodLevel(R,wood)-3;level<=woodLevel(R,wood);++level) {
        double a, b; const Vec tree=at(Vale::kTree[0],Vale::kTree[1]); const int face=faceOf(tree,a,b); const double s=std::ldexp(1.0,level); const Tile t{face,level,int((a+1)/2*s),int((b+1)/2*s)}; const Grove g=plant(*vale,t,wood,level>=woodLevel(R,wood)); int near=0;
        for (const auto& q:g.trees) { const Vec p=g.middle+Vec{q.x,q.y,q.z}; if (length(p-up*(R+base))<Vale::kField*.9) { ++near; check(length(normalize(p)-tree)*R<.5,"the tree stands elsewhere"); check(std::fabs(length(p)-R-vale->height(tree,1))<1.5,"the tree hangs"); } }
        check(near==1,"trees in the field: "+std::to_string(near));
    }
    check(vale->swept(up,.1),"stones in the field"); std::printf(bad ? "FAILED\n" : "vale: field %.1f m, west %.0f m, elsewhere %.0f m\n",high-low,west,other); return bad ? 1 : 0;
}
