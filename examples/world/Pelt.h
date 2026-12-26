#pragma once
// Fur of a walking animal. The locks are those of the engine's FUR (libraries/modeling/MeshOps.cpp, appendFurLock): an arched strip
// that shares its stem and ends in three tips of different length, seven triangles, opaque, the normal of the skin under it. FUR
// itself bakes models that stand still, so here the locks are grown over a skin with bones when the model has come, and walk with it.
// Colour comes from the picture of the skin at the root, so spots and stripes stay where they are and nothing more is downloaded.
// The first locks of the list already lie evenly over the whole body: fewer are drawn of an animal that is farther away, and broader ones.
// A coat that hangs (mammoths, src/Woolly.h) has locks with two more joints: they follow the skin over the back, fall by their own weight from
// the flanks and the belly and draw together at the tips, by the clump and guard of FUR. A third of them are short and fill the ground between.
#include "engine/spatial/FloatVector.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace genesis::world {

class Pelt {
public:
    using float3=aiverse::render::float3; using float2=aiverse::render::float2;
    /// color of a lock: r how light, g where across it, 0..1, b how far along it (Hide.h draws its hairs by them), a how long it is against Style::hang; of one that does not hang 255, or 250 less the number of the garment it grows on, 244 on a foot that has a boot (src/Wardrobe.h).
    struct Vertex { float3 pos, nrm; float2 uv; std::uint32_t color=0xffffffffu, side=0xff808080u; std::uint8_t joints[4]{}, weights[4]{}; };      // side: which way across the lock is, and in the last byte its width, 255: twice Style::width
    static constexpr int kVertices=9, kLongVertices=15;      // of a lock; of one that hangs
    /// length and width of a lock on the back in metres; locks: how many grow. 0: a bare animal.
    struct Style { float length=0, width=0; int locks=0; bool upright=false; float hang=0, girth=0, low=0, mane=1, lift=1; int points() const { return hang>0 ? kLongVertices : kVertices; } };       // upright: it stands on two legs, so the hair falls down its back; mane: what part of the length of the neck and shoulders the hair has behind them; lift: how far it stands off the skin
    struct Bone { float3 at, lie; float part=1, hang=0; float3 axis{0,1,0}; };       // hang: the same of a coat that hangs; where the hair lies at this bone and what part of the length it has; axis: which way the bone goes, of a grown body only
    struct Ball { float3 at; float r=0; Ball() {} Ball(float3 p, float q) : at(p), r(q) {} };
    static constexpr int kIndices=21, kLongIndices=45, kPack=7000;      // kPack: locks of one buffer and of one draw; what a herd wears further off fits into one

