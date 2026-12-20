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
    // A grazing screen pixel covers orders of magnitude more soil than
    // a pixel looking straight down. Ordinary box mips of the landing map
    // average to flat grey. Build a band-limited slope and pigment pyramid:
    // each level retains the next larger population of fines. The RHI
    // trilinear sampler selects the footprint separately for each fragment.
    static constexpr int side=512;
    aiverse::render::Image dust,slope,regional;
    int first=-1;
    void release(aiverse::gfx::Device& dev) {
        for (auto* image:{&dust,&slope,&regional}) {
            if (image->tex.valid()) dev.destroyTexture(image->tex);
            *image={};
        }
        first=-1;
    }
    void attach(aiverse::gfx::Device& dev,aiverse::render::Model& model) {
        namespace gfx=aiverse::gfx;
        if (!dust.tex.valid()) {
            gfx::TextureDesc desc{};
            desc.width=desc.height=side;
            desc.repeat=true;
            desc.mipLevels=10;
            dust.name="Lunar sediment reflectance";
            slope.name="Lunar sediment slope";
            regional.name="Lunar regional reflectance";
            for (auto* image:{&dust,&slope,&regional}) {
                if (image==&regional) {
                    desc.width=desc.height=side/2;
                    desc.mipLevels=9;
                }
                desc.label=image->name.c_str();
                image->tex=dev.createTexture(desc);
                if (!image->tex.valid()) { release(dev); return; }
                image->width=image->height=desc.width;
                image->borrowedTexture=true;
            }
            std::vector<uint8_t> color(4*side*side),normal(color.size());
            gfx::TextureUploadDesc upload{};
            for (int n=side;n>0;n/=2,++upload.mipLevel) {
                auto noise=[n](int x,int y,uint32_t salt) {
                    uint32_t v=uint32_t(x&(n-1))*0x632be5abu+uint32_t(y&(n-1))*0x85157af5u+salt;
                    v^=v>>16; v*=0x7feb352du; v^=v>>15; v*=0x846ca68bu;
                    return float(v>>8)/8388608.f-1.f;
                };
                const auto salt=uint32_t(n)*0x9e3779b9u;
                // Never repeat the final handful of texels down a long
                // grazing ray. Hand off unresolved frequencies to the wider
                // chart before the mip becomes an identifiable lattice.
                const float amplitude=std::clamp((n-8)*(.99f/32),0.f,1.f)*
                    (n>=512 ? .45f : n>=256 ? .83f : 1.22f);
                for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
                    const auto k=4*(i+n*j);
                    const float h=noise(i,j,salt);
                    const float l=noise(i-1,j,salt),r=noise(i+1,j,salt);
                    const float a=noise(i,j-1,salt),b=noise(i,j+1,salt);
                    const float stain=noise(i,j,salt^0x3478319bu);
                    const float pigment=amplitude*(39*h+24*stain+8*(l+r+a+b));
                    color[k]=color[k+1]=color[k+2]=uint8_t(std::clamp(153+pigment,60.f,255.f));
                    color[k+3]=255;
                    const float scale=amplitude*(.23f+.058f*stain);
                    const auto v=aiverse::render::normalize(aiverse::render::float3{scale*(l-r),scale*(a-b),1});
                    normal[k]=uint8_t(127.5f*(1+v.x));
                    normal[k+1]=uint8_t(127.5f*(1+v.y));
                    normal[k+2]=uint8_t(127.5f*(1+v.z));
                    normal[k+3]=255;
                }
                upload.width=upload.height=n;
                upload.rowPitchBytes=4*n;
                upload.data=color.data();
                if (!dev.updateTextureRegion(dust.tex,upload)) { release(dev); return; }
                if (n<side) {
                    // The distant DEM already supplies the primary albedo.
                    // Keep the unresolved regional relief low contrast.
                    for (int j=0;j<n*n*4;j+=4)
                        color[j]=color[j+1]=color[j+2]=uint8_t(204+.20f*(color[j]-153));
                    auto region=upload;
                    --region.mipLevel;
                    if (!dev.updateTextureRegion(regional.tex,region)) { release(dev); return; }
                }
                upload.data=normal.data();
                if (!dev.updateTextureRegion(slope.tex,upload)) { release(dev); return; }
            }
        }
        first=int(model.images.size());
        model.images.push_back(dust);
        model.images.push_back(slope);
        model.images.push_back(regional);
    }

    void configure(const aiverse::render::Model& model,double d) {
        namespace r=aiverse::render;
        constexpr double ratio=2.37;
        // Two fixed physical scales near the ground, both visible in one
        // frame. The 2 m chart covers the transition from the powder bed.
        // The 144 m chart survives much farther down a grazing ray. Move
        // to the existing regional sequence by the sixth octave.
        const double octave=std::clamp(std::log(d/.019)/std::log(ratio),0.,18.);
        const bool local=first>=0 && octave<6;
        const int level=local ? 5 : int(octave);
        const float u=local ? float(std::clamp((octave-3.)/3.,0.,1.)) : float(octave-level);
        weight=u*u*(3.f-2.f*u);
        if (local) weight=.46f*(1.f-weight);
        auto chart=[&](auto& materials,int index) {
            materials=model.materials;
            auto& m=materials.front();
            // Hand the 2 m chart to the first regular octave, preserving
            // its exact scale and phase. A dominant 144 m map at walking
            // height would leave very few texels on nearby ground.
            const double width=local && index==6 ? 144. :
                index==6 || (local && index==5) ? 2. : .0138*std::pow(ratio,index);
            if (!local && index==6) index=5;
            const float scale=float(1./width);
            m.uvScale={scale,scale};
            m.uvOffset={float(std::fmod(.5+index*.381966,1.)),float(std::fmod(.5+index*.754878,1.))};
            m.normalScale=index<6 ? 1.05f : .86f;
            if (first>=0 && (index<=6 || index>=15)) {
                m.baseTex=index<7 ? first : first+2;
                m.normalTex=first+1;
                m.normalScale=index<7 ? 1.25f : .14f;
            }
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
