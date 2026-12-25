// GPU-TWIN: exempt — optional offline cartographic projection of mission data.
#include "../systems/Dynamics.h"
#include <atomic>
#include <bit>
#include <sstream>
#include <string>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string_view>
#include <thread>

namespace lunar {
using namespace systems::dynamics::detail;
using systems::dynamics::pi;
using systems::dynamics::Vec;
using std::string_view;
// Metric satellite radius and solar angular radius from the S11 system.
const double radius=systems::dynamics::setup(2).bodies[2].radiusSolar*systems::dynamics::solarRadiusM;
constexpr double solar=systems::dynamics::solarRadiusM/systems::dynamics::auM;
constexpr double deg=pi/180;
constexpr double upper=12000;

struct Surface {
    int w{},h{},cw{},ch{};
    std::vector<std::uint16_t> relief;
    std::vector<std::uint8_t> rgb;
    std::vector<float> close;
    std::array<double,256> linear{};
    Surface() {
        for (int i=0;i<256;++i) {
            const double x=i/255.;
            linear[i]=x<=.04045 ? x/12.92 : std::pow((x+.055)/1.055,2.4);
        }
    }

    template<class T> void load(std::istream& in,std::vector<T>& data,std::size_t count) {
        data.resize(count);
        check(bool(in.read(reinterpret_cast<char*>(data.data()),count*sizeof(T))),"truncated map");
    }
    void read(std::istream& in) {
        std::uint32_t header[6]{};
        check(std::endian::native==std::endian::little && in.read(reinterpret_cast<char*>(header),sizeof(header))
              && header[0]==0x314d4544 && header[1]>=128 && header[1]<=32768 && header[2]==header[1]/2 && header[1]%2==0
              && header[3]>=128 && header[3]<=32768 && header[4]==header[3]/2 && header[3]%2==0 && header[5]<=1,"map header");
        w=header[1]; h=header[2]; cw=header[3]; ch=header[4];
        load(in,relief,std::size_t(w)*h);
        for (auto v:relief) check(v<44000,"global height bounds");
        load(in,rgb,std::size_t(cw)*ch*3);
        if (header[5]) load(in,close,8192*7168);
        check(in.peek()==std::char_traits<char>::eof(),"trailing map bytes");
        for (auto v:close) check(std::isfinite(v) && std::abs(v)<upper,"local height bounds");
    }
    struct Sample { double u,v,pitch,z; };
    static int wrap(int x,int n) { return x<0 ? x+n : x>=n ? x-n : x; }
    template<class T> static double bilinear(const std::vector<T>& a,int width,int height,double x,double y) {
        const int i=int(std::floor(x)),j=int(std::floor(y));
        const int i0=wrap(i,width),i1=wrap(i+1,width);
        const int j0=std::clamp(j,0,height-1)*width,j1=std::clamp(j+1,0,height-1)*width;
        const double fx=x-i, fy=y-j;
        return (a[j0+i0]*(1-fx)+a[j0+i1]*fx)*(1-fy)+(a[j1+i0]*(1-fx)+a[j1+i1]*fx)*fy;
    }
    // Pixel centers, east-positive, x through Greenwich and y through north.
    Sample sample(Vec p,bool fine) const {
        const double lon=std::atan2(-p.z,p.x),lat=std::atan2(p.y,std::sqrt(p.x*p.x+p.z*p.z));
        const double u=.5+lon/(2*pi),v=.5-lat/pi;
        if (fine && !close.empty() && lon>-27.99*deg && lon<-12.01*deg && lat>2.01*deg && lat<15.99*deg)
            return {u,v,radius*deg/512,bilinear(close,8192,7168,(lon/deg+28)*512-.5,(16-lat/deg)*512-.5)};
        return {u,v,radius*2*pi/w,.5*bilinear(relief,w,h,u*w-.5,v*h-.5)-10000};
    }
    Vec color(Sample p) const {
        const double x=p.u*cw-.5,y=p.v*ch-.5;
        const int i=int(std::floor(x)),j=int(std::floor(y));
        const double fx=x-i,fy=y-j;
        const auto texel=[&](int a,int b){
            const auto idx=(std::size_t(std::clamp(b,0,ch-1))*cw+wrap(a,cw))*3;
            return Vec{linear[rgb[idx]],linear[rgb[idx+1]],linear[rgb[idx+2]]};
        };
        const auto row=[&](int b){return add(scale(texel(i,b),1-fx),scale(texel(i+1,b),fx));};
        return add(scale(row(j),1-fy),scale(row(j+1),fy));
    }
    Vec normal(Vec r,Vec p,double step,bool fine) const {
        const Vec a=unit(cross(std::abs(r.y)<.999 ? Vec{0,1,0} : Vec{1,0,0},r)),b=cross(r,a);
        const auto slope=[&](Vec d) {
            const auto inc=scale(d,.5*step);
            return (sample(add(p,inc),fine).z-sample(sub(p,inc),fine).z)/step;
        };
        return unit(sub(r,add(scale(a,slope(a)),scale(b,slope(b)))));
    }

