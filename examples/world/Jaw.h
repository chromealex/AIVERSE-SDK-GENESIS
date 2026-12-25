#pragma once
// A mouth that opens. The files of the animals know only a head in one piece, so the lower jaw is parted from it when the model is loaded, as Moves.h makes
// the run from the walk: the skin is cut along the line of the lips, what lies under it hangs on a bone of its own behind the corner of the mouth, and the
// inside is lined with a palate, a floor and a tongue, for beasts of prey with teeth. Shut, the body is what it was to the last point.
// The line of the lips is measured on every model (kLips); bodies made from the numbers of a planet bring theirs in a node "mouth" (src/CreatureFile.h).
// No renderer: Herd.h turns the bone, jaw_check.cpp measures. The body's own axes: x side, y up, z fore, metres.
#include "engine/render/Animation.h"
#include "engine/render/Model.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace genesis::world {

struct Jaw {
    using Model=aiverse::render::Model; using ModelVertex=aiverse::render::ModelVertex; using mat4=aiverse::render::mat4; using float3=aiverse::render::float3;
    int node=-1;                    // the bone of the lower jaw in the model, -1: a body without a mouth
    float wide=0;                   // radians, as far as it opens
    double at[2]{}, along[2]{}, up[2]{}, length=0;      // corner of the lips and the way from it to their front, y and z; metres between them

