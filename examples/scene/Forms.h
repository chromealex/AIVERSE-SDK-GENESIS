// Plants that are not trees, as TerraWeave prototypes: geometry of the plant plans whose habit has no
// Arbor recipe (Terra.h hands the engine's prototype over, this file replaces what it draws).
//
//   columnar + frond    a trunk with a crown of divided leaves (palms and tree ferns)
//   columnar + spine    ribbed water-storing columns with arms, or barrels
//   rosette + fleshy    thick pointed leaves from the ground
//   rosette (herbs)     flat leaves from the ground; ending in snap traps or standing as pitchers
//   cushion, tuft       low domes of shoots; tufts as clumps of blades
//
// Every length, count and angle comes from the plan (PlantPlan.h); the seed only varies turns, leans and
// lengths. A model has three detail tiers (TerraWeave picks one by distance) and three materials:
//   0 stem    trunk, spines: the plan's stem colour
//   1 leaf    everything green: neutral white, the season's colour comes from the forest's foliage tint
//             (PlantLifeTerra.h foliageTint); vertex colours shade it and carry the flutter weight in alpha
//   2 accent  flowers, trap and pitcher mouths: Terra.h recolours them as they open
//
// Limitations: far cards (TerraWeave impostors) show stem and leaves without the shading or the flowers;
// a clump of ground plants follows the slope only by sinking its roots, not plant by plant.
#pragma once

#include "Herd.h"
#include "PlantLife.h"
#include "engine/render/Model.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::scene::forms {

using render::float2;
using render::float3;

inline constexpr float kTurn=6.2831853f, kGolden=2.3999632f;

// Does a plan need this file (true), or is it an Arbor tree or a meadow (false)?
inline bool handles(const Plant& p) {
    if (p.layer=="aquatic" || p.habit=="branched") return false;
    return !(p.layer=="ground" && p.habit=="tuft");
}

namespace detail {
struct Part { std::vector<render::ModelVertex> v; std::vector<uint32_t> i; };

inline float unit(std::uint64_t seed,int salt) {
    return float(plantlife::detail::mixBits(seed+std::uint64_t(salt)*0x9e3779b97f4a7c15ULL)%65536)/65536.f;
}
inline uint32_t shade(float k,float weight=0) {
    const uint32_t g=uint32_t(std::lround(std::clamp(k,0.f,1.f)*255.f)), a=uint32_t(std::lround(std::clamp(weight,0.f,1.f)*255.f));
    return g|(g<<8)|(g<<16)|(a<<24);
}
// Flutter weight of a point `lengthM` out along a leaf: the engine's sway graph moves a vertex by
// weight^2 x up to 0.35 m, and a leaf's tip should tremble by a share of its own length.
inline float flutter(float lengthM,float along) { return std::sqrt(std::clamp(lengthM*.3f,0.f,1.f))*along; }

inline float3 any(float3 d) { return std::fabs(d.y)<.9f ? float3{0,1,0} : float3{1,0,0}; }
inline float3 polar(float yaw,float tilt) { return {std::sin(tilt)*std::cos(yaw),std::cos(tilt),std::sin(tilt)*std::sin(yaw)}; }

struct Pen {
    std::array<Part,3> part;
    float3 at{};   // offset of the plant being drawn (clumps)

    uint32_t vertex(int m,float3 p,float3 n,float2 uv,uint32_t c) {
        auto& o=part[std::size_t(m)];
        render::ModelVertex v;
        v.pos=p+at; v.nrm=render::normalize(n); v.uv=uv; v.color=c;
        o.v.push_back(v);
        return uint32_t(o.v.size()-1);
    }
    void quad(int m,uint32_t a,uint32_t b,uint32_t c,uint32_t d) {
        auto& i=part[std::size_t(m)].i;
        i.insert(i.end(),{a,b,c,b,d,c});
    }
    void triangle(int m,float3 a,float3 b,float3 c,uint32_t ca,uint32_t cb,uint32_t cc) {
        const float3 n=render::cross(b-a,c-a);
        const uint32_t x=vertex(m,a,n,{0,0},ca), y=vertex(m,b,n,{1,0},cb), z=vertex(m,c,n,{.5f,1},cc);
        part[std::size_t(m)].i.insert(part[std::size_t(m)].i.end(),{x,y,z});
    }