    // Orthographic first intersection. Distances are in metres. Starting on
    // the outer bounding sphere also resolves displaced limbs and ridgelines.
    bool hit(Vec plane,Vec viewer,bool fine,Vec& p,Sample& sp) const {
        const double d=dot(plane,viewer), disc=d*d-dot(plane,plane)+(radius+upper)*(radius+upper);
        if (disc<0) return false;
        const double length=std::sqrt(disc),end=-d-length;
        double t=-d+length,prev=t,above=0;
        for (int i=0;i<800 && t>=end;++i) {
            p=add(plane,scale(viewer,t));
            const double l=norm(p);
            sp=sample(p,fine);
            const double gap=l-radius-sp.z;
            if (gap<.05) {
                if (gap<-.05 && i>0) {
                    // Tighten the bracket by false position on the final cell.
                    double a=t,below=gap;
                    for (int k=0;k<6;++k) {
                        t=a+(prev-a)*(-below)/(above-below);
                        p=add(plane,scale(viewer,t));
                        sp=sample(p,fine);
                        const double h0=norm(p)-radius-sp.z;
                        if (std::abs(h0)<.05) break;
                        if (h0>0) { prev=t; above=h0; }
                        else { a=t; below=h0; }
                    }
                }
                return true;
            }
            const double mu=(d+t)/l;
            prev=t; above=gap;
            const double denom=std::max(.45,mu+.75*std::sqrt(std::max(0.,1-mu*mu)));
            t-=std::max(.33*sp.pitch,gap/denom);
        }
        return false;
    }

