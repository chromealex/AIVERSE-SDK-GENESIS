// The worker of the page that computes the ground: maps in, sheets out. No renderer, no shared memory.
#include "Sheet.h"
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <vector>
#include <emscripten/emscripten.h>

using namespace genesis;
using planet::Vec;

namespace {
std::vector<std::unique_ptr<planet::Surface>> bodies;
constexpr int N=world::kGrid, W=N+3;
double heights[W*W];
Vec points[W*W];
planet::Cover cover[W*W];
world::Sheet sheet;
}

extern "C" {
/// Pictures: life, ground, clouds, color; w, h, pointer each. Returns the body's number.
EMSCRIPTEN_KEEPALIVE int world_open(const char* json, int length, int w, int h, const std::uint8_t* relief, const std::intptr_t* p) {
    const auto pic=[&](int i) { return planet::Picture{int(p[3*i]),int(p[3*i+1]),reinterpret_cast<const std::uint8_t*>(p[3*i+2])}; };
    bodies.push_back(planet::open({std::string_view(json,std::size_t(length)),w,h,relief,pic(0),pic(1),pic(2),pic(3)}));
    return bodies.back() ? int(bodies.size())-1 : -1;
}
EMSCRIPTEN_KEEPALIVE int world_sheet_size() { return int(sizeof(world::Sheet)); }
EMSCRIPTEN_KEEPALIVE const world::Sheet* world_sheet(int body, int face, int level, int x, int y) {
    const auto& s=*bodies[std::size_t(body)];
    const planet::Tile t{face,level,x,y};
    s.fill(t,N,heights,cover);
    const double R=s.radius(), sea=s.sea();
    for (int j=0;j<W;++j) for (int i=0;i<W;++i) points[j*W+i]=t.at(double(i-1)/N,double(j-1)/N)*(R+heights[j*W+i]);
    auto& o=sheet;
    const auto at=[](int i, int j) { return (j+1)*W+i+1; };
    double low=1e30, high=-1e30;
    for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) { const double h=heights[at(i,j)]; low=std::min(low,h); high=std::max(high,h); }
    const Vec mid=t.at(.5,.5), centre=mid*(R+(low+high)/2);
    const Vec across=planet::normalize(t.at(1,.5)-t.at(0,.5)), along=planet::normalize(planet::cross(mid,across));
    // Normals against the local vertical, in axes that hang on the tile's own.
    static float nx[world::kTexels*world::kTexels], ny[world::kTexels*world::kTexels];
    float most=.02f;
    for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) {
        const Vec n=planet::normalize(planet::cross(points[at(i+1,j)]-points[at(i-1,j)],points[at(i,j+1)]-points[at(i,j-1)]));
        const Vec up=planet::normalize(points[at(i,j)]), a=planet::normalize(across-up*planet::dot(across,up)), b=planet::cross(up,a);
        const int k=j*world::kTexels+i;
        nx[k]=float(planet::dot(n,a)); ny[k]=float(planet::dot(n,b));
        most=std::max({most,std::fabs(nx[k]),std::fabs(ny[k])});
    }
    // The mean slope of a wide step is slight; from orbit the ranges read as they do on photographs with a lower sun.
    const double wide=std::clamp((std::log2(t.side(R)/N)-9)/3,0.0,1.0); const float relief=float(1+1.2*wide);
    for (int k=0;k<world::kTexels*world::kTexels;++k) { nx[k]*=relief; ny[k]*=relief; const float n=std::hypot(nx[k],ny[k]); if (n>.95f) { nx[k]*=.95f/n; ny[k]*=.95f/n; } }
    most=std::min(most*relief,.95f);
    const double shore=2*t.side(R)/N;
    const auto byte=[&](float v) { return std::uint8_t(std::lround((v/most*.5f+.5f)*254)); };
    for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) {
        const int k=j*world::kTexels+i; const auto& c=cover[at(i,j)];
        const double deep=std::clamp((sea-heights[at(i,j)])/shore,-1.0,1.0);
        const std::uint8_t f[4]{byte(nx[k]),byte(ny[k]),c.trees,std::uint8_t(128+std::lround(deep*127))}, l[4]{c.color[0],c.color[1],c.color[2],c.snow}, q[4]{c.sand,c.ice,c.rock,c.grass};
        std::copy(f,f+4,o.form+4*k); std::copy(l,l+4,o.look+4*k); std::copy(q,q+4,o.kind+4*k);
    }
    constexpr int step=N/world::kMesh, M=world::kMesh;
    float reach=0;
    const auto knot=[&](int i, int j, double down) {
        const Vec& p=points[at(i*step,j*step)], up=planet::normalize(p), d=p-centre-up*down;
        Vec q=p;
        const int u=i&1, v=j&1;
        if (u || v) q=(points[at((i-u)*step,(j-v)*step)]+points[at((i+u)*step,(j+v)*step)])*.5;
        world::Knot k{{float(d.x),float(d.y),float(d.z)},float(planet::dot(q-p,up)),float(std::clamp(sea-heights[at(i*step,j*step)],-1e6,1e6)+down)};
        reach=std::max(reach,float(planet::length(d)));
        return k;
    };
    int n=0;
    for (int j=0;j<=M;++j) for (int i=0;i<=M;++i) o.knots[n++]=knot(i,j,0);
    const double skirt=std::max((high-low)*.06,t.side(R)*.012);
    for (int i=0;i<=M;++i) o.knots[n++]=knot(i,0,skirt);
    for (int i=0;i<=M;++i) o.knots[n++]=knot(M,i,skirt);
    for (int i=0;i<=M;++i) o.knots[n++]=knot(M-i,M,skirt);
    for (int i=0;i<=M;++i) o.knots[n++]=knot(0,M-i,skirt);
    const auto put=[](double* d, Vec v) { d[0]=v.x; d[1]=v.y; d[2]=v.z; };
    put(o.centre,centre); put(o.across,across); put(o.along,along);
    o.reach=reach; o.low=float(low); o.high=float(high); o.slope=most;
    return &o;
}
EMSCRIPTEN_KEEPALIVE double world_height(int body, double x, double y, double z, double step) { return bodies[std::size_t(body)]->height({x,y,z},step); }
}