    // A swept tube: radius per path point; ribs > 0 folds the wall into that many ridges.
    struct Ring { float3 p; float r; float shade; };
    void tube(int m,const std::vector<Ring>& path,int sides,int ribs=0,float ribDepth=.16f) {
        if (path.size()<2) return;
        float3 u{};
        uint32_t last=0;
        for (std::size_t k=0;k<path.size();++k) {
            const float3 dir=render::normalize(path[std::min(k+1,path.size()-1)].p-path[k ? k-1 : 0].p);
            u=k ? u-dir*render::dot(u,dir) : render::cross(any(dir),dir);
            u=render::normalize(u);
            const float3 w=render::cross(dir,u);
            // The wall's slope along the path leans the normals (domes, tapers).
            const std::size_t lo=k ? k-1 : 0, hi=std::min(k+1,path.size()-1);
            const float run=std::max(render::length(path[hi].p-path[lo].p),1e-4f), rise=(path[hi].r-path[lo].r)/run;
            uint32_t first=0;
            for (int s=0;s<=sides;++s) {
                const float a=float(s)/float(sides)*kTurn;
                const float fold=ribs>0 ? std::cos(a*float(ribs)) : 0.f;   // 1 ridge, -1 furrow
                const float3 out=u*std::cos(a)+w*std::sin(a), side=w*std::cos(a)-u*std::sin(a);
                const float r=path[k].r*(1-ribDepth*(.5f-.5f*fold)*(ribs>0 ? 1.f : 0.f));
                const float3 n=out+side*(ribs>0 ? ribDepth*.5f*float(ribs)*std::sin(a*float(ribs)) : 0.f)-dir*rise;
                const uint32_t id=vertex(m,path[k].p+out*r,n,{float(s)/float(sides)*2.f,float(k)*.5f},shade(path[k].shade*(ribs>0 ? .8f+.2f*fold : 1.f)));
                if (!s) first=id;
            }
            if (k) for (int s=0;s<sides;++s) quad(m,last+uint32_t(s),first+uint32_t(s),last+uint32_t(s)+1,first+uint32_t(s)+1);
            last=first;
        }
    }
    // A flat or folded leaf along a path. half: half width per point, fold: how far the midrib lies
    // below the edges (share of the half width).
    struct Rib { float3 p; float half; float shade; float weight; };
    void leaf(int m,const std::vector<Rib>& path,float3 across,float fold=.25f) {
        uint32_t last=0;
        for (std::size_t k=0;k<path.size();++k) {
            const float3 dir=render::normalize(path[std::min(k+1,path.size()-1)].p-path[k ? k-1 : 0].p);
            const float3 up=render::normalize(render::cross(dir,across));
            const float h=path[k].half, v=float(k)/float(path.size()-1);
            const float3 lift=up*(h*fold);
            const uint32_t c=shade(path[k].shade,path[k].weight), mid=shade(path[k].shade*.82f,path[k].weight);
            const uint32_t a=vertex(m,path[k].p-across*h+lift,up+across*fold,{0,v},c);
            vertex(m,path[k].p,up,{.5f,v},mid);
            vertex(m,path[k].p+across*h+lift,up-across*fold,{1,v},c);
            if (k) { quad(m,last,a,last+1,a+1); quad(m,last+1,a+1,last+2,a+2); }
            last=a;
        }
    }
    // A flower: a cup of petals facing `dir`.
    void flower(float3 p,float3 dir,float r,int petals) {
        const float3 u=render::normalize(render::cross(any(dir),dir)), w=render::cross(dir,u);
        for (int k=0;k<petals;++k) {
            const float a=float(k)/float(petals)*kTurn, b=a+kTurn*.42f/float(petals), c=a-kTurn*.42f/float(petals);
            const auto out=[&](float x,float y,float z) { return p+(u*std::cos(x)+w*std::sin(x))*y+dir*z; };
            triangle(2,p,out(c,r*.7f,r*.45f),out(a,r,r*.55f),shade(.7f),shade(1),shade(1));
            triangle(2,p,out(a,r,r*.55f),out(b,r*.7f,r*.45f),shade(.7f),shade(1),shade(1));
        }
    }
};

struct Size {
    float height, crown, stem, leaf, width, angle, leaves;
    explicit Size(const Plant& p)
        : height(std::max(float(p.heightMm)*.001f,.01f)),crown(std::max(float(p.crownMm)*.001f,.02f)),stem(std::max(float(p.stemMm)*.001f,.002f)),
          leaf(std::max(float(p.leafMm)*.001f,.004f)),width(std::max(float(p.leafWidthMm)*.001f,.001f)),angle(float(p.leafAngleMrad)*.001f),leaves(float(p.leaves)) {}
};

// A trunk with a crown of large divided leaves.
inline void palm(Pen& pen,const Size& s,std::uint64_t seed,int tier) {
    const float yaw=unit(seed,1)*kTurn, lean=(.02f+.1f*unit(seed,2))*s.height, r=s.stem*.5f;
    const int rows=tier==0 ? 14 : tier==1 ? 6 : 3, sides=tier==0 ? 10 : tier==1 ? 6 : 4;
    std::vector<Pen::Ring> trunk;
    const auto at=[&](float f) { return float3{std::cos(yaw)*lean*f*f,s.height*f,std::sin(yaw)*lean*f*f}; };
    trunk.push_back({{0,-.3f,0},r*1.35f,.8f});
    for (int k=0;k<=rows;++k) {
        const float f=float(k)/float(rows);
        // A flared foot, then a slow taper; leaf scars as rings on the near tier.
        trunk.push_back({at(f),r*(1-.35f*f+.35f*std::exp(-f*14.f))*(tier==0 && k%2 ? 1.05f : 1.f),.75f+.25f*float(k%2)});
    }
    pen.tube(0,trunk,sides);
    const float3 top=at(1);
    const int fronds=std::clamp(int(s.leaves),5,22);
    for (int k=0;k<fronds;++k) {
        const float a=yaw+float(k)*kGolden, young=float(k)/float(fronds);
        // The youngest leaves stand, the oldest hang; the plan's angle is the crown's middle.
        const float tilt=s.angle*(1.35f-1.0f*young)+.12f*(unit(seed,10+k)-.5f), len=s.leaf*(.85f+.2f*unit(seed,40+k));
        const float bend=.55f+.5f*(1-young);
        const int joints=tier==0 ? 7 : tier==1 ? 5 : 4;
        std::vector<float3> rachis{top};
        for (int j=1;j<=joints;++j) rachis.push_back(rachis.back()+polar(a,std::min(tilt+bend*float(j)/float(joints),2.9f))*(len/float(joints)));
        const float3 across{-std::sin(a),0,std::cos(a)};
        const auto on=[&](float f) { const float x=f*float(joints); const int j=std::min(int(x),joints-1); return rachis[std::size_t(j)]+(rachis[std::size_t(j)+1]-rachis[std::size_t(j)])*(x-float(j)); };
        const float tone=.72f+.28f*unit(seed,70+k);
        const auto reach=[&](float f) { return s.width*.5f*std::sin(std::clamp(.25f+f*.72f,0.f,1.f)*3.14159f); };
        if (tier==2) {   // one folded strip
            std::vector<Pen::Rib> strip;
            for (int j=0;j<=joints;++j) { const float f=float(j)/float(joints); strip.push_back({rachis[std::size_t(j)],reach(f)*.75f,tone,flutter(len,f)}); }
            pen.leaf(1,strip,across,.45f);
            continue;
        }
        std::vector<Pen::Rib> spine;
        for (int j=0;j<=joints;++j) { const float f=float(j)/float(joints); spine.push_back({rachis[std::size_t(j)],std::max(r*.16f*(1-f),.004f),tone*.8f,flutter(len,f)}); }
        pen.leaf(1,spine,across,0);
        const int pairs=tier==0 ? 20 : 9;
        for (int j=0;j<pairs;++j) {
            const float f=(float(j)+1.2f)/float(pairs+1);
            const float3 base=on(f), along=render::normalize(on(std::min(f+.06f,1.f))-on(std::max(f-.06f,0.f)));
            const float w=len/float(pairs)*(tier==0 ? .75f : 1.f), out=reach(f);
            for (int side=-1;side<=1;side+=2) {
                // Leaflets point outward and a little forward, and hang at their ends.
                const float3 dir=render::normalize(across*float(side)+along*.55f);
                const float3 tip=base+dir*out-float3{0,1,0}*(out*.28f), mid=base+dir*(out*.45f);
                const float ww=flutter(len,f), wt=flutter(len,std::min(f+.35f,1.f));
                pen.triangle(1,base-along*(w*.35f),mid-along*(w*.5f),base+along*(w*.35f),shade(tone*.8f,ww),shade(tone,ww),shade(tone*.8f,ww));
                pen.triangle(1,mid-along*(w*.5f),mid+along*(w*.5f),base+along*(w*.35f),shade(tone,ww),shade(tone,ww),shade(tone*.8f,ww));
                pen.triangle(1,mid-along*(w*.5f),tip,mid+along*(w*.5f),shade(tone,ww),shade(tone,wt),shade(tone,ww));
            }
        }
    }
}

// Ribbed water-storing column; tall ones grow upturned arms, short ones stay barrels.
inline void column(Pen& pen,const Size& s,std::uint64_t seed,int tier,bool tall,bool ribbed) {
    const float r=s.stem*.5f;
    const int ribs=ribbed ? std::clamp(int(9+s.stem*9),9,20) : 0;
    const int sides=tier==2 ? 8 : ribs>0 ? ribs*(tier==0 ? 4 : 2) : tier==0 ? 16 : 10;
    const int folds=tier==2 ? 0 : ribs;
    const auto body=[&](std::vector<float3> path,float radius) {
        std::vector<Pen::Ring> rings;
        const int n=int(path.size());
        for (int k=0;k<n;++k) {
            const float f=float(k)/float(n-1);
            rings.push_back({path[std::size_t(k)],radius*(tall ? .86f+.14f*std::sin(f*2.6f+.3f) : .8f+.2f*std::sin(f*2.4f+.4f)),.78f+.22f*f});
        }
        // The dome over the growing tip.
        const float3 end=path.back(), dir=render::normalize(path.back()-path[std::size_t(n-2)]);
        const float r0=rings.back().r;
        const int cap=tier==0 ? 4 : 2;
        for (int k=1;k<=cap;++k) { const float a=float(k)/float(cap)*1.5708f; rings.push_back({end+dir*(r0*std::sin(a)),std::max(r0*std::cos(a),.001f),1}); }
        pen.tube(1,rings,sides,folds);
        // Spines along the ridges: pale needles in pairs, only near the eye.
        if (tier==0 && ribs>0) {
            const int levels=std::clamp(int(240/ribs),4,18);
            const float len=std::max(s.leaf*.8f,.02f);
            for (int l=0;l<levels;++l) {
                const float x=(float(l)+.5f)/float(levels)*float(rings.size()-1);
                const std::size_t j=std::min(std::size_t(x),rings.size()-2);
                const float t=x-float(j), rr=rings[j].r+(rings[j+1].r-rings[j].r)*t;
                const float3 c=rings[j].p+(rings[j+1].p-rings[j].p)*t, d=render::normalize(rings[j+1].p-rings[j].p);
                float3 u=render::cross(any(d),d); u=render::normalize(u);
                const float3 w=render::cross(d,u);
                for (int k=0;k<ribs;++k) {
                    const float a=float(k)/float(ribs)*kTurn;
                    const float3 out=u*std::cos(a)+w*std::sin(a), side=w*std::cos(a)-u*std::sin(a), p=c+out*(rr*.98f);
                    for (int q=-1;q<=1;q+=2) pen.triangle(0,p-d*(len*.05f),p+d*(len*.05f),p+(out+side*(.7f*float(q))+d*.35f)*len,shade(1),shade(1),shade(1));
                }
            }
        }
        return std::pair{end+dir*r0,dir};
    };
    std::vector<std::pair<float3,float3>> tips;
    const float top=std::max(s.height-r,r*.8f);
    std::vector<float3> trunk{{0,-std::min(.3f,s.height*.15f),0}};
    const int rows=tier==0 ? 9 : tier==1 ? 5 : 3;
    for (int k=0;k<=rows;++k) trunk.push_back({0,top*float(k)/float(rows),0});
    tips.push_back(body(trunk,r));
    if (tall) {
        const int arms=int(unit(seed,3)*4.99f);
        for (int k=0;k<arms;++k) {
            const float a=unit(seed,4)*kTurn+float(k)*kGolden, ra=r*(.55f+.15f*unit(seed,20+k)), out=std::max(s.crown*.5f-ra,r+ra*1.6f)*(.7f+.3f*unit(seed,30+k));
            const float y=s.height*(.28f+.25f*unit(seed,40+k)), up=(s.height-y)*(.35f+.45f*unit(seed,50+k));
            const float3 d{std::cos(a),0,std::sin(a)};
            // Out of the trunk, round the elbow, then up beside it.
            std::vector<float3> arm{{d.x*r*.5f,y-ra*.3f,d.z*r*.5f}};
            const int bend=tier==0 ? 6 : 3;
            const float el=std::min(out*.6f,up*.8f);
            for (int j=0;j<=bend;++j) { const float t=float(j)/float(bend)*1.5708f; arm.push_back(float3{0,y,0}+d*(out-el+el*std::sin(t))+float3{0,1,0}*(el*(1-std::cos(t)))); }
            const int straight=tier==0 ? 4 : 2;
            for (int j=1;j<=straight;++j) arm.push_back(float3{0,y+el,0}+d*out+float3{0,1,0}*(up*float(j)/float(straight)));
            tips.push_back(body(arm,ra));
        }
    }
    if (tier<2) for (std::size_t k=0;k<tips.size();++k) {
        const int buds=tier==0 ? 5 : 3;
        const float fr=std::clamp(r*.32f,.015f,.09f);
        for (int j=0;j<buds;++j) {
            const float a=float(j)/float(buds)*kTurn+unit(seed,60+int(k))*kTurn, ring=j ? (tall ? r*.35f : r*.4f) : 0.f;
            const float3 d=render::normalize(float3{std::cos(a)*.5f*(j ? 1.f : 0.f),1,std::sin(a)*.5f*(j ? 1.f : 0.f)});
            pen.flower(tips[k].first+float3{std::cos(a)*ring,-ring*.35f,std::sin(a)*ring},d,fr,tier==0 ? 8 : 5);
        }
    }
    if (tier) pen.tube(0,{{{0,-.05f,0},r*.8f,.7f},{{0,s.height*.02f,0},r*.82f,.7f}},5);   // the corky foot also keeps material 0 in use
}

// Thick pointed leaves from the ground.
inline void succulentRosette(Pen& pen,const Size& s,std::uint64_t seed,int tier) {
    const int n=std::clamp(int(s.leaves),6,26);
    const float yaw=unit(seed,1)*kTurn;
    pen.tube(0,{{{0,-s.height*.2f,0},s.stem*.5f,.6f},{{0,s.height*.08f,0},s.stem*.4f,.7f}},tier==0 ? 7 : 4);
    const int rows=tier==0 ? 6 : tier==1 ? 4 : 2;
    for (int k=0;k<n;++k) {
        const float young=float(k)/float(n), a=yaw+float(k)*kGolden;
        const float tilt=s.angle*(1.45f-1.15f*young), len=s.leaf*(.72f+.33f*std::sin((1-young)*2.4f))*(.92f+.16f*unit(seed,10+k));
        const float3 across{-std::sin(a),0,std::cos(a)};
        const float tone=.68f+.32f*unit(seed,40+k);
        // Cross-section: a channelled top and a keel below, swelling at a third, ending in a point.
        float3 p=polar(a,1.2f)*(s.stem*.3f)+float3{0,s.height*.04f,0};
        uint32_t last=0;
        for (int j=0;j<=rows;++j) {
            const float f=float(j)/float(rows);
            const float3 dir=polar(a,tilt-.35f*f*(1-young)), up=render::cross(dir,across)*-1.f;
            const float3 top=up.y>=0 ? up : up*-1.f;
            const float half=s.width*.5f*(j==rows ? .02f : (.62f+.9f*f-1.35f*f*f)*1.0f), thick=half*(.55f-.25f*f);
            const float light=tone*(.72f+.28f*f);
            const uint32_t v=pen.vertex(1,p-across*half+top*(thick*.35f),across*-1.f+top*.4f,{0,f},shade(light));
            pen.vertex(1,p-top*(thick*.1f),top,{.5f,f},shade(light*.85f));
            pen.vertex(1,p+across*half+top*(thick*.35f),across+top*.4f,{1,f},shade(light));
            pen.vertex(1,p-top*thick,top*-1.f,{.5f,f},shade(light*.7f));
            if (j) for (uint32_t q=0;q<4;++q) pen.quad(1,last+q,v+q,last+(q+1)%4,v+(q+1)%4);
            last=v;
            if (j<rows) p=p+dir*(len/float(rows));
        }
        if (tier==0) pen.triangle(0,p-across*(s.width*.03f),p+across*(s.width*.03f),p+polar(a,tilt*.8f)*(len*.06f),shade(.5f),shade(.5f),shade(.3f));
    }
    if (tier<2) for (int k=0;k<(tier==0 ? 6 : 3);++k) {
        const float a=float(k)*kGolden+yaw, ring=s.width*.35f*(k ? 1.f : 0.f);
        const float3 d=render::normalize(float3{std::cos(a)*.6f*(k ? 1.f : 0.f),1,std::sin(a)*.6f*(k ? 1.f : 0.f)});
        pen.flower(float3{std::cos(a)*ring,s.height*.62f,std::sin(a)*ring},d,s.width*.4f,tier==0 ? 6 : 4);
    }
}

// Flat leaves from the ground: plain, ending in a trap, or rolled into a pitcher.
inline void herbRosette(Pen& pen,const Size& s,std::uint64_t seed,int tier,const std::string& organ) {
    const bool trap=organ=="trap", pitcher=organ=="pitcher";
    const int n=std::clamp(int(s.leaves),4,18);
    const float yaw=unit(seed,1)*kTurn;
    pen.tube(0,{{{0,-s.height*.25f,0},std::max(s.stem*.5f,.003f),.6f},{{0,s.height*.06f,0},std::max(s.stem*.4f,.002f),.8f}},4);
    const int rows=tier==0 ? 6 : tier==1 ? 4 : 2;
    for (int k=0;k<n;++k) {
        const float a=yaw+float(k)*kGolden, len=s.leaf*(.75f+.35f*unit(seed,10+k)), tone=.7f+.3f*unit(seed,40+k);
        const float3 across{-std::sin(a),0,std::cos(a)};
        if (pitcher) {
            // A tube that leans out, then stands up, widening to a red mouth under a lid.
            const float tilt=std::min(s.angle,1.1f);
            std::vector<Pen::Ring> tube;
            float3 p{};
            for (int j=0;j<=rows;++j) {
                const float f=float(j)/float(rows);
                tube.push_back({p,std::max(s.width*.5f*(.18f+.95f*f*(1.25f-.45f*f)),.002f),tone*(.7f+.3f*f)});
                if (j<rows) p=p+polar(a,tilt*(1-f)*(1-f))*(len/float(rows));
            }
            const int sides=tier==0 ? 9 : tier==1 ? 6 : 4;
            pen.tube(1,tube,sides);
            const float r=tube.back().r;
            const float3 up{0,1,0};
            pen.tube(2,{{p-up*(r*.15f),r*.98f,.6f},{p+up*(r*.2f),r*1.28f,1},{p+up*(r*.08f),r*.9f,.7f}},sides);
            const float3 back=polar(a,1.5708f)*-1.f, hinge=p+back*(r*1.05f)+up*(r*.2f);
            pen.leaf(1,{{hinge,r*.3f,tone,0},{hinge-back*(r*.8f)+up*(r*1.1f),r*.95f,tone,0},{hinge-back*(r*2.1f)+up*(r*1.3f),r*.25f,tone,0}},across,.15f);
            continue;
        }
        const float tilt=s.angle*(.85f+.3f*unit(seed,70+k)), droop=trap ? -.25f : .45f, blade=trap ? .7f : 1.f;
        std::vector<Pen::Rib> path;
        float3 p{0,s.height*.03f,0};
        for (int j=0;j<=rows;++j) {
            const float f=float(j)/float(rows);
            const float half=trap ? s.width*(.12f+.28f*f) : s.width*.5f*std::max(std::sin(std::pow(f,.8f)*2.95f+.1f),.04f);
            path.push_back({p,half,tone*(.75f+.25f*f),flutter(len,f)*.7f});
            if (j<rows) p=p+polar(a,tilt+droop*f)*(len*blade/float(rows));
        }
        pen.leaf(1,path,across,.22f);
        if (!trap) continue;
        // Two lobes hinged on the midrib, red inside, a comb of teeth on the rims.
        const float3 dir=polar(a,tilt+droop), up=render::normalize(render::cross(dir,across)*(render::cross(dir,across).y>=0 ? 1.f : -1.f));
        const float L=len*.34f, W=std::max(s.width*.62f,L*.5f);
        const int arc=tier==0 ? 7 : tier==1 ? 5 : 3;
        for (int side=-1;side<=1;side+=2) {
            const float3 out=render::normalize(across*float(side)+up*.75f), inner=render::normalize(up-across*float(side)*.5f);
            std::vector<float3> rim, root;
            for (int j=0;j<=arc;++j) {
                const float f=float(j)/float(arc);
                root.push_back(p+dir*(L*f));
                rim.push_back(p+dir*(L*f)+out*(W*std::sqrt(std::max(std::sin(f*3.0f+.07f),.02f))));
            }
            for (int j=0;j<arc;++j) {
                const float3 lift=inner*(W*.02f);
                const std::size_t q=std::size_t(j);
                pen.triangle(2,root[q]+lift,rim[q]+lift,rim[q+1]+lift,shade(.75f),shade(1),shade(1));
                pen.triangle(2,root[q]+lift,rim[q+1]+lift,root[q+1]+lift,shade(.75f),shade(1),shade(.75f));
                pen.triangle(1,root[q],rim[q],rim[q+1],shade(tone),shade(tone),shade(tone));
                pen.triangle(1,root[q],rim[q+1],root[q+1],shade(tone),shade(tone),shade(tone));
                if (tier<2) pen.triangle(1,rim[q],rim[q+1],(rim[q]+rim[q+1])*.5f+render::normalize(out+up*.6f)*(W*.42f),shade(tone),shade(tone),shade(1));
            }
        }
    }
    if (!trap && !pitcher && tier<2) pen.flower({0,s.height*.7f,0},{0,1,0},std::max(s.width*.35f,.01f),tier==0 ? 8 : 5);
}

// A dome of tiny shoots.
inline void cushion(Pen& pen,const Size& s,std::uint64_t seed,int tier) {
    const int rows=tier==0 ? 5 : tier==1 ? 3 : 2, sides=tier==0 ? 16 : tier==1 ? 9 : 6;
    const float r=s.crown*.5f;
    pen.tube(0,{{{0,-s.height*.6f,0},r*.5f,.5f},{{0,s.height*.1f,0},r*.4f,.5f}},4);
    uint32_t last=0;
    for (int j=0;j<=rows;++j) {
        const float t=float(j)/float(rows)*1.5708f;
        uint32_t first=0;
        for (int k=0;k<=sides;++k) {
            const float a=float(k%sides)/float(sides)*kTurn, lump=.86f+.28f*unit(seed,200+(k%sides)*7+j);
            const float3 out{std::cos(a)*std::cos(t),std::sin(t),std::sin(a)*std::cos(t)};
            const float hump=j==0 || j==rows ? 1.f : lump;
            const uint32_t v=pen.vertex(1,{out.x*r*hump,out.y*s.height*hump-(j==0 ? s.height*.35f : 0.f),out.z*r*hump},
                {out.x*s.height+out.x*.2f*r,out.y*r,out.z*s.height+out.z*.2f*r},{float(k)/float(sides),float(j)/float(rows)},shade(.55f+.45f*(lump-.86f)/.28f));
            if (!k) first=v;
        }
        if (j) for (int k=0;k<sides;++k) pen.quad(1,last+uint32_t(k),first+uint32_t(k),last+uint32_t(k)+1,first+uint32_t(k)+1);
        last=first;
    }
    // The shoots that make the dome, near the eye: tiny leafy tips all over it.
    if (tier==0) for (int k=0;k<70;++k) {
        const float a=float(k)*kGolden, t=1.45f*(1-std::sqrt((float(k)+.5f)/70.f)*.95f), size=std::max(s.height*.16f,r*.05f)*(.7f+.6f*unit(seed,400+k));
        const float3 out{std::cos(a)*std::cos(t),std::sin(t),std::sin(a)*std::cos(t)}, p{out.x*r*.97f,out.y*s.height*.97f,out.z*r*.97f};
        const float3 side{-std::sin(a),0,std::cos(a)}, tip=p+render::normalize(out+float3{0,.6f,0})*size;
        pen.triangle(1,p-side*(size*.45f),p+side*(size*.45f),tip,shade(.5f),shade(.5f),shade(1));
        pen.triangle(1,p-float3{out.x,0,out.z}*(size*.45f),p+float3{out.x,0,out.z}*(size*.45f),tip,shade(.55f),shade(.55f),shade(1));
    }
}

// A clump of blades (shrub-sized tufts; the meadow draws the ground layer's).
inline void tuft(Pen& pen,const Size& s,std::uint64_t seed,int tier) {
    const int all=std::clamp(int(s.leaves),6,32), n=tier==0 ? all : tier==1 ? all*2/3 : all/3+2, rows=tier==0 ? 4 : 2;
    pen.tube(0,{{{0,-s.height*.1f,0},s.crown*.08f,.6f},{{0,s.height*.03f,0},s.crown*.06f,.7f}},4);
    for (int k=0;k<n;++k) {
        const float a=float(k)*kGolden, tilt=s.angle*(.35f+.9f*unit(seed,10+k)), len=s.leaf*(.65f+.4f*unit(seed,40+k)), tone=.7f+.3f*unit(seed,70+k);
        std::vector<Pen::Rib> path;
        float3 p=float3{std::cos(a),0,std::sin(a)}*(s.crown*.1f*unit(seed,100+k));
        for (int j=0;j<=rows;++j) {
            const float f=float(j)/float(rows);
            path.push_back({p,std::max(s.width,.006f)*(tier==2 ? 1.4f : .8f)*(1-.92f*f),tone*(.65f+.35f*f),flutter(len,f)});
            if (j<rows) p=p+polar(a,tilt+.7f*f)*(len/float(rows));
        }
        pen.leaf(1,path,{-std::sin(a),0,std::cos(a)},.3f);
    }
}

inline void plant(Pen& pen,const Plant& p,std::uint64_t seed,int tier) {
    const Size s(p);
    if (p.habit=="columnar" && p.leaf=="frond") palm(pen,s,seed,tier);
    else if (p.habit=="columnar") column(pen,s,seed,tier,p.layer=="canopy",p.ribs);
    else if (p.habit=="rosette" && p.stem=="succulent") succulentRosette(pen,s,seed,tier);
    else if (p.habit=="rosette") herbRosette(pen,s,seed,tier,p.leaf);
    else if (p.habit=="cushion") cushion(pen,s,seed,tier);
    else tuft(pen,s,seed,tier);
}
} // namespace detail

