// Grass of the world viewer from the engine's Terra (TerraWeaveGrassTuft.h): every blade, stem and spikelet of a tuft.
//
//   clang++ -std=c++20 -O2 -I$AIVERSE_ROOT tools/world/grass.cpp -o grass && ./grass examples/world/plants/grass.bin
//
// Three levels of ribbons for the meadow, fewer blades and each wider, so it keeps its cover while its triangles fall; then
// the pieces themselves, from which Grass.h grows the tufts at the feet with as many vertices as they need. No pictures.
// File: 'GRS1', number of tufts; then for each: kind (0 low lawn, 1 dry tussock, 2 green meadow, 3 marsh,
// 4 ferns and horsetails, 5 low flowering plants, our own: Earth before the grasses; 6 reeds and cattails, 7 cotton grass of the
// marshes), height (float), (the dryness 255 of kinds 5 to 7 is a petal, a plume, a cob or wool)
// 3 x (vertices, indices), then vertices (20 bytes: float3 position, normal as 3 bytes + how far up the tuft, brightness,
// dryness, sway, transmission) and uint16 indices, level by level. After them 'GRN1' and for each tuft: uint32 strips and
// seeds; a strip: 7 x (int16x3 place / 400 cm, uint8 half the width / 200 cm, int8x3 upper side, uint8 dryness, 0), uint8
// what (0 blade, 1 stem, 2 litter), a number of its own, 2 x 0; a seed: from, to int16x3, uint8 width / 200 cm, dryness, number, 0.
#include "engine/world/TerraWeaveGrassTuft.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <numeric>
#include <string>
#include <vector>
using namespace aiverse::terraweave;
using V=SprigVec;

struct Node { V at, up, half; float dry=0, sway=0; };
struct Strip { Node node[7]; int what=0; float own=0; };
struct Seed { V from, to; float width=0, dry=0, own=0; };
struct Kind { int kind; const char* form; int variant; int blades[3]; float wide[3]; };

