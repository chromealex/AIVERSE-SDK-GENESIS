// GPU-TWIN: exempt — presentation-only regolith surface for phone GPUs.
#pragma once
#include "engine/gfx/Gfx.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace lunar::flight {
// One tile of regolith relief: slope in RG, reflectance with cavity shading
// in B, height in A. The size distribution of clods and pits follows a power
// law, so the tile reads as soil at any width. The shader sums it at widths
// that differ by `ratio` and are fixed in metres. Zooming in adds narrower
// widths and leaves the wider ones where they are.
struct WebRegolith {
    static constexpr int side=1024;
    static constexpr float relief=64.f;     // texels spanned by the height channel
    static constexpr float steepest=2.f;    // slope at the ends of RG

    static std::vector<float> blur(const std::vector<float>& from,int radius) {
        std::vector<float> to(from.size()),line(side);
        auto pass=[&](const std::vector<float>& in,std::vector<float>& out,int step,int row) {
            const float inv=1.f/(2*radius+1);
            for(int j=0;j<side;++j) {
                float sum=0;
                for(int i=-radius;i<=radius;++i)sum+=in[(i&(side-1))*step+j*row];
                for(int i=0;i<side;++i) {
                    line[i]=sum*inv;
                    sum+=in[((i+radius+1)&(side-1))*step+j*row]-in[((i-radius)&(side-1))*step+j*row];
                }
                for(int i=0;i<side;++i)out[i*step+j*row]=line[i];
            }
        };
        pass(from,to,1,side);
        pass(to,to,side,1);
        return to;
    }

