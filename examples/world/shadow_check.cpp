// The shadow of a crater's rim under a low sun, without a renderer: the ground that shaders() hands to the maps of the sun is asked, place by place, whether it stands in the way
// of the star, and the answer is held against the true one, worked out from the relief itself. One place, eight heights from 1500 km to 200 m: the same shadow from each.
#include "Ground.h"
#include <cstdio>
#include <string>
#include <vector>

using namespace genesis::world;
using genesis::planet::Vec;
namespace pl=genesis::planet;

namespace {
int failed=0;
void check(bool ok, const std::string& what, double got) { std::printf("%s %s: %g\n",ok ? "ok  " : "FAIL",what.c_str(),got); failed+=!ok; }
constexpr double R=4077000, kWide=17000, kDisc=.0134;      // a planet without an air, its crater, half the disc of its star at a third of our distance
const Vec kMiddle=pl::direction(59.69,-74.1);
/// A bowl 2.6 km deep with a flat floor, a peak and a rim whose height is uneven, on rolling ground.
double land(Vec d) {
    const double t=pl::length(d-kMiddle)*R/kWide; const Vec e=pl::normalize(pl::cross(Vec{0,1,0},kMiddle)), n=pl::cross(kMiddle,e); const double a=std::atan2(pl::dot(d,n),pl::dot(d,e));
    const double rim=700+160*std::sin(3*a+1)+90*std::sin(7*a)+40*std::sin(17*a), s=std::clamp((t-.55)/.45,0.,1.), bowl=t<1 ? -2600+(2600+rim)*s*s*(3-2*s) : rim*std::pow(t,-3.);
    return bowl+900*std::exp(-t*t*60)+45*std::sin(d.x*R/2100)*std::sin(d.z*R/2700)+4*std::sin(d.x*R/310+d.y*R/270);
}
void bake(const Ground::Key& k, Sheet& o) {
    const pl::Tile t{k.face,k.level,k.x,k.y}; constexpr int M=kMesh; o={}; std::vector<Vec> p((M+1)*(M+1)); double low=1e30, high=-1e30;
    for (int j=0;j<=M;++j) for (int i=0;i<=M;++i) { const Vec d=pl::normalize(t.at(double(i)/M,double(j)/M)); const double h=land(d); low=std::min(low,h); high=std::max(high,h); p[std::size_t(j*(M+1)+i)]=d*(R+h); }
    const Vec mid=pl::normalize(t.at(.5,.5)), c=mid*(R+(low+high)/2), a=pl::normalize(t.at(1,.5)-t.at(0,.5)), b=pl::normalize(pl::cross(mid,a)); double reach=0;
    const auto put=[](double* q, Vec v) { q[0]=v.x; q[1]=v.y; q[2]=v.z; }; put(o.centre,c); put(o.across,a); put(o.along,b);
    for (std::size_t i=0;i<p.size();++i) { const Vec d=p[i]-c; o.knots[i]={{float(d.x),float(d.y),float(d.z)},0,-1e6f}; reach=std::max(reach,pl::length(d)); }
    o.reach=float(reach); o.low=float(low); o.high=float(high); o.slope=.3f;
}
/// Share of the star's disc over the horizon at a place. height(direction): the ground there, below -1e8 where nothing is known.
template<class H> double sunlit(Vec d, Vec sun, double grain, const H& height) {
    const Vec p=d*(R+land(d)); double worst=-1;
    for (double t=grain*4;t<120000;t+=std::max(grain*.5,t*.004)) { const Vec q=p+sun*t; const double r=pl::length(q), h=height(q*(1/r)); if (h>-1e8) worst=std::max(worst,(R+h-r)/t); if (r-R>1600) break; }
    const double x=std::clamp(-worst/kDisc,-1.,1.); return .5+(x*std::sqrt(1-x*x)+std::asin(x))/pl::kPi;
}
double meshed(const std::vector<Ground::Shown>& tiles, Vec d) {
    double a, b; const int face=pl::faceOf(d,a,b); a=(a+1)/2; b=(b+1)/2;
    for (const auto& s:tiles) {
        const auto& t=s.node->tile; if (t.face!=face) continue; const double k=std::ldexp(1.,t.level), u=a*k-t.x, v=b*k-t.y; if (u<0 || v<0 || u>=1 || v>=1 || (s.quarter>=0 && s.quarter!=(u>=.5)+2*(v>=.5))) continue;
        return Ground::mesh(*s.node,a,b,R);
    }
    return -1e9;
}
void heights(bool phone) {
    const std::string name=phone ? "phone, " : "computer, ";
    const Vec east=pl::normalize(pl::cross(Vec{0,1,0},kMiddle)), north=pl::cross(kMiddle,east), sun=pl::normalize(east*-std::cos(.092)+kMiddle*std::sin(.092));      // five degrees over the west
    struct Place { const char* name; double x, y; }; const Place places[]={{"floor under the western wall",-.45,.1},{"floor behind the peak",.2,.02},{"foot of the eastern wall",.6,-.15},{"eastern wall, by the edge of the shadow",.655,.05},{"eastern wall",.92,.05},{"plain in front",-1.5,.2}};
    for (const auto& at:places) {
        const Vec spot=pl::normalize(kMiddle+(east*at.x+north*at.y)*(kWide/R)); double least=2, most=-1, off=0; std::size_t extra=0; int calls=0;
        for (const double far:{1500e3,600e3,310e3,130e3,47e3,18e3,2e3,200.}) {
            check(SunShade::shown(far,false,phone),name+"maps of the sun are drawn from, m",far);
            const auto card=aiverse::gfx::createCpuDevice(); auto& dev=*card; Ground ground; ground.smaller=false; if (phone) { ground.stride=2; ground.thrifty=true; ground.spare=250; ground.fine=.56; } Ground::View v; auto sheet=std::make_unique<Sheet>();
            Frame& f=v.frame; f.width=1200; f.height=700; f.radius=R; f.unit=1; f.camera.fovY=.62f; const double pixel=2*std::tan(f.camera.fovY*.5)/f.height;
            const double tilt=.44; const Vec n=pl::normalize(Vec{0,1,0}-spot*spot.y), e=pl::cross(n,spot); f.eye=spot*(R+land(spot)+far*std::cos(tilt))-n*(far*std::sin(tilt)); f.altitude=pl::length(f.eye)-R-land(pl::normalize(f.eye));
            const Vec up=pl::normalize(f.eye), north_=pl::normalize(Vec{0,1,0}-up*up.y); f.turn[0]=pl::cross(north_,up); f.turn[1]=up; f.turn[2]=north_*-1.; (void)e;
            const auto s=f.toSceneAxis(sun); f.sun={float(s.x),float(s.y),float(s.z)}; const auto look=f.toSceneAxis(pl::normalize(spot*(R+land(spot))-f.eye));
            const float3 cz{float(-look.x),float(-look.y),float(-look.z)}, cx=normalize(cross(float3{0,0,-1},cz*-1.f)*1.f+float3{1,0,0}*1e-6f), cy=normalize(cross(cz,cx));
            const float th=std::tan(f.camera.fovY*.5f), tw=th*float(f.width)/float(f.height); const float3 g=cz*-1.f, planes[4]={normalize(cx+g*tw),normalize(cx*-1.f+g*tw),normalize(cy+g*th),normalize(cy*-1.f+g*th)};
            std::vector<Ground::Shown> tiles; double tall=0;
            for (int step=0;step<120;++step) {
                f.seconds=step*.2; ground.begin(f.seconds); ground.choose(f,pixel,planes,false,v); tall=ground.shaders(f,pixel,planes,v,tiles);
                const auto list=ground.wishes; bool any=false; for (const auto& w:list) { bake(w.key,*sheet); ground.take(dev,w.key,*sheet); any=true; } if (!any && step>8) break;
            }
            const double grain=std::max(far*pixel*3,2.); const double truth=sunlit(spot,sun,grain,land), got=sunlit(spot,sun,grain,[&](Vec d) { return meshed(tiles,d); }), view=sunlit(spot,sun,grain,[&](Vec d) { return meshed(v.tiles,d); });
            // From far above a pixel is wider than the edge itself.
            if (far<=310e3) { least=std::min(least,got); most=std::max(most,got); off=std::max(off,std::fabs(got-truth)); } extra=std::max(extra,tiles.size()-v.tiles.size()); ++calls;
            std::printf("     %s%s, %7.1f km: true %.2f, by the maps %.2f, by the picture's own ground alone %.2f; tiles %zu + %zu, %.0f km towards the sun\n",name.c_str(),at.name,far/1000,truth,got,view,v.tiles.size(),tiles.size()-v.tiles.size(),tall/1000);
        }
        check(calls==8 && off<.15,name+at.name+": from no height is the light off by more",off); check(most-least<.2,name+at.name+": and it is the same from all",most-least);
        check(extra<=(phone ? 60u : 200u),name+at.name+": tiles beside the picture",double(extra));
    }
    check(!SunShade::shown(phone ? 30e3 : 500e3,true,phone),name+"under an air they end",1);
}
}