    double light(Vec p,Vec sun,double pitch,bool fine) const {
        const double mu=dot(p,sun)/norm(p);
        if (mu<-.18) return 0;
        double clearance=solar;
        for (double t=.7*pitch; t<radius*.5;) {
            const Vec q=add(p,scale(sun,t));
            const double h0=norm(q)-radius;
            if (h0>upper && dot(q,sun)>0) break;
            const auto s=sample(q,fine);
            const double gap=h0-s.z;
            if (gap<=-solar*t) return 0;
            clearance=std::min(clearance,gap/t);
            t+=std::max(.7*s.pitch,.75*gap);
        }
        // Area of a disk above the highest sampled terrain horizon.
        const double a=std::clamp(clearance/solar,-1.,1.);
        return .5+(std::asin(a)+a*std::sqrt(1-a*a))/pi;
    }
};

inline Vec radial(double lon,double lat) {
    return {std::cos(lon)*std::cos(lat),std::sin(lat),-std::sin(lon)*std::cos(lat)};
}

struct Plate {
    Vec anchor{},viewer{},right{},up{},sun{};
    double span{},exposure{};
    bool regional{};
    Plate(string_view preset,double sunDeg,double gain,double elevation=33) {
        regional=preset=="copernicus";
        const bool far=preset=="far";
        check(far || regional || preset=="near","view");
        const auto r=regional ? radial(-20.08*deg,9.62*deg) : radial(far ? pi : 0,0);
        const Vec east=unit(cross({0,1,0},r)),north=cross(r,east);
        if (regional) {
            const double el=elevation*deg,az=16*deg;
            const auto south=add(scale(north,-std::cos(az)),scale(east,std::sin(az)));
            viewer=add(scale(r,std::sin(el)),scale(south,std::cos(el)));
            right=unit(cross(r,viewer));
            up=cross(viewer,right);
            anchor=scale(r,radius);
            const double height=(sunDeg ? sunDeg : 9)*deg;
            // Keep the subsolar latitude at +1 degree, as on the disks.
            const double cosHour=(std::sin(height)-r.y*std::sin(deg))/(std::cos(9.62*deg)*std::cos(deg));
            check(std::abs(cosHour)<=1,"unreachable solar elevation");
            sun=radial(-20.08*deg-std::acos(cosHour),deg);
            span=157000;
            exposure=gain*1.35;
        } else {
            viewer=r; right=east; up=north;
            const double angle=(sunDeg ? sunDeg : far ? -57. : 45.)*deg;
            sun=radial(angle+(far ? pi : 0),deg);
            anchor=scale(east,std::copysign((far ? .135 : .1)*radius,angle));
            span=2.19*radius;
            exposure=gain*(far ? .75 : .845);
        }
    }
    Vec shade(const Surface& map,double x,double y) const {
        Vec p{};
        Surface::Sample sp{};
        const Vec t=add(anchor,add(scale(right,x*span),scale(up,y*span)));
        if (!map.hit(t,viewer,regional,p,sp)) return {};
        const Vec r=unit(p);
        if (dot(r,sun)<-.18) return {};
        const auto normal=map.normal(r,p,sp.pitch,regional);
        const double mu=std::max(.0001,dot(normal,viewer)),inc=std::max(0.,dot(normal,sun));
        const double direct=inc>0 ? map.light(p,sun,sp.pitch,regional) : 0.;
        // USGS Lunar Lambert disk function. Display exposure absorbs the
        // spatially constant phase term. Weak diffuse fill on the dayside.
        const double weight=.65;
        const double disk=(1-weight)*inc+weight*2*inc/(inc+mu);
        const double fill=(regional ? .0018 : .002)*std::clamp(5*dot(r,sun),0.,1.);
        const auto albedo=map.color(sp);
        const double luma=dot(albedo,{.2126,.7152,.0722});
        const double contrast=std::pow(std::min(1.0,luma/.55),.32);
        return scale(albedo,exposure*contrast*(disk*direct+fill));
    }
};

inline std::uint8_t srgb(double v) {
    // Smooth shoulder on bright ejecta, linear light below it.
    if (v>.56) v=.955-.395*std::exp(-((v-.56)/.395));
    return std::uint8_t(std::clamp(std::lround(255*(v<=.0031308 ? 12.92*v : 1.055*std::pow(v,1/2.4)-.055)),0l,255l));
}

std::vector<std::uint8_t> project(const Surface& map,const Plate& plate,int width,int height,int aa,int threads) {
    std::vector<std::uint8_t> result(std::size_t(width)*height*3);
    std::atomic<int> row=0;
    const auto worker=[&]() {
        for (;;) {
            const int j=row.fetch_add(1);
            if (j>=height) break;
            for (int i=0;i<width;++i) {
                Vec sum{};
                for (int a=0;a<aa;++a) for (int b=0;b<aa;++b) {
                    const double x=(i+(a+.5)/aa)/width-.5,y=(height*.5-j-(b+.5)/aa)/width;
                    sum=add(sum,plate.shade(map,x,y));
                }
                const auto k=(std::size_t(j)*width+i)*3;
                result[k]=srgb(sum.x/(aa*aa));
                result[k+1]=srgb(sum.y/(aa*aa));
                result[k+2]=srgb(sum.z/(aa*aa));
            }
        }
    };
    std::vector<std::thread> pool;
    for (int i=1;i<threads;++i) pool.emplace_back(worker);
    worker();
    for (auto& thread:pool) thread.join();
    return result;
}

template<class T> T number(string_view s) {
    T value{};
    std::istringstream input{std::string(s)};
    check((input>>std::noskipws>>value) && input.peek()==std::char_traits<char>::eof(),"numeric option");
    return value;
}

void verify() {
    check(std::abs(radius-1737400)<1e-6,"S11 moon");
    Surface m;
    m.w=m.cw=1024; m.h=m.ch=512;
    m.relief.assign(m.w*m.h,20000);
    m.rgb.assign(3*m.w*m.h,160);
    for (auto p:{Vec{0,1,0},Vec{0,-1,0},Vec{-1,0,0},Vec{1,0,0}})
        check(m.sample(p,false).z==0 && dot(p,m.normal(p,scale(p,radius),100,false))>.99999,"surface");
    check(std::abs(m.sample({0,0,-1},false).u-.75)<1e-10,"east");
    check(m.sample({-1,0,1e-7},false).z==m.sample({-1,0,-1e-7},false).z,"seam");
    const auto p=scale(Vec{1,0,0},radius),sun=unit({.07,0,-1});
    check(m.light(p,sun,500,false)>.999,"lit plain");
    for (int j=250;j<262;++j) m.relief[j*1024+514]=31000;
    check(m.light(p,sun,500,false)<.001,"shadow behind peak");
    const Plate disk("near",0,1);
    check(disk.shade(m,1,1).x==0 && disk.shade(m,-.45,0).x==0,"limb");
    const auto test=project(m,disk,96,96,2,2);
    check(test==project(m,disk,96,96,2,1) && test[(48*96+48)*3]>80,"repeat");
}
} // namespace lunar

int main(int argc,char** argv) {
    using namespace lunar;
    try {
        if (argc==2 && string_view(argv[1])=="--verify") { verify(); return 0; }
        check(argc==8 || argc==9,"usage: lunar atlas view output.ppm width aa sunDegrees gain [cameraElevation]");
        Surface map;
        const int w=number<int>(argv[4]),aa=number<int>(argv[5]);
        const double angle=number<double>(argv[6]),gain=number<double>(argv[7]);
        check(w>=128 && w<=8192 && aa>=1 && aa<=4 && std::abs(angle)<=180 && gain>0 && gain<=32,"arguments");
        const double elevation=argc==9 ? number<double>(argv[8]) : 33;
        check(elevation>=20 && elevation<=90,"camera elevation");
        const Plate plate(argv[2],angle,gain,elevation);
        const int h=plate.regional ? w*2/3 : w;
        std::ifstream input(argv[1],std::ios::binary);
        map.read(input);
        check(!plate.regional || !map.close.empty(),"Copernicus tile missing");
        auto pixels=project(map,plate,w,h,aa,std::clamp(std::thread::hardware_concurrency(),1u,24u));
        std::ofstream out(argv[3],std::ios::binary);
        out<<"P6\n"<<w<<' '<<h<<"\n255\n";
        out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
        check(bool(out),"write failed");
    } catch (const std::exception& e) {
        std::cerr<<"Lunar projection failed: "<<e.what()<<'\n';
        return 1;
    }
}