    /// Metres, y and z: where the lips end at the front, and their corner. bites: teeth are made for it.
    struct Lips { const char* name; double front[2], corner[2]; bool bites; };
    static const Lips* lips(std::string_view name) {
        static constexpr Lips kLips[]{
            {"bison",{0.7706,1.3883},{0.9110,1.3364},false}, {"wildebeest",{0.8692,1.2098},{0.9841,1.1598},false}, {"horse",{1.0221,1.3667},{1.1376,1.2968},false},
            {"zebra",{1.1089,1.3173},{1.2119,1.2499},false}, {"deer",{1.2423,1.2219},{1.3225,1.1530},false}, {"deer.hind",{1.2423,1.2219},{1.3225,1.1530},false},
            {"dromedary",{2.0648,2.0187},{2.1192,1.9098},false}, {"gazelle",{0.7587,0.5678},{0.7891,0.5344},false}, {"gazelle.doe",{0.7587,0.5678},{0.7891,0.5344},false},
            {"giraffe",{3.9534,1.8339},{4.0353,1.7367},false}, {"guanaco",{1.4335,0.9286},{1.4779,0.8858},false}, {"reindeer",{0.9659,1.1610},{1.0269,1.1000},false},
            {"tapir",{0.6904,1.2621},{0.7342,1.1272},false}, {"elephant",{1.5568,1.6147},{1.7804,1.4862},false}, {"capybara",{0.4002,0.7495},{0.4122,0.6421},false},
            {"jaguar",{0.5746,0.8206},{0.5736,0.7315},true}, {"lion",{1.0518,1.3261},{1.0487,1.1944},true}, {"lion.lioness",{0.9266,1.1926},{0.9205,1.0599},true},
            {"ostrich",{2.2486,0.7412},{2.2563,0.6622},false}, {"ostrich.hen",{2.2486,0.7412},{2.2563,0.6622},false}, {"kite",{0.4332,0.2129},{0.4332,0.1956},false},
            {"vulture",{0.5067,0.2506},{0.5081,0.2308},false}, {"macaw",{0.2892,0.2340},{0.2888,0.2129},false}, {"macaw.blue",{0.2892,0.2340},{0.2888,0.2129},false},
            {"kepler-452b.browser",{0.2811,0.4135},{0.3093,0.3720},false}, {"kepler-452b.grazer",{0.2984,0.8927},{0.3566,0.8023},false}, {"kepler-452b.predator",{0.2489,0.7055},{0.2695,0.5899},true},
            {"kepler-452b.prowler",{0.1661,0.3182},{0.1773,0.2632},true}, {"kepler-452b.flyer",{0.1893,0.2199},{0.1897,0.2021},false}, {"kepler-452b.glider",{0.1891,0.2254},{0.1888,0.1885},false},
            {"planet-of-an-f-star-hypothetical.browser",{0.8745,0.9033},{0.9290,0.8231},false}, {"planet-of-an-f-star-hypothetical.grazer",{1.4555,1.3833},{1.5315,1.2653},false}, {"planet-of-an-f-star-hypothetical.predator",{0.9891,1.3224},{1.0237,1.1277},true},
            {"planet-of-an-f-star-hypothetical.prowler",{0.4315,0.5675},{0.4497,0.4770},true}, {"planet-of-an-f-star-hypothetical.flyer",{0.1327,0.1580},{0.1330,0.1453},false}, {"planet-of-an-f-star-hypothetical.glider",{0.1273,0.1546},{0.1271,0.1290},false},
            {"super-earth-of-a-k-star-hypothetical.browser",{0.4486,0.5867},{0.4872,0.5299},false}, {"super-earth-of-a-k-star-hypothetical.grazer",{0.8562,1.0853},{0.9230,0.9817},false}, {"super-earth-of-a-k-star-hypothetical.predator",{0.3811,0.9398},{0.4081,0.7881},true},
            {"super-earth-of-a-k-star-hypothetical.prowler",{0.2378,0.4030},{0.2515,0.3352},true}, {"super-earth-of-a-k-star-hypothetical.flyer",{0.2101,0.2406},{0.2105,0.2210},false}, {"super-earth-of-a-k-star-hypothetical.glider",{0.2067,0.2449},{0.2063,0.2047},false},
            {"kepler-452b.horned",{0.2917,0.8798},{0.3494,0.7903},false}, {"super-earth-of-a-k-star-hypothetical.horned",{0.7711,0.9937},{0.8338,0.8963},false}, {"planet-of-an-f-star-hypothetical.woolly",{0.6134,0.6207},{0.6506,0.5658},false},
            {"triceratops",{1.2258,4.0718},{1.5700,3.2480},false}, {"triceratops-macro",{1.2321,4.0430},{1.5653,3.2455},false}, {"tyrannosaurus",{4.0211,4.9132},{4.1091,3.8992},false},
            {"ankylosaurus",{0.9415,2.9528},{1.0091,2.5952},false}, {"edmontosaurus",{2.6936,4.8863},{2.9020,4.4397},false}, {"iguanodon",{2.7279,4.7893},{2.9999,4.1697},false},
            {"lystrosaurus",{0.2428,0.6931},{0.3320,0.5689},false}, {"stegosaurus",{0.8600,2.8131},{0.9151,2.4174},false}, {"diplodocus",{4.9326,9.2320},{5.1125,8.8294},false},
            {"allosaurus",{2.7444,3.0302},{2.7842,2.3712},false}, {"brachiosaurus",{10.8118,6.8307},{10.9950,6.3647},false}, {"coelophysis",{1.0908,1.0592},{1.1035,0.8655},false},
            {"dimetrodon",{0.5426,1.3555},{0.5660,1.0492},false}, {"plateosaurus",{2.4913,2.9694},{2.5356,2.6744},false}};        if (const auto s=name.rfind('/');s!=name.npos) name.remove_prefix(s+1);
        for (const auto& l:kLips) if (name==l.name) return &l; return nullptr;
    }

