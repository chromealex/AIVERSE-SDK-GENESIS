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
        const int id=EM_ASM_INT({return Module['orbitTile']($0,$1,$2);},
                                loc.lat/WebLocation::rad,loc.lon/WebLocation::rad,d);
        if (!atlas.id) {
            gfx::TextureDesc desc;
            desc.width=8192; desc.height=4096; desc.repeat=true; desc.mipmaps=true;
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
        const bool ok=u.data && dev.updateTextureRegion(atlas,u);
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