    /// The skin in its rest, y up and z ahead. `bare` tells at a point of the picture that nothing grows there; `eyes` are kept free.
    Pelt(const Style& s, std::vector<Vertex> skin, std::vector<std::uint32_t> faces, std::vector<Bone> bones, std::vector<Ball> eyes, Ball face=Ball()) : style_(s), skin_(std::move(skin)), faces_(std::move(faces)), bones_(std::move(bones)), eyes_(std::move(eyes)), face_(face) {
        area_.reserve(faces_.size()/3); double sum=0;
        for (std::size_t i=0;i+2<faces_.size();i+=3) { const Vertex &a=skin_[faces_[i]], &b=skin_[faces_[i+1]], &c=skin_[faces_[i+2]]; const Bone o=lie(a); const float part=style_.hang>0 ? std::max(.25f,o.hang) : o.part; if (part>=.04f) sum+=double(length(cross(b.pos-a.pos,c.pos-a.pos)))/double(std::max(.4f,part)); area_.push_back(sum); }
    }
    /// The same faces for every lock, drawn from both sides.
    static std::vector<std::uint32_t> faces(int locks) {
        static constexpr std::uint8_t f[kIndices]{0,1,3, 0,3,2, 1,4,3, 1,5,4, 2,3,6, 3,4,7, 4,5,8}; std::vector<std::uint32_t> v; v.reserve(std::size_t(locks)*kIndices);
        for (int i=0;i<locks;++i) for (int k:f) v.push_back(std::uint32_t(i*kVertices+k));
        return v;
    }
    static std::vector<std::uint32_t> longFaces(int locks) {
        static constexpr std::uint8_t f[kLongIndices]{0,1,3, 0,3,2, 1,4,3, 2,3,5, 3,6,5, 3,4,6, 4,7,6, 5,6,9, 5,9,8, 6,10,9, 6,7,10, 7,11,10, 8,9,12, 9,10,13, 10,11,14}; std::vector<std::uint32_t> v; v.reserve(std::size_t(locks)*kLongIndices);
        for (int i=0;i<locks;++i) for (int k:f) v.push_back(std::uint32_t(i*kLongVertices+k));
        return v;
    }
    /// The next `n` roots; true when all have been tried. What has grown so far is spread evenly over the body.
    template<class Bare> bool grow(int n, const Bare& bare) {
        if (area_.empty() || area_.back()<=0) return true;
        for (;n>0 && next_<style_.locks;--n,++next_) root(std::uint32_t(next_),bare);
        return next_>=style_.locks;
    }
    std::vector<Vertex> vertices;       // whoever draws them takes them away as they come

private:
    static float length(float3 a) { return std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z); }
    static float3 cross(float3 a, float3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
    static float dot(float3 a, float3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
    static float3 unit(float3 a) { const float l=length(a); return l>1e-9f ? a*(1/l) : float3{0,1,0}; }
    static std::uint32_t hash(std::uint32_t h) { h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^h>>16; }
    /// Slow waves over the body: neighbours bend the same way.
    static float wave(float3 p, float k) { return .5f*(std::sin(p.x*k+1.7f*std::sin(p.y*k*.83f+.4f))+std::sin(p.z*k*1.13f+1.3f*std::sin(p.x*k*.71f+p.y*k*.57f))); }
    Bone lie(const Vertex& v) const { Bone b; b.lie={0,0,0}; b.part=b.hang=0; for (int i=0;i<4;++i) if (v.weights[i] && v.joints[i]<bones_.size()) { const Bone& q=bones_[v.joints[i]]; const float w=v.weights[i]/255.f; b.lie=b.lie+q.lie*w; b.part+=q.part*w; b.hang+=q.hang*w; } return b; }
    static float smooth(float a, float b, float x) { x=std::clamp((x-a)/(b-a),0.f,1.f); return x*x*(3-2*x); }

    template<class Bare> void root(std::uint32_t i, const Bare& bare) {
        std::uint32_t bits=i; bits=bits<<16|bits>>16; bits=(bits&0x00ff00ffu)<<8|(bits&0xff00ff00u)>>8; bits=(bits&0x0f0f0f0fu)<<4|(bits&0xf0f0f0f0u)>>4; bits=(bits&0x33333333u)<<2|(bits&0xccccccccu)>>2; bits=(bits&0x55555555u)<<1|(bits&0xaaaaaaaau)>>1;
        const auto dice=[&](std::uint32_t lane) { return float(hash((i*8u+lane)^0x5a17c3u)>>8)/16777216.f; };
        const double q=double(bits)/4294967296.0*area_.back(); const std::size_t f=std::min(std::size_t(std::upper_bound(area_.begin(),area_.end(),q)-area_.begin()),area_.size()-1);
        const Vertex &a=skin_[faces_[f*3]], &b=skin_[faces_[f*3+1]], &c=skin_[faces_[f*3+2]];
        const float r=std::sqrt(dice(0)), y=r*dice(1), x=1-r, z=r-y; const Vertex& near=x>=y && x>=z ? a : y>=z ? b : c;
        const float3 at=a.pos*x+b.pos*y+c.pos*z, n=unit(a.nrm*x+b.nrm*y+c.nrm*z); const float2 uv{a.uv.x*x+b.uv.x*y+c.uv.x*z,a.uv.y*x+b.uv.y*y+c.uv.y*z};
        for (const auto& e:eyes_) if (length(at-e.at)<e.r*1.7f) return;
        if (bare(uv.x,uv.y)) return;
        Bone own=lie(a); { const Bone v=lie(b), w=lie(c); own.lie=own.lie*x+v.lie*y+w.lie*z; own.part=own.part*x+v.part*y+w.part*z; own.hang=own.hang*x+v.hang*y+w.hang*z; } if (style_.hang>0) { falls(i,at,n,uv,own,near); return; } if (own.part<.04f) return;
        float3 along=own.lie-n*dot(own.lie,n); const float flat=length(along); along=flat>1e-3f ? along*(1/flat) : unit(cross(n,{1,0,0})); const float3 across=cross(along,n);
        const float slow=wave(at,26), quick=wave(at,71), lay=.80f+.20f*dice(2), side=.20f*slow+.16f*quick+.26f*(dice(3)-.5f), guard=dice(4)*dice(4)*dice(4);
        const float reach=style_.length*own.part*(.72f+.42f*dice(5)+.14f*slow+.35f*guard), wide=style_.width*(.30f+.70f*own.part)*(.70f+.55f*dice(6));
        const float3 way=unit(along*lay+across*side), up=n*((.10f+.10f*dice(7)+.24f*guard)*style_.lift), tip=(way+up)*reach; const float bend=(.05f+.05f*dice(2))*reach, tone=.90f+.12f*quick+.06f*slow+.20f*(dice(6)-.5f);      // locks throw no shadow on each other: a dark root and their own shades stand for it
        const auto point=[&](float3 centre, float dx, float gain, float t, float over) { Vertex v; v.pos=centre+across*(.5f*wide*dx); v.uv=uv; v.nrm=unit(n+across*(dx*.42f)+along*(.22f*t-.10f)); const auto byte=[](float q) { return std::uint32_t(std::clamp(q,0.f,1.f)*255+.5f); }; v.color=(near.color&0xff000000u)|byte(t)<<16|byte(over*.5f+.5f)<<8|byte(gain*tone); v.side=byte(wide/(2*style_.width))<<24|byte(across.z*.5f+.5f)<<16|byte(across.y*.5f+.5f)<<8|byte(across.x*.5f+.5f); for (int k=0;k<4;++k) { v.joints[k]=near.joints[k]; v.weights[k]=near.weights[k]; } vertices.push_back(v); };
        const float3 foot=at-n*(.04f*reach+.0008f), mid=at+tip*.46f+n*bend; const float lean=.22f*quick, late=dice(1);
        const float root=.62f+.36f*(1-style_.lift); point(foot,-.42f,root,0,-1); point(foot,.42f,root,0,1);
        point(mid,-.84f,.84f,.46f,-1); point(mid+n*(.28f*bend),-.31f,.92f,.46f,-.37f); point(mid+n*(.32f*bend),.24f,.95f,.46f,.29f); point(mid,.81f,.86f,.46f,1);
        point(at+tip*(.74f+.22f*late)+n*(bend*.6f),-.64f+lean,1.06f,.9f,-.76f); point(at+tip+n*bend,.04f+lean,1.14f,1,.03f); point(at+tip*(.95f-.19f*late)+n*(bend*.7f),.61f+lean,1.08f,.9f,.75f);
    }

    /// A lock of a coat that hangs. It starts along the skin, bends round the trunk no faster than the trunk does, and hangs down where nothing holds it up.
    void falls(std::uint32_t i, float3 at, float3 n, float2 uv, const Bone& own, const Vertex& near) {
        const auto dice=[&](std::uint32_t lane) { return float(hash((i*8u+lane)^0x3b91e5u)>>8)/16777216.f; }; const bool under=i%3==2;
        const float W=style_.width, ahead=face_.r>0 ? length(at-face_.at)/face_.r : 9, calm=own.hang<.2f ? 1 : smooth(.55f,1.5f,ahead);      // short over the muzzle, longer from the brow on, a cap on the crown and a beard under the jaw
        const float zone=own.hang>.6f ? .40f+.60f*smooth(.75f,-.25f,n.y) : 1, guard=dice(4)*dice(4)*dice(4), clump=.72f;
        const float tuft_=own.hang>.4f && own.hang<.75f && ahead<3 && at.y>face_.at.y-face_.r*1.2f ? 1+1.5f*std::max(smooth(.35f,.8f,n.y)*smooth(.85f,1.25f,ahead),smooth(-.05f,-.6f,n.y)*smooth(.45f,.9f,ahead)) : 1;
        float reach=style_.hang*own.hang*zone*tuft_*(.05f+.95f*calm)*(.70f+.42f*dice(5)+.30f*guard); if (under) reach*=.42f; reach=std::min(reach,std::max(W*1.2f,at.y-style_.low*(.8f+.6f*dice(7)))); reach=std::max(reach,W*(.9f+.8f*dice(7)));
        const float cell=W*5.5f; const auto part=[&](float q) { return std::floor(q/cell); }; const float cx=part(at.x), cy=part(at.y*.55f), cz=part(at.z); const std::uint32_t own_=hash(std::uint32_t(int(cx)*73856093)^std::uint32_t(int(cy)*19349663)^std::uint32_t(int(cz)*83492791));      // the tuft it belongs to
        const auto tuft=[&](int lane) { return float(hash(own_+std::uint32_t(lane)*7919u)>>8)/16777216.f; }; const float3 centre{(cx+.3f+.4f*tuft(0))*cell,(cy+.5f)*cell/.55f,(cz+.3f+.4f*tuft(1))*cell};
        float3 along=own.lie-n*dot(own.lie,n); const float flat=length(along); along=flat>1e-3f ? along*(1/flat) : unit(cross(n,{1,0,0})); const float3 across=cross(along,n);
        const float slow=wave(at,.9f/style_.girth), side=.20f*slow+.30f*(tuft(2)-.5f)+.34f*(dice(3)-.5f), near_=dot(centre-at,across);
        const float lift=(own.hang<.2f ? .07f : 0)+(under ? .34f+.3f*dice(7) : .16f+.12f*dice(7)+.30f*guard+.16f*tuft(3)), wide=W*(under ? 1.05f : 1)*(.72f+.56f*dice(6))*std::clamp(reach/(W*5),.45f,1.f), tone=.86f+.26f*tuft(4)+.10f*slow+.20f*(dice(6)-.5f);
        const float pull=std::clamp(near_,-cell,cell)*clump*std::min(1.f,.30f*reach/cell*3); float3 path[4], way[4]; float3 dir=unit(along+across*side+n*lift), p=at; const float3 down{0,-1,0}; const float step=reach/3;
        for (int k=0;k<4;++k) { way[k]=dir; path[k]=p; const float s=(k+1)*step; dir=unit(dir+down*(.75f*step/std::max(style_.hang*.33f,.02f))); const float in=dot(dir,n), most=-std::min(s/style_.girth,1.2f)*.8f; if (in<most) dir=unit(dir+n*(most-in)); p=p+dir*step+across*(pull/3); }
        const std::uint32_t long_=std::uint32_t(std::clamp(reach/style_.hang,.02f,1.f)*255)<<24;      // wind and steps move it by its length
        const float bend=(.03f+.04f*dice(2))*std::min(reach,W*6), late=dice(1), lean=.30f*(dice(0)-.5f); const float3 foot=at-n*(.10f*W), light=own.hang>.5f && own.hang<.7f ? unit(n-float3{0,.85f*std::max(0.f,n.y),0}) : n;      // the round top of a thigh lies under the hair of the flank and is not lit like a back
        const auto point=[&](float3 centre_, float dx, float gain, float t, float over) { Vertex v; v.pos=centre_+across*(.5f*wide*dx); v.uv=uv; v.nrm=unit(light*(1-.35f*t)+across*(dx*.45f)+along*(.20f*t-.08f)); const auto byte=[](float q) { return std::uint32_t(std::clamp(q,0.f,1.f)*255+.5f); };
            v.color=long_|byte(t)<<16|byte(over*.5f+.5f)<<8|byte(gain*tone); v.side=byte(wide/(2*W))<<24|byte(across.z*.5f+.5f)<<16|byte(across.y*.5f+.5f)<<8|byte(across.x*.5f+.5f); for (int k=0;k<4;++k) { v.joints[k]=near.joints[k]; v.weights[k]=near.weights[k]; } vertices.push_back(v); };
        const float dark=under ? .74f : 1; point(foot,-.42f,.42f*dark,0,-1); point(foot,.42f,.42f*dark,0,1);
        for (int k=1;k<3;++k) { const float g=(k==1 ? .66f : .84f)*dark, t=k==1 ? .30f : .60f; point(path[k],-.95f,g,t,-1); point(path[k]+n*bend,0,g*1.05f,t,0); point(path[k],.95f,g,t,1); }
        const float3 last=path[2]+(path[3]-path[2])*.30f; point(last,-.86f,.90f*dark,.72f,-1); point(last+n*(.8f*bend),-.30f,.93f*dark,.72f,-.35f); point(last+n*(.8f*bend),.28f,.94f*dark,.72f,.33f); point(last,.84f,.91f*dark,.72f,1);
        const auto end=[&](float q) { return path[2]+(path[3]-path[2])*q; }; point(end(.62f+.30f*late),-.62f+lean,1.0f*dark,.93f,-.76f); point(end(1.f),.03f+lean,1.06f*dark,1,.03f); point(end(.95f-.28f*late),.60f+lean,1.01f*dark,.93f,.75f);
    }

    Style style_; std::vector<Vertex> skin_; std::vector<std::uint32_t> faces_; std::vector<Bone> bones_; std::vector<Ball> eyes_; Ball face_; std::vector<double> area_; int next_=0;
};

/// How the hair lies at a bone, by its name: backwards over the trunk, down the legs, from the nose to the nape, to the end of the tail.
inline Pelt::Bone peltBone(const std::string& name, Pelt::float3 at, Pelt::float3 head, Pelt::float3 muzzle, bool upright=false) {
    using float3=Pelt::float3; const auto is=[&](const char* p) { return name.rfind(p,0)==0; }; Pelt::Bone b; b.at=at; b.lie={0,-.45f,-1};
    if (upright && is("tail")) { b.lie={0,.8f,-.6f}; b.part=1.9f; return b; }
    if (upright && is("ear")) { b.lie={0,.4f,-.4f}; b.part=.22f; return b; }
    if (upright && (is("head") || is("jaw"))) { b.lie={0,.25f,-1}; b.part=.42f; return b; }
    if (upright) { b.lie={0,-1,-.1f}; b.part=is("toe") ? .3f : is("arm") || is("cannon") ? .55f : is("tibia") || is("peg") ? .75f : 1; return b; }
    if (is("neck")) { b.lie={0,-.75f,-1}; b.part=1.05f; }
    else if (is("head") || is("jaw")) { const float3 d=head-muzzle; const float l=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z); b.lie=l>1e-4f ? d*(1/l) : b.lie; b.part=.38f; }
    else if (is("ear")) { b.lie={0,1,-.2f}; b.part=.30f; }
    else if (is("scapula") || is("femur") || is("mfemur")) { b.lie={0,-1,-.45f}; b.part=.9f; }
    else if (is("humerus") || is("tibia") || is("peg") || is("mtibia")) { b.lie={0,-1,-.30f}; b.part=.66f; }
    else if (is("radius") || is("metatarsus") || is("mmetatarsus")) { b.lie={0,-1,-.12f}; b.part=.38f; }
    else if (is("cannon")) { b.lie={0,-1,0}; b.part=.34f; }
    else if (is("hoof") || is("toe") || is("mtoe")) { b.lie={0,-.7f,.7f}; b.part=.20f; }
    else if (is("tail")) { b.lie={0,-1,-.5f}; b.part=.6f; }
    else if (is("nose") || is("wing")) b.part=0;
    return b;
}

