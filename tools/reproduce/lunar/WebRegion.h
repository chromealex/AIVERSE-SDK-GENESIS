// GPU-TWIN: exempt — static presentation mesh authoring for the lunar fly-in.
#pragma once
#include "WebAtlas.h"
#include "WebBudget.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <vector>

namespace lunar::flight {
// The local relief raster is anchored to Apollo, not to the camera.
class ApolloGrid {
    std::vector<int16_t> relief;
public:
    static constexpr int n=513;
    std::vector<float> axis;
    static const ApolloGrid& instance() {
        static const ApolloGrid grid;
        return grid;
    }
    ApolloGrid() {
        std::ifstream input("landing.bin",std::ios::binary);
        axis.resize(n);
        relief.resize(n*n);
        if (!input.read(reinterpret_cast<char*>(axis.data()),n*sizeof(float)) ||
            !input.read(reinterpret_cast<char*>(relief.data()),n*n*sizeof(int16_t)) ||
            input.peek()!=std::char_traits<char>::eof() || axis.front()!=-768 || axis.back()!=768) {
            axis.clear();
            return;
        }
        for (int i=1;i<n;++i) if (!(axis[i]>axis[i-1])) { axis.clear(); return; }
    }
    float height(double x,double z) const {
        auto cell=[&](double v) {
            const int upper=int(std::upper_bound(axis.begin(),axis.end(),v)-axis.begin());
            return std::clamp(upper,1,n-1)-1;
        };
        const int i=cell(x),j=cell(z),a=i+n*j;
        const double s=(x-axis[i])/(axis[i+1]-axis[i]);
        const double t=(z-axis[j])/(axis[j+1]-axis[j]);
        const double mm=s+t<=1 ? relief[a]*(1-s-t)+relief[a+1]*s+relief[a+n]*t :
            relief[a+n+1]*(s+t-1)+relief[a+1]*(1-t)+relief[a+n]*(1-s);
        return float(.002*mm);
    }
};

// East/up/south orthographic patch in the same frame as WebLocation.
// The reference sphere and procedural detail both use double precision:
// a float Moon-centred position loses centimetres at the surface.
class MareSurface {
    static constexpr double R=1737400.,rad=.017453292519943295;
    static constexpr double apLat=.67416*rad,apLon=23.47314*rad;
    struct Point { double x,y,z; };
    struct Frame {
        double sl,cl,sp,cp;
        Frame(double lat,double lon):sl(std::sin(lon)),cl(std::cos(lon)),
            sp(std::sin(lat)),cp(std::cos(lat)) {}
        Point direction(double east,double up,double south) const {
            const double q=cp*up+sp*south;
            return {cl*q-sl*east,sp*up-cp*south,sl*q+cl*east};
        }
    };
    Frame frame,apollo{apLat,apLon};
    double reference=0;
    float apHeight=0;
    static float smooth(float u) {
        u=std::clamp(u,0.f,1.f);
        return u*u*(3-2*u);
    }
    static uint32_t mix(uint32_t x) {
        x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu;
        return x^(x>>16);
    }
    // Slice a fixed 3D field with the lunar sphere. No longitude seam,
    // polar singularity, location-specific seed or screen-space origin.
    static float detail(Point p,uint32_t level=1,uint32_t last=8,double size=3.) {
        float h=0;
        for (;level<=last;++level,size*=3.) {
            const double x=p.x*(R/size),y=p.y*(R/size),z=p.z*(R/size);
            const int a=int(std::floor(x)),b=int(std::floor(y)),c=int(std::floor(z));
            const float u=float(x-a),v=float(y-b),w=float(z-c);
            const uint32_t key=uint32_t(a)*0xd192ed03u+uint32_t(b)*0x94d049bbu+
                               uint32_t(c)*0x369dea0fu+level*0x9e3779b9u;
            float relief=0;
            // Each support fits within one cell of its corner, including
            // the jittered centre and ejecta rim. Eight neighbours suffice.
            for (int i=0;i<8;++i) {
                const int ix=i&1,iy=(i>>1)&1,iz=i>>2;
                const auto bits=mix(key+ix*0xd192ed03u+iy*0x94d049bbu+iz*0x369dea0fu);
                const float dx=u-ix+(float(bits&255)-127.5f)*.00265f;
                const float dy=v-iy+(float((bits>>8)&255)-127.5f)*.00265f;
                const float dz=w-iz+(float((bits>>16)&255)-127.5f)*.00265f;
                const float r=.17f+.0085f*float(bits>>27);
                const float d2=dx*dx+dy*dy+dz*dz;
                if (d2>=2.25f*r*r) continue;
                // Eroded bowls have continuous slopes at the floor,
                // crest and apron. Break the circular silhouette gently.
                float q=d2/(r*r)*(1+.075f*std::sin(12*dx+7*dy-15*dz));
                // Sub-grid wall slumps and terraces in the large secondary
                // bowls. Warp only the flanks, leaving floor and apron fixed.
                if(level>=6 && q>.12f && q<1.98f) {
                    const float flank=smooth((q-.12f)*3.f)*smooth((1.98f-q)*2.f);
                    const float sector=std::sin(25*dx-18*dy+13*dz);
                    const float fault=std::sin(46*dz+21*dy+32*dx+sector);
                    q+=flank*(.070f*sector+.035f*fault+.024f*std::sin(17*q+2*sector));
                }
                const float bowl=1-smooth(q/1.26f);
                const float rim=smooth((q-.54f)/.65f)*(1-smooth((q-1.19f)/.86f));
                const float depth=(level>=7?.109f:.128f)-.008f*((bits>>24)&7);
                relief+=r*depth*(.21f*rim-bowl);
            }
            const double phase=(level&1)?3.1*x-2.4*y+1.9*z:1.6*x+3.3*y-2.5*z;
            relief+=.004f*float(std::sin(phase+level));
            h+=float(size)*relief;
        }
        return h;
    }
    float heightAt(Point p,float dem) const {
        float h=dem+detail(p);
        // Only the authored Apollo patch is level under the LM. Its
        // footprint is geographically fixed even when viewed off-centre.
        const double q=apollo.cl*p.x+apollo.sl*p.z;
        if (apollo.cp*q+apollo.sp*p.y>.99999998) {
            const double e=R*(apollo.cl*p.z-apollo.sl*p.x);
            const double s=R*(apollo.sp*q-apollo.cp*p.y);
            // Keep the low-relief landing raster across the instrument field.
            // A broad apron avoids a steep shelf where the synthetic
            // regional height field resumes outside Tranquility Base.
            const float blend=smooth((float(std::hypot(e,s))-60)/260);
            if (blend<1) h+=(1-blend)*(apHeight+ApolloGrid::instance().height(e,s)-h);
        }
        return h;
    }
public:
    double datum() const { return reference; }
    MareSurface(double lat,double lon):frame(lat,lon) {
        apHeight=WebAtlas::sample(apLat,apLon).height+detail(apollo.direction(0,1,0));
        reference=heightAt(frame.direction(0,1,0),WebAtlas::sample(lat,lon).height);
    }
    struct Sample { float height,tint; };
    Sample sample(double x,double z) const {
        const double r=R+reference,d2=x*x+z*z;
        const double up=std::sqrt(r*r-d2);
        const auto p=frame.direction(x/r,up/r,z/r);
        const auto data=WebAtlas::sampleXYZ(p.x,p.y,p.z);
        double h=heightAt(p,data.height);
        // Metre and half-metre bowls between the resolved craters and the
        // gravel. Fade them out where the core grid gets wider than a bowl.
        if (WebBudget::phone()) {
            const float near=1-smooth(float((std::sqrt(d2)-14.)/34.));
            if (near>0) h+=near*(.8f*detail(p,9,9,1.9)+.7f*detail(p,10,10,1.1));
        }
        // Rationalized sphere sag avoids near-surface cancellation.
        const double radius=R+h;
        const float y=float(h-reference-d2/(radius+std::sqrt(radius*radius-d2)));
        return {y,std::clamp(data.albedo/.62f,.045f,1.f)};
    }
};

} // namespace lunar::flight
