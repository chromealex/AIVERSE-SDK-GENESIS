#pragma once
// The ground of a small body: an asteroid, a moon that is not round, a comet. The large shape is the measured mesh of
// examples/solar/<body>/shape.bin, the rest down to centimetres is craters and roughness on the lattices of Noise.h.
// No renderer, no JSON, no files.
//
// The surface contract counts heights along a line from the body's middle. Where such a line meets the ground more than once (the neck
// of 67P) one height cannot tell it: those bodies carry in shape.bin a place on the unit ball for every point (tools/solar/fold.py), and
// their ground is a skin laid out on that ball, see Surface::folded(). Of the others the outermost ground is kept. The mesh itself has flat triangles of metres to kilometres; between
// its points the ground here is the blend of their tangent planes, smooth everywhere and without seams.
#include "Craters.h"
#include <algorithm>
#include <limits>
#include <span>
#include <vector>

namespace genesis::planet {

struct RockLook {
    double radiusM=1000;                             // of the ball of the same volume
    double craters=.5;                               // 0 a heap of rubble that keeps none, 1 covered with them
    double grit=.5;                                  // how rough the ground is
    double start=.06;                                // the widest relief the mesh does not have, in radii
    double spots=.10;                                // how patchy the brightness is
    std::uint32_t seed=0;
    float color[3]{.2f,.19f,.18f};                   // linear, where there is no picture
};
// Equirectangular like every map here, sRGB, three bytes a pixel; may be empty.
struct RockSkin { int width=0, height=0; std::vector<std::uint8_t> rgb; Tones tones{}; };      // tones: instead of rgb

class Rock final : public Surface, private Craters {
public:
    /// shape.bin: counts of points and triangles, points in 16 bits from -1 to 1, a byte of open sky each, triangles; of a folded body
    /// the places of the points on the ball, as the points themselves.
    Rock(const RockLook& look,std::span<const std::uint8_t> shape,RockSkin skin) : look(look), skin(std::move(skin)) {
        R=look.radiusM; airless=true; terraced=1e9;
        load(shape);
    }
    bool whole() const { return !knots.empty() || !patches.empty(); }
    bool folded() const override { return !patches.empty(); }
    double radius() const override { return R; }
    double sea() const override { return -std::numeric_limits<double>::infinity(); }