/// The coat of a model by the name of its file. Lengths of the hair on the back; a lock stands for some dozens of hairs, a larger animal
/// has wider ones. Whoever is not here is bare: elephants, birds, reptiles, and the tapir, whose hair is too short and thin to be seen.
inline Pelt::Style peltOf(const std::string& name) {
    struct Coat { const char* name; Pelt::Style style; };
    static constexpr Coat coats[]{
        {"lion",{.0300f,.0053f,28000}}, {"jaguar",{.0200f,.0040f,28000}}, {"capybara",{.0607f,.0040f,28000}},
        {"zebra",{.0150f,.0056f,28000}}, {"horse",{.0150f,.0056f,28000}}, {"wildebeest",{.0210f,.0056f,28000}}, {"gazelle",{.0180f,.0037f,28000}}, {"giraffe",{.0200f,.0081f,28000}},
        {"deer",{.0405f,.0056f,28000}},
        // Long hair of the cold: a bison has it on the forehand, a reindeer under the neck, the wool of a guanaco is of one length.
        {"bison",{.0675f,.0110f,20000,false,.27f,.42f,.18f,.24f}}, {"reindeer",{.0621f,.0072f,20000,false,.20f,.26f,.17f,.28f}}, {"guanaco",{.0607f,.0068f,20000,false,.15f,.20f,.17f,.80f}}, {"dromedary",{.0486f,.0081f,28000}} };
    for (const auto& c:coats) if (const std::string n=c.name;name==n || name.rfind(n+'.',0)==0) return c.style;
    const auto ends=[&](const char* q) { const std::string t=q; return name.size()>t.size() && name.compare(name.size()-t.size(),t.size(),t)==0; };
    if (ends(".woolly")) return {.1215f,.0085f,20000,false,.26f,.17f,.05f,.9f};
    if (ends(".prowler")) return {.0405f,.0053f,28000};
    return {};
}

