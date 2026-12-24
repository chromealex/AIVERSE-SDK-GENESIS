// Diamond dust of the viewer (examples/world/Crystals.h) against rays traced here through hexagonal prisms of ice: where the rings and the false suns stand,
// how bright they are, how much light is given out in all.
#include "examples/world/Crystals.h"
#include <array>
#include <cstdio>
#include <functional>
#include <random>
#include <vector>

namespace gw=genesis::world;
static int bad=0;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x); ++bad; } } while (0)

struct V { double x=0, y=0, z=0; };
static V operator+(V a, V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
static V operator*(V a, double k) { return {a.x*k,a.y*k,a.z*k}; }
static double dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static V cross(V a, V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
static V unit(V a) { return a*(1/std::sqrt(dot(a,a))); }
constexpr double kPi=3.14159265358979, kDeg=kPi/180;

static double glass(double c, double q, double e) { const double a=(c-e*q)/(c+e*q), b=(q-e*c)/(q+e*c); return .5*(a*a+b*b); }

/// Rays that travel along d through prisms of radius 1 and the given length. axes() turns each crystal, out(direction, share) takes what leaves it. Back: rays that hit.
static int trace(int rays, double n, double length, V d, const std::function<std::array<V,3>(std::mt19937&)>& axes, const std::function<void(V,double)>& out) {
    std::mt19937 dice(7); std::uniform_real_distribution<double> one(0,1); int hits=0; const double R=std::hypot(1,length/2);
    const V side=unit(cross(d,std::fabs(d.z)<.9 ? V{0,0,1} : V{1,0,0})), top=cross(d,side);
    for (int i=0;i<rays;++i) {
        const auto a=axes(dice); std::array<V,8> face; std::array<double,8> far;
        for (int k=0;k<6;++k) { face[std::size_t(k)]=a[0]*std::cos(k*kPi/3)+a[1]*std::sin(k*kPi/3); far[std::size_t(k)]=std::sqrt(3)/2; }
        face[6]=a[2]; face[7]=a[2]*-1; far[6]=far[7]=length/2;
        const double r=R*std::sqrt(one(dice)), t=2*kPi*one(dice); V p=side*(r*std::cos(t))+top*(r*std::sin(t))+d*(-3*R);
        double in=-1e9, off=1e9; std::size_t at=0;
        for (std::size_t k=0;k<8;++k) { const double c=dot(d,face[k]), s=(far[k]-dot(p,face[k]))/c; if (c<0 && s>in) { in=s; at=k; } if (c>0) off=std::min(off,s); }
        if (in>=off) continue;
        ++hits; p=p+d*in; V m=face[at]; double c=-dot(d,m), q=std::sqrt(1-(1-c*c)/n/n), f=glass(c,q,n), w=1-f; out(d+m*(2*c),f); V v=d*(1/n)+m*(c/n-q);
        for (int b=0;b<12 && w>1e-4;++b) {
            double s=1e9; for (std::size_t k=0;k<8;++k) { const double e=dot(v,face[k]); if (e>1e-9) if (const double z=(far[k]-dot(p,face[k]))/e; z<s) { s=z; at=k; } }
            p=p+v*s; m=face[at]; c=dot(v,m); const double g=1-(1-c*c)*n*n; f=1; if (g>0) { q=std::sqrt(g); f=glass(c,q,1/n); out(v*n+m*(q-n*c),w*(1-f)); } w*=f; v=v+m*(-2*c);
        }
    }
    return hits;
}

int main() {
    // Edges of the rings: 22 and 46 degrees, red inside.
    CHECK(std::fabs(gw::iceBend(1.31,60)-21.84)<.05 && std::fabs(gw::iceBend(1.31,90)-45.7)<.15);
    CHECK(gw::iceBend(gw::kIce[0],60)<gw::iceBend(gw::kIce[1],60)-.1 && gw::iceBend(gw::kIce[1],60)<gw::iceBend(gw::kIce[2],60)-.2);
    // A false sun moves away from the ring as the star climbs, and above 60.7 degrees there is none.
    CHECK(std::fabs(gw::iceBend(1.31,60,std::sin(30*kDeg))-gw::iceBend(1.31,60))>2 && gw::iceBend(1.31,60,std::sin(60*kDeg))>0 && gw::iceBend(1.31,60,std::sin(61.5*kDeg))<0);

    // Crystals turned every way.
    std::vector<double> sum(180); std::normal_distribution<double> bell; const V d{1,0,0};
    const int hits=trace(700000,1.31,2,d,[&](std::mt19937& g) { const V c=unit({bell(g),bell(g),bell(g)}), a=unit(cross(c,{bell(g),bell(g),bell(g)})); return std::array<V,3>{a,cross(c,a),c}; },
        [&](V o, double w) { sum[std::size_t(std::min(std::acos(std::clamp(dot(o,d),-1.,1.))/kDeg,179.))]+=w; });
    const auto ice=[](double a) { return double(gw::ice_text::iceRing(float(a),float(gw::iceBend(1.31,60)),float(gw::iceBend(1.31,90)),.05f)); };
    const auto traced=[&](int a, int b) { double w=0; for (int i=a;i<b;++i) w+=sum[std::size_t(i)]; return w*2/(hits*(std::cos(a*kDeg)-std::cos(b*kDeg))); };
    const auto drawn=[&](int a, int b) { double w=0; for (int i=a*20;i<b*20;++i) w+=ice((i+.5)/20)*(std::cos(i*kDeg/20)-std::cos((i+1)*kDeg/20)); return w/(std::cos(a*kDeg)-std::cos(b*kDeg)); };
    for (const auto& q : {std::array<int,2>{8,21},{22,23},{23,25},{25,28},{28,33},{33,44},{46,48},{48,55},{60,80},{80,120},{120,170}}) {
        const double t=traced(q[0],q[1]), y=drawn(q[0],q[1]); std::printf("%3d-%3d degrees: traced %.2f, drawn %.2f\n",q[0],q[1],t,y); CHECK(y>t*.7-.05 && y<t*1.35+.05);
    }
    const double through=sum[0]/hits; std::printf("straight on %.2f, given out by the rings and the rest %.2f\n",through,drawn(0,180)); CHECK(std::fabs(drawn(0,180)+through-1)<.12);

    // Plates that fall level, the star 15 degrees high: the light gathers where the false sun is drawn, level with the star.
    const double up=std::sin(15*kDeg); const V low=unit({std::cos(15*kDeg),0,-up}); std::vector<double> along(90); double dogs=0, all=0;
    const int plates=trace(300000,1.31,.3,low,[&](std::mt19937& g) { std::uniform_real_distribution<double> t(0,2*kPi); const double k=t(g); return std::array<V,3>{V{std::cos(k),std::sin(k),0},V{-std::sin(k),std::cos(k),0},V{0,0,1}}; },
        [&](V o, double w) { all+=w; if (std::fabs(o.z-low.z)>1e-6) return; const double t=std::fabs(std::atan2(o.y,o.x))/kDeg; if (t<90) along[std::size_t(t)]+=w; if (t>15 && t<50) dogs+=w; });
    std::size_t most=10; for (std::size_t i=10;i<80;++i) if (along[i]>along[most]) most=i;
    const double edge=gw::iceBend(1.31,60,up); double lit=0; for (int i=-60;i<900;++i) for (int j=-90;j<90;++j) lit+=2*gw::ice_text::iceDog(float(i*.05),float(j*.1),.25f)*.05*.1*kDeg*kDeg/(4*kPi)*std::cos(15*kDeg);
    std::printf("false sun: traced in degree %d, drawn from %.1f; share of the light traced %.3f, drawn %.3f\n",int(most),edge,dogs/plates,lit); CHECK(std::fabs(double(most)+.5-edge)<1.5);
    CHECK(std::fabs(all/plates-1)<.02 && lit>.7*dogs/plates && lit<1.2*dogs/plates);
    // Plates lean by a degree or three, and no more light comes off them than falls on them.
    double lean=0; for (int i=0;i<900;++i) lean+=gw::ice_text::iceTilt(float(i*.05))*std::sin(i*.05*kDeg)*std::cos(i*.05*kDeg)*.05*kDeg*2*kPi; std::printf("leaning plates %.2f\n",lean); CHECK(std::fabs(lean-1)<.05);
    CHECK(gw::ice_text::iceGlass(1)<.03 && gw::ice_text::iceGlass(1)>.01 && gw::ice_text::iceGlass(.02f)>.8);
    CHECK(gw::crystalsGlsl().find("inline")==std::string::npos);
    return bad!=0;
}
