// GPU-TWIN: exempt — static presentation vertex attributes and material setup.
#pragma once
#include "engine/render/Model.h"
#include <algorithm>
#include <cmath>

namespace lunar::flight {
// One metre-space chart, including the vertices shared by adjacent rings.
// Vary the Jacobian without splitting or wrapping triangles at tile edges.
inline void terrainUV(aiverse::render::ModelVertex& v) {
    namespace r=aiverse::render;
    const double x=v.pos.x,z=v.pos.z;
    double u=.932*x+.362*z,w=.932*z-.362*x;
    double ux=.932,uz=.362,wx=-.362,wz=.932;
    for (double size=1.7;size<=500000.;size*=5.137) {
        const double a=(.92*x+.53*z)/size+size;
        const double b=(.81*z-.56*x)/size+.8*size;
        u+=.074*size*(std::sin(a)-std::sin(size));
        w+=.074*size*(std::sin(b)-std::sin(.8*size));
        ux+=.074*.92*std::cos(a); uz+=.074*.53*std::cos(a);
        wx-=.074*.56*std::cos(b); wz+=.074*.81*std::cos(b);
    }
    v.uv={float(u),float(w)};
    const auto t=r::normalize(r::cross(v.nrm,r::float3{float(wx),0,float(wz)}));
    v.tangent={t.x,t.y,t.z,ux*wz-uz*wx>0?-1.f:1.f};
}

// Keep both chart scales fixed in metres throughout each overlap.
// Both passes use the exact same STRATA selection and vertex buffer.
struct SurfaceCharts {
    std::vector<aiverse::render::Material> fine,coarse;
    float weight=0;
    void configure(const aiverse::render::Model& model,double d) {
        namespace r=aiverse::render;
        const double ratio=2.37;
        // Keep the near field at subpixel to pixel scale rather than
        // stretching a single 3.2 mm texel across several screen pixels.
        // Settle on the 251 km chart before the globe overlaps the
        // ground. Two transparent shells sort by object, not by pixel:
        // a second chart above the ground could obscure the entire globe.
        const double octave=std::clamp(std::log(d/.019)/std::log(ratio),0.,19.);
        const int level=int(octave);
        const float u=float(octave-level);
        weight=u*u*(3.f-2.f*u);
        auto chart=[&](auto& materials,int index) {
            materials=model.materials;
            auto& m=materials.front();
            const float scale=float(1./(.0138*std::pow(ratio,index)));
            m.uvScale={scale,scale};
            m.uvOffset={float(std::fmod(.5+index*.381966,1.)),float(std::fmod(.5+index*.754878,1.))};
            m.normalScale=index<6 ? 1.05f : .86f;
        };
        chart(fine,level);
        if (weight>.001f) {
            chart(coarse,level+1);
            auto& mat=coarse.front();
            mat.alpha=r::AlphaMode::Blend;
            mat.baseColor.w=std::min(weight,.985f);
            mat.castShadow=false;
        }
    }
};
}