    /// The measured shape alone: metres from the middle; its upright if asked.
    double shape(Vec d,Vec* upright=nullptr) const {
        double a=0, b=0;
        const int face=faceOf(d,a,b);
        const auto cell=[&](double x) { return std::clamp(int((x+1)*.5*side),0,side-1); };
        const auto at=std::size_t((face*side+cell(b))*side+cell(a));
        double sum=0, r=0;
        Vec n;
        for (auto i=first[at];i<first[at+1];++i) {
            const Knot& k=knots[list[i]];
            const Vec o=d-k.d;
            const double q=1-dot(o,o)*k.near;
            if (q<=0) continue;
            const double w=q*q*q, x=k.plane/std::max(dot(d,k.n),.05)-k.r;
            sum+=w; r+=w*(k.r+x/std::sqrt(1+x*x*k.bend)); n=n+k.n*w;       // a plane seen edge-on does not run away
        }
        if (sum<=0) { if (upright) *upright=d; return R; }
        if (upright) *upright=normalize(n);
        return r/sum;
    }
    /// The point of a folded body's shape at a place of the ball, metres from the middle, and the upright there.
    Vec skinAt(Vec q,Vec& upright) const {
        double a=0, b=0;
        const int face=faceOf(q,a,b);
        const auto cell=[&](double x) { return std::clamp(int((x+1)*.5*side),0,side-1); };
        const auto at=std::size_t((face*side+cell(b))*side+cell(a));
        double sum=0;
        Vec p, n;
        for (auto i=first[at];i<first[at+1];++i) {
            const Patch& k=patches[list[i]];
            const Vec o=q-k.d;
            const double e=1-dot(o,o)*k.near;
            if (e<=0) continue;
            const double w=e*e*e;
            sum+=w; p=p+(k.p+Vec{k.j[0]*o.x+k.j[1]*o.y+k.j[2]*o.z,k.j[3]*o.x+k.j[4]*o.y+k.j[5]*o.z,k.j[6]*o.x+k.j[7]*o.y+k.j[8]*o.z})*w;
            n=n+Vec{k.n[0],k.n[1],k.n[2]}*w;
        }
        if (sum<=0) { upright=q; return q*R; }
        upright=normalize(n);
        return p*(1/sum);
    }
    void spots(const std::array<Vec,8>& places,double step,std::array<Vec,8>& points,std::array<Vec,8>& ups) const override {
        Relief<Exact> o;
        climb(o,places,Origins{},Vec{},step);
        for (int l=0;l<kLanes;++l) { const auto i=std::size_t(l); points[i]=o.foot[i]+o.normal[i]*double(o.up[l]); ups[i]=o.normal[i]; }
    }
    void lay(const Tile& tile,int n,Vec* points,Vec* ups,Cover* cover) const override { bake(tile,n,nullptr,points,ups,cover); }
    double height(Vec direction,double step) const override {
        const Vec d=normalize(direction);
        if (folded()) return outermost(d,step)-R;
        std::array<Vec,kLanes> all;
        all.fill(d);
        Relief<Exact> o;
        climb(o,all,Origins{},Vec{},step);
        return o.base[0]+double(o.up[0])-R;
    }
    void heights(const std::array<Vec,8>& d,double step,std::array<double,8>& h) const override {
        static_assert(kLanes==8);
        if (folded()) { for (std::size_t l=0;l<8;++l) h[l]=height(d[l],step); return; }
        Relief<Exact> o;
        climb(o,d,Origins{},Vec{},step);
        for (int l=0;l<kLanes;++l) h[std::size_t(l)]=o.base[std::size_t(l)]+double(o.up[l])-R;
    }
    void fill(const Tile& tile,int n,double* height,Cover* cover) const override {
        if (!folded()) { bake(tile,n,height,nullptr,nullptr,cover); return; }
        const auto many=std::size_t((n+3)*(n+3));
        std::vector<Vec> points(many), ups(many);
        bake(tile,n,nullptr,points.data(),ups.data(),cover);
        for (std::size_t k=0;k<many;++k) height[k]=length(points[k])-R;
    }

private:
    /// Heights, or the points and uprights of a folded body.
    void bake(const Tile& tile,int n,double* height,Vec* points,Vec* ups,Cover* cover) const {
        const double step=tile.side(R)/n;
        const int row=n+3;
        Vec middle, up;
        if (folded()) middle=skinAt(tile.at(.5,.5),up); else middle=tile.at(.5,.5)*shape(tile.at(.5,.5));
        const Origins from=origins(middle);
        std::vector<Shade> shades(cover ? std::size_t(row*row) : 0);
        std::array<Vec,kLanes> d;
        std::array<int,kLanes> to;
        const auto take=[&]<class F>(F,const Origins& o,Vec m,int count) {
            if (!count) return;
            for (int l=count;l<kLanes;++l) { d[std::size_t(l)]=d[0]; to[std::size_t(l)]=to[0]; }
            Relief<F> s;
            climb(s,d,o,m,step);
            for (int l=0;l<count;++l) {
                const auto k=std::size_t(to[std::size_t(l)]);
                const auto i=std::size_t(l);
                if (points) { points[k]=s.foot[i]+s.normal[i]*double(s.up[l]); ups[k]=s.normal[i]; } else height[k]=s.base[i]+double(s.up[l])-R;
                if (cover) shades[k]={points ? normalize(points[k]) : d[i],s.normal[std::size_t(l)],float(s.tone[l]),float(s.rough[l])};
            }
        };
        // Neighbours meet: the rim of a tile is worked out from the body's middle, the inside in floats from the tile's.
        int rim=0, in=0;
        std::array<Vec,kLanes> inside;
        std::array<int,kLanes> insideTo;
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) {
            const Vec at=tile.at(double(i)/n,double(j)/n);
            const int k=(j+1)*row+i+1;
            if (i<=0 || j<=0 || i>=n || j>=n) {
                d[std::size_t(rim)]=at; to[std::size_t(rim++)]=k;
                if (rim==kLanes) { take(Exact{},Origins{},Vec{},rim); rim=0; }
            } else {
                inside[std::size_t(in)]=at; insideTo[std::size_t(in++)]=k;
                if (in==kLanes) { std::swap(d,inside); std::swap(to,insideTo); take(Real{},from,middle,in); std::swap(d,inside); std::swap(to,insideTo); in=0; }
            }
        }
        take(Exact{},Origins{},Vec{},rim);
        d=inside; to=insideTo;
        take(Real{},from,middle,in);
        if (cover) paint(n,height,points,shades,cover);
    }
    struct Knot { Vec d, n; double r=0, plane=0, near=0, bend=0; };      // near: one over the square of its reach
    struct Patch { Vec d, p; double near=0; float n[3]{}, j[9]{}; };      // place on the ball, point; how the point moves with the place
    struct Origin { std::array<std::uint32_t,3> c{}; std::array<double,3> f{}; };
    using Origins=std::array<Origin,sizes>;
    struct Shade { Vec d, n; float tone=0, rough=0; };
    template<class F> struct Relief { std::array<double,kLanes> base; std::array<Vec,kLanes> foot, normal; F up, tone, rough; };

