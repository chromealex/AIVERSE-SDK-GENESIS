// The skin the camera holds on to (Hold.h): a ray finds its spot, the spot goes with the bones, and inside is told from outside at every edge.
#include "Hold.h"
#include <cstdio>
#include <random>

using namespace genesis::world;
using aiverse::render::float3;
static int bad=0;
static void must(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED: %s\n",what); } }

int main() {
    struct Vertex { float3 pos; std::uint8_t joints[4]{}, weights[4]{255,0,0,0}; };
    // A ball of radius 1 whose upper half hangs on the second bone.
    std::vector<Vertex> ball; std::vector<std::uint32_t> faces; const int N=24, M=48;
    for (int j=0;j<=N;++j) for (int i=0;i<=M;++i) { const float a=3.14159265f*j/N, b=6.2831853f*i/M; Vertex v; v.pos={std::sin(a)*std::cos(b),std::cos(a),std::sin(a)*std::sin(b)}; v.joints[0]=v.pos.y>.5f; ball.push_back(v); }
    for (int j=0;j<N;++j) for (int i=0;i<M;++i) { const std::uint32_t p=std::uint32_t(j*(M+1)+i), q=p+M+1; for (std::uint32_t k:{p,p+1,q+1,p,q+1,q}) faces.push_back(k); }
    Flesh f; must(!f.any(),"empty at first"); f.add(ball.data(),ball.size(),faces.data(),faces.size(),true); must(f.any() && f.points()==ball.size(),"all of it is kept");
    float rows[24]{1,0,0,0, 0,1,0,0, 0,0,1,0, 1,0,0,0, 0,1,0,0, 0,0,1,0}; std::vector<float3> skin; f.pose(rows,skin);
    Flesh::Grip g; must(f.cast(skin,{4,.9f,0},{-1,0,0},g) && std::fabs(g.way-(4-std::sqrt(1-.81f)))<.02f,"a ray meets the near side"); must(aiverse::render::dot(f.out(skin,g),float3{0,1,0})>.8f,"and the way out leads outwards there");
    { Flesh::Grip past; must(!f.cast(skin,{4,1.5f,0},{-1,0,0},past) && past.way<0,"another goes past"); }
    const float3 was=f.at(skin,g); rows[15]=.5f; rows[19]=.25f; f.pose(rows,skin); const float3 now=f.at(skin,g); must(aiverse::render::length(now-was-float3{.5f,.25f,0})<1e-5f,"the spot goes with its bone"); rows[15]=rows[19]=0; f.pose(rows,skin);
    std::mt19937 dice(3); std::normal_distribution<float> n; std::uniform_real_distribution<float> u(.3f,2.5f);
    for (int i=0;i<3000;++i) { float3 d{n(dice),n(dice),n(dice)}; d=d*(1/aiverse::render::length(d)); if (i<200) d=ball[std::size_t(i*5)].pos; const float r=u(dice); Flesh::Grip q; const auto o=f.nearest(skin,d*r,&q); must(std::fabs(o.metres-(r-1))<.012f,"metres to the skin, below zero inside"); must(aiverse::render::dot(o.out,d)>.95f,"the way out"); must(aiverse::render::length(f.at(skin,q)-o.at)<1e-4f,"and the same spot held"); }
    // Hair is seen from both sides: nobody is inside it.
    Flesh hair; const Vertex strip[3]{{{0,0,0}},{{1,0,0}},{{0,1,0}}}; const std::uint32_t one[3]{0,1,2}; hair.add(strip,3,one,3,false); hair.pose(rows,skin); must(hair.nearest(skin,{.2f,.2f,.3f}).metres>.29f && hair.nearest(skin,{.2f,.2f,-.3f}).metres>.29f,"hair has two sides");
    f.clear(); must(!f.any(),"and let go"); if (!bad) std::puts("hold: ok"); return bad ? 1 : 0;
}