// Replace a prototype's geometry and materials by the plan's form. count > 1 draws a clump of that many
// plants inside `radiusM` (ground covers).
inline void replace(render::Model& m,const Plant& p,std::uint64_t seed,int count=1,float radiusM=0) {
    m.vertices.clear(); m.indices.clear(); m.meshes.clear(); m.nodes.clear(); m.images.clear();
    render::Material stem; stem.name="stem"; stem.roughness=.9f; stem.doubleSided=true;
    stem.baseColor={p.stemColor[0],p.stemColor[1],p.stemColor[2],1};
    if (p.leaf=="spine") stem.baseColor={.72f,.66f,.5f,1};   // this plan's stem material draws only its dry spines
    render::Material leaf; leaf.name="leaf"; leaf.roughness=p.stem=="succulent" ? .55f : .8f; leaf.doubleSided=true;
    render::Material accent; accent.name="accent"; accent.roughness=.7f; accent.doubleSided=true;
    accent.baseColor={p.accent[0],p.accent[1],p.accent[2],1};
    m.materials={stem,leaf,accent};
    for (int tier=0;tier<3;++tier) {
        detail::Pen pen;
        for (int k=0;k<std::max(count,1);++k) {
            const std::uint64_t s=plantlife::detail::mixBits(seed*131+std::uint64_t(k)+1);
            if (count>1) {
                const float a=float(k)*kGolden+detail::unit(s,501), r=radiusM*std::sqrt((float(k)+.5f)/float(count));
                pen.at={std::cos(a)*r,0,std::sin(a)*r};
            }
            detail::plant(pen,p,s,tier);
        }
        render::MeshDef mesh;
        mesh.name="form LOD"+std::to_string(tier);
        for (int k=0;k<3;++k) {
            const auto& part=pen.part[std::size_t(k)];
            if (part.i.empty()) continue;
            render::Primitive prim;
            prim.material=k;
            prim.firstVertex=uint32_t(m.vertices.size()); prim.vertexCount=uint32_t(part.v.size());
            prim.firstIndex=uint32_t(m.indices.size()); prim.indexCount=uint32_t(part.i.size());
            m.vertices.insert(m.vertices.end(),part.v.begin(),part.v.end());
            // Wind every triangle the way its normals point: the back face of a leaf shades from behind.
            for (std::size_t t=0;t+2<part.i.size();t+=3) {
                const auto &a=part.v[part.i[t]], &b=part.v[part.i[t+1]], &c=part.v[part.i[t+2]];
                const bool turned=render::dot(render::cross(b.pos-a.pos,c.pos-a.pos),a.nrm+b.nrm+c.nrm)<0;
                for (std::size_t o:{t,turned ? t+2 : t+1,turned ? t+1 : t+2}) m.indices.push_back(prim.firstVertex+part.i[o]);
            }
            mesh.primitives.push_back(prim);
        }
        m.meshes.push_back(std::move(mesh));
    }
    m.meshes[0].lods={{1,260.f},{2,110.f}};   // Terra picks the tier by distance; these are the renderer's fallback
    render::Node node; node.name="form"; node.mesh=0;
    m.nodes.push_back(std::move(node));
    render::generateTangents(m.vertices,m.indices,0,uint32_t(m.indices.size()));
    m.finalize();
}

} // namespace aiverse::genesis::scene::forms
