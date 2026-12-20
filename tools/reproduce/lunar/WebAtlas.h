// GPU-TWIN: exempt — static presentation atlas decoding and mesh import.
// Raster conventions and source products are specified in web_atlas.py.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <numbers>
#include <vector>

namespace lunar::flight {
class WebAtlas {
    static constexpr int w=2880,h=1440,cw=1920,ch=960,n=1025,c=456;
    static constexpr double pi=std::numbers::pi;
    static inline std::vector<int16_t> globe,crater;
    static inline std::vector<uint8_t> colour,localColour;
    static inline std::array<float,2> poleHeight{},poleColour{};

    static bool decode(std::ifstream& in,std::vector<int16_t>& out,int cols,int rows,int step) {
        const int count=rows*cols;
        std::vector<uint8_t> bytes(2*count);
        if (!in.read(reinterpret_cast<char*>(bytes.data()),2*count)) return false;
        out.resize(count);
        for (int j=0,k=0;j<rows;++j) {
            int value=0;
            for (int i=0;i<cols;++i,++k) {
                const int code=bytes[k]+256*bytes[k+count];
                value+=((code>>1)^-(code&1))*step;
                if (std::abs(value)>15000) return false;
                out[k]=int16_t(value);
            }
        }
        return true;
    }
    template<class T>
    static std::array<float,2> poles(const std::vector<T>& q,int cols) {
        double north=0,south=0;
        for (int i=0;i<cols;++i) {
            north+=q[i];
            south+=q[q.size()-cols+i];
        }
        return {float(north/cols),float(south/cols)};
    }
    template<int cols,int rows,class T>
    static float interpolate(const std::vector<T>& q,double x,double y,
                             const std::array<float,2>* caps=nullptr) {
        const int a=int(std::floor(x)),i=a<0 ? cols-1 : a;
        const int b=std::clamp(int(y),0,rows-1),d=std::min(b+1,rows-1);
        const int r=i==cols-1 ? 0 : i+1;
        const float u=float(x-a);
        auto row=[&](int j) {
            const T* p=q.data()+j*cols;
            return p[i]+(p[r]-p[i])*u;
        };
        const float first=row(b);
        // Longitudes converge to a single value at either geographic pole.
        if (caps && y<0) return first+((*caps)[0]-first)*float(-2*y);
        if (caps && y>rows-1) return first+((*caps)[1]-first)*float(2*(y-(rows-1)));
        return first+(row(d)-first)*float(y-b);
    }
public:
    // Height above the 1737.4 km sphere in metres. Albedo is the relative
    // linear luminance of the colour texture, without a photometric calibration.
    struct Sample { float height,albedo; };
    static bool ready() { return !globe.empty(); }
    static bool load() {
        if (ready()) return true;
        std::ifstream in("atlas.bin",std::ios::binary);
        char magic[8];
        if (!in.read(magic,8) || !std::equal(magic,magic+8,"LATLAS01")) return false;
        std::vector<int16_t> global,local;
        std::vector<uint8_t> map(cw*ch),inset(c*c);
        if (!decode(in,global,w,h,8) || !decode(in,local,n,n,2) ||
            !in.read(reinterpret_cast<char*>(map.data()),map.size()) ||
            !in.read(reinterpret_cast<char*>(inset.data()),inset.size()) ||
            in.peek()!=std::char_traits<char>::eof()) return false;
        poleHeight=poles(global,w);
        poleColour=poles(map,cw);
        globe.swap(global); crater.swap(local); colour.swap(map); localColour.swap(inset);
        return true;
    }
    static Sample sample(double lat,double lon) {
        if (!ready() || !std::isfinite(lat) || !std::isfinite(lon)) return {0,.5f};
        // East-positive radians, equirectangular pixel centres.
        double u=.5+lon/(2*pi);
        u-=std::floor(u);
        const double v=std::clamp(.5-lat/pi,0.,1.);
        float z=interpolate<w,h>(globe,u*w-.5,v*h-.5,&poleHeight);
        float y=interpolate<cw,ch>(colour,u*cw-.5,v*ch-.5,&poleColour);
        const double dx=(u-.5)*360+20.08,dy=(v-.5)*180+9.62;
        const double edge=std::max(std::abs(dx),std::abs(dy));
        if (edge<3) {
            // Blend the outer quarter degree into LOLA. SLDEM samples include
            // both end vertices, whereas the LROC colour cells are centred.
            const float a=std::min(1.f,float((3-edge)*4)),t=a*a*(3-2*a);
            const double x=(dx+3)/6,s=(dy+3)/6;
            z+=t*(interpolate<n,n>(crater,x*(n-1),s*(n-1))-z);
            y+=t*(interpolate<c,c>(localColour,std::clamp(x*c-.5,0.,c-1.),
                                              std::clamp(s*c-.5,0.,c-1.))-y);
        }
        return {z,y/255.f};
    }
    // Unit direction with +Y north and +Z at 90 degrees east.
    static Sample sampleXYZ(double x,double y,double z) {
        return sample(std::asin(std::clamp(y,-1.,1.)),std::atan2(z,x));
    }
};
}
