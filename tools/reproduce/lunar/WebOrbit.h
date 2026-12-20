#pragma once
// GPU-TWIN: exempt — WebGL asset decoding and progressive texture upload.
// The preview stays live until every texel has a valid source. Fill one
// page per frame from the small GLB or the requested high resolution JPEG.
namespace lunar::flight {
struct OrbitNormals {
    aiverse::gfx::TextureHandle atlas{},colorAtlas{};
    int w=0,h=0,slot=-1,next=0,colorSlot=-1,cw=0,ch=0;
    uint32_t loaded=0;
    std::vector<uint8_t> preview,colorPreview;
    uint64_t fence=0;
    bool disabled=false;
    void capture(const aiverse::render::Model& m) {
        slot=m.materials.front().normalTex;
        colorSlot=m.materials.front().baseTex;
        if (slot<0 || colorSlot<0) { slot=colorSlot=-1; return; }
        const auto& base=m.images.at(colorSlot);
        cw=base.width; ch=base.height;
        colorPreview=base.sharedRgba ? *base.sharedRgba : base.rgba;
        if (!cw || !ch || colorPreview.size()!=size_t(cw)*ch*4) { slot=colorSlot=-1; return; }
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
            // Renderer reconstructs positive Z from XY just like a BC5 normal.
            desc.format=gfx::PixelFormat::RG8;
            atlas=dev.createTexture(desc);
            desc.width=6144; desc.height=3072; desc.mipLevels=9;
            desc.format=gfx::PixelFormat::RGBA8;
            desc.label="Lunar LROC albedo";
            colorAtlas=dev.createTexture(desc);
            if (!atlas.id || !colorAtlas.id) {
                disabled=true;
                if(id>=0) EM_ASM({Module['orbitTaken']($0,0);},id);
                return;
            }
        }
        while(next<32 && (loaded&(1u<<next))) ++next;
        if(next==32 && !preview.empty()) {
            std::vector<uint8_t>().swap(preview);
            std::vector<uint8_t>().swap(colorPreview);
        }
        if (id<0 && next==32) return;
        const int tile=id<0?next:id;
        const bool ok=upload(dev,atlas,tile,id>=0,preview,w,h,1024,2) &&
                      upload(dev,colorAtlas,tile,id>=0,colorPreview,cw,ch,768,4);
        fence=dev.beginResourceRetirement();
        if(id>=0) {
            if(ok) loaded|=1u<<id;
            EM_ASM({Module['orbitTaken']($0,$1);},id,int(ok));
        } else if (ok) ++next;
        else disabled=true;
    }
    static bool upload(aiverse::gfx::Device& dev,aiverse::gfx::TextureHandle texture,
                       int tile,bool detail,const std::vector<uint8_t>& pixels,
                       int width,int height,int edge,int channels) {
        using namespace aiverse;
        gfx::TextureUploadDesc u;
        u.x=edge*(tile%8); u.y=edge*(tile/8);
        u.width=u.height=edge; u.rowPitchBytes=edge*channels;
        render::Image page;
        if (detail) {
            std::ifstream f(channels==2?"/orbit.jpg":"/color.jpg",std::ios::binary);
            std::string bytes(std::istreambuf_iterator<char>(f),{});
            if(!render::decodeImage(bytes,page) || page.width!=edge || page.height!=edge ||
               page.rgba.size()!=size_t(edge)*edge*4) return false;
            if(channels==2) for(int i=0;i<edge*edge;++i) {
                page.rgba[2*i]=page.rgba[4*i];
                page.rgba[2*i+1]=page.rgba[4*i+1];
            }
        } else {
            page.rgba.resize(edge*edge*channels);
            for(int y=0;y<edge;++y) {
                auto src=pixels.data()+4*width*((u.y+y)*height/(4*edge));
                auto dst=page.rgba.data()+edge*channels*y;
                for(int x=0;x<edge;++x)
                    std::memcpy(dst+channels*x,src+4*((u.x+x)*width/(8*edge)),channels);
            }
        }
        auto* data=page.rgba.data();
        u.data=data;
        if(!dev.updateTextureRegion(texture,u)) return false;
        // The last independent mip is 1x1 for relief or 3x3 for colour.
        for(int n=edge;n%2==0;n/=2) {
            for(int y=0;y<n/2;++y) for(int x=0;x<n/2;++x) {
                const auto* src=data+2*channels*(y*n+x);
                auto* dst=data+channels*(y*(n/2)+x);
                for(int c=0;c<channels;++c)
                    dst[c]=uint8_t((src[c]+src[channels+c]+src[channels*n+c]+src[channels*n+channels+c]+2)/4);
            }
            ++u.mipLevel;
            u.x/=2; u.y/=2; u.width=u.height=n/2; u.rowPitchBytes=channels*n/2;
            if(!dev.updateTextureRegion(texture,u)) return false;
        }
        return true;
    }
    void bind(aiverse::render::Model& model) const {
        if (next==32 && loaded && slot>=0 && size_t(slot)<model.images.size() &&
            size_t(colorSlot)<model.images.size()) {
            auto& im=model.images[slot];
            im.tex=atlas; im.width=8192; im.height=4096; im.borrowedTexture=true;
            im.gpuNormalXY=true;
            auto& base=model.images[colorSlot];
            base.tex=colorAtlas; base.width=6144; base.height=3072; base.borrowedTexture=true;
        }
    }
};
}
