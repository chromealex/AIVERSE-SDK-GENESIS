// GPU-TWIN: exempt — static presentation atlas decoding and mesh import.
// Raster conventions and source products are specified in web_atlas.py.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <numbers>
#include <numeric>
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
    // Equirectangular samples converge along a parallel. Match the physical
    // meridional footprint with a wrapped triangular filter before sampling
    // the tangent mesh. Two sliding box filters cost O(columns) per row.
    template<int cols,int rows,class T>
    static void filterCaps(std::vector<T>& data,bool reflectance) {
        std::vector<float> row(cols),scratch(cols);
        for (int j=0;j<rows;++j) {
            const double polar=(std::min(j,rows-1-j)+.5)*pi/rows;
            if (polar>=pi/6) continue;
            const int radius=std::min(cols/2-1,int(.5/std::sin(polar)));
            T* src=data.data()+j*cols;
            std::copy_n(src,cols,row.begin());
            for (int pass=0;pass<2;++pass) {
                double sum=0;
                for (int k=-radius;k<=radius;++k) sum+=row[(cols+k)%cols];
                for (int i=0;i<cols;++i) {
                    scratch[i]=float(sum/(2*radius+1));
                    sum+=row[(i+radius+1)%cols]-row[(cols+i-radius)%cols];
                }
                row.swap(scratch);
            }
            // The optical mosaic contains alternating dark and exposed
            // longitude sectors around the poles. Where its coverage is
            // unreliable, fade to the local mean reflectance of the cap.
            // Retain the LOLA terrain and its real relief all the way in.
            const float t=std::clamp(float((polar*180/pi-2.)/5.),0.f,1.f);
            const float blend=reflectance ? t*t*(3-2*t) : 1.f;
            const float mean=reflectance ? float(std::accumulate(row.begin(),row.end(),0.)/cols) : 0.f;
            for (int i=0;i<cols;++i) src[i]=T(std::lround(mean+blend*(row[i]-mean)));
        }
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
        // Bilinear latitude creates steps in the normals at every parallel.
        // On the polar cap reconstruct the meridional derivative continuously
        // with a cubic B-spline, reflecting across the pole and rotating
        // longitude by pi to reach the opposite half of the same cap.
        const double edge=std::min(y+.5,rows-.5-y);
        if (caps && edge<rows/18.) {
            auto mirrored=[&](int j) {
                if (j>=0 && j<rows) return row(j);
                const int k=j<0 ? -j-1 : 2*rows-1-j;
                const T* p=q.data()+k*cols;
                const int l=(i+cols/2)%cols;
                return float(p[l]+(p[(l+1)%cols]-p[l])*u);
            };
            const int k=int(std::floor(y));
            const float f=float(y-k),g=1.f-f;
            const float cubic=(g*g*g*mirrored(k-1)+(4-6*f*f+3*f*f*f)*mirrored(k)
                +(4-6*g*g+3*g*g*g)*mirrored(k+1)+f*f*f*mirrored(k+2))/6.f;
            const float centre=std::min(float(edge)*2,1.f);
            const float value=std::lerp((*caps)[y>rows/2],cubic,centre*centre*(3-2*centre));
            const float t=std::clamp(float(5.-90.*edge/rows),0.f,1.f);
            return std::lerp(first+(row(d)-first)*float(y-b),value,t*t*(3-2*t));
        }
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
        filterCaps<w,h>(global,false);
        filterCaps<cw,ch>(map,true);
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