/// Maps that wait for their turn hold what moves as it stood some pictures ago, and that old shadow lay on the animal itself in dark patches that came and went (Dec 26 2026).
/// Bodies walk past the eye for four seconds, the maps are sized as look() does it: every map that a point of a body or the ground under it is looked up in (sunMaps: the finest first, passing over from .84 to .96 of its half) has to be drawn in that very picture.
namespace {
void steady() {
    for (const bool every:{true,false}) for (const int side:{2048,1024}) for (const double first:{1.4,5.7,22.6}) {
        double half[4], cx[4], cy[4]; const double step=std::cbrt(std::max(first*64,160.)/first); for (int i=0;i<4;++i) { half[i]=i ? half[i-1]*step : first; cx[i]=0; cy[i]=half[i]*.6; }
        const unsigned always=every ? 1u : 0u; int looked=0, late=0, idle=0; constexpr int kFrames=120;
        for (int n=0;n<kFrames;++n) {
            const double t=n/30.; std::vector<SunShade::Mover> all; for (int k=0;k<9;++k) all.push_back({-30+k*7.5+1.1*t,2+k*k*1.9-.4*t,k%3 ? 4.1 : 2.1});
            const unsigned fresh=always|SunShade::lags(all,half,cx,cy,4,side,always); for (int i=0;i<4;++i) idle+=!(fresh>>i&1);
            for (const auto& m:all) for (int a=0;a<16;++a) for (const double r:{0.,.5,1.}) {
                const double x=m.x+m.r*r*std::cos(a*pl::kPi/8), y=m.y+m.r*r*std::sin(a*pl::kPi/8);
                for (int i=0;i<4;++i) { const double e=std::max(std::fabs(x-cx[i]),std::fabs(y-cy[i]))/half[i]; if (e>=.96) continue; if (2*half[i]/side<=SunShade::kCoarse && m.r>=2*half[i]/side*.75) { ++looked; late+=!(fresh>>i&1); } if (e<=.84) break; }
            }
        }
        const std::string name="finest map "+std::to_string(first).substr(0,4)+" m, "+std::to_string(side)+(every ? "" : ", one map a picture"); check(looked>1000 && !late,name+": looks into an old map of what moves",late); check(idle>=kFrames/2,name+": and the maps without it still wait, a picture",double(idle)/kFrames);
    }
    const double half[4]={5,16,50,160}, zero[4]{}; check(!SunShade::lags({},half,zero,zero,4,2048,1),"nothing moves: no copies",0);
}
/// Tiles come in and sink to their own heights (Ground::kTurn), and three maps out of four wait for their turn: none that waits holds the ground more than a texel or so off. Ground at rest costs nothing.
void sinking() {
    for (const double deep:{.05,1.,30.}) for (const double fps:{60.,15.}) {
        const double half[4]={.35,2.7,20.8,160}; double old[4]{}, held[4]={deep,deep,deep,deep}, worst[4]{}; int extra=0, rest=0; double before=deep;
        for (int n=1;n<int(fps*4);++n) {
            const double t=n/fps, high=t<1.5 ? deep*std::exp(-t/.22) : 0; std::vector<SunShade::Stir> all; if (before!=high) all.push_back({1.,before-high}); before=high;
            const unsigned late=SunShade::late(all,half,old,2048,4), due=1u|1u<<(1+n%3)|late; for (int i=0;i<4;++i) { if (due>>i&1) { held[i]=high; old[i]=0; } worst[i]=std::max(worst[i],std::fabs(held[i]-high)-2*half[i]/2048-6e-4); }
            (t<1.6 ? extra : rest)+=late!=0;
        }
        const std::string name="ground that sinks "+std::to_string(deep).substr(0,5)+" m, "+std::to_string(int(fps))+" pictures a second"; check(worst[0]<=0 && worst[1]<=0 && worst[2]<=0 && worst[3]<=0,name+": a map that waits is off by more than a texel, m",*std::max_element(worst,worst+4)); check(extra>0 && !rest,name+": pictures with more maps once it lies still",rest);
    }
    double old[4]{}; const double half[4]={.35,2.7,20.8,160}; check(SunShade::late({{100,5}},half,old,2048,4)==8,"ground that moves a hundred metres off is only in the widest map",old[3]);
}
}

int main() { const auto air=[](double gas, double gasM, double haze, double hazeM) { AirModel m; m.rayleighPermille=gas; m.rayleighHeightM=gasM; m.miePermille=haze; m.mieHeightM=hazeM; return m.veils(); };
    check(air(1000,8000,1000,1200) && air(19,10282,1620,7217),"the air of the Earth and the dust of Mars are seen",1); check(!air(0,14927,120,2239) && !air(0,8000,0,1200),"the trace of haze over a bare rock is not",0);
    steady(); sinking(); heights(false); heights(true); std::printf(failed ? "%d failed\n" : "all good\n",failed); return failed!=0; }
