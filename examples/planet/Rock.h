#pragma once
// The ground of a small body: an asteroid, a moon that is not round, a comet. The large shape is the measured mesh of
// examples/solar/<body>/shape.bin, the rest down to centimetres is craters and roughness on the lattices of Noise.h.
// No renderer, no JSON, no files.
//
// The surface contract counts heights along a line from the body's middle, so where such a line meets the ground more than
// once (the neck of 67P) the outermost ground is kept. The mesh itself has flat triangles of metres to kilometres; between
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
    /// shape.bin: counts of points and triangles, points in 16 bits from -1 to 1, a byte of open sky each, triangles.
    Rock(const RockLook& look,std::span<const std::uint8_t> shape,RockSkin skin) : look(look), skin(std::move(skin)) {
        R=look.radiusM; airless=true; terraced=1e9;
        if (load(shape)) sort();
    }
    bool whole() const { return !knots.empty(); }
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
    double height(Vec direction,double step) const override {
        const Vec d=normalize(direction);
        std::array<Vec,kLanes> all;
        all.fill(d);
        Relief<Exact> o;
        climb(o,all,Origins{},Vec{},step);
        return o.base[0]+double(o.up[0])-R;
    }
    void heights(const std::array<Vec,8>& d,double step,std::array<double,8>& h) const override {
        static_assert(kLanes==8);
        Relief<Exact> o;
        climb(o,d,Origins{},Vec{},step);
        for (int l=0;l<kLanes;++l) h[std::size_t(l)]=o.base[std::size_t(l)]+double(o.up[l])-R;
    }
    void fill(const Tile& tile,int n,double* height,Cover* cover) const override {
        const double step=tile.side(R)/n;
        const int row=n+3;
        const Vec middle=tile.at(.5,.5)*shape(tile.at(.5,.5));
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
                height[k]=s.base[std::size_t(l)]+double(s.up[l])-R;
                if (cover) shades[k]={d[std::size_t(l)],s.normal[std::size_t(l)],float(s.tone[l]),float(s.rough[l])};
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
        if (cover) paint(n,height,shades,cover);
    }

private:
    struct Knot { Vec d, n; double r=0, plane=0, near=0, bend=0; };      // near: one over the square of its reach
    struct Origin { std::array<std::uint32_t,3> c{}; std::array<double,3> f{}; };
    using Origins=std::array<Origin,sizes>;
    struct Shade { Vec d, n; float tone=0, rough=0; };
    template<class F> struct Relief { std::array<double,kLanes> base; std::array<Vec,kLanes> normal; F up, tone, rough; };

    RockLook look;
    RockSkin skin;
    double R=1000;
    int side=1;
    std::vector<Knot> knots;
    std::vector<std::uint32_t> first, list;          // which points reach a cell of the cube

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
        sort();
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
        return true;
    }
    void sort() {
        side=std::clamp(int(std::sqrt(double(knots.size())/6)),4,96);
        const auto each=[&](auto&& use) {
            for (std::size_t i=0;i<knots.size();++i) {
                const Knot& k=knots[i];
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
            o.base[i]=shape(d[i],&o.normal[i]);
            const Vec q=d[i]*o.base[i]-middle, n=o.normal[i];
            P.x[l]=T(q.x); P.y[l]=T(q.y); P.z[l]=T(q.z);
            N.x[l]=T(n.x); N.y[l]=T(n.y); N.z[l]=T(n.z);
            lean[l]=T(1/std::max(dot(n,d[i]),.4));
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
    void paint(int n,const double* height,const std::vector<Shade>& shades,Cover* cover) const {
        const int row=n+3;
        const auto at=[&](int i,int j) { return std::size_t(std::clamp(j,-1,n+1)+1)*std::size_t(row)+std::size_t(std::clamp(i,-1,n+1)+1); };
        const auto point=[&](int i,int j) { const auto k=at(i,j); return shades[k].d*(R+height[k]); };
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