    /// Parts the jaw in every copy of the body. The joints of the points have to be those of the skin, not of a palette.
    static Jaw make(Model& m, std::string_view name) {
        Jaw o; if (m.skins.empty() || m.skins[0].joints.size()>=64 || m.meshes.empty()) return o; auto& skin=m.skins[0]; int head=-1, mouth=-1;
        for (std::size_t j=0;j<skin.joints.size();++j) if (m.nodes[std::size_t(skin.joints[j])].name=="head") head=int(j); if (head<0) return o;
        for (std::size_t i=0;i<m.nodes.size();++i) if (m.nodes[i].name=="mouth") mouth=int(i);
        const int top=skin.joints[std::size_t(head)]; double front[2], corner[2]; bool bites=false, hooked=false; float3 tip{0,0,-1e9f};
        for (const auto& p:m.meshes[0].primitives) if (is(m,p,"skin")) for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount;++v) if (const auto& x=m.vertices[v];share(x,head)>.8f && x.pos.z>tip.z) tip=x.pos;
        if (const Lips* l=lips(name)) { for (int i=0;i<2;++i) { front[i]=l->front[i]; corner[i]=l->corner[i]; } bites=l->bites; for (const char* h:{"macaw","kite","vulture","tapir","elephant","triceratops","lystrosaurus"}) hooked|=std::string_view(l->name).rfind(h,0)==0; }
        else if (mouth>=0) {        // the skin paints its lips from this place outwards, a little down to the front (src/CreatureSkin.h)
            const auto& q=m.nodes[std::size_t(mouth)].t; std::vector<mat4> w; aiverse::render::Pose rest; aiverse::render::bindPose(m,rest); aiverse::render::worldMatrices(m,rest,w); const double hz=w[std::size_t(top)].at(2,3), my=w[std::size_t(mouth)].at(1,3), mz=w[std::size_t(mouth)].at(2,3), s=std::hypot(double(q.y),double(q.z))/.71; if (s<=0 || tip.z<=mz) return o;
            corner[1]=hz+.42*s; front[1]=std::max(mz+.1*s,double(tip.z)-.05*s); corner[0]=my-.12*(corner[1]-mz); front[0]=my-.12*(front[1]-mz); bites=m.nodes[std::size_t(mouth)].s.x>1.5f; hooked=m.nodes[std::size_t(mouth)].s.y>1.5f;
            if (hooked) { const double hy=w[std::size_t(top)].at(1,3), l=std::hypot(my-hy+.12*s,mz-hz), c=(mz-hz)/l, d=(my-hy+.12*s)/l; const auto line=[&](double f, double* o) { const double u=-.07*f-.02; o[0]=hy+s*(d*f+c*u); o[1]=hz+s*(c*f-d*u); }; line(.46,corner); line(.92,front); } }      // the edge of a beak, and its tip hangs down before it
        else return o;
        for (int i=0;i<2;++i) { o.at[i]=corner[i]; o.along[i]=front[i]-corner[i]; } o.length=std::hypot(o.along[0],o.along[1]); if (o.length<=0) return o; for (double& a:o.along) a/=o.length; o.up[0]=o.along[1]; o.up[1]=-o.along[0];
        o.wide=bites ? .62f : .46f;
        // The bone: behind the corner, a little over the line, as the hinge of a skull is.
        const double back=.42*o.length, over=.10*o.length; const float3 hinge{0,float(o.at[0]-o.along[0]*back+o.up[0]*over),float(o.at[1]-o.along[1]*back+o.up[1]*over)};
        aiverse::render::Node n; n.name="jaw"; n.parent=top; const auto& bind=skin.inverseBind[std::size_t(head)]; n.t=bind.transformPoint(hinge);
        o.node=int(m.nodes.size()); m.nodes[std::size_t(top)].children.push_back(o.node); m.nodes.push_back(n); m.order.push_back(o.node);
        mat4 to=bind; to.m[12]-=n.t.x; to.m[13]-=n.t.y; to.m[14]-=n.t.z; const int jaw=int(skin.joints.size()); skin.joints.push_back(o.node); skin.inverseBind.push_back(to);
        const int lining=int(m.materials.size()); { aiverse::render::Material q; q.name="mouth"; q.roughness=.42f; q.doubleSided=true; m.materials.push_back(q); }
        std::vector<ModelVertex> vertices; std::vector<std::uint32_t> indices;
        for (std::size_t level=0;level<m.meshes.size();++level) { std::vector<Seam> seams; Bins bins; auto& parts=m.meshes[level].primitives;
            for (auto& p:parts) { std::vector<ModelVertex> v(m.vertices.begin()+p.firstVertex,m.vertices.begin()+p.firstVertex+p.vertexCount); std::vector<std::uint32_t> f; for (std::uint32_t i=0;i<p.indexCount;++i) f.push_back(m.indices[p.firstIndex+i]-p.firstVertex);
                const bool hide=is(m,p,"skin"); if (hide || is(m,p,"hair")) o.part(v,f,head,jaw,hide,hooked,level<3 && hide ? &seams : nullptr,bins); put(p,v,f,vertices,indices); }
            if (seams.empty()) continue;
            std::vector<ModelVertex> v; std::vector<std::uint32_t> f; o.line(seams,bins,head,jaw,bites && level<2,vertices,indices,parts,v,f); if (f.empty()) continue;
            aiverse::render::Primitive p=parts[0]; p.material=lining; p.morphTargets=0; p.morphDeltas.clear(); put(p,v,f,vertices,indices); parts.push_back(std::move(p)); }
        m.vertices=std::move(vertices); m.indices=std::move(indices); return o;
    }

