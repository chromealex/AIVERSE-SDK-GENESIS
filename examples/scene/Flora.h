// Procedural plant meshes from a planet's plant plans (Herd.h Plant, schema 29 `plantPlans`).
//
// A plant is grown as a skeleton of tapered branch segments: a branched habit splits its bole into
// limbs at the plan's branch angle and keeps splitting (pipe model radii); a needle crown keeps one
// leader with whorls of drooping branches; a columnar habit carries a tuft of fronds at the top;
// several stems (`stems`) start from the ground for shrubs. Leaves are cards of the plan's leaf
// size grouped on the last two branch orders, lit with normals bent away from the crown centre so
// a crown reads as a volume. Ground plants (grass) are patches of curved blades.
//
// Every plant comes in three host-chosen detail levels (fewer branch orders and fewer, larger
// cards) and in a few seeded variants. Trunk and crown are separate MeshBuilders: the crown keeps
// grey vertex shades and takes its colour from the material, so a per-instance tint (season) only
// colours leaves; the crown pivot is the top of the bole (crownBase) for wind poses.
//
// Limitations: no textures (vertex colour and lighting only), leaves are opaque cards rather
// than alpha-cut leaf textures, no fruit or flowers, roots are not drawn.
#pragma once

#include "Herd.h"
#include "engine/render/Math3D.h"
#include "engine/render/Renderer3D.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::scene::flora {

using render::float3;

// Linear plan colour -> vertex colour (vertex colours are gamma-encoded).
inline float3 vertexColour(const std::array<float,3>& c,float k=1) {
    return {std::pow(std::clamp(c[0]*k,0.f,1.f),1/2.2f),std::pow(std::clamp(c[1]*k,0.f,1.f),1/2.2f),
            std::pow(std::clamp(c[2]*k,0.f,1.f),1/2.2f)};
}

struct Rng {
    std::uint64_t s;
    explicit Rng(std::uint64_t seed) : s(seed*0x9e3779b97f4a7c15ULL+0x632be59bd9b4e019ULL) {}
    std::uint64_t next() { s^=s>>12; s^=s<<25; s^=s>>27; return s*0x2545f4914f6cdd1dULL; }
    float unit() { return float(next()>>40)/float(1ULL<<24); }
    float range(float a,float b) { return a+(b-a)*unit(); }
};

struct Segment { float3 a, b; float ra, rb; int order; };
struct Card { float3 centre, normal, along; float size; float shade; };

struct Skeleton {
    std::vector<Segment> segments;
    std::vector<Card> cards;
    float3 crownCentre{0,0,0};
    float crownRadius=1, crownBase=0, height=1;
};

inline float3 perpendicular(float3 d) {
    const float3 a=std::fabs(d.y)<.9f ? float3{0,1,0} : float3{1,0,0};
    return render::normalize(render::cross(d,a));
}

// Rotate `d` away from itself by `angle` around a direction picked by `turn` (radians).
inline float3 tilt(float3 d,float angle,float turn) {
    const float3 u=perpendicular(d), v=render::cross(d,u);
    const float3 side=u*std::cos(turn)+v*std::sin(turn);
    return render::normalize(d*std::cos(angle)+side*std::sin(angle));
}

enum class Kind { broad, needle, frond, blade };

inline Kind kindOf(const Plant& p) {
    if (p.leaf=="needle" || p.leaf=="scale") return Kind::needle;
    if (p.leaf=="frond" || p.habit=="columnar") return Kind::frond;
    if (p.leaf=="blade" || p.habit=="tuft") return Kind::blade;
    return Kind::broad;
}

class Grower {
public:
    Grower(const Plant& p,std::uint64_t seed,bool canopy) : p_(p), rng_(seed), canopy_(canopy) {
        h_=std::max(float(p.heightMm)*.001f,.3f);
        crown_=std::max(float(p.crownMm)*.001f,h_*.25f);
        stem_=std::clamp(float(p.stemMm)*.001f,.01f,h_*.2f);
        angle_=std::clamp(float(p.branchAngleMrad)*.001f,.3f,1.5f);
        leaf_=std::clamp(float(p.leafMm)*.001f,.01f,2.f);
    }

