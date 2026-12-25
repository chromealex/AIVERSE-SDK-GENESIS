// GPU-TWIN: exempt — static presentation mesh authoring for the lunar fly-in.
#pragma once
#include "WebAtlas.h"
#include "WebBudget.h"
#include "WebCraters.h"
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
    float heightAt(Point p,float dem,double spacing,float* tone=nullptr) const {
        const auto field=WebCraters::at(p.x,p.y,p.z,spacing);
        float h=dem+field.height,open=1;
        // Only the authored Apollo patch is level under the LM. Its
        // footprint is geographically fixed even when viewed off-centre.
        const double q=apollo.cl*p.x+apollo.sl*p.z;
        if (apollo.cp*q+apollo.sp*p.y>.99999998) {
            const double e=R*(apollo.cl*p.z-apollo.sl*p.x);
            const double s=R*(apollo.sp*q-apollo.cp*p.y);
            // Keep the low-relief landing raster across the instrument field.
            // A broad apron avoids a steep shelf where the synthetic
            // regional height field resumes outside Tranquility Base.
            const float blend=open=smooth((float(std::hypot(e,s))-60)/260);
            if (blend<1) h+=(1-blend)*(apHeight+ApolloGrid::instance().height(e,s)-h);
        }
        if(tone)*tone=1+(field.tone-1)*open;
        return h;
    }
public:
    double datum() const { return reference; }
    MareSurface(double lat,double lon):frame(lat,lon) {
        const auto site=apollo.direction(0,1,0);
        apHeight=WebAtlas::sample(apLat,apLon).height+WebCraters::at(site.x,site.y,site.z,WebCraters::spacing(0)).height;
        reference=heightAt(frame.direction(0,1,0),WebAtlas::sample(lat,lon).height,WebCraters::spacing(0));
    }
    struct Sample { float height,tint; };
    Sample sample(double x,double z) const {
        const double r=R+reference,d2=x*x+z*z;
        const double up=std::sqrt(r*r-d2);
        const auto p=frame.direction(x/r,up/r,z/r);
        const auto data=WebAtlas::sampleXYZ(p.x,p.y,p.z);
        float tone=1;
        const double h=heightAt(p,data.height,WebCraters::spacing(std::sqrt(d2)),&tone);
        // Rationalized sphere sag avoids near-surface cancellation.
        const double radius=R+h;
        const float y=float(h-reference-d2/(radius+std::sqrt(radius*radius-d2)));
        return {y,std::clamp(tone*data.albedo/.62f,.045f,1.f)};
    }
};

} // namespace lunar::flight