/// A plant without a blade of grass. `half`: every second leaflet, drawn twice as wide farther off; `whole`: from afar a frond is one ribbon.
struct Frond { std::vector<Strip> all; std::vector<std::size_t> half; std::vector<Strip> whole; };
constexpr float kPi=3.14159265f;
inline Strip ribbonOf(V from, V to, V up, float half, int what, float own, float dry, float swayA, float swayB, float droop=0) {
    Strip s; s.what=what; s.own=own; const V way=to-from, side=sprig_detail::normalize(sprig_detail::cross(way,up)); const float l=std::sqrt(sprig_detail::dot(way,way));
    for (int q=0;q<7;++q) { const float t=float(q)/6; auto& o=s.node[q]; o.at=from+way*t+V{0,-1,0}*(droop*l*t*t); o.up=up; o.half=side*(half*(what ? 1-.7f*t : std::sin(kPi*std::pow(.10f+.88f*t,.75f)))); o.dry=dry; o.sway=swayA+(swayB-swayA)*t; }
    return s;
}
/// Fronds of a fern stand in a ring and arch outwards; leaflets in two rows, the longest a third of the way up.
inline Frond fern(sprig_detail::Rng& g, int fronds, float tall) {
    using namespace sprig_detail; Frond f;
    for (int i=0;i<fronds;++i) {
        const float a=float(i)*2.39996f+g.bell(.3f), l=tall*g.range(.75f,1.2f), rise=g.range(1.10f,1.42f), bend=g.range(1.15f,1.75f), dry=g.range(.02f,.16f), own=g.unit(); const V out{std::cos(a),0,std::sin(a)}, across{-out.z,0,out.x};
        constexpr int M=24; V at[M+1], way[M+1]; at[0]=out*(tall*.03f); for (int k=0;k<=M;++k) { const float t=float(k)/M, e=rise-bend*t*t*.6f-bend*t*.4f; way[k]=out*std::cos(e)+V{0,1,0}*std::sin(e); if (k) at[k]=at[k-1]+(way[k-1]+way[k])*(l/M*.5f); }
        const auto on=[&](const V (&q)[M+1], float t) { const float x=std::clamp(t,0.f,.9999f)*M; const int j=int(x); return q[j]+(q[j+1]-q[j])*(x-float(j)); };
        const auto wide=[&](float t) { return l*.25f*std::pow(std::max(0.f,std::sin(kPi*std::pow(std::clamp(t,0.f,1.f),.62f))),.85f); };
        Strip stem, whole; stem.what=1; stem.own=whole.own=own; for (int q=0;q<7;++q) { const float t=float(q)/6; const V up=cross(across,on(way,t)); for (Strip* s:{&stem,&whole}) { auto& o=s->node[q]; o.at=on(at,t); o.up=up; o.dry=dry+(s==&stem ? .25f*(1-t) : 0); o.sway=t; } stem.node[q].half=across*(.30f*(1.1f-t)); whole.node[q].half=across*std::max(wide(t)*.95f,.12f); }
        f.half.push_back(f.all.size()); f.all.push_back(stem); f.whole.push_back(whole);
        constexpr int K=15; for (int k=0;k<K;++k) for (const float side:{-1.f,1.f}) {
            const float t=.13f+.85f*(float(k)+(side>0 ? .5f : 0.f))/K, w=std::max(wide(t),l*.02f)*g.range(.9f,1.08f); const V T=on(way,t), up=cross(across,T); if (k%2==0) f.half.push_back(f.all.size());
            f.all.push_back(ribbonOf(on(at,t),on(at,t)+normalize(across*side+T*.38f+up*.10f)*w,normalize(up+across*(side*.12f)),std::max(l*.85f/K*.40f,w*.07f),0,own*.7f+.3f*g.unit(),dry+.08f*g.unit(),t,std::min(1.f,t+.1f),.16f)); } }
    return f;
}
/// Horsetails: straight jointed stems, a ring of thin leaves at every joint, shorter towards the top.
inline Frond horsetail(sprig_detail::Rng& g, int stems, float tall) {
    using namespace sprig_detail; Frond f;
    for (int i=0;i<stems;++i) {
        const float a=float(i)*2.39996f, r=tall*.09f*std::sqrt(float(i)+.3f), l=tall*g.range(.55f,1.1f), own=g.unit(), dry=g.range(.02f,.14f); const V root{std::cos(a)*r,0,std::sin(a)*r}, lean=normalize(V{std::cos(a)*.10f+g.bell(.06f),1,std::sin(a)*.10f+g.bell(.06f)}), x=normalize(cross(lean,V{std::sin(a),.1f,std::cos(a)})), z=cross(x,lean);
        f.half.push_back(f.all.size()); f.all.push_back(ribbonOf(root,root+lean*l,z,.32f,1,own,dry+.1f,0,1));
        for (int c=0;c<2;++c) { Strip s=ribbonOf(root,root+lean*l,c ? x : z,1,0,own,dry,0,1); for (int q=0;q<7;++q) { const float t=float(q)/6; s.node[q].half=normalize(s.node[q].half+(c ? z : x)*1e-3f)*(l*(t<.1f ? .02f : .13f*(1.05f-t))); } f.whole.push_back(s); }
        constexpr int J=6, N=7; for (int j=0;j<J;++j) for (int n=0;n<N;++n) { const float t=.20f+.74f*float(j)/(J-1), b=(float(n)+.5f*float(j%2))/N*2*kPi+own*6, w=l*.21f*(1.12f-t); const V out=x*std::cos(b)+z*std::sin(b); if (n%2==0) f.half.push_back(f.all.size());
            f.all.push_back(ribbonOf(root+lean*(l*t),root+lean*(l*t)+normalize(out+lean*.55f)*w,normalize(lean-out*.4f),l*.0045f,0,own*.6f+.4f*g.unit(),dry,t,t,.12f)); } }
    return f;
}