/// The coat a made body brings itself (src/CreatureFile.h): a material called "coat LENGTH WIDTH", with "round" when it hangs down on all sides.
inline Pelt::Style peltIn(const std::string& material) {
    if (material.rfind("coat ",0)!=0) return {}; char* end=nullptr; Pelt::Style s; s.length=std::strtof(material.c_str()+5,&end); s.width=std::strtof(end,&end); s.upright=std::string(end)==" round"; if (std::string(end).rfind(" hang ",0)==0) { s.hang=std::strtof(end+6,&end); s.girth=std::strtof(end,&end); s.low=std::strtof(end,&end); if (!(s.hang>0 && s.hang<6 && s.girth>.02f && s.low>=0)) s.hang=0; }
    if (!(s.length>0 && s.length<2 && s.width>0 && s.width<1)) return {}; s.locks=s.hang>0 ? 20000 : 28000; return s;
}

/// How the beasts of a kind differ in colour (src/CloakKin.h): a material called "dye R G B BLEACH WINTER". On the Earth the second pigment is rust and nobody turns white here.
struct Dye { float take[3]{.30f,.95f,2.0f}, bleach=.10f, winter=0; };      // take: what one measure of it takes of red, green and blue, natural logarithms
inline bool dyeIn(const std::string& material, Dye& o) {
    if (material.rfind("dye ",0)!=0) return false; char* end=const_cast<char*>(material.c_str())+4; float v[5]; for (float& x:v) x=std::strtof(end,&end);
    for (int i=0;i<3;++i) { if (!(v[i]>.001f && v[i]<=1)) return false; o.take[i]=-std::log(v[i]/.8f); } o.bleach=std::clamp(v[3],0.f,1.f); o.winter=std::clamp(v[4],0.f,1.f); return true;
}
/// One beast of a kind by its size, which it keeps for life: colour the picture of the hide is multiplied by, and how much of it is white hair (grey), fades at the tips (bleach), turns white on snow (winter), pale under-wool at the roots.
struct Paint { float tint[3]{1,1,1}, grey=0, bleach=0, winter=0, wool=0; };
inline Paint paintOf(const Dye& d, float size) {
    std::uint32_t h; std::memcpy(&h,&size,4); const auto dice=[&](std::uint32_t lane) { std::uint32_t x=(h+lane*0x9e3779b9u)*0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16; x*=0x2c1b3c6du; x^=x>>15; return float(x>>8)/16777216.f; };
    Paint o; const float mean=(d.take[0]*.3f+d.take[1]*.6f+d.take[2]*.1f); float dark=(dice(1)+dice(2)-1)*.42f, second=(dice(3)+dice(4)-1)*.40f; const bool young=size<.8f;
    if (young) { dark-=.38f; second+=.24f; } else if (dice(5)<.38f) dark+=.20f;      // a calf is lighter and brighter, a male darker
    o.bleach=d.bleach*(.5f+dice(6))*(young ? .3f : 1); o.winter=d.winter; o.wool=.10f; if (!young && dice(7)>.86f) o.grey=.05f+.11f*dice(8);      // the old go grey
    const float rare=dice(9); if (rare<.006f) { o.grey=.86f; dark=-.1f; second=0; } else if (rare<.012f) { dark+=.95f; o.bleach=o.wool=0; }      // hardly any pigment, or too much of the dark one: one in a hundred and seventy each
    for (int i=0;i<3;++i) o.tint[i]=std::exp(-dark*(1+.09f*float(i))-second*(d.take[i]-mean)); return o;
}