    static aiverse::gfx::TextureHandle create(aiverse::gfx::Device& dev) {
        constexpr int mask=side-1;
        const size_t area=size_t(side)*side;
        std::vector<float> h(area,0.f),tone(area,1.f);
        uint32_t state=0x5e7825abu;
        const auto random=[&] {
            state^=state<<13;state^=state>>17;state^=state<<5;
            return float(state>>8)/16777216.f;
        };
        const auto hash=[](uint32_t x) {
            x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;
            return float((x^(x>>16))&65535)/32767.5f-1.f;
        };
        // Rolling ground with amplitude close to the wavelength's power.
        for(int step=256;step>=2;step/=2) {
            const float amplitude=.052f*std::pow(float(step),.86f);
            const int cells=side/step;
            const auto value=[&](int i,int j){return hash(uint32_t((i&(cells-1))+cells*(j&(cells-1)))*0x9e3779b9u+uint32_t(step)*7919u);};
            for(int y=0;y<side;++y)for(int x=0;x<side;++x) {
                const int i=x/step,j=y/step;
                float s=float(x%step)/step,t=float(y%step)/step;
                s=s*s*(3-2*s);t=t*t*(3-2*t);
                h[x+side*y]+=amplitude*std::lerp(std::lerp(value(i,j),value(i+1,j),s),std::lerp(value(i,j+1),value(i+1,j+1),s),t);
            }
        }
        // Worn pits with a low rim.
        for(int k=0;k<150;++k) {
            const float r=7.f*std::pow(1.f-.985f*random(),-.5f),cx=side*random(),cy=side*random();
            const float depth=r*(.10f+.13f*random());
            for(int y=int(cy-1.7f*r);y<=cy+1.7f*r;++y)for(int x=int(cx-1.7f*r);x<=cx+1.7f*r;++x) {
                const float d=std::hypot(x-cx,y-cy)/r;
                const float bowl=d<1 ? -(1-d*d)*(1-.4f*d*d) : 0.f,rim=.26f*std::exp(-14.f*(d-1.04f)*(d-1.04f));
                h[(x&mask)+side*(y&mask)]+=depth*(bowl+rim);
            }
        }
        // Clods and grains, largest first. Each rests on the soil below it
        // and keeps one reflectance over its whole outline.
        const auto ground=blur(h,3);
        constexpr int clods=120000;
        for(int k=0;k<clods;++k) {
            const float r=std::min(9.f,1.25f*std::pow((k+.6f)/clods,-.31f));
            const float cx=side*random(),cy=side*random(),angle=6.2831853f*random();
            const float cs=std::cos(angle),sn=std::sin(angle),aspect=1.f+.7f*random();
            const float phase=6.2831853f*random(),lobe=.04f+.09f*random(),sharp=.3f+1.5f*random()*random();
            const float tiltX=.5f*(random()-.5f),tiltY=.5f*(random()-.5f),height=r*(.42f+.5f*random());
            // Bare grains differ in colour. Dust coats everything larger alike.
            const float shade=random(),bare=std::clamp((4.5f-r)/2.5f,0.f,1.f);
            const float light=1+(shade>.95f ? .55f : shade<.06f ? -.36f : .34f*shade-.17f)*(.22f+.78f*bare);
            const float base=ground[(int(cx)&mask)+side*(int(cy)&mask)];
            const int reach=int(1.35f*r+2);
            for(int y=int(cy)-reach;y<=int(cy)+reach;++y)for(int x=int(cx)-reach;x<=int(cx)+reach;++x) {
                const float dx=(x-cx)/r,dy=(y-cy)/r,u=cs*dx+sn*dy,v=(cs*dy-sn*dx)*aspect;
                const float d2=u*u+v*v;
                if(d2>1.7f)continue;
                const float theta=std::atan2(v,u);
                const float edge=1+lobe*std::sin(3*theta+phase)+.6f*lobe*std::sin(5*theta-2*phase);
                const float d=std::sqrt(d2)/edge;
                if(d>=1)continue;
                // From a rounded clod to a flat topped chip.
                const float cap=std::pow(1-std::pow(d,1.5f+sharp),.62f);
                const float rough=r>4 ? .055f*r*hash(uint32_t(x/2*7877+y/2*104729+k)) *(1-d) : 0.f;
                const float top=base+height*(cap*(1+tiltX*u+tiltY*v)-.22f)+rough;
                const size_t at=size_t(x&mask)+side*size_t(y&mask);
                if(top>h[at]) { h[at]=top;tone[at]=light; }
            }
        }
        for(uint32_t i=0;i<area;++i)h[i]+=.13f*hash(i*2654435761u);
        // Light reaches a hollow from a narrower part of the sky.
        {
            const auto near=blur(blur(h,3),3),wide=blur(blur(h,14),14);
            float mean=0;
            for(size_t i=0;i<area;++i) {
                const float open=1.f-.115f*std::max(0.f,near[i]-h[i])-.042f*std::max(0.f,wide[i]-h[i])
                                 +.02f*std::clamp(h[i]-near[i],0.f,3.f);
                tone[i]=(tone[i]+.09f*hash(uint32_t(i)*0x85157af5u))*std::clamp(open,.25f,1.2f);
                mean+=tone[i];
                h[i]-=.8f*wide[i];
            }
            mean/=float(area);
            for(auto& t:tone)t/=mean;
        }
        aiverse::gfx::TextureDesc desc{};
        desc.width=desc.height=side;
        desc.repeat=true;
        desc.mipLevels=11;
        desc.label="Lunar regolith relief";
        const auto texture=dev.createTexture(desc);
        if(!texture.valid())return texture;
        struct Texel { float x,y,tone,height; };
        std::vector<Texel> level(area);
        for(int y=0;y<side;++y)for(int x=0;x<side;++x) {
            const auto at=[&](int i,int j){return h[(i&mask)+side*(j&mask)];};
            level[x+side*y]={.5f*(at(x+1,y)-at(x-1,y)),.5f*(at(x,y+1)-at(x,y-1)),tone[x+side*y],at(x,y)};
        }
        std::vector<float>{}.swap(h);std::vector<float>{}.swap(tone);
        std::vector<uint8_t> bytes(4*area);
        const auto pack=[](float v){return uint8_t(std::clamp(v,0.f,1.f)*255.f+.5f);};
        aiverse::gfx::TextureUploadDesc upload{};
        for(int n=side;n>0;n/=2,++upload.mipLevel) {
            for(int i=0;i<n*n;++i) {
                const auto& t=level[i];
                bytes[4*i]=pack(.5f+t.x/(2*steepest));
                bytes[4*i+1]=pack(.5f+t.y/(2*steepest));
                bytes[4*i+2]=pack(.5f*t.tone);
                bytes[4*i+3]=pack(.5f+t.height/relief);
            }
            upload.width=upload.height=n;
            upload.rowPitchBytes=4*n;
            upload.data=bytes.data();
            if(!dev.updateTextureRegion(texture,upload)) { dev.destroyTexture(texture);return {}; }
            // Slopes average to the slope of the wider footprint.
            for(int y=0;y<n/2;++y)for(int x=0;x<n/2;++x) {
                const int k=2*(x+n*y);
                const auto a=level[k],b=level[k+1],c=level[k+n],d=level[k+n+1];
                level[x+n/2*y]={.25f*(a.x+b.x+c.x+d.x),.25f*(a.y+b.y+c.y+d.y),
                                .25f*(a.tone+b.tone+c.tone+d.tone),.25f*(a.height+b.height+c.height+d.height)};
            }
        }
        return texture;
    }