private:
    struct Seam { float3 a, b; };
    /// What the head measures along its lips: how far down and up it goes from them, how wide they are.
    struct Bins { static constexpr int n=24; std::array<double,n> low{}, high{}, half{}; static int of(double a) { return std::clamp(int(a*20),0,n-1); }
        static double look(const std::array<double,n>& v, double a) { const double q=std::clamp(a*20-.5,0.,n-1.001); const int i=int(q); return v[std::size_t(i)]+(v[std::size_t(i+1)]-v[std::size_t(i)])*(q-i); }
        static void smooth(std::array<double,n>& v) { for (int t=0;t<2;++t) { auto o=v; for (int i=0;i<n;++i) { double s=0, k=0; for (int j=std::max(0,i-1);j<=std::min(n-1,i+1);++j) if (v[std::size_t(j)]>0) { s+=v[std::size_t(j)]; ++k; } o[std::size_t(i)]=k>0 ? s/k : 0; } v=o; } } };
    static double step(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static bool is(const Model& m, const aiverse::render::Primitive& p, const char* what) { return m.materials[std::size_t(p.material)].name==what; }
    static float share(const ModelVertex& x, int joint) { float s=0; for (int i=0;i<4;++i) if (x.joints[i]==joint) s+=float(x.weights[i])/255.f; return s; }
    static void put(aiverse::render::Primitive& p, const std::vector<ModelVertex>& v, const std::vector<std::uint32_t>& f, std::vector<ModelVertex>& vertices, std::vector<std::uint32_t>& indices) {
        p.firstVertex=std::uint32_t(vertices.size()); p.vertexCount=std::uint32_t(v.size()); p.firstIndex=std::uint32_t(indices.size()); p.indexCount=std::uint32_t(f.size()); vertices.insert(vertices.end(),v.begin(),v.end()); for (auto i:f) indices.push_back(i+p.firstVertex); }

    /// Along the lips, 0 at their corner and 1 at the front; over them, metres.
    double fore(float3 p) const { return ((p.y-at[0])*along[0]+(p.z-at[1])*along[1])/length; }
    double over(float3 p) const { return (p.y-at[0])*up[0]+(p.z-at[1])*up[1]; }
    /// How much of a point under the lips goes with the jaw: all of it before their corner, less and less in the cheek and the throat behind it.
    double goes(double a, double d) const { return std::max(step(0,.18,a),step(0,.16*length,-d)*step(-.62,.02,a)); }
    static void hang(ModelVertex& x, int head, int jaw, double w) {
        int from=-1, free=-1; for (int i=0;i<4;++i) { if (x.weights[i] && x.joints[i]==head) from=i; if (!x.weights[i]) free=i; } if (from<0) return; const int much=int(std::lround(x.weights[from]*std::clamp(w,0.,1.))); if (much<=0) return;
        if (much==x.weights[from]) { x.joints[from]=std::uint8_t(jaw); return; }
        if (free<0) { free=from ? 0 : 1; for (int i=0;i<4;++i) if (i!=from && x.weights[i]<x.weights[free]) free=i; x.weights[from]=std::uint8_t(std::min(255,x.weights[from]+x.weights[free])); }
        x.joints[free]=std::uint8_t(jaw); x.weights[free]=std::uint8_t(much); x.weights[from]=std::uint8_t(x.weights[from]-much); }
    static ModelVertex between(const ModelVertex& a, const ModelVertex& b, float t) {
        ModelVertex o=t<.5f ? a : b; o.pos=a.pos+(b.pos-a.pos)*t; o.nrm=aiverse::render::normalize(a.nrm+(b.nrm-a.nrm)*t); o.uv={a.uv.x+(b.uv.x-a.uv.x)*t,a.uv.y+(b.uv.y-a.uv.y)*t};
        o.tangent={a.tangent.x+(b.tangent.x-a.tangent.x)*t,a.tangent.y+(b.tangent.y-a.tangent.y)*t,a.tangent.z+(b.tangent.z-a.tangent.z)*t,a.tangent.w}; o.color=0; for (int c=0;c<32;c+=8) o.color|=std::uint32_t(std::lround(float(a.color>>c&255)*(1-t)+float(b.color>>c&255)*t))<<c;
        std::vector<std::pair<float,int>> all; const auto add=[&](const ModelVertex& v, float k) { for (int i=0;i<4;++i) if (const float w=float(v.weights[i])*k;w>0) { const auto q=std::find_if(all.begin(),all.end(),[&](const auto& e) { return e.second==v.joints[i]; }); if (q==all.end()) all.push_back({w,v.joints[i]}); else q->first+=w; } }; add(a,1-t); add(b,t);
        std::sort(all.begin(),all.end(),[](const auto& p, const auto& q) { return p.first>q.first; }); if (all.size()>4) all.resize(4); float sum=0; for (const auto& e:all) sum+=e.first; int left=255; for (int i=0;i<4;++i) { o.joints[i]=0; o.weights[i]=0; } for (std::size_t i=all.size();i-->0;) { const int w=i ? int(all[i].first/sum*255) : left; o.joints[i]=std::uint8_t(all[i].second); o.weights[i]=std::uint8_t(w); left-=w; } return o; }

    void part(std::vector<ModelVertex>& v, std::vector<std::uint32_t>& f, int head, int jaw, bool welded, bool hooked, std::vector<Seam>* seams, Bins& bins) const {
        const std::size_t n=v.size(); const double end=hooked ? 1.02 : 1e9;
        // What hangs together: the hide in one piece, teeth, tusks and every blade of hair by itself.
        std::vector<std::uint32_t> root(n); for (std::uint32_t i=0;i<n;++i) root[i]=i; const auto find=[&](std::uint32_t i) { while (root[i]!=i) i=root[i]=root[root[i]]; return i; };
        if (welded) { std::map<std::array<std::int32_t,3>,std::uint32_t> known; for (std::uint32_t i=0;i<n;++i) { if (share(v[i],head)<=0) continue; const auto q=[&](float x) { return std::int32_t(std::lround(x/length*2e4)); }; const auto [at_,fresh]=known.insert({{q(v[i].pos.x),q(v[i].pos.y),q(v[i].pos.z)},i}); if (!fresh) root[find(i)]=find(at_->second); } }
        for (std::size_t i=0;i+2<f.size();i+=3) { root[find(f[i+1])]=find(f[i]); root[find(f[i+2])]=find(f[i]); }
        struct Piece { std::uint32_t count=0; double high=-1e9, fore=0; bool head=false; }; std::vector<Piece> pieces(n); std::uint32_t most=0; for (std::uint32_t i=0;i<n;++i) { auto& p=pieces[find(i)]; ++p.count; if (share(v[i],head)>0) { p.head=true; if (const double d=over(v[i].pos);d>p.high) { p.high=d; p.fore=fore(v[i].pos); } } } for (std::uint32_t i=0;i<n;++i) if (find(i)==i && pieces[i].head) most=std::max(most,pieces[i].count);
        const auto whole=[&](std::uint32_t i) { return welded && pieces[find(i)].count*8>=most; };      // a large part of the hide: it is cut, not taken as one
        const auto under=[&](double a, double d) { return d<0 && a<end; }; const double loose=welded ? 0 : .12*length;      // a beard grows from the chin, though its roots reach over the lips
        std::vector<double> hangs(n,0); for (std::uint32_t i=0;i<n;++i) { if (whole(i)) { const double a=fore(v[i].pos), d=over(v[i].pos); hangs[i]=under(a,d) ? goes(a,d) : 0; if (seams && share(v[i],head)>.5f && a>-.1 && a<1.2) { auto& low=bins.low[std::size_t(Bins::of(a))]; auto& high=bins.high[std::size_t(Bins::of(a))]; low=std::max(low,-d); high=std::max(high,d); } }
            else if (const auto& p=pieces[find(i)];p.head && under(p.fore,p.high-loose)) hangs[i]=goes(p.fore,p.high-loose); }
        // Where an edge crosses the lips it gets a point for each of them.
        std::map<std::pair<std::uint32_t,std::uint32_t>,std::array<std::uint32_t,2>> cuts; std::vector<std::uint32_t> faces; faces.reserve(f.size()); const auto low=[&](std::uint32_t p) { return under(fore(v[p].pos),over(v[p].pos)) ? 1u : 0u; }; const auto cut=[&](std::uint32_t p, std::uint32_t q)->const std::array<std::uint32_t,2>* {
            const bool s=low(p); if (s==low(q) || share(v[p],head)+share(v[q],head)<=0) return nullptr; const auto in=s ? p : q, out=s ? q : p;
            // From under the lips it comes out over them or, where the upper jaw hooks down, before the lower one: whichever is first.
            const double a=over(v[in].pos), b=over(v[out].pos), c=fore(v[in].pos)-end, d=fore(v[out].pos)-end; double part=1; if (b>=0) part=std::min(part,a/(a-b)); if (d>=0) part=std::min(part,c/(c-d)); const float t=float(s ? part : 1-part); const float3 at_=v[p].pos+(v[q].pos-v[p].pos)*t; const double way=fore(at_); if (way<=0) return nullptr;
            const auto key=std::minmax(p,q); if (const auto i=cuts.find(key);i!=cuts.end()) return &i->second; const ModelVertex x=key.first==p ? between(v[p],v[q],t) : between(v[q],v[p],1-t); const auto i=std::uint32_t(v.size()); v.push_back(x); v.push_back(x); hangs.push_back(0); hangs.push_back(goes(way,std::min(0.,over(at_)))); return &(cuts[key]={i,i+1}); };
        for (std::size_t i=0;i+2<f.size();i+=3) { const std::uint32_t t[3]{f[i],f[i+1],f[i+2]}; if (!seams || !whole(t[0])) { faces.insert(faces.end(),t,t+3); continue; }
            const std::array<std::uint32_t,2>* e[3]; std::array<std::uint32_t,2> kept[3]; int many=0; for (int k=0;k<3;++k) { e[k]=cut(t[k],t[(k+1)%3]); if (e[k]) { kept[k]=*e[k]; ++many; } } if (!many) { faces.insert(faces.end(),t,t+3); continue; }
            const auto face=[&](std::uint32_t a, std::uint32_t b, std::uint32_t c) { faces.push_back(a); faces.push_back(b); faces.push_back(c); };
            if (many==1) { for (int k=0;k<3;++k) if (e[k]) { const auto p=t[k], q=t[(k+1)%3], r=t[(k+2)%3]; face(p,kept[k][low(p)],r); face(kept[k][low(q)],q,r); } continue; }
            // Two edges: the corner between them is alone on its side.
            for (int k=0;k<3;++k) if (e[k] && e[(k+2)%3]) { const auto p=t[k], q=t[(k+1)%3], r=t[(k+2)%3]; const auto s=low(p); const auto &x=kept[k], &y=kept[(k+2)%3]; face(p,x[s],y[s]); face(x[1-s],q,r); face(x[1-s],r,y[1-s]); seams->push_back({v[x[0]].pos,v[y[0]].pos}); break; } }
        f=std::move(faces); for (std::size_t i=0;i<v.size();++i) if (hangs[i]>0) hang(v[i],head,jaw,hangs[i]);
    }

    /// Palate, floor, tongue and teeth between the lips.
    void line(const std::vector<Seam>& seams, Bins& b, int head, int jaw, bool bites, const std::vector<ModelVertex>& hide, const std::vector<std::uint32_t>& faces, const std::vector<aiverse::render::Primitive>& parts, std::vector<ModelVertex>& v, std::vector<std::uint32_t>& f) const {
        double end=0; for (const auto& s:seams) for (const float3 p:{s.a,s.b}) { const double a=fore(p); end=std::max(end,a); auto& h=b.half[std::size_t(Bins::of(a))]; h=std::max(h,std::fabs(double(p.x))); } if (end<.2) return; for (auto* q:{&b.low,&b.high,&b.half}) Bins::smooth(*q);
        const auto place=[&](double x, double a, double d) { return float3{float(x),float(at[0]+along[0]*a*length+up[0]*d),float(at[1]+along[1]*a*length+up[1]*d)}; }; const auto taper=[&](double a) { return step(0,.22,a)*step(end,end-.16,a); };
        const auto room=[&](double a, bool lower) { const double h=Bins::look(b.half,a); return taper(a)*(lower ? std::min(.58*Bins::look(b.low,a),.62*h) : std::min(.42*Bins::look(b.high,a),.75*h)); };
        // Nothing of the inside may look out through a cheek: how wide the head is at a place of the middle plane, on the side of x.
        struct Side { float3 a, b, c; }; std::vector<Side> sides; for (const auto& p:parts) for (std::uint32_t i=p.firstIndex;i+2<p.firstIndex+p.indexCount;i+=3) { const Side t{hide[faces[i]].pos,hide[faces[i+1]].pos,hide[faces[i+2]].pos}; const double a=std::max({fore(t.a),fore(t.b),fore(t.c)}), b=std::min({fore(t.a),fore(t.b),fore(t.c)}), h=std::min({std::fabs(over(t.a)),std::fabs(over(t.b)),std::fabs(over(t.c))}); if (a>-.1 && b<1.3 && h<length && share(hide[faces[i]],head)+share(hide[faces[i]],jaw)>.3f) sides.push_back(t); }
        const auto wide=[&](float3 p) { double best=1e9; for (const auto& t:sides) { const float y0=t.a.y-p.y, z0=t.a.z-p.z, y1=t.b.y-p.y, z1=t.b.z-p.z, y2=t.c.y-p.y, z2=t.c.z-p.z; const float u=y1*z2-z1*y2, w=y2*z0-z2*y0, k=y0*z1-z0*y1, sum=u+w+k; if (sum==0 || !((u>=0 && w>=0 && k>=0) || (u<=0 && w<=0 && k<=0))) continue; const double x=(t.a.x*u+t.b.x*w+t.c.x*k)/sum; if (x*(p.x<0 ? -1 : 1)>-1e-6) best=std::min(best,std::fabs(x)); } return best>1e8 ? 0 : best; };
        const auto within=[&](double x, double a, double d) { for (int i=0;i<7;++i) { const double w=wide(place(x==0 ? 1e-6 : x,a,d)); if (w>std::fabs(x)*1.12+.01*length) return place(x,a,d); if (i>2 && w>0) x*=.75; d*=.68; } return place(x*.3,a,0); };
        const auto add=[&](float3 p, float3 n, float3 c, double w) { ModelVertex x; x.pos=p; x.nrm=n; x.uv={0,0}; const auto byte=[](float q) { return std::uint32_t(std::clamp(q,0.f,1.f)*255+.5f); }; x.color=0xff000000u|byte(c.z)<<16|byte(c.y)<<8|byte(c.x); x.joints[0]=std::uint8_t(head); x.weights[0]=255; hang(x,head,jaw,w); v.push_back(x); return std::uint32_t(v.size()-1); };
        const auto quad=[&](std::uint32_t p, std::uint32_t q, std::uint32_t r, std::uint32_t s) { for (auto i:{p,q,r,p,r,s}) f.push_back(i); };
        static constexpr float3 kLip{.30f,.105f,.090f}, kGum{.26f,.070f,.062f}, kDeep{.085f,.018f,.016f}, kTongue{.40f,.125f,.115f}, kTooth{.72f,.66f,.50f}, kRoot{.46f,.36f,.22f};
        for (const auto& s:seams) for (const bool lower:{false,true}) { std::uint32_t row[2][3]; const float3 ends[2]{s.a,s.b}; for (int e=0;e<2;++e) { const float3 p=ends[e]; const double a=fore(p), d=std::min(0.,over(p)), h=room(a,lower)*(lower ? -1 : 1), w=lower ? goes(a,d) : 0; const float3 n{0,float(up[0])*(lower ? 1.f : -1.f),float(up[1])*(lower ? 1.f : -1.f)}, side{p.x>0 ? -.6f : .6f,n.y*.8f,n.z*.8f}; const float dark=float(step(.75,.15,a)); const auto shade=[&](float3 c) { return c+(kDeep-c)*(dark*.85f); };
                row[e][0]=add(p,side,shade(kLip),w); float3 in=place(p.x*.5,a,d*.5); if (d>=-.01*length) for (float s:{.78f,.62f,.46f,.30f}) { in=within(p.x*s,a,h*.72); bool shut=true; for (float t:{.25f,.5f,.75f}) { const float3 q=p+(in-p)*t; shut=shut && (std::fabs(over(q))<.004*length || wide(q)>std::fabs(q.x)*1.03); } if (shut) break; }
                row[e][1]=add(in,side,shade(kGum),w); row[e][2]=add(within(0,a,h),n,shade(kGum*.8f),w); }
            quad(row[0][0],row[1][0],row[1][1],row[0][1]); quad(row[0][1],row[1][1],row[1][2],row[0][2]); }
        // The tongue lies on the floor.
        { constexpr int along_=9, across=6; std::uint32_t g[along_][across+1]; for (int i=0;i<along_;++i) { const double t=double(i)/(along_-1), a=.06+(end*.86-.06)*t, half=Bins::look(b.half,a)*.62*std::sqrt(std::max(0.,1-std::pow(std::max(0.,(t-.6)/.4),2)))+1e-5, deep=room(a,true); for (int k=0;k<=across;++k) { const double u=2.*k/across-1, d=-deep*(.92-.62*std::sqrt(std::max(0.,1-u*u))*(1-.25*std::exp(-u*u*30))); g[i][k]=add(within(half*u,a,d),{float(u*.6),float(up[0]*.8),float(up[1]*.8)},kTongue+(kDeep-kTongue)*float(step(.6,.0,t)*.9),goes(a,0)); } } for (int i=0;i+1<along_;++i) for (int k=0;k<across;++k) quad(g[i][k],g[i+1][k],g[i+1][k+1],g[i][k+1]); }
        if (!bites) return;
        const auto tooth=[&](double x, double a, double tall, double thick, bool lower) { const double w=lower ? goes(a,0) : 0, s=lower ? 1 : -1; constexpr int sides=6; const auto tipAt=add(place(x*.94,a-.012,s*tall),{0,float(up[0]*s),float(up[1]*s)},kTooth,w); std::uint32_t ring[sides]; for (int i=0;i<sides;++i) { const double q=2*3.14159265358979*i/sides; ring[i]=add(place(x+std::cos(q)*thick*.8,a+std::sin(q)*thick/length,-s*tall*.22),{float(std::cos(q)),float(along[0]*std::sin(q)),float(along[1]*std::sin(q))},kRoot,w); } for (int i=0;i<sides;++i) for (auto k:{ring[i],ring[(i+1)%sides],tipAt}) f.push_back(k); };
        for (const bool lower:{false,true}) for (int side:{-1,1}) { const double shift=lower ? .035 : 0; for (int i=0;i<7;++i) { const double a=end*(.34+.075*i)+shift; tooth(side*Bins::look(b.half,a)*(lower ? .74 : .84),a,length*(.055+.012*(i%2)),length*.026,lower); }
            const double a=end*(lower ? .925 : .885); tooth(side*Bins::look(b.half,a)*(lower ? .66 : .76),a,length*(lower ? .14 : .19),length*.034,lower); for (int i=0;i<2;++i) tooth(side*Bins::look(b.half,end*.95)*(.12+.24*i),end*(.955-.012*i),length*.045,length*.020,lower); }
    }
};

} // namespace genesis::world