    Skeleton grow() {
        out_.height=h_;
        switch (kindOf(p_)) {
            case Kind::needle: conifer(); break;
            case Kind::frond: palm(); break;
            default: broadleaf(); break;
        }
        // Crown volume for card normals.
        float3 lo{1e9f,1e9f,1e9f}, hi{-1e9f,-1e9f,-1e9f};
        for (const auto& c:out_.cards) {
            lo={std::min(lo.x,c.centre.x),std::min(lo.y,c.centre.y),std::min(lo.z,c.centre.z)};
            hi={std::max(hi.x,c.centre.x),std::max(hi.y,c.centre.y),std::max(hi.z,c.centre.z)};
        }
        if (!out_.cards.empty()) {
            out_.crownCentre=(lo+hi)*.5f;
            out_.crownRadius=std::max({hi.x-lo.x,hi.y-lo.y,hi.z-lo.z})*.5f+1e-3f;
        }
        return out_;
    }

private:
    // Leaf cards along a twig: clusters of the plan's leaves, each card about four leaves across.
    void leaves(float3 a,float3 b,float density,Kind k) {
        const float len=render::length(b-a);
        const float size=k==Kind::needle ? std::max({leaf_*6.f,.18f,h_*.025f}) : std::max({leaf_*3.5f,.14f,h_*.035f});
        const int n=std::max(1,int(len/size*density*(canopy_ ? 1.35f : .6f)));
        const float3 d=render::normalize(b-a);
        for (int i=0;i<n;++i) {
            const float t=(float(i)+rng_.unit())/float(n);
            const float3 at=a+(b-a)*t;
            Card c;
            const float3 off=tilt(d,1.2f,rng_.range(0,6.283f));
            c.centre=at+off*size*.45f;
            // Leaves turn toward the light: normals lean up.
            c.normal=render::normalize(off*.6f+float3{0,1,0}*.8f+float3{rng_.range(-.3f,.3f),0,rng_.range(-.3f,.3f)});
            c.along=render::normalize(render::cross(c.normal,perpendicular(c.normal))*.4f+d);
            c.size=size*rng_.range(.75f,1.25f);
            c.shade=rng_.range(.8f,1.1f);
            out_.cards.push_back(c);
        }
    }

    void branch(float3 at,float3 dir,float len,float r,int order,int maxOrder,Kind k) {
        // A branch bends a little as it goes and sheds children along its upper part.
        const int pieces=order==0 ? 4 : 3;
        float3 a=at, d=dir;
        float ra=r;
        for (int i=0;i<pieces;++i) {
            const float t1=float(i+1)/float(pieces);
            const float rb=r*(1.f-.55f*t1);
            // Gravity droop for long side branches, phototropism for the leader.
            d=render::normalize(d+float3{rng_.range(-.12f,.12f),order==0 ? .05f : -.04f*float(order),rng_.range(-.12f,.12f)});
            const float3 b=a+d*(len/float(pieces));
            out_.segments.push_back({a,b,ra,rb,order});
            if (order>=maxOrder-1) leaves(a,b,order==maxOrder ? 1.6f : .8f,k);
            if (order<maxOrder && i>=(order==0 ? 1 : 0)) {
                const int kids=order==0 ? 2 : 1+int(rng_.unit()<.6f);
                for (int c=0;c<kids;++c) {
                    const float turn=float(out_.segments.size())*2.39996f+rng_.range(-.4f,.4f);
                    const float3 cd=tilt(d,angle_*rng_.range(.75f,1.1f),turn);
                    const float cl=len*rng_.range(.5f,.68f)*(1.f-.25f*t1);
                    branch(b,cd,cl,std::max(rb*.62f,.004f),order+1,maxOrder,k);
                }
            }
            a=b; ra=rb;
        }
        if (order>=maxOrder-1) leaves(a,a+d*len*.15f,1.f,k);
    }

    void broadleaf() {
        const int stems=std::clamp(int(p_.stems),1,6);
        const float bole=canopy_ ? h_*rng_.range(.32f,.42f) : h_*.08f;
        out_.crownBase=bole;
        for (int s=0;s<stems;++s) {
            const float turn=float(s)*2.39996f+rng_.range(0,.5f);
            const float3 base=stems==1 ? float3{0,0,0} : float3{std::cos(turn),0,std::sin(turn)}*stem_*1.2f;
            const float3 up=stems==1 ? render::normalize(float3{rng_.range(-.05f,.05f),1,rng_.range(-.05f,.05f)})
                                     : tilt({0,1,0},.25f,turn);
            const float r=stem_*.5f/std::sqrt(float(stems));
            const float3 top=base+up*bole;
            out_.segments.push_back({base,top,r*1.25f,r,0});
            // Limbs from the top of the bole, reaching the plan's crown.
            const int limbs=canopy_ ? 3+int(rng_.unit()*2.f) : 2+int(rng_.unit()*2.f);
            const float reach=std::max(h_-bole,crown_*.5f);
            for (int l=0;l<limbs;++l) {
                const float lt=turn+float(l)*6.283f/float(limbs)+rng_.range(-.3f,.3f);
                const float3 d=tilt(up,angle_*rng_.range(.55f,.85f),lt);
                branch(top,d,reach*rng_.range(.62f,.78f),r*.7f,1,canopy_ ? 4 : 3,Kind::broad);
            }
            branch(top,up,reach*.7f,r*.75f,1,canopy_ ? 4 : 3,Kind::broad);
        }
    }