/// Low flowering plants, as in the clearings of the last Cretaceous: leafy stems with one open flower each.
inline Frond bloom(sprig_detail::Rng& g, int stems, float tall) {
    using namespace sprig_detail; Frond f;
    for (int i=0;i<stems;++i) {
        const float a=float(i)*2.39996f, r=tall*.13f*std::sqrt(float(i)+.3f), l=tall*g.range(.6f,1.12f), own=g.unit(), dry=g.range(.02f,.16f); const V root{std::cos(a)*r,0,std::sin(a)*r}, lean=normalize(V{std::cos(a)*.22f+g.bell(.10f),1,std::sin(a)*.22f+g.bell(.10f)}), x=normalize(cross(lean,V{std::sin(a),.1f,std::cos(a)})), z=cross(x,lean);
        f.half.push_back(f.all.size()); f.all.push_back(ribbonOf(root,root+lean*l,z,.16f,1,own,dry+.1f,0,1));
        for (int k=0;k<6;++k) { const float t=.10f+.70f*float(k)/6, w=float(k)*2.4f+own*6, long_=tall*.20f*(1.15f-t*.7f); const V out=x*std::cos(w)+z*std::sin(w), at=root+lean*(l*t); if (k%2==0) f.half.push_back(f.all.size()); f.all.push_back(ribbonOf(at,at+normalize(out+lean*.55f)*long_,normalize(lean-out*.5f),long_*.24f,0,own*.6f+.4f*g.unit(),dry+.06f*g.unit(),t,t,.22f)); }
        const V top=root+lean*l, face=normalize(lean+V{g.bell(.35f),.3f,g.bell(.35f)}), u=normalize(cross(face,V{.3f,.1f,1})), v=cross(face,u); const float wide=g.range(1.5f,2.3f);
        for (int k=0;k<5;++k) { const float w=float(k)*1.2566f+own; const V out=u*std::cos(w)+v*std::sin(w); f.half.push_back(f.all.size()); f.all.push_back(ribbonOf(top,top+normalize(out+face*.28f)*wide,face,wide*.42f,0,.5f+.5f*g.unit(),1,1,1,.05f)); }
        for (int c=0;c<2;++c) f.whole.push_back(ribbonOf(root+lean*(l*(.05f+.4f*float(c))),root+lean*(l*(.55f+.35f*float(c)))+(c ? x : z)*(l*.12f),c ? z : x,l*.055f,0,own,dry,0,1)); for (const V& d:{u,v}) f.whole.push_back(ribbonOf(top-d*wide,top+d*wide,face,wide*.75f,0,1,1,1,1)); }
    return f;
}

