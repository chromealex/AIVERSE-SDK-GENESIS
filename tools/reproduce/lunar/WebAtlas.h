// GPU-TWIN: exempt — static presentation atlas decoding and mesh import.
// Raster conventions and source products are specified in web_atlas.py.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <numbers>
#include <numeric>
#include <vector>

namespace lunar::flight {
// A shared derivative at each DEM sample keeps neighbouring slopes
// continuous under low-angle light. Limit tangents at extrema to avoid
// adding a ridge around a crater or cutting below its measured floor.
inline float heightSegment(float a,float b,float c,float d,float t) {
    auto tangent=[](float x,float y) {
        return x*y>0.f ? 2.f*x*y/(x+y) : 0.f;
    };
    const float l=tangent(b-a,c-b),r=tangent(c-b,d-c);
    return b+t*(l+t*(3.f*(c-b)-2.f*l-r+t*(l+r-2.f*(c-b))));
}

template<int cols,int rows,bool global>
float sampleHeight(const std::vector<int16_t>& q,double x,double y,
                   const std::array<float,2>* caps=nullptr) {
    const int i=int(std::floor(x)),j=int(std::floor(y));
    const float u=float(x-i),v=float(y-j);
    auto row=[&](int k) {
        int start=i;
        if constexpr(global) {
            if (k<0 || k>=rows) {
                k=k<0 ? -1-k : 2*rows-1-k;
                start+=cols/2;
            }
        } else k=std::clamp(k,0,rows-1);
        const auto* p=q.data()+k*cols;
        auto get=[&](int a) {
            if constexpr(global) return p[(start+a+cols)%cols];
            else return p[std::clamp(start+a,0,cols-1)];
        };
        return heightSegment(get(-1),get(0),get(1),get(2),u);
    };
    const float h=heightSegment(row(j-1),row(j),row(j+1),row(j+2),v);
    if constexpr(global) {
        const float t=std::clamp(float(2*std::min(y+.5,rows-.5-y)),0.f,1.f);
        if(t<1 && caps) return std::lerp((*caps)[y>rows/2],h,t*t*(3-2*t));
    }
    return h;
}

class WebAtlas {
    static constexpr int w=5760,h=2880,cw=1920,ch=960,n=1025,c=456;
    static constexpr double pi=std::numbers::pi;
    static inline std::vector<int16_t> globe,crater;
    static inline std::vector<uint8_t> colour,localColour;
    static inline std::array<float,2> poleHeight{},poleColour{};

    static bool decode(std::ifstream& in,std::vector<int16_t>& out,int cols,int rows,int step) {
        const int count=rows*cols;
        // The low and high byte planes follow each other. Read one row of
        // both at a time instead of holding a second copy of the raster.
        std::vector<uint8_t> bytes(2*cols);
        const auto start=in.tellg();
        out.resize(count);
        for (int j=0,k=0;j<rows;++j) {
            for (int plane=0;plane<2;++plane) {
                in.seekg(start+std::streamoff(j*cols+plane*count));
                if (!in.read(reinterpret_cast<char*>(bytes.data()+plane*cols),cols)) return false;
            }
            int value=0;
            for (int i=0;i<cols;++i,++k) {
                const int code=bytes[i]+256*bytes[i+cols];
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
        if (!in.read(magic,8) || !std::equal(magic,magic+8,"LATLAS02")) return false;
        std::vector<int16_t> global,local;
        std::vector<uint8_t> map(cw*ch),inset(c*c);
        if (!decode(in,global,w,h,8) || !decode(in,local,n,n,2) ||
            !in.read(reinterpret_cast<char*>(map.data()),map.size()) ||
            !in.read(reinterpret_cast<char*>(inset.data()),inset.size()) ||
            in.peek()!=std::char_traits<char>::eof()) return false;
        in.close();
        // The decoded rasters replace the 37 MB download in MEMFS.
        std::remove("atlas.bin");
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
        float z=sampleHeight<w,h,true>(globe,u*w-.5,v*h-.5,&poleHeight);
        float y=interpolate<cw,ch>(colour,u*cw-.5,v*ch-.5,&poleColour);
        const double dx=(u-.5)*360+20.08,dy=(v-.5)*180+9.62;
        const double edge=std::max(std::abs(dx),std::abs(dy));
        if (edge<3) {
            // Blend the outer quarter degree into LOLA. SLDEM samples include
            // both end vertices, whereas the LROC colour cells are centred.
            const float a=std::min(1.f,float((3-edge)*4)),t=a*a*(3-2*a);
            const double x=(dx+3)/6,s=(dy+3)/6;
            z+=t*(sampleHeight<n,n,false>(crater,x*(n-1),s*(n-1))-z);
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
