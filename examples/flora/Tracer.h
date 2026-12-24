#pragma once
// A small path tracer to look at plants of src/Flora.h without a video card: sun, sky, one bounce, light through leaves. For stills of the
// workshop only; the scene draws them with examples/world/Forest.h.
#include "../../src/Flora.h"
#include <atomic>
#include <thread>

namespace genesis::florist {
using namespace aiverse::genesis::flora;
struct F3 { float x=0, y=0, z=0; };
inline F3 operator+(F3 a, F3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; } inline F3 operator-(F3 a, F3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline F3 operator*(F3 a, float k) { return {a.x*k,a.y*k,a.z*k}; } inline F3 operator*(F3 a, F3 b) { return {a.x*b.x,a.y*b.y,a.z*b.z}; }
inline float dot(F3 a, F3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; } inline F3 cross(F3 a, F3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline F3 unit(F3 a) { const float l=std::sqrt(dot(a,a)); return l>1e-12f ? a*(1/l) : F3{0,1,0}; } inline F3 f3(V v) { return {float(v.x),float(v.y),float(v.z)}; }

/// One mesh with its pictures, stood somewhere.
struct Body { std::vector<F3> p, n, t; std::vector<float> uv, open; std::vector<std::uint32_t> index; const Skin* skin=nullptr; bool leaf=false; double glow=0; };
struct Scene {
    struct Tri { F3 a, e1, e2; std::uint32_t body, i; }; struct Box { F3 lo{1e30f,1e30f,1e30f}, hi{-1e30f,-1e30f,-1e30f}; void add(F3 q) { lo={std::min(lo.x,q.x),std::min(lo.y,q.y),std::min(lo.z,q.z)}; hi={std::max(hi.x,q.x),std::max(hi.y,q.y),std::max(hi.z,q.z)}; } };
    struct Node { Box box; std::uint32_t first=0, count=0, right=0; };
    std::vector<Body> bodies; std::vector<Tri> tris; std::vector<Node> nodes; F3 sun=unit(F3{.55f,.75f,.45f}), soil{.17f,.13f,.09f}; float sunny=3.1f, sky=1, gain=1, haze=0; int bounces=2; float near=0, key=.155f; F3 vault{}; F3 mist{.42f,.52f,.50f}, deep{.05f,.06f,.04f}; bool ground=true, night=false, litter=false;        // gain: of the film, 0: as the picture asks for, its middle tone at `key`; near: above 0, how far the last ray looks: what stands farther off gives the even light under a roof of leaves (deep, vault: from above); deep: the light left among leaves after the last bounce; haze: metres to half white, 0: clear air; litter: fallen leaves on the ground

    void add(const Mesh& m, const Skin& s, bool leaf, V at={}, double turn=0, double size=1, double glow=0) {
        if (m.index.empty()) return; Body b; b.skin=&s; b.leaf=leaf; b.glow=glow; b.index=m.index; const double c=std::cos(turn), k=std::sin(turn); const auto spin=[&](V v) { return V{v.x*c+v.z*k,v.y,v.z*c-v.x*k}; };
        for (const auto& v:m.vertices) { b.p.push_back(f3(at+spin(v.p*size))); b.n.push_back(f3(spin(v.n))); b.t.push_back(f3(spin(v.top))); b.uv.push_back(float(v.u)); b.uv.push_back(float(v.v)); b.open.push_back(float(v.open)); } bodies.push_back(std::move(b));
    }
    void add(const Variant& v, const Model& m, int level, V at={}, double turn=0, double size=1) { add(v.level[level].rind,m.rind,false,at,turn,size,m.genome.rind.glow); add(v.level[level].leaf,m.leaves,true,at,turn,size,std::max(m.genome.leaf.glow,m.genome.flesh.glow)); }
    void build() {
        tris.clear(); nodes.clear(); for (std::size_t b=0;b<bodies.size();++b) for (std::size_t i=0;i+2<bodies[b].index.size();i+=3) { const auto& q=bodies[b]; const F3 a=q.p[q.index[i]]; tris.push_back({a,q.p[q.index[i+1]]-a,q.p[q.index[i+2]]-a,std::uint32_t(b),std::uint32_t(i)}); }
        nodes.reserve(tris.size()*2+1); if (!tris.empty()) split(0,std::uint32_t(tris.size()));
    }
    std::uint32_t split(std::uint32_t from, std::uint32_t to) {
        const std::uint32_t me=std::uint32_t(nodes.size()); nodes.emplace_back(); Box box, mid; for (auto i=from;i<to;++i) { const auto& t=tris[i]; box.add(t.a); box.add(t.a+t.e1); box.add(t.a+t.e2); mid.add(t.a+(t.e1+t.e2)*(1/3.f)); } nodes[me].box=box;
        const F3 d=mid.hi-mid.lo; if (to-from<=4 || std::max({d.x,d.y,d.z})<1e-7f) { nodes[me].first=from; nodes[me].count=to-from; return me; }
        const int ax=d.x>d.y && d.x>d.z ? 0 : d.y>d.z ? 1 : 2; const auto c=[ax](const Tri& t) { const F3 q=t.a*3+t.e1+t.e2; return ax==0 ? q.x : ax==1 ? q.y : q.z; }; auto half=(from+to)/2;
        // Cut where the two boxes are least likely to be met by a ray (surface times number), of sixteen places.
        { constexpr int B=16; const float lo=3*(ax==0 ? mid.lo.x : ax==1 ? mid.lo.y : mid.lo.z), wide=3*(ax==0 ? d.x : ax==1 ? d.y : d.z); struct Bin { Box box; std::uint32_t n=0; } bin[B]; const auto of=[&](const Tri& t) { return std::clamp(int((c(t)-lo)/wide*B),0,B-1); }; for (auto i=from;i<to;++i) { const auto& t=tris[i]; auto& b=bin[of(t)]; b.box.add(t.a); b.box.add(t.a+t.e1); b.box.add(t.a+t.e2); ++b.n; }
            const auto face=[](const Box& b) { const F3 e=b.hi-b.lo; return e.x<0 ? 0.f : e.x*e.y+e.y*e.z+e.z*e.x; }; float right_[B]{}; Box b; std::uint32_t n=0; for (int k=B-1;k>0;--k) { if (bin[k].n) { b.add(bin[k].box.lo); b.add(bin[k].box.hi); } n+=bin[k].n; right_[k]=n ? face(b)*float(n) : 1e30f; } b={}; n=0; float best=1e30f; int at=-1; for (int k=0;k<B-1;++k) { if (bin[k].n) { b.add(bin[k].box.lo); b.add(bin[k].box.hi); } n+=bin[k].n; if (n && face(b)*float(n)+right_[k+1]<best) { best=face(b)*float(n)+right_[k+1]; at=k; } }
            const auto m=at<0 ? from : std::uint32_t(std::partition(tris.begin()+from,tris.begin()+to,[&](const Tri& t) { return of(t)<=at; })-tris.begin()); if (m>from && m<to) half=m; else std::nth_element(tris.begin()+from,tris.begin()+half,tris.begin()+to,[&](const Tri& p, const Tri& q) { return c(p)<c(q); }); }
        split(from,half); const auto r=split(half,to); nodes[me].right=r; return me;
    }
    struct Hit { float t=1e30f, u=0, v=0; const Tri* tri=nullptr; };
    static void texel(const Image& im, float u, float v, bool repeat, float out[4]) {
        const auto wrap=[&](int a, int n) { return repeat ? (a%n+n)%n : std::clamp(a,0,n-1); }; const float x=u*float(im.w)-.5f, y=v*float(im.h)-.5f, fx=std::floor(x), fy=std::floor(y); const int i=int(fx), j=int(fy); const float a=x-fx, b=y-fy;
        const std::uint8_t* q[4]={im.at(wrap(i,im.w),wrap(j,im.h)),im.at(wrap(i+1,im.w),wrap(j,im.h)),im.at(wrap(i,im.w),wrap(j+1,im.h)),im.at(wrap(i+1,im.w),wrap(j+1,im.h))}; for (int k=0;k<4;++k) out[k]=((float(q[0][k])*(1-a)+float(q[1][k])*a)*(1-b)+(float(q[2][k])*(1-a)+float(q[3][k])*a)*b)/255;
    }
    void uv(const Hit& h, float& u, float& v) const { const auto& b=bodies[h.tri->body]; const std::uint32_t* k=&b.index[h.tri->i]; const float w=1-h.u-h.v; u=b.uv[k[0]*2]*w+b.uv[k[1]*2]*h.u+b.uv[k[2]*2]*h.v; v=b.uv[k[0]*2+1]*w+b.uv[k[1]*2+1]*h.u+b.uv[k[2]*2+1]*h.v; }
    bool there(const Hit& h) const { const auto& b=bodies[h.tri->body]; if (!b.leaf) return true; float u, v; uv(h,u,v); const Image& im=b.skin->colour; if (im.w>=512) return im.at(std::clamp(int(u*float(im.w)),0,im.w-1),std::clamp(int(v*float(im.h)),0,im.h-1))[3]>127; float c[4]; texel(im,u,v,false,c); return c[3]>.5f; }
    bool cast(F3 o, F3 d, Hit& h, bool any=false) const {
        if (nodes.empty()) return false; const F3 inv{1/(std::fabs(d.x)<1e-9f ? 1e-9f : d.x),1/(std::fabs(d.y)<1e-9f ? 1e-9f : d.y),1/(std::fabs(d.z)<1e-9f ? 1e-9f : d.z)}; std::uint32_t stack[128]; int n=0; stack[n++]=0; bool got=false;
        while (n) { const auto me=stack[--n]; const Node& q=nodes[me]; const F3 a=(q.box.lo-o)*inv, b=(q.box.hi-o)*inv; const float lo=std::max({std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z),0.f}), hi=std::min({std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z),h.t}); if (lo>hi) continue;
            if (!q.count) { const auto far=[&](const Node& e) { const F3 m=e.box.lo+e.box.hi; return m.x*d.x+m.y*d.y+m.z*d.z; }; const bool turn=far(nodes[me+1])>far(nodes[q.right]); stack[n++]=turn ? me+1 : q.right; stack[n++]=turn ? q.right : me+1; continue; }
            for (auto i=q.first;i<q.first+q.count;++i) { const Tri& t=tris[i]; const F3 p=cross(d,t.e2); const float det=dot(t.e1,p); if (std::fabs(det)<1e-14f) continue; const F3 s=o-t.a; const float u=dot(s,p)/det; if (u<0 || u>1) continue; const F3 r=cross(s,t.e1); const float v=dot(d,r)/det; if (v<0 || u+v>1) continue; const float w=dot(t.e2,r)/det; if (w<1e-4f || w>=h.t) continue; const Hit c{w,u,v,&t}; if (!there(c)) continue; h=c; got=true; if (any) return true; } }
        return got;
    }
    F3 heaven(F3 d) const { if (night) return F3{.006f,.010f,.022f}*sky; const float y=std::max(d.y,0.f), g=std::pow(1-y,4.f); return (F3{.22f,.42f,.85f}*(1-g)+F3{.72f,.82f,.95f}*g)*(.85f*sky); }
    /// Dead leaves on the ground: each a small oval that lies its own way, the uppermost seen.
    static void fallen(F3 p, F3& c, F3& n) { for (int layer=0;layer<3;++layer) { const float s=layer==0 ? 7.f : layer==1 ? 10.f : 14.f, x=p.x*s+float(layer)*17.3f, z=p.z*s; const int i=int(std::floor(x)), j=int(std::floor(z)); for (int a=-1;a<2;++a) for (int b=-1;b<2;++b) { const auto h=detail::hash(i+a,j+b,std::uint32_t(40+layer)); const float q=detail::part(h); if (q>.8f) continue; const float ox=x-float(i+a)-detail::part(h*3u), oz=z-float(j+b)-detail::part(h*7u), t=6.2832f*detail::part(h*11u), u=ox*std::cos(t)+oz*std::sin(t), v=oz*std::cos(t)-ox*std::sin(t), wide=.24f*(1-u*u*2.2f); if (std::fabs(u)>.66f || std::fabs(v)>wide) continue;
                const float k=.55f+.9f*detail::part(h*13u); c=(q<.12f ? F3{.13f,.085f,.03f} : q<.5f ? F3{.095f,.06f,.034f} : F3{.06f,.044f,.03f})*(k*(1-.25f*std::fabs(v)/std::max(wide,.01f))); if (std::fabs(v)<.02f) c=c*1.35f; n=unit(F3{(detail::part(h*17u)-.5f)*.7f+v*std::sin(t),1,(detail::part(h*19u)-.5f)*.7f-v*std::cos(t)}); return; } } }
    /// What comes along a ray. rng: xorshift state of the pixel.
    F3 light(F3 o, F3 d, std::uint32_t& rng, int depth=0) const {
        const auto luck=[&] { rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return float(rng>>8)/16777216.f; }; Hit h; const bool hit=cast(o,d,h); const float floor=ground && d.y<-1e-5f ? -o.y/d.y : 1e30f;
        if (!hit && floor>400) return heaven(d); F3 p, n, face, c, own{}; float through=0, rough=.9f, hollow=1;
        if (floor<h.t) { p=o+d*floor; n=face={0,1,0}; const float w=1+.22f*detail::noise(p.x*1.7f,p.z*1.7f,5)+.18f*detail::noise(p.x*9,p.z*9,6)+.15f*detail::noise(p.x*60,p.z*60,7); c=soil*w; if (litter) fallen(p,c,n); }
        else { const auto& b=bodies[h.tri->body]; const std::uint32_t* k=&b.index[h.tri->i]; const float w=1-h.u-h.v; p=o+d*h.t; const auto at=[&](const std::vector<F3>& a) { return a[k[0]]*w+a[k[1]]*h.u+a[k[2]]*h.v; }; face=unit(cross(h.tri->e1,h.tri->e2)); n=unit(at(b.n)); float u, v, q[4], r[4]; uv(h,u,v); texel(b.skin->colour,u,v,!b.leaf,q); texel(b.skin->relief,u,v,!b.leaf,r);
            const auto lin=[](float s) { return s<=.04045f ? s/12.92f : std::pow((s+.055f)/1.055f,2.4f); }; c={lin(q[0]),lin(q[1]),lin(q[2])}; const F3 top=unit(at(b.t)-n*dot(at(b.t),n)), side=cross(top,n); const float nx=r[0]*2-1, ny=r[1]*2-1; n=unit(side*nx+top*ny+n*std::sqrt(std::max(.05f,1-nx*nx-ny*ny))); if (b.leaf) through=r[2]; rough=r[3]; hollow=.35f+.65f*(b.open[k[0]]*w+b.open[k[1]]*h.u+b.open[k[2]]*h.v); if (b.glow>0) own=c*float(b.glow*1.2)*smoothstep(.10f,.5f,std::max({c.x,c.y,c.z}));
            if (dot(face,d)>0) face=face*-1; if (dot(n,d)>0) n=b.leaf ? n*-1 : unit(n-d*(1.02f*dot(n,d))); }
        F3 out=own; const F3 beam{1,.95f,.86f}; const float s=dot(n,sun); const F3 off=p+face*2e-3f;
        if (!night) { const F3 j=unit(sun+F3{luck()-.5f,luck()-.5f,luck()-.5f}*.012f); Hit q; const bool front=dot(face,sun)>0; if (s>0 && front) { if (!cast(off,j,q,true)) { const F3 half_=unit(sun-d); const float g=2/(rough*rough*rough*rough+1e-3f)-2, fr=.04f+.6f*std::pow(1-std::max(0.f,-dot(half_,d)),5.f), sp=fr*(g+8)/25*std::pow(std::max(0.f,dot(n,half_)),std::max(g,1.f)); out=out+(c*(1-through*.5f)+F3{1,1,1}*std::min(sp,4.f))*beam*(s*sunny); } }
            else if (through>0 && !front) { if (!cast(p-face*2e-3f,j,q,true)) out=out+c*F3{1.25f,1.3f,.55f}*beam*(through*sunny*std::fabs(s)); } }
        // Sky and one bounce, by a cosine round the normal.
        const float a=6.2831853f*luck(), z=luck(), r=std::sqrt(z); const F3 x=unit(std::fabs(n.y)<.9f ? cross(F3{0,1,0},n) : cross(F3{1,0,0},n)), y=cross(n,x); F3 e=unit(x*(r*std::cos(a))+y*(r*std::sin(a))+n*std::sqrt(1-z)); const bool past=through>0 && luck()<through*.45f; if (past) e=e*-1; const F3 from=past ? p-face*2e-3f : off;
        if (depth<bounces) out=out+c*light(from,e,rng,depth+1); else { Hit q; if (near>0) q.t=near; if (!cast(from,e,q,true)) out=out+c*(near>0 ? deep*(1.6f+1.8f*std::max(e.y,0.f))+vault*std::max(e.y,0.f) : heaven(e)); else out=out+c*deep*hollow; }
        return out;
    }
    static float smoothstep(float a, float b, float x) { x=std::clamp((x-a)/(b-a),0.f,1.f); return x*x*(3-2*x); }
    /// RGB bytes of a picture from `eye` to `to`; lens: degrees of its height.
    std::vector<std::uint8_t> shoot(int w, int h, V eye, V to, double lens, int rays, int threads=0) const {
        std::vector<std::uint8_t> out(std::size_t(w*h*3)); std::vector<F3> seen(std::size_t(w*h)); const F3 o=f3(eye), z=florist::unit(f3(to-eye)), x=florist::unit(cross(z,F3{0,1,0})), y=cross(x,z); const float k=float(std::tan(lens*kPi/360)); std::atomic<int> row{0};
        const auto run=[&] { for (int j;(j=row++)<h;) for (int i=0;i<w;++i) { std::uint32_t rng=detail::hash(i,j,77)|1; F3 s; for (int r=0;r<rays;++r) { const float a=(float(i)+detail::part(detail::hash(i+r*w,j,1)))/float(w)*2-1, b=1-(float(j)+detail::part(detail::hash(i,j+r*h,2)))/float(h)*2; const F3 way=florist::unit(z+x*(a*k*float(w)/float(h))+y*(b*k)); F3 q=light(o,way,rng); if (haze>0) { Hit t; cast(o,way,t); const float end=std::min(t.t,way.y<-1e-5f ? -o.y/way.y : 1e30f), clear=end>1e29f ? 0.f : std::exp(-.69f*end/haze); q=q*clear+mist*(1-clear); } s=s+F3{std::min(q.x,6.f),std::min(q.y,6.f),std::min(q.z,6.f)}; } s=s*(1.f/float(rays));
seen[std::size_t(j*w+i)]=s; } };
        std::vector<std::thread> all; const int n=threads>0 ? threads : std::max(1,int(std::thread::hardware_concurrency())/2); for (int i=0;i<n;++i) all.emplace_back(run); for (auto& t:all) t.join();
        float g=gain; if (g<=0) { double sum=0; for (const F3& c:seen) sum+=std::log(.004+.25*c.x+.65*c.y+.1*c.z); g=float(std::clamp(key/std::exp(sum/double(seen.size())),.6,14.)); }
        const auto film=[&](float c) { c*=night ? 2.2f : .72f*g; c=(c*(2.51f*c+.03f))/(c*(2.43f*c+.59f)+.14f); return detail::srgb(c); }; for (std::size_t i=0;i<seen.size();++i) { out[i*3]=film(seen[i].x); out[i*3+1]=film(seen[i].y); out[i*3+2]=film(seen[i].z); } return out;
    }
};
} // namespace genesis::florist