/// The same of a coat that hangs: longest on the trunk, trousers on the thighs, less and less down to the feet. next: where the bone after this one is, for a trunk or an arm at the mouth.
/// mane: Style::mane; fore: how far to the shoulders this bone is, 0 at the hips, 1 there.
inline Pelt::Bone peltHang(const std::string& name, Pelt::Bone b, const Pelt::float3* next, float mane=1, float fore=1) {
    const auto is=[&](const char* p) { return name.rfind(p,0)==0; }; b.hang=.85f; if (is("neck")) { b.lie={0,-1,-.35f}; b.hang=.80f; } else if (is("head") || is("jaw")) b.hang=.46f; else if (is("ear")) b.hang=.09f; else if (is("scapula") || is("femur") || is("mfemur")) { b.lie={0,-1,-.20f}; b.hang=.60f; }
    else if (is("humerus") || is("tibia") || is("peg") || is("mtibia")) { b.lie={0,-1,-.10f}; b.hang=.24f; } else if (is("cannon") || is("radius") || is("metatarsus") || is("mmetatarsus")) { b.lie={0,-1,0}; b.hang=.15f; } else if (is("toe") || is("hoof") || is("mtoe")) { b.lie={0,-1,.2f}; b.hang=.07f; }
    else if (is("tail")) { b.lie={0,-1,-.4f}; b.hang=.34f; } else if (is("nose") || is("feeler")) { b.lie={0,-1,.2f}; b.hang=.11f; if (next) { const Pelt::float3 d=*next-b.at; const float l=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z); if (l>1e-4f) b.lie=d*(1/l); } } else if (is("wing")) b.hang=0; else b.lie={0,-1,-.30f};
    if (!is("neck") && !is("head") && !is("jaw") && !is("tail")) { const float q=std::clamp((fore-.6f)/.4f,0.f,1.f); b.hang*=mane+(1-mane)*q*q*(3-2*q); }
    return b;
}

} // namespace genesis::world