/// Reeds and cattails: stiff stems and long leaves that stand up out of the water; on top a plume that hangs to one side or a brown cob. Half as tall as they
/// are, for the pieces of a tuft fit into 80 cm: who plants them says how large.
inline Frond reed(sprig_detail::Rng& g, int stems, float tall, bool cob) {
    using namespace sprig_detail; Frond f; const float wind=g.unit()*6.28f;
    for (int i=0;i<stems;++i) {
        const float a=float(i)*2.39996f+g.bell(.4f), r=tall*.075f*std::sqrt(float(i)+.2f), l=tall*g.range(.72f,1.f), own=g.unit(), dry=g.range(.05f,.40f); const V root{std::cos(a)*r,0,std::sin(a)*r}, lean=normalize(V{std::cos(a)*.05f+g.bell(.05f),1,std::sin(a)*.05f+g.bell(.05f)}), x=normalize(cross(lean,V{std::sin(a),.1f,std::cos(a)})), z=cross(x,lean);
        const bool heads=!cob || i%2==0; f.half.push_back(f.all.size()); f.all.push_back(ribbonOf(root,root+lean*(l*(heads ? .97f : .5f)),z,.17f,1,own,dry+.1f,0,1));
        const int leaves=cob ? 5 : 6; for (int k=0;k<leaves;++k) {        // those of a cattail rise from the foot, those of a reed from the stem, by turns to either side
            const float t=cob ? .01f : .16f+.60f*float(k)/float(leaves), w=(cob ? float(k)*2.1f : float(k%2)*kPi+float(k)*.25f)+own*6, long_=cob ? l*g.range(.70f,1.02f) : tall*g.range(.26f,.40f); const V out=x*std::cos(w)+z*std::sin(w), at=root+lean*(l*t); if (k%2==0) f.half.push_back(f.all.size());
            f.all.push_back(ribbonOf(at,at+normalize(out*(cob ? .13f : .62f)+lean)*long_,normalize(lean*(cob ? .15f : .7f)-out),cob ? .34f : .42f,0,own*.6f+.4f*g.unit(),dry+.2f*g.unit(),t,std::min(1.f,t+long_/tall),cob ? .05f : .24f)); }
        if (heads && cob) { const V top=root+lean*(l*.80f); for (int c=0;c<2;++c) { Strip s=ribbonOf(top,top+lean*(tall*.13f),c ? x : z,.55f,0,own,1,1,1); for (int q=0;q<7;++q) s.node[q].half=normalize(s.node[q].half+(c ? z : x)*1e-3f)*(q==0 || q==6 ? .30f : .58f); f.half.push_back(f.all.size()); f.all.push_back(s); f.whole.push_back(s); } }
        else if (heads) { const V top=root+lean*(l*.90f), hang{std::cos(wind),-.35f,std::sin(wind)}; for (int k=0;k<9;++k) { const float t=float(k)/9, w=float(k)*2.4f+own*6; const V out=x*std::cos(w)+z*std::sin(w), at=top+lean*(l*.10f*t); if (k%3==0) f.half.push_back(f.all.size()); f.all.push_back(ribbonOf(at,at+normalize(lean*.8f+out*.35f+hang*.55f)*(tall*.12f*(1.15f-t*.6f)),normalize(out+lean*.2f),.42f,0,.4f+.6f*g.unit(),1,1,1,.30f)); }
            f.whole.push_back(ribbonOf(top,top+normalize(lean+hang*.35f)*(tall*.16f),x,1.0f,0,own,1,1,1,.2f)); }
        f.whole.push_back(ribbonOf(root,root+lean*(l*.9f),i%2 ? x : z,.8f,0,own,dry,0,1)); if (i%2==0) f.whole.push_back(ribbonOf(root,root+normalize(lean+x*.18f)*(l*.75f),z,1.0f,0,own,dry+.1f,0,1)); }
    return f;
}
/// Cotton grass: thin stems with a ball of white wool each over a few narrow leaves.
inline Frond cotton(sprig_detail::Rng& g, int stems, float tall) {
    using namespace sprig_detail; Frond f;
    for (int i=0;i<stems;++i) {
        const float a=float(i)*2.39996f+g.bell(.4f), r=tall*.12f*std::sqrt(float(i)+.2f), l=tall*g.range(.55f,1.f), own=g.unit(), dry=g.range(.1f,.45f); const V root{std::cos(a)*r,0,std::sin(a)*r}, lean=normalize(V{std::cos(a)*.18f+g.bell(.10f),1,std::sin(a)*.18f+g.bell(.10f)}), x=normalize(cross(lean,V{std::sin(a),.1f,std::cos(a)})), z=cross(x,lean), top=root+lean*l;
        f.half.push_back(f.all.size()); f.all.push_back(ribbonOf(root,top,z,.10f,1,own,dry+.15f,0,1)); f.whole.push_back(ribbonOf(root,top,x,.32f,0,own,dry,0,1));
        for (int k=0;k<4;++k) { const float w=float(k)*1.9f+own*6; const V out=x*std::cos(w)+z*std::sin(w); if (k==0) f.half.push_back(f.all.size()); f.all.push_back(ribbonOf(root,root+normalize(out*.5f+lean)*(tall*g.range(.35f,.6f)),normalize(lean*.5f-out),.12f,0,own*.6f+.4f*g.unit(),dry+.3f*g.unit(),0,.6f,.15f)); }
        const float wool=g.range(1.0f,1.6f); for (int k=0;k<9;++k) { const float w=float(k)*2.4f+own*6, up=1-2*(float(k)+.5f)/9; const V out=normalize((x*std::cos(w)+z*std::sin(w))*std::sqrt(1-up*up)+lean*(up*.9f)-V{0,.25f,0}); if (k%3==0) f.half.push_back(f.all.size()); f.all.push_back(ribbonOf(top-out*(wool*.1f),top+out*wool,normalize(cross(out,V{.3f,.2f,1})),wool*.34f,0,.6f+.4f*g.unit(),1,1,1,.12f)); }
        for (const V& d:{x,lean}) f.whole.push_back(ribbonOf(top-d*wool,top+d*wool,z,wool*.85f,0,1,1,1,1)); }
    return f;
}

