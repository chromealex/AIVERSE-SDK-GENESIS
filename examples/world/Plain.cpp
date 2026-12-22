// A stand-in for the ground until examples/planet has its own: the maps as they are, smoothed between their points.
#include "../planet/Tile.h"
#include <algorithm>
#include <limits>
#include <string>
#include <vector>

namespace genesis::planet {
namespace {
double number(std::string_view j, std::string_view key, double other) {
    const std::string k="\""+std::string(key)+"\":";
    const auto at=j.find(k);
    return at==j.npos ? other : std::atof(std::string(j.substr(at+k.size(),24)).c_str());
}
class Plain final : public Surface {
    double r, level; int w, h;
    std::vector<float> z;
    struct Image { int w=0, h=0; std::vector<std::uint8_t> p; } life, color;
    static Image copy(const Picture& p) { return p.rgba ? Image{p.width,p.height,{p.rgba,p.rgba+std::size_t(p.width)*std::size_t(p.height)*4}} : Image{}; }
    template<class F> static double smooth(int w, int h, Vec d, F&& at) {
        const double u=(longitude(d)+180)/360*w-.5, v=(90-latitude(d))/180*h-.5;
        const double x=std::floor(u), y=std::floor(v), a=u-x, b=v-y;
        const auto cubic=[](double p, double q, double r, double s, double t) { return q+.5*t*(r-p+t*(2*p-5*q+4*r-s+t*(3*(q-r)+s-p))); };
        double row[4];
        for (int j=0;j<4;++j) {
            const int yy=std::clamp(int(y)-1+j,0,h-1); double c[4];
            for (int i=0;i<4;++i) c[i]=at(((int(x)-1+i)%w+w)%w,yy);
            row[j]=cubic(c[0],c[1],c[2],c[3],a);
        }
        return cubic(row[0],row[1],row[2],row[3],b);
    }
    static double noise(Vec p) {
        const auto cell=[](double x, double y, double z) {
            std::uint32_t h=std::uint32_t(std::int64_t(x))*0x9E3779B1u^std::uint32_t(std::int64_t(y))*0x85EBCA77u^std::uint32_t(std::int64_t(z))*0xC2B2AE3Du;
            h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; h^=h>>15; return h/2147483648.0-1;
        };
        const Vec i{std::floor(p.x),std::floor(p.y),std::floor(p.z)}, f=p-i;
        const auto s=[](double t) { return t*t*t*(t*(t*6-15)+10); };
        const double a=s(f.x), b=s(f.y), c=s(f.z);
        double v=0;
        for (int k=0;k<8;++k) v+=cell(i.x+(k&1),i.y+(k>>1&1),i.z+(k>>2))*((k&1)?a:1-a)*((k>>1&1)?b:1-b)*((k>>2)?c:1-c);
        return v;
    }
public:
    explicit Plain(const Maps& m) : r(number(m.globe,"radiusKm",6371)*1000), level(m.globe.find("\"sea\":\"water\"")!=m.globe.npos ? 0 : -std::numeric_limits<double>::infinity()),
        w(m.width), h(m.height), z(std::size_t(w)*std::size_t(h)), life(copy(m.life)), color(copy(m.color)) {
        const std::size_t n=z.size();
        for (int y=0;y<h;++y) {
            std::uint16_t last=0;
            for (int x=0;x<w;++x) {
                const auto i=std::size_t(y)*std::size_t(w)+std::size_t(x);
                const auto g=std::uint16_t(m.relief[i]|m.relief[n+i]<<8);
                last=std::uint16_t(last+std::uint16_t((g>>1)^std::uint16_t(-(g&1))));
                const int v=std::int16_t(last); z[i]=float(v>0 ? 2*v : 8*v);
            }
        }
    }
    double radius() const override { return r; }
    double sea() const override { return level; }
    double height(Vec d, double step) const override {
        double v=smooth(w,h,d,[&](int x, int y) { return double(z[std::size_t(y)*std::size_t(w)+std::size_t(x)]); });
        const double land=v>0 ? std::min(v/300,1.0) : 0;
        for (int k=0;k<24;++k) {
            const double wave=20480*std::ldexp(1.0,-k), t=std::clamp((wave/step-1.9)/1.7,0.0,1.0);
            if (t<=0) break;
            v+=noise(d*(r/wave)+Vec{k*17.3,k*5.1,k*9.7})*wave*(k<5 ? .035*land : .02)*t*t*(3-2*t);
        }
        return v;
    }
    void fill(const Tile& t, int n, double* out, Cover* cover) const override {
        const double step=t.side(r)/n;
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i,++out,++cover) {
            const Vec d=t.at(double(i)/n,double(j)/n);
            *out=height(d,step);
            const auto pick=[&](const Image& m, int c) { return std::clamp(smooth(m.w,m.h,d,[&](int x, int y) { return double(m.p[(std::size_t(y)*std::size_t(m.w)+std::size_t(x))*4+std::size_t(c)]); }),0.0,255.0); };
            Cover c;
            if (life.w) { c.trees=std::uint8_t(pick(life,0)); c.grass=std::uint8_t(pick(life,1)); c.snow=std::uint8_t(pick(life,2)); }
            for (int k=0;k<3;++k) c.color[k]=color.w ? std::uint8_t(pick(color,k)) : std::uint8_t(120-k*14);
            c.soil=std::uint8_t(255-c.snow);
            *cover=c;
        }
    }
};
} // namespace
std::unique_ptr<Surface> open(const Maps& m) { return std::make_unique<Plain>(m); }
} // namespace genesis::planet
