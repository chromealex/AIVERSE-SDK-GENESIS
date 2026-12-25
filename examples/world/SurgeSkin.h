#pragma once
// What the water of a giant wave (Surge.h) looks like close by, as two tiles worked out once: seas of a wind that has blown for long, and the heaps and lace of white water.
// A tile is laid at several sizes, each turned by another angle, so none is seen to repeat; the card's own smaller pictures of it keep the far water calm,
// where noise worked out point by point fell into dots. The camera asks the same numbers here that the shader draws.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <string>
#include <vector>

namespace genesis::world {

class SurgeSkin {
public:
    static constexpr double kAll=4096;          // metres after which every size of both tiles begins again: places are counted within it
    /// How a tile lies: turns and sizes that fit kAll whole. Wide: metres of one tile.
    struct Lay { int a, b; double wide() const { return kAll/std::sqrt(double(a)*a+double(b)*b); } };
    static constexpr Lay kLays[6]={{4,1},{13,-9},{57,22},{-190,143},{613,-540},{2,-1}};       // 993 m, 259, 67, 17, 5 and 1832

    explicit SurgeSkin(int side) : side_(side) { waves(); froth(); }
    int side() const { return side_; }
    /// Slopes to x and y (.5 is none, kSlope the most), height, where the tops break.
    const std::uint8_t* waves_() const { return sea_.data(); }
    /// Height of the heaps, lace, slopes of the heaps.
    const std::uint8_t* froth_() const { return foam_.data(); }
    static constexpr double kSlope=1;
    /// Height of the seas, -.5 to .5, and of the heaps of foam, 0 to 1, at a place of the lay, as the card reads its largest picture.
    double wave(int lay, double x, double y) const { return read(sea_,2,lay,x,y)-.5; }
    double heap(int lay, double x, double y) const { return read(foam_,0,lay,x,y); }

    /// Soft noise of whole cells, 0 to 1; the same as grain() of the shader.
    static double grain(double x, double y, double z) {
        const double q[3]={x,y,z}; double f[3]; std::uint32_t c[3]; for (int i=0;i<3;++i) { const double k=std::floor(q[i]); c[i]=std::uint32_t(std::int32_t(k)); const double t=q[i]-k; f[i]=t*t*(3-2*t); }
        double v=0; for (int k=0;k<8;++k) { std::uint32_t h=(c[0]+(k&1))*374761393u+(c[1]+(k>>1&1))*668265263u+(c[2]+(k>>2))*2246822519u; h=(h^(h>>13))*1274126177u; h^=h>>16;
            v+=(k&1 ? f[0] : 1-f[0])*(k&2 ? f[1] : 1-f[1])*(k&4 ? f[2] : 1-f[2])*(h&65535u)/65535.; }
        return v;
    }