    RockLook look;
    RockSkin skin;
    double R=1000;
    int side=1;
    std::vector<Knot> knots;
    std::vector<Patch> patches;                      // instead of the knots, of a folded body
    std::vector<std::uint32_t> first, list;          // which points reach a cell of the cube
    static constexpr int kNet=64;
    mutable std::vector<Vec> net;                    // of a folded body: its skin at points of a coarse lattice, made when first asked for

    bool load(std::span<const std::uint8_t> b) {
        const auto u16=[&](std::size_t at) { return unsigned(b[at])|unsigned(b[at+1])<<8; };
        const auto u32=[&](std::size_t at) { return u16(at)|u16(at+2)<<16; };
        if (b.size()<8) return false;
        const std::size_t n=u32(0), t=u32(4), at=8+n*7+(n&1);
        if (n<4 || n>65536 || t>200000 || b.size()<at+t*6) return false;
        std::vector<Vec> p(n), up(n);
        std::vector<std::array<std::size_t,3>> faces(t);
        for (std::size_t i=0;i<n;++i) p[i]={u16(8+i*6)/32767.5-1,u16(10+i*6)/32767.5-1,u16(12+i*6)/32767.5-1};
        double volume=0;
        for (std::size_t i=0;i<t;++i) {
            auto& f=faces[i];
            for (std::size_t k=0;k<3;++k) { f[k]=u16(at+(i*3+k)*2); if (f[k]>=n) return false; }
            const Vec c=cross(p[f[1]]-p[f[0]],p[f[2]]-p[f[0]]);
            volume+=dot(p[f[0]],c)/6;
            for (const auto k : f) up[k]=up[k]+c;
        }
        if (!(volume>0)) return false;
        const double scale=R/std::cbrt(volume*3/(4*kPi));
        if (const auto more=at+t*6;b.size()>=more+n*6) {
            std::vector<Vec> places(n);
            for (std::size_t i=0;i<n;++i) places[i]=normalize(Vec{u16(more+i*6)/32767.5-1,u16(more+2+i*6)/32767.5-1,u16(more+4+i*6)/32767.5-1});
            for (auto& q : p) q=q*scale;
            fold(p,up,places,faces);
            return true;
        }
        std::vector<double> wide(n), edge(n);        // the longest edge at a point as an angle, and in metres
        for (const auto& f : faces) for (std::size_t k=0;k<3;++k) {
            const auto i=f[k], j=f[(k+1)%3];
            const double l=length(p[i]-p[j])*scale, a=length(normalize(p[i])-normalize(p[j]));
            for (const auto q : {i,j}) { wide[q]=std::max(wide[q],a); edge[q]=std::max(edge[q],l); }
        }
        std::vector<Knot> all;
        for (std::size_t i=0;i<n;++i) {
            if (edge[i]<=0) continue;
            Knot k;
            k.r=length(p[i])*scale; k.d=normalize(p[i]); k.n=normalize(up[i]); k.plane=k.r*dot(k.d,k.n);
            const double reach=1.75*std::max(wide[i],.35*edge[i]/k.r);
            k.near=1/(reach*reach); k.bend=1/(4*edge[i]*edge[i]);
            if (dot(k.d,k.n)>.02) all.push_back(k);
        }
        knots=std::move(all);
        sort(knots);
        // Ground under other ground: a point far below one that stands in the same direction.
        std::vector<Knot> outer;
        for (const Knot& k : knots) {
            double a=0, c=0;
            const int face=faceOf(k.d,a,c);
            const auto cell=[&](double x) { return std::clamp(int((x+1)*.5*side),0,side-1); };
            const auto q=std::size_t((face*side+cell(c))*side+cell(a));
            bool under=false;
            for (auto i=first[q];i<first[q+1] && !under;++i) {
                const Knot& o=knots[list[i]];
                const Vec e=o.d-k.d;
                under=o.r-k.r>1.5/std::sqrt(k.bend) && dot(e,e)*o.near<.3;
            }
            if (!under) outer.push_back(k);
        }
        knots=std::move(outer);
        sort(knots);
        return true;
    }
    void fold(const std::vector<Vec>& p,const std::vector<Vec>& up,const std::vector<Vec>& places,const std::vector<std::array<std::size_t,3>>& faces) {
        // How the point moves with its place, the best fit over its neighbours in a frame of the ball's own.
        struct Fit { double wide=0, aa=0, ab=0, bb=0; Vec a, b; };
        std::vector<Fit> fits(p.size());
        const auto frame=[](Vec d,Vec& a,Vec& b) { a=normalize(cross(std::fabs(d.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},d)); b=cross(d,a); };
        for (const auto& f : faces) for (std::size_t k=0;k<3;++k) for (const auto& [i,j] : {std::pair{f[k],f[(k+1)%3]},std::pair{f[(k+1)%3],f[k]}}) {
            Vec a, b;
            frame(places[i],a,b);
            const Vec o=places[j]-places[i], m=p[j]-p[i];
            const double x=dot(o,a), y=dot(o,b);
            Fit& t=fits[i];
            t.wide=std::max(t.wide,length(o)); t.aa+=x*x; t.ab+=x*y; t.bb+=y*y; t.a=t.a+m*x; t.b=t.b+m*y;
        }
        patches.reserve(p.size());
        for (std::size_t i=0;i<p.size();++i) {
            const Fit& t=fits[i];
            const double det=t.aa*t.bb-t.ab*t.ab;
            if (!(det>0)) continue;
            Vec a, b;
            frame(places[i],a,b);
            const Vec A=(t.a*t.bb-t.b*t.ab)*(1/det), B=(t.b*t.aa-t.a*t.ab)*(1/det), n=normalize(up[i]);
            Patch k;
            k.d=places[i]; k.p=p[i]; k.near=1/(t.wide*t.wide*1.75*1.75);
            k.n[0]=float(n.x); k.n[1]=float(n.y); k.n[2]=float(n.z);
            const double u[3]{A.x,A.y,A.z}, v[3]{B.x,B.y,B.z}, x[3]{a.x,a.y,a.z}, y[3]{b.x,b.y,b.z};
            for (std::size_t r=0;r<3;++r) for (std::size_t c=0;c<3;++c) k.j[r*3+c]=float(u[r]*x[c]+v[r]*y[c]);
            patches.push_back(k);
        }
        sort(patches);
    }
    /// How far from the middle the outermost ground of a folded body lies in a direction: the farthest triangle of a coarse
    /// lattice the line goes through, and from there the place is moved until its ground is on the line.
    double outermost(Vec dir,double step) const {
        constexpr int n=kNet, side_=n+1;
        if (net.empty()) {
            net.reserve(std::size_t(6*side_*side_));
            Vec up;
            for (int f=0;f<6;++f) for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) net.push_back(skinAt(Tile{f,0,0,0}.at(double(i)/n,double(j)/n),up));
        }
        double best=0;
        Vec place=dir;
        const auto meet=[&](Vec a,Vec b,Vec c,auto&& at) {
            const double u=dot(dir,cross(b,c)), v=dot(dir,cross(c,a)), w=dot(dir,cross(a,b)), sum=u+v+w;
            if (!((u>=0 && v>=0 && w>=0) || (u<=0 && v<=0 && w<=0)) || std::fabs(sum)<1e-300) return;
            const double r=dot(a*u+b*v+c*w,dir)/sum;
            if (r>best) { best=r; place=at(u/sum,v/sum,w/sum); }
        };
        for (int f=0;f<6;++f) for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const auto k=std::size_t((f*side_+j)*side_+i);
            const Vec &a=net[k], &b=net[k+1], &c=net[k+side_], &d=net[k+side_+1];
            const double far=dot(a,dir), wide=length(d-a)+length(c-b);
            if (far+wide<best || dot(a,a)-far*far>wide*wide) continue;
            const auto at=[&](double x,double y) { return Tile{f,0,0,0}.at((i+x)/n,(j+y)/n); };
            meet(a,b,d,[&](double,double v,double w) { return at(v+w,w); });
            meet(a,d,c,[&](double,double v,double w) { return at(v,v+w); });
        }
        if (best<=0) return R;
        const double rough=best;
        // The relief stands on the upright, which leans from the line.
        std::array<Vec,8> at, points, ups;
        for (int turn=0;turn<8;++turn) {
            at.fill(place); spots(at,step,points,ups); best=dot(points[0],dir);
            if (length(points[0]-dir*best)<R*1e-7) return std::fabs(best-rough)<R*.05 ? best : rough;      // slipped off a lip to the ground under it
            aim(place,dir*best-points[0],dir);
        }
        return length(points[0]-dir*best)<R*1e-3 ? best : rough;       // it grazes an edge
    }
    /// Moves a place so that its point goes by `way`, seen along `dir`.
    void aim(Vec& q,Vec way,Vec dir) const {
        Vec n;
        const double e=1e-4;
        const Vec a=normalize(cross(std::fabs(q.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},q)), b=cross(q,a), p=skinAt(q,n);
        const auto flat=[&](Vec v) { return v-dir*dot(v,dir); };
        const Vec A=flat((skinAt(normalize(q+a*e),n)-p)*(1/e)), B=flat((skinAt(normalize(q+b*e),n)-p)*(1/e)), w=flat(way);
        const double aa=dot(A,A), ab=dot(A,B), bb=dot(B,B), det=aa*bb-ab*ab+aa*bb*1e-6;
        if (!(det>0)) return;
        double x=(dot(w,A)*bb-dot(w,B)*ab)/det, y=(dot(w,B)*aa-dot(w,A)*ab)/det;
        const double l=std::hypot(x,y), most=.03;
        if (l>most) { x*=most/l; y*=most/l; }
        q=normalize(q+a*x+b*y);
    }
    template<class K> void sort(const std::vector<K>& knots) {
        side=std::clamp(int(std::sqrt(double(knots.size())/6)),4,96);
        const auto each=[&](auto&& use) {
            for (std::size_t i=0;i<knots.size();++i) {
                const K& k=knots[i];
                const double reach=1/std::sqrt(k.near);
                for (int f=0;f<6;++f) {
                    const double z=dot(k.d,kFaces[f].out);
                    if (z<.25) continue;
                    const double a=std::atan(dot(k.d,kFaces[f].across)/z)*4/kPi, b=std::atan(dot(k.d,kFaces[f].along)/z)*4/kPi, w=reach*2.2;
                    if (a+w<-1 || a-w>1 || b+w<-1 || b-w>1) continue;
                    const auto cell=[&](double x) { return std::clamp(int(std::floor((x+1)*.5*side)),0,side-1); };
                    for (int y=cell(b-w);y<=cell(b+w);++y) for (int x=cell(a-w);x<=cell(a+w);++x) use(std::size_t((f*side+y)*side+x),std::uint32_t(i));
                }
            }
        };
        first.assign(std::size_t(6*side*side+1),0);
        each([&](std::size_t c,std::uint32_t) { ++first[c+1]; });
        for (std::size_t i=1;i<first.size();++i) first[i]+=first[i-1];
        list.resize(first.back());
        auto next=first;
        each([&](std::size_t c,std::uint32_t i) { list[next[c]++]=i; });
    }
    Origins origins(Vec middle) const {
        Origins o;
        for (int k=0;k<sizes;++k) {
            const Vec q=turned(k,middle)*(1/wave(k));
            const double v[3]{q.x,q.y,q.z};
            for (std::size_t i=0;i<3;++i) { const double w=std::floor(v[i]); o[std::size_t(k)].c[i]=std::uint32_t(std::int64_t(w)); o[std::size_t(k)].f[i]=v[i]-w; }
        }
        return o;
    }
    // Eight places: the shape and what stands on it. Relief grows along the shape's upright; the contract wants it along the
    // line from the middle.
    template<class F> void climb(Relief<F>& o,const std::array<Vec,kLanes>& d,const Origins& from,Vec middle,double step) const {
        using T=std::remove_cvref_t<decltype(o.up.v[0])>;
        Three<F> P, N;
        F lean;
        for (int l=0;l<kLanes;++l) {
            const auto i=std::size_t(l);
            if (folded()) o.foot[i]=skinAt(d[i],o.normal[i]); else { o.base[i]=shape(d[i],&o.normal[i]); o.foot[i]=d[i]*o.base[i]; }
            const Vec q=o.foot[i]-middle, n=o.normal[i];
            P.x[l]=T(q.x); P.y[l]=T(q.y); P.z[l]=T(q.z);
            N.x[l]=T(n.x); N.y[l]=T(n.y); N.z[l]=T(n.z);
            lean[l]=folded() ? T(1) : T(1/std::max(dot(n,d[i]),.4));
        }
        const auto place=[&](int k) {
            const Three<F> q=turned(k,P);
            const Origin& g=from[std::size_t(k)];
            const F s(1/wave(k));
            return Three<F>{q.x*s+F(g.f[0]),q.y*s+F(g.f[1]),q.z*s+F(g.f[2])};
        };
        const double widest=std::max(look.start*R*2,4.);
        const F unit(1);
        F up(0), tone(0), laid(0), rough(0);
        // Rubble and fine ground lie in fields of a tenth of the body.
        for (int k=0, taken=0;k<sizes && taken<3;++k) {
            const double l=wave(k);
            if (l>R*.45) continue;
            rough+=noise<false>(from[std::size_t(k)].c,place(k),look.seed+771u+unsigned(k)).v*F(taken==0 ? .9 : .5);
            ++taken;
        }
        const F field=mix(F(.45),F(1.35),smooth(-.45,.5,rough));
        for (int k=0;k<sizes;++k) {
            const double l=wave(k), w=ramp(1.9,3.6,l/step)*ramp(widest*1.5,widest*.75,l);
            if (l<step*1.9) break;
            if (w<=0) continue;
            const unsigned s=look.seed+unsigned(k)*7u;
            const Three<F> at=place(k);
            const auto& c=from[std::size_t(k)].c;
            const F v=noise<false>(c,at,s).v;
            const double slope=(l<1 ? .022 : .020)+(l<1 ? .025 : .055)*look.grit;
            up+=v*field*(unit-F(.6)*laid)*F(l*slope*w);
            tone+=v*F(w*(l>R*.02 ? .6 : .3));
            if (l>2 && look.craters>0) {
                // Old ground is covered with craters: two sowings where one lattice is not enough.
                for (int sowing=0;sowing<2;++sowing) {
                    const double share=std::min(look.craters*1.7-sowing,1.);
                    if (share<=0) break;
                    const auto q=craters(c,at,turned(k,N),s+5u+unsigned(sowing)*50021u,F(share)*(F(1.15)-F(.3)*field),l,step);
                    const F on=(unit-F(.85)*laid)*F(w);
                    up+=q.height*on*F(l); tone+=q.tone*on*F(1.6); laid=most(laid,q.laid);
                }
            }
        }
        o.up=up*lean; o.tone=tone; o.rough=rough;
    }
    void paint(int n,const double* height,const Vec* points,const std::vector<Shade>& shades,Cover* cover) const {
        const int row=n+3;
        const auto at=[&](int i,int j) { return std::size_t(std::clamp(j,-1,n+1)+1)*std::size_t(row)+std::size_t(std::clamp(i,-1,n+1)+1); };
        const auto point=[&](int i,int j) { const auto k=at(i,j); return points ? points[k] : shades[k].d*(R+height[k]); };
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) {
            const Shade& s=shades[at(i,j)];
            const Vec up=normalize(cross(point(i+1,j)-point(i-1,j),point(i,j+1)-point(i,j-1)));
            const double steep=1-std::clamp(dot(up,s.n),0.,1.);
            // Fine ground slides off slopes and gathers in the smooth fields; a heap of rubble is stones between them.
            const double sand=ramp(-.25,-.8,s.rough), rock=std::clamp(ramp(.03,.16,steep)+ramp(.25,.8,s.rough)*.45+ramp(.5,1.,look.grit)*.75*(1-sand),0.,1.);
            double c[3];
            colour(s.d,c);
            const double light=std::clamp(1+s.tone*look.spots,.55,1.7);
            Cover o;
            o.rock=std::uint8_t(std::lround(rock*255)); o.sand=std::uint8_t(std::lround(sand*(1-rock)*255));
            for (int k=0;k<3;++k) o.color[k]=std::uint8_t(std::lround(std::sqrt(std::clamp(c[k]*light,0.,1.))*255));
            cover[at(i,j)]=o;
        }
    }
    void colour(Vec d,double (&c)[3]) const {
        if (skin.rgb.empty() && skin.tones.tone.empty()) { for (int k=0;k<3;++k) c[k]=look.color[k]; return; }
        const double x=(longitude(d)+180)/360*skin.width-.5, y=std::clamp((90-latitude(d))/180*skin.height-.5,0.,skin.height-1.001);
        const double fx=std::floor(x), fy=std::floor(y);
        for (int k=0;k<3;++k) c[k]=0;
        for (int j=0;j<2;++j) for (int i=0;i<2;++i) {
            const int X=((int(fx)+i)%skin.width+skin.width)%skin.width, Y=std::min(int(fy)+j,skin.height-1);
            const double w=(i ? x-fx : 1-x+fx)*(j ? y-fy : 1-y+fy);
            Vec p; if (skin.rgb.empty()) p=skin.tones.at(X,Y); else { const auto* b=&skin.rgb[(std::size_t(Y)*std::size_t(skin.width)+std::size_t(X))*3]; p={double(b[0]),double(b[1]),double(b[2])}; }
            const double at[3]{p.x,p.y,p.z};
            for (int k=0;k<3;++k) { const double v=at[k]/255.; c[k]+=w*(v<=.04045 ? v/12.92 : std::pow((v+.055)/1.055,2.4)); }
        }
    }
};
} // namespace genesis::planet