int main(int argc, char** argv) {
    if (argc<2) { std::fprintf(stderr,"grass OUT/grass.bin\n"); return 2; }
    std::vector<Kind> all;
    for (const auto& [k,f,n]:{std::tuple{0,"savanna-lawn",2},{1,"savanna-tussock",1},{1,"savanna-plume",1},{2,"fescue",1},{2,"timothy",1},{3,"sedge",2}}) for (int v=0;v<n;++v)
        all.push_back(k==0 ? Kind{k,f,v,{140,55,16},{1.5f,2.6f,6}} : k==3 ? Kind{k,f,v,{150,60,20},{1.15f,1.9f,4}} : Kind{k,f,v,{230,85,26},{1.5f,2.7f,6}});
    for (int v=0;v<4;++v) all.push_back({4,v<3 ? "fern" : "horsetail",v,{4,3,6},{1,2.1f,1}});      // of these `blades` are the rows of a ribbon
    for (int v=0;v<2;++v) all.push_back({5,"flowers",v,{4,3,4},{1,1.35f,1}});
    for (int v=0;v<4;++v) all.push_back({6,v<2 ? "reed" : "cattail",v,{5,4,4},{1,1.6f,1}});
    for (int v=0;v<2;++v) all.push_back({7,"cotton grass",v,{4,3,3},{1,1.5f,1}});
    std::string far, near="GRN1"; const auto put=[](std::string& to, const auto& v) { to.append(reinterpret_cast<const char*>(&v),sizeof v); };
    const auto byte=[](float v) { return std::uint8_t(std::lround(std::clamp(v,0.f,1.f)*255)); };
    far="GRS1"; put(far,std::uint32_t(all.size()));
    for (const auto& k:all) {
        using namespace sprig_detail;
        const bool own_=k.kind>=4; auto form=*findGrassTuft(own_ ? "sedge" : k.form); if (own_) form.heightCm=38, form.spreadCm=22, form.widthCm=.8f; GrassTuftTier tier{6,1,1,1,3,6,.42f,0,0,false};
        const auto mesh=buildGrassTuft(form,detail::mix64(1000003+std::uint64_t(k.variant)*7919+form.name.size()*104729),tier); Frond plant;
        const auto& v=mesh.vertices; const auto p=[&](std::size_t i) { return V{v[i].x,v[i].y,v[i].z}; }; const auto n=[&](std::size_t i) { return V{v[i].nx,v[i].ny,v[i].nz}; };
        Rng g{detail::mix64(std::uint64_t(k.variant)*77+form.name.size())}; std::vector<Strip> strips; std::vector<Seed> seeds; struct Head { V at[2]; float wide; std::size_t from, to; }; std::vector<Head> heads; std::size_t stem=0, own=0;
        const auto head=[&] { if (seeds.size()<=own) return; const auto& s=strips[stem]; const V top=s.node[6].at, d=normalize(top-s.node[5].at); float low=9e9f, high=-9e9f, r=0;
            for (std::size_t i=own;i<seeds.size();++i) for (const V q:{seeds[i].from,seeds[i].to}) { const V e=q-top; const float a=dot(e,d); low=std::min(low,a); high=std::max(high,a); const V o=e-d*a; r+=std::sqrt(dot(o,o))/float(2*(seeds.size()-own)); }
            heads.push_back({{top+d*low,top+d*high},r*1.1f+.05f,own,seeds.size()}); own=seeds.size(); };
        if (own_) { sprig_detail::Rng q{detail::mix64(std::uint64_t(k.variant)*131+17)}; plant=k.kind==7 ? cotton(q,k.variant ? 9 : 6,k.variant ? 32.f : 40.f) : k.kind==6 ? reed(q,k.variant%2 ? 6 : 8,75,k.variant>=2) : k.kind==5 ? bloom(q,k.variant ? 11 : 8,k.variant ? 30.f : 44.f) : k.variant<3 ? fern(q,k.variant==0 ? 11 : k.variant==1 ? 9 : 7,k.variant==0 ? 62.f : k.variant==1 ? 48.f : 34.f) : horsetail(q,9,46); strips=plant.all; }
        for (std::size_t i=0;!own_ && i<v.size();) {
            const int strip=int(v[i].u*16); Strip s; s.own=g.unit();
            if (strip<8) { for (int r=0;r<7;++r) { const std::size_t a=i+std::size_t(r)*3; auto& q=s.node[r]; const bool tip=r==6; q.at=p(tip ? a : a+1); q.up=n(tip ? a : a+1); q.half=tip ? V{} : (p(a+2)-p(a))*.5f; q.dry=float(v[a].color>>8&255)/255; q.sway=float(v[a].color>>24)/255; } i+=19; strips.push_back(s); }
            else if (strip==8 && std::fabs(v[i].v-v[i+2].v)>1e-4f) { // a twig of the head: three pairs
                s.what=1; for (int r=0;r<7;++r) { const float t=float(r)/3; const int j=std::min(int(t),1); const auto mid=[&](int k) { return (p(i+std::size_t(k)*2)+p(i+std::size_t(k)*2+1))*.5f; }; auto& q=s.node[r]; const V a=mid(j), e=mid(j+1)-a; q.at=a+e*(t-float(j)); q.up=n(i); q.half=normalize(p(i+1)-p(i))*.012f; q.dry=float(v[i].color>>8&255)/255; q.sway=1; } i+=6; strips.push_back(s); }
            else if (strip==8) { head(); s.what=1; for (int r=0;r<7;++r) { const std::size_t a=i+std::size_t(r)*4; auto& q=s.node[r]; q.at=(p(a)+p(a+1)+p(a+2))*(1/3.f); q.up=n(a); q.half=p(a)-q.at; q.dry=float(v[a].color>>8&255)/255; q.sway=float(v[a].color>>24)/255; } i+=28; stem=strips.size(); strips.push_back(s); }
            else if (strip==9) { const V a=p(i), b=p(i+3); const V w=p(i+1)-p(i+2); seeds.push_back({a,b,std::sqrt(dot(w,w)),float(v[i].color>>8&255)/255,g.unit()}); i+=4; }
            else { std::fprintf(stderr,"%s: strip %d\n",k.form,strip); return 1; }
        }
        head();
        // Dead leaves of other years lie between the tufts, curled as they dried.
        const std::size_t standing=strips.size();
        for (int i=0;i<(k.kind==6 ? 0 : own_ ? 7 : k.kind==2 ? 16 : 30);++i) {
            Strip s; s.what=2; s.own=g.unit(); const float a=g.unit()*6.28f, r=form.spreadCm*(.5f+2.2f*std::sqrt(g.unit())), long_=form.heightCm*g.range(.10f,.42f), wide=form.widthCm*g.range(.35f,.6f), bend=g.bell(1.6f), rise=g.range(.1f,1.4f); float way=g.unit()*6.28f; V at{std::cos(a)*r,.25f,std::sin(a)*r};
            for (int q=0;q<7;++q) { const float t=float(q)/6; const V d{std::cos(way),0,std::sin(way)}, across{-d.z,g.bell(.5f),d.x}; auto& o=s.node[q]; o.at={at.x,.22f+rise*std::sin(t*3.1f)*g.range(.7f,1.2f),at.z}; o.up=normalize(V{g.bell(.6f),1,g.bell(.6f)}); o.half=normalize(across)*(wide*.5f*(1.1f-t*.9f)); o.dry=k.kind==5 ? .9f : 1; at=at+d*(long_/6); way+=bend/6+g.bell(.25f); }
            strips.push_back(s);
        }
        // ---- the meadow's levels
        float top=0; if (!own_) for (const auto& q:v) top=std::max(top,q.y*.01f); for (const auto& s:plant.all) for (const auto& q:s.node) top=std::max(top,q.at.y*.01f); put(far,std::uint32_t(k.kind)); put(far,top);
        std::vector<std::size_t> rank(standing); std::iota(rank.begin(),rank.end(),0); std::vector<float> size(standing);
        for (std::size_t i=0;i<standing;++i) { float l=0, w=0; for (int r=0;r<7;++r) { const auto& q=strips[i].node[r]; if (r) { const V e=q.at-strips[i].node[r-1].at; l+=std::sqrt(dot(e,e)); } w=std::max(w,std::sqrt(dot(q.half,q.half))); } size[i]=l*w*g.range(.35f,1); }
        std::sort(rank.begin(),rank.end(),[&](std::size_t a, std::size_t b) { return size[a]>size[b]; });
        std::string body[3]; std::uint32_t count[3][2]{}; const int rows[3]={7,4,3};
        for (int l=0;l<3;++l) {
            std::string vs; std::vector<std::uint16_t> ix; std::uint32_t nv=0;
            const auto ribbon=[&](const auto& at, int rows, float wide, float own, bool closed, bool comb=false) {      // comb: a whole frond, its leaflets are cut out by the shader, which needs the side
                const std::uint32_t base=nv;
                for (int r=0;r<rows;++r) { const Node q=at(float(r)/float(rows-1)); const bool last=r==rows-1 && closed; const V up=normalize(q.up);
                    for (const float side:{-1.f,1.f}) { if (last && side>0) break; const V o=(last ? q.at : q.at+q.half*(side*wide))*.01f; put(vs,o.x); put(vs,o.y); put(vs,o.z);
                        for (const float e:{up.x,up.y,up.z}) put(vs,byte(e*.5f+.5f)); put(vs,byte(std::max(o.y,0.f)/top)); put(vs,byte(comb ? last ? .5f : side*.5f+.5f : .55f+.4f*own)); put(vs,byte(q.dry)); put(vs,byte(q.sway)); put(vs,byte(comb ? .5f : .62f)); ++nv; } }
                for (int r=0;r+1<rows;++r) { const auto a=std::uint16_t(base+std::uint32_t(r)*2); for (const int o:{0,1,2}) ix.push_back(std::uint16_t(a+o)); if (r+2<rows || !closed) for (const int o:{1,3,2}) ix.push_back(std::uint16_t(a+o)); }
            };
            const std::size_t many=!own_ ? std::min(rank.size(),std::size_t(k.blades[l])) : l==0 ? plant.all.size() : l==1 ? plant.half.size() : plant.whole.size();
            for (std::size_t i=0;i<many;++i) { const auto& s=!own_ ? strips[rank[i]] : l==0 ? plant.all[i] : l==1 ? plant.all[plant.half[i]] : plant.whole[i];
                ribbon([&](float t) { const float x=t*6; const int j=std::min(int(x),5); const float f=x-float(j); const auto &a=s.node[j], &b=s.node[j+1]; Node o; o.at=a.at+(b.at-a.at)*f; o.up=a.up+(b.up-a.up)*f; o.half=a.half+(b.half-a.half)*f; o.dry=a.dry+(b.dry-a.dry)*f; o.sway=a.sway+(b.sway-a.sway)*f; return o; },own_ ? k.blades[l] : rows[l],s.what ? k.wide[l]*1.3f : k.wide[l],s.own,true,k.kind==4 && l==2); }
            for (std::size_t i=0;i<heads.size() && (l<2 || i%3==0);++i) { const auto& h=heads[i]; const V d=normalize(h.at[1]-h.at[0]), x=normalize(cross(d,V{std::sin(float(i)),.1f,std::cos(float(i))}));
                if (form.head!=TuftHead::Spike) { // loose: some of its spikelets, larger
                    const std::size_t all=h.to-h.from, some=std::min(all,std::size_t(l==0 ? 22 : l==1 ? 9 : 5)); const float grow=std::min(l==2 ? 4.5f : 3.f,std::sqrt(float(all)/float(some)));
                    for (std::size_t q=0;q<some;++q) { const auto& e=seeds[h.from+q*all/some]; const V way=(e.to-e.from)*grow, z=normalize(cross(way,V{std::sin(float(q)),.3f,std::cos(float(q)*1.7f)})); ribbon([&](float t) { Node o; o.at=e.from+way*t; o.half=z*(t<.1f ? .02f : e.width*.5f*grow); o.up=normalize(cross(z,way)); o.dry=e.dry; o.sway=1; return o; },3,1,e.own,true); }
                } else ribbon([&](float t) { Node o; o.at=h.at[0]+(h.at[1]-h.at[0])*t; o.half=x*(h.wide*(l==2 ? 1.6f : 1.f)*(.25f+.75f*std::sin(3.1f*std::min(1.f,.15f+t)))); o.up=normalize(cross(x,d)); o.dry=form.ripe; o.sway=1; return o; },l==0 ? 5 : 3,1,.3f,true); }
            count[l][0]=nv; count[l][1]=std::uint32_t(ix.size()); body[l]=vs; body[l].append(reinterpret_cast<const char*>(ix.data()),ix.size()*2); if (ix.size()%2) body[l].append(2,'\0');
            if (nv>65535) { std::fprintf(stderr,"%s: too many\n",k.form); return 1; }
        }
        // Past eighteen hundred spikelets a head is as full with fewer of them, a little larger.
        if (const std::size_t all=seeds.size(), some=1800; all>some) { const float grow=std::sqrt(float(all)/float(some)); std::vector<Seed> kept; for (std::size_t q=0;q<some;++q) { auto e=seeds[q*all/some]; e.to=e.from+(e.to-e.from)*grow; e.width*=grow; kept.push_back(e); } seeds=std::move(kept); }
        for (const auto& c:count) { put(far,c[0]); put(far,c[1]); }
        for (const auto& b:body) far+=b;
        // ---- the pieces
        put(near,std::uint32_t(strips.size())); put(near,std::uint32_t(seeds.size())); const auto place=[&](V q) { for (const float e:{q.x,q.y,q.z}) put(near,std::int16_t(std::lround(std::clamp(e*400,-32000.f,32000.f)))); };
        for (const auto& s:strips) { for (const auto& q:s.node) { place(q.at); put(near,byte(std::sqrt(dot(q.half,q.half))*200/255)); const V up=normalize(q.up); for (const float e:{up.x,up.y,up.z}) put(near,std::int8_t(std::lround(e*127))); put(near,byte(q.dry)); put(near,std::uint8_t(0)); } put(near,std::uint8_t(s.what)); put(near,byte(s.own)); put(near,std::uint16_t(0)); }
        for (const auto& s:seeds) { place(s.from); place(s.to); put(near,byte(s.width*200/255)); put(near,byte(s.dry)); put(near,byte(s.own)); put(near,std::uint8_t(0)); }
        std::printf("%s.%d: %.2f m, triangles %u %u %u, close up %zu strips %zu seeds\n",k.form,k.variant,top,count[0][1]/3,count[1][1]/3,count[2][1]/3,strips.size(),seeds.size());
    }
    std::ofstream(argv[1],std::ios::binary)<<far<<near; std::printf("%zu KB\n",(far.size()+near.size())/1024);
}