    // tapSea, tapFoam: a tile at a place c, metres (along the crest, down the slope), gx, gy: how far the next pixels lie; slopes come back in metres a metre along c.
    static std::string glsl(int first) {
        std::string s="uniform sampler2D tex"+std::to_string(first)+", tex"+std::to_string(first+1)+";\n#define tSea tex"+std::to_string(first)+"\n#define tFoam tex"+std::to_string(first+1)+"\n";
        for (int i=0;i<6;++i) s+="#define LAY"+std::to_string(i)+" vec2("+std::to_string(kLays[i].a)+".,"+std::to_string(kLays[i].b)+".)\n";
        return s+R"(
vec2 layAt(vec2 m,vec2 c){ return vec2(m.x*c.x-m.y*c.y,m.y*c.x+m.x*c.y)*(1./4096.); }
vec2 layBack(vec2 m,vec2 g){ return vec2(m.x*g.x+m.y*g.y,m.x*g.y-m.y*g.x)/length(m); }
vec4 tapSea(vec2 m,vec2 c,vec2 gx,vec2 gy){ vec4 q=textureGrad(tSea,layAt(m,c),layAt(m,gx),layAt(m,gy)); return vec4(layBack(m,q.xy*2.-1.),q.z-.5,q.w); }
vec4 tapFoam(vec2 m,vec2 c,vec2 gx,vec2 gy){ vec4 q=textureGrad(tFoam,layAt(m,c),layAt(m,gx),layAt(m,gy)); return vec4(q.xy,layBack(m,q.zw*2.-1.)); }
)";
    }

private:
    int side_; std::vector<std::uint8_t> sea_, foam_;
    static constexpr double kTwo=6.283185307179586;
    static std::uint32_t mix(std::uint32_t h) { h^=h>>15; h*=0x85EBCA77u; h^=h>>13; h*=0xC2B2AE3Du; return h^h>>16; }
    static std::uint8_t byte(double v) { return std::uint8_t(std::clamp(v*255+.5,0.,255.)); }
    double read(const std::vector<std::uint8_t>& t, int part, int lay, double x, double y) const {
        const auto& m=kLays[lay]; const double u=(m.a*x-m.b*y)/kAll*side_-.5, v=(m.b*x+m.a*y)/kAll*side_-.5, i=std::floor(u), j=std::floor(v), f=u-i, g=v-j; const int k=side_-1;
        const auto at=[&](int a, int b) { return t[(std::size_t((std::int64_t(j)+b)&k)*std::size_t(side_)+std::size_t((std::int64_t(i)+a)&k))*4+std::size_t(part)]/255.; };
        return (at(0,0)*(1-f)+at(1,0)*f)*(1-g)+(at(0,1)*(1-f)+at(1,1)*f)*g;
    }
    using Complex=std::complex<float>;
    // Back from waves to heights: rows, then columns.
    static void line(Complex* a, int n, int step, std::vector<Complex>& w) {
        w.resize(std::size_t(n)); int bits=0; while (1<<bits<n) ++bits;
        for (int i=0;i<n;++i) { int r=0; for (int b=0;b<bits;++b) r|=(i>>b&1)<<(bits-1-b); w[std::size_t(r)]=a[i*step]; }
        for (int m=2;m<=n;m*=2) { const Complex turn(float(std::cos(kTwo/m)),float(std::sin(kTwo/m))); for (int i=0;i<n;i+=m) { Complex q(1,0); for (int j=0;j<m/2;++j) { const Complex x=w[std::size_t(i+j)], y=w[std::size_t(i+j+m/2)]*q; w[std::size_t(i+j)]=x+y; w[std::size_t(i+j+m/2)]=x-y; q*=turn; } } }
        for (int i=0;i<n;++i) a[i*step]=w[std::size_t(i)];
    }
    static void back(std::vector<Complex>& a, int n) { std::vector<Complex> w; for (int i=0;i<n;++i) line(&a[std::size_t(i)*std::size_t(n)],n,1,w); for (int i=0;i<n;++i) line(&a[std::size_t(i)],n,n,w); }
    // Heights whose waves of every length are equally steep, as in the open sea shorter than its longest; most run across the crest, and their tops are drawn together (Gerstner).
    void waves() {
        const int n=side_; const std::size_t all=std::size_t(n)*std::size_t(n); std::vector<Complex> h(all);
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const int x=i<n/2 ? i : i-n, y=j<n/2 ? j : j-n; const double k=std::hypot(x,y); if (k<1.5 || k>n*.36) continue;
            std::uint32_t s=mix(std::uint32_t(x+4096)*0x9E3779B1u^mix(std::uint32_t(y+4096))); const auto next=[&] { s=mix(s+0x9E3779B9u); return (s>>8)/16777216.+1e-7; };
            const double c=y/k, spread=.22+.78*c*c, big=std::sqrt(-2*std::log(next()))*spread*std::exp(-2.2*(1.5/k)*(1.5/k))*std::exp(-k*k/(n*n*.05))/(k*k), a=kTwo*next();
            const Complex v(float(big*std::cos(a)),float(big*std::sin(a))); h[std::size_t(j)*std::size_t(n)+std::size_t(i)]=v;
        }
        std::vector<Complex> dx(all), dy(all); for (int j=0;j<n;++j) for (int i=0;i<n;++i) { const std::size_t q=std::size_t(j)*std::size_t(n)+std::size_t(i); const int x=i<n/2 ? i : i-n, y=j<n/2 ? j : j-n; const double k=std::max(std::hypot(x,y),1.); dx[q]=h[q]*Complex(0,float(x/k)); dy[q]=h[q]*Complex(0,float(y/k)); }
        back(h,n); back(dx,n); back(dy,n);
        const auto look=[&](const std::vector<Complex>& f, double x, double y) { const double i=std::floor(x), j=std::floor(y), a=x-i, b=y-j; const int m=n-1; const auto at=[&](int p, int q) { return double(f[std::size_t((int(j)+q)&m)*std::size_t(n)+std::size_t((int(i)+p)&m)].real()); };
            return (at(0,0)*(1-a)+at(1,0)*a)*(1-b)+(at(0,1)*(1-a)+at(1,1)*a)*b; };
        double sum=0; for (int j=0;j<n;++j) for (int i=0;i<n;++i) { const double s=(h[std::size_t(j)*std::size_t(n)+std::size_t((i+1)%n)]-h[std::size_t(j)*std::size_t(n)+std::size_t(i)]).real(); sum+=s*s; }
        const double steep=.19/std::sqrt(sum/double(all)), pull=.85*steep; std::vector<double> z(all), tight(all);      // height in points of the tile
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) { double x=i, y=j; for (int k=0;k<4;++k) { const double ax=look(dx,x,y)*pull, ay=look(dy,x,y)*pull; x=i-ax; y=j-ay; }
            const std::size_t q=std::size_t(j)*std::size_t(n)+std::size_t(i); z[q]=look(h,x,y)*steep; tight[q]=1+pull*(look(dx,x+1,y)-look(dx,x-1,y)+look(dy,x,y+1)-look(dy,x,y-1))*.5; }
        double top=0; for (double v:z) top=std::max(top,std::fabs(v)); high_=2*top/n; sea_.resize(all*4);
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) { const auto at=[&](int p, int q) { return z[std::size_t((j+q)&(n-1))*std::size_t(n)+std::size_t((i+p)&(n-1))]; }; std::uint8_t* o=&sea_[(std::size_t(j)*std::size_t(n)+std::size_t(i))*4];
            o[0]=byte(.5+.5*(at(1,0)-at(-1,0))*.5); o[1]=byte(.5+.5*(at(0,1)-at(0,-1))*.5); o[2]=byte(.5+at(0,0)/(2*top)); o[3]=byte((.95-tight[std::size_t(j)*std::size_t(n)+std::size_t(i)])*1.6); }
    }
    // The nearest and the next nearest of points strewn one to a cell, m cells a side, and how high the heap round the nearest is.
    static void strewn(double x, double y, int m, std::uint32_t seed, double& near, double& next) {
        const double i=std::floor(x), j=std::floor(y); near=next=9; for (int q=-1;q<=1;++q) for (int p=-1;p<=1;++p) { const int a=((int(i)+p)%m+m)%m, b=((int(j)+q)%m+m)%m; const std::uint32_t h=mix(std::uint32_t(a)*0x9E3779B1u^mix(std::uint32_t(b)+seed*977u));
            const double dx=i+p+(h&1023u)/1023.-x, dy=j+q+(h>>10&1023u)/1023.-y, d=dx*dx+dy*dy; if (d<near) { next=near; near=d; } else if (d<next) next=d; }
        near=std::sqrt(near); next=std::sqrt(next);
    }
    static double soft(double x, double y, int m, std::uint32_t seed) { const double i=std::floor(x), j=std::floor(y), f=x-i, g=y-j, u=f*f*(3-2*f), v=g*g*(3-2*g); const auto at=[&](int p, int q) { return (mix(std::uint32_t(((int(i)+p)%m+m)%m)*0x9E3779B1u^mix(std::uint32_t(((int(j)+q)%m+m)%m)+seed*1013u))&65535u)/65535.; }; return (at(0,0)*(1-u)+at(1,0)*u)*(1-v)+(at(0,1)*(1-u)+at(1,1)*u)*v; }
    // White water: round heaps upon heaps, as in a cloud that boils; and the lace that is left of it, threads round holes of many sizes.
    void froth() {
        const int n=side_; const std::size_t all=std::size_t(n)*std::size_t(n); std::vector<double> z(all), web(all);
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) { const double x=(i+.5)/n, y=(j+.5)/n; double wx=0, wy=0; for (int o=0, m=4;o<4;++o, m*=2) { wx+=(soft(x*m,y*m,m,11u+std::uint32_t(o))-.5)*.17/m; wy+=(soft(x*m,y*m,m,31u+std::uint32_t(o))-.5)*.17/m; }
            double v=0, k=.42, near, next; for (int o=0, m=5;o<5 && m<n/3;++o, m=m*2+1) { strewn((x+wx)*m,(y+wy)*m,m,std::uint32_t(o)+1,near,next); v+=k*(1-std::min(near*near*1.25,1.)); k*=.58; }
            double low=0; for (int o=0, m=3;o<3;++o, m*=2) low+=(soft(x*m,y*m,m,51u+std::uint32_t(o))-.5)/(1<<o); z[std::size_t(j)*std::size_t(n)+std::size_t(i)]=v+.34*low;
            double t=0; for (int o=0, m=9;o<3;++o, m=m*2+3) { strewn((x+wx*1.8)*m,(y+wy*1.8)*m,m,71u+std::uint32_t(o),near,next); const double some=soft(x*7+o,y*7,7,81u+std::uint32_t(o)); t=std::max(t,(1-std::min((next-near)/(.10+.10*o),1.))*std::clamp(some*2.2-.45,0.,1.)*(1-.18*o)); }
            web[std::size_t(j)*std::size_t(n)+std::size_t(i)]=t; }
        // Even shares: as much of the tile is under .3 as there should be, whatever the sums above give; so a share of foam is asked for by its number.
        std::vector<double> in=z; std::sort(in.begin(),in.end()); std::vector<double> even(all); for (std::size_t q=0;q<all;++q) even[q]=double(std::lower_bound(in.begin(),in.end(),z[q])-in.begin())/double(all);
        foam_.resize(all*4); for (int j=0;j<n;++j) for (int i=0;i<n;++i) { const auto at=[&](int p, int q) { return z[std::size_t((j+q)&(n-1))*std::size_t(n)+std::size_t((i+p)&(n-1))]; }; std::uint8_t* o=&foam_[(std::size_t(j)*std::size_t(n)+std::size_t(i))*4]; const std::size_t q=std::size_t(j)*std::size_t(n)+std::size_t(i);
            const double s=.11*n*.5*.5; o[0]=byte(even[q]); o[1]=byte(web[q]); o[2]=byte(.5+.5*(at(1,0)-at(-1,0))*s*.5); o[3]=byte(.5+.5*(at(0,1)-at(0,-1))*s*.5); }
    }
public:
    /// Height of a tile of the seas from its lowest to its highest place, in widths of the tile.
    double high() const { return high_; }
private:
    double high_=0;
};

} // namespace genesis::world
