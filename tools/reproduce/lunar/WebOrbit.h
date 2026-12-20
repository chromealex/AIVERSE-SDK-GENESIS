#pragma once
// GPU-TWIN: exempt — WebGL asset decoding and progressive texture upload.
// The preview stays live until every texel has a valid source. Fill one
// page per frame from the small GLB or the requested high resolution JPEG.
namespace lunar::flight {
struct OrbitNormals {
    aiverse::gfx::TextureHandle atlas{};
    int w=0,h=0,slot=-1,next=0;
    uint32_t loaded=0;
    std::vector<uint8_t> preview;
    uint64_t fence=0;
    bool disabled=false;
    void capture(const aiverse::render::Model& m) {
        slot=m.materials.front().normalTex;
        if (slot<0) return;
        const auto& im=m.images.at(slot);
        w=im.width; h=im.height;
        preview=im.sharedRgba ? *im.sharedRgba : im.rgba;
        if (!w || !h || preview.size()!=size_t(w)*h*4) slot=-1;
    }
    void update(aiverse::gfx::Device& dev,const WebLocation& loc,double d) {
        using namespace aiverse;
        if (disabled || slot<0) return;
        // Avoid multiple full-size texture versions in flight on tiled GPUs.
        if (fence) {
            if (!dev.resourceRetirementComplete(fence)) return;
            dev.endResourceRetirement(fence);
            fence=0;
        }
        const int id=EM_ASM_INT({return Module['orbitTile']($0,$1,$2);},
                                loc.lat/WebLocation::rad,loc.lon/WebLocation::rad,d);
        if (!atlas.id) {
            gfx::TextureDesc desc;
            desc.width=8192; desc.height=4096; desc.repeat=true; desc.mipLevels=11;
            desc.label="Lunar orbital relief";
            atlas=dev.createTexture(desc);
            if (!atlas.id) {
                disabled=true;
                if(id>=0) EM_ASM({Module['orbitTaken']($0,0);},id);
                return;
            }
        }
        while(next<32 && (loaded&(1u<<next))) ++next;
        if(next==32 && !preview.empty()) std::vector<uint8_t>().swap(preview);
        if (id<0 && next==32) return;
        const int tile=id<0?next:id;
        gfx::TextureUploadDesc u;
        u.x=1024*(tile%8); u.y=1024*(tile/8);
        u.width=u.height=1024; u.rowPitchBytes=4096;
        render::Image page;
        if (id>=0) {
            std::ifstream f("/orbit.jpg",std::ios::binary);
            std::string bytes(std::istreambuf_iterator<char>(f),{});
            if(render::decodeImage(bytes,page) && page.width==1024 && page.height==1024 &&
               page.rgba.size()==4194304) u.data=page.rgba.data();
        } else {
            page.rgba.resize(4194304);
            for(int y=0;y<1024;++y) {
                auto src=preview.data()+4*w*((u.y+y)*h/4096);
                auto dst=page.rgba.data()+4096*y;
                for(int x=0;x<1024;++x) std::memcpy(dst+4*x,src+4*((u.x+x)*w/8192),4);
            }
            u.data=page.rgba.data();
        }
        // Upload only this page and its own mip pyramid. Regenerating
        // the entire 8K texture per JPEG churns transient driver memory.
        bool ok=u.data && dev.updateTextureRegion(atlas,u);
        auto* rgba=page.rgba.data();
        for (int n=1024;ok && n>1;n/=2) {
            for (int y=0;y<n/2;++y) for (int x=0;x<n/2;++x) {
                const auto* src=rgba+8*(y*n+x);
                auto* dst=rgba+4*(y*(n/2)+x);
                for(int c=0;c<4;++c)
                    dst[c]=uint8_t((src[c]+src[4+c]+src[4*n+c]+src[4*n+4+c]+2)/4);
            }
            ++u.mipLevel;
            u.x/=2; u.y/=2; u.width=u.height=n/2; u.rowPitchBytes=2*n;
            ok=dev.updateTextureRegion(atlas,u);
        }
        if(ok) fence=dev.beginResourceRetirement();
        if(id>=0) {
            if(ok) loaded|=1u<<id;
            EM_ASM({Module['orbitTaken']($0,$1);},id,int(ok));
        } else if (ok) ++next;
        else disabled=true;
    }
    void bind(aiverse::render::Model& model) const {
        if (next==32 && loaded && slot>=0 && size_t(slot)<model.images.size()) {
            auto& im=model.images[slot];
            im.tex=atlas; im.width=8192; im.height=4096; im.borrowedTexture=true;
        }
    }
};
}