    void conifer() {
        const float3 up{0,1,0};
        const float r=stem_*.5f;
        out_.crownBase=h_*.12f;
        // Leader in pieces.
        const int pieces=10;
        for (int i=0;i<pieces;++i) {
            const float y0=h_*float(i)/pieces, y1=h_*float(i+1)/pieces;
            out_.segments.push_back({{0,y0,0},{0,y1,0},r*(1-float(i)/pieces*.9f),r*(1-float(i+1)/pieces*.9f),0});
        }
        // Whorls: long at the base of the crown, short at the top.
        const int whorls=std::clamp(int(h_*1.2f),6,16);
        for (int w=0;w<whorls;++w) {
            const float t=float(w)/float(whorls);
            const float y=out_.crownBase+(h_*.97f-out_.crownBase)*t;
            const float len=crown_*.5f*std::pow(1.f-t,.9f)+.15f;
            const int n=5+int(rng_.unit()*2);
            for (int i=0;i<n;++i) {
                const float turn=float(i)*6.283f/float(n)+float(w)*1.3f+rng_.range(-.2f,.2f);
                const float3 d=tilt(up,std::clamp(angle_,1.f,1.5f)+rng_.range(0,.25f),turn);
                branch({0,y,0},d,len,std::max(r*(1-t)*.35f,.006f),1,2,Kind::needle);
            }
        }
        leaves({0,h_*.92f,0},{0,h_*1.02f,0},1.5f,Kind::needle);
    }

    void palm() {
        const float r=stem_*.5f;
        float3 a{0,0,0}, d=render::normalize(float3{rng_.range(-.12f,.12f),1,rng_.range(-.12f,.12f)});
        for (int i=0;i<8;++i) {
            const float3 b=a+d*(h_/8.f);
            out_.segments.push_back({a,b,r*(1-.04f*float(i)),r*(1-.04f*float(i+1)),0});
            a=b; d=render::normalize(d+float3{0,.04f,0});
        }
        out_.crownBase=a.y;
        const int fronds=std::clamp(int(p_.leaves),6,14);
        for (int f=0;f<fronds;++f) {
            const float turn=float(f)*2.39996f;
            float3 fd=tilt({0,1,0},rng_.range(.9f,1.5f),turn);
            const float len=std::max(crown_*.5f,leaf_);
            float3 fa=a;
            for (int i=0;i<4;++i) {
                fd=render::normalize(fd+float3{0,-.18f,0});
                const float3 fb=fa+fd*(len/4.f);
                out_.segments.push_back({fa,fb,.02f,.015f,2});
                leaves(fa,fb,2.f,Kind::frond);
                fa=fb;
            }
        }
    }

    const Plant& p_;
    Rng rng_;
    bool canopy_;
    float h_=1, crown_=1, stem_=.1f, angle_=.7f, leaf_=.05f;
    Skeleton out_;
};

// Detail levels: 0 = every branch and card, 1 = three branch orders and a quarter of the cards twice as
// large, 2 = the bole and a sixteenth of the cards four times as large.
struct Lod { int maxOrder; int sides; int keepEvery; float grow; };
inline constexpr std::array<Lod,3> kLods{{{9,7,1,1.f},{2,4,4,2.1f},{0,3,16,4.3f}}};

inline void tube(render::MeshBuilder& b,const Segment& s,int sides,float3 colour,float3 tipColour) {
    const float3 d=render::normalize(s.b-s.a);
    const float3 u=perpendicular(d), v=render::cross(d,u);
    const uint32_t base=uint32_t(b.vertexCount());
    for (int i=0;i<=sides;++i) {
        const float t=6.2831853f*float(i)/float(sides);
        const float3 n=u*std::cos(t)+v*std::sin(t);
        b.addVertex(s.a+n*s.ra,n,render::rgbaf({colour.x,colour.y,colour.z,1}));
        b.addVertex(s.b+n*s.rb,n,render::rgbaf({tipColour.x,tipColour.y,tipColour.z,1}));
    }
    for (int i=0;i<sides;++i) {
        const uint32_t a0=base+uint32_t(i)*2, a1=a0+1, b0=a0+2, b1=a0+3;
        b.addTriangle(a0,b0,a1); b.addTriangle(a1,b0,b1);
    }
}