    // `p` is a chart in metres, `sun` the sun direction in its frame.
    // Returns slope in xy, reflectance in z and direct light in w.
    static constexpr const char* glsl=R"(
// Tile n is 204.8 m * RATIO^n wide and turned by n golden angles, so
// neighbouring widths share no axis. SPIN is one step of both.
const float RATIO=6.4;
const mat2 SPIN=mat2(-0.7373688,0.6754904,-0.6754904,-0.7373688);
// The phases keep every tile fixed to the ground when the landing frame moves.
vec2 phase(float n) { return u_phase[int(clamp(n,-11.0,4.0))+11].xy; }
// Clods and chips stay below a few metres. Craters carry the wider relief.
mediump float strength(float n) { return clamp(0.18-0.37*n,0.0,1.0); }
// Separate minerals show in sand. Coarser soil keeps one coat of dust.
mediump float mineral(float n) { return 1.0+clamp(-0.6*n-1.8,0.0,1.1); }
void layer(mat2 turn,vec2 p,float scale,float lod,float n,float w,inout mediump vec3 sum) {
    mediump float gain=w*strength(n);
    if(gain<=0.0)return;
    mediump vec4 t=textureLod(tex2,turn*p*scale+phase(n),lod);
    mediump vec2 g=t.xy*4.0-2.0;
    sum.xy+=(g*turn)*gain;
    sum.z*=max(0.15,1.0+gain*mineral(n)*(2.0*t.z-1.0));
}
// `foot` is the binary logarithm of the pixel footprint in metres.
mediump vec4 regolith(vec2 p,float foot,mediump vec3 sun) {
    // The narrowest tile in use spans 80 to 512 pixels.
    float x=(foot-1.3561438)*0.3734093,n=floor(x)+1.0,w=n-x;
    w=smoothstep(0.12,0.88,w);   // one octave step in four reads two tiles
    float angle=n*2.3999632,c=cos(angle),s=sin(angle),scale=exp2(-n*2.6780719)*0.0048828125;
    float lod=foot+log2(scale)+10.0;
    mat2 a=mat2(c,s,-s,c),b=SPIN*a;
    mediump vec3 sum=vec3(0.0,0.0,1.0);
    if(w>0.0)layer(a,p,scale,lod,n,w,sum);
    if(w<1.0)layer(SPIN*b,p,scale*0.0244140625,lod-5.3561438,n+2.0,1.0-w,sum);
    // The middle tile also casts: compare its height with the ray to the sun.
    mediump float gain=strength(n+1.0);
    if(gain<=0.0)return vec4(sum,1.0);
    vec2 uv=b*p*(scale*0.15625)+phase(n+1.0);
    float level=lod-2.6780719;
    mediump vec4 t=textureLod(tex2,uv,level);
    vec2 run=b*sun.xy;
    float l=max(length(run),1e-4);
    mediump float far=textureLod(tex2,uv+run*(0.009/l),level).a;
    mediump vec2 g=t.xy*4.0-2.0;
    sum.xy+=(g*b)*gain;
    sum.z*=max(0.15,1.0+gain*mineral(n+1.0)*(2.0*t.z-1.0));
    return vec4(sum,1.0-0.8*gain*smoothstep(0.0,0.0025,(far-t.a)*0.0625-0.009*sun.z/l));
}
)";
};
}