// A leaf card: a diamond folded along its midrib, normals bent away from the crown centre.
inline void card(render::MeshBuilder& b,const Card& c,float size,const Skeleton& sk,Kind k) {
    const float3 side=render::normalize(render::cross(c.normal,c.along));
    const float w=k==Kind::needle ? .35f : k==Kind::frond ? .3f : .55f;
    const float3 tip=c.centre+c.along*size*.5f, back=c.centre-c.along*size*.5f;
    const float3 l=c.centre+side*size*w*.5f-c.normal*size*.08f, r=c.centre-side*size*w*.5f-c.normal*size*.08f;
    const float3 out=render::normalize(c.centre-sk.crownCentre+float3{0,sk.crownRadius*.3f,0});
    const float3 n=render::normalize(out*.75f+c.normal*.25f);
    // Inner leaves are darker (self-shadowing of the crown).
    const float depth=std::clamp(render::length(c.centre-sk.crownCentre)/sk.crownRadius,0.f,1.f);
    const float g=std::clamp(c.shade*(.55f+.45f*depth),0.f,1.f);
    const uint32_t col=render::rgbaf({g,g,g,1});
    const uint32_t i0=b.addVertex(back,n,col), i1=b.addVertex(l,n,col), i2=b.addVertex(tip,n,col), i3=b.addVertex(r,n,col);
    b.addTriangle(i0,i1,i2); b.addTriangle(i0,i2,i3);
    // Both windings with the same normal: the back of a leaf lights like its front (a flipped
    // normal on a double-sided material turns half the crown black).
    b.addTriangle(i0,i2,i1); b.addTriangle(i0,i3,i2);
}

struct Meshes { render::MeshBuilder trunk, crown; };

// Trunk and crown of one detail level. The crown is built relative to crownBase (its pivot).
inline Meshes build(const Skeleton& sk,const Plant& p,int level) {
    Meshes m;
    const auto& lod=kLods[std::size_t(level)];
    const float3 bark=vertexColour(p.stemColor), barkTip=vertexColour(p.stemColor,1.25f);
    const Kind k=kindOf(p);
    for (const auto& s:sk.segments) {
        if (s.order>lod.maxOrder) continue;
        if (level>0 && s.rb<.01f*float(level)) continue;
        const int sides=s.order==0 ? lod.sides : std::max(3,lod.sides-2);
        tube(m.trunk,s,sides,bark,barkTip);
    }
    for (std::size_t i=0;i<sk.cards.size();i+=std::size_t(lod.keepEvery)) {
        Card c=sk.cards[i];
        c.centre=c.centre-float3{0,sk.crownBase,0};
        Skeleton shifted=sk;   // only centre and radius are read
        shifted.crownCentre=sk.crownCentre-float3{0,sk.crownBase,0};
        card(m.crown,c,c.size*lod.grow,shifted,k);
    }
    return m;
}

// A ground patch (1 m square) of curved blades for the ground layer.
inline render::MeshBuilder grassPatch(const Plant& p,std::uint64_t seed,int blades) {
    render::MeshBuilder b;
    Rng rng(seed);
    const float h=std::clamp(float(p.heightMm)*.001f,.08f,1.2f);
    const float w=std::clamp(float(p.leafWidthMm)*.001f,.004f,.03f)*3.f;
    for (int i=0;i<blades;++i) {
        const float3 at{rng.range(-.5f,.5f),0,rng.range(-.5f,.5f)};
        const float turn=rng.range(0,6.283f), lean=rng.range(.1f,.6f), len=h*rng.range(.6f,1.2f);
        const float3 dir{std::cos(turn),0,std::sin(turn)}, side{-dir.z,0,dir.x};
        const float g=rng.range(.75f,1.1f);
        uint32_t prevL=0, prevR=0;
        for (int s=0;s<=2;++s) {
            const float t=float(s)/2.f;
            const float3 c=at+dir*(lean*len*t*t)+float3{0,len*t*(1-.25f*lean*t),0};
            const float half=w*.5f*(1-t*.9f);
            const float3 n=render::normalize(float3{0,1,0}*.9f-dir*.15f);   // close to the ground's normal: blades light like the turf
            const float shade=std::min(g*(.7f+.4f*t),1.f);
            const uint32_t col=render::rgbaf({shade,shade,shade,1});
            const uint32_t L=b.addVertex(c+side*half,n,col), R=b.addVertex(c-side*half,n,col);
            if (s>0) { b.addTriangle(prevL,prevR,L); b.addTriangle(prevR,R,L); b.addTriangle(prevL,L,prevR); b.addTriangle(prevR,L,R); }
            prevL=L; prevR=R;
        }
    }
    return b;
}

} // namespace aiverse::genesis::scene::flora
