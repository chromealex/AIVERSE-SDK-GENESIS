// GPU-TWIN: exempt — presentation-only relief shared by the terrain mesh and its shader.
#pragma once
#include "engine/gfx/Gfx.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace lunar::flight {
// One crater field on the whole Moon, cut by the sphere out of fixed 3D cells.
// Every crater has a place, size and age that depend on its cell alone, so it
// stays put at any distance and in any landing frame. The mesh carries the
// octaves its vertices resolve and the fragment shader adds the narrower ones.
// `share` splits each octave between them, and both halves always sum to one.
struct WebCraters {
    static constexpr int octaves=14;
    static constexpr double finest=.75;     // metres, width of a cell in octave 0
    static constexpr double moon=1737400.;
    // Distance between terrain vertices per metre from the landing point.
    inline static double pitch=.0105;
    static double spacing(double r) { return std::max(.15,pitch*r); }
    static float smooth(float u) {
        u=std::clamp(u,0.f,1.f);
        return u*u*(3-2*u);
    }
    static float share(double cell,double spacing) { return smooth(float((cell/spacing-10.)/15.)); }
    static uint32_t mix(uint32_t x) {
        x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu;
        return x^(x>>16);
    }
    struct Relief { float height=0,tone=1; };
    // `x,y,z` is a unit vector in the lunar frame.
    static Relief at(double x,double y,double z,double spacing) {
        Relief sum;
        double size=finest;
        for(int k=0;k<octaves;++k,size*=2) {
            const float part=share(size,spacing);
            if(part<=0)continue;
            const double X=x*(moon/size),Y=y*(moon/size),Z=z*(moon/size);
            const int a=int(std::floor(X)),b=int(std::floor(Y)),c=int(std::floor(Z));
            const float u=float(X-a),v=float(Y-b),w=float(Z-c);
            const uint32_t key=uint32_t(a)*0xd192ed03u+uint32_t(b)*0x94d049bbu+uint32_t(c)*0x369dea0fu+uint32_t(k+1)*0x9e3779b9u;
            const float U=smooth(u),V=smooth(v),W=smooth(w);
            float h=0,tone=0;
            for(int i=0;i<8;++i) {
                const int ix=i&1,iy=(i>>1)&1,iz=i>>2;
                const auto bits=mix(key+ix*0xd192ed03u+iy*0x94d049bbu+iz*0x369dea0fu);
                const uint32_t kind=bits*0x9e3779b1u;
                const float swell=float(kind&255u)/127.5f-1.f;
                h+=.022f*swell*(ix?U:1-U)*(iy?V:1-V)*(iz?W:1-W);
                const float dx=u-ix+(float(bits&255u)-127.5f)*.00265f;
                const float dy=v-iy+(float((bits>>8)&255u)-127.5f)*.00265f;
                const float dz=w-iz+(float((bits>>16)&255u)-127.5f)*.00265f;
                const float r=.17f+.0085f*float(bits>>27);
                const float d2=dx*dx+dy*dy+dz*dz;
                if(d2>=2.25f*r*r)continue;
                const float q=d2/(r*r)*(1+.075f*std::sin(12*dx+7*dy-15*dz));
                if(q>=2.25f)continue;
                const float fresh=smooth((float(kind>>24)/255.f-.76f)*5.f);
                const float worn=.035f+.095f*float((kind>>16)&255u)/255.f;
                const float soft=.21f*smooth((q-.54f)/.65f)*(1-smooth((q-1.19f)/.86f))-(1-smooth(q/1.26f));
                const float t=(2.25f-q)/1.25f;
                const float crisp=q<1 ? 1.2f*q-1 : .2f*t*t*t;
                h+=r*(worn*(1-fresh)*soft+.25f*fresh*crisp);
                tone+=fresh*(.13f*smooth(t)-.06f*(1-smooth(q*2.5f)));
            }
            sum.height+=float(size)*part*h;
            sum.tone*=1+part*tone;
        }
        return sum;
    }
    // The same field per pixel. `p` is metres in the landing frame and `foot`
    // the pixel footprint. Returns the slope along x and z, and the tone.
    static constexpr const char* glsl=R"(
uint cellMix(uint x) { x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^(x>>16); }
float ease1(float u) { u=clamp(u,0.0,1.0); return u*u*(3.0-2.0*u); }
vec3 ease3(vec3 u) { return u*u*(3.0-2.0*u); }
vec3 craters(vec2 p,float foot) {
    float r2=dot(p,p),pitch=max(0.15,u_east.w*sqrt(r2)),tone=1.0;
    vec3 d=u_east.xyz*p.x+u_south.xyz*p.y-u_up.xyz*(r2/(1737400.0+sqrt(max(0.0,3.01855876e12-r2)))),slope=vec3(0.0);
    int k=max(0,int(floor(log2(foot*6.0))));
    for(;k<14;++k) {
        float size=0.75*float(1<<k),part=1.0-ease1((size/pitch-10.0)/15.0);
        if(part<=0.0)break;
        part*=smoothstep(1.2,3.6,0.3*size/foot);
        ivec3 mask=ivec3((1<<k)-1);
        vec3 q=(vec3(u_cell.xyz&mask)+u_frac.xyz)/float(1<<k)+d/size,low=floor(q),f=q-low;
        ivec3 c=(u_cell.xyz>>k)+ivec3(low);
        uint key=uint(c.x)*0xd192ed03u+uint(c.y)*0x94d049bbu+uint(c.z)*0x369dea0fu+uint(k+1)*0x9e3779b9u;
        vec3 E=ease3(f),D=6.0*f*(1.0-f),g=vec3(0.0);
        float light=0.0;
        for(int i=0;i<8;++i) {
            ivec3 o=ivec3(i&1,(i>>1)&1,i>>2);
            uint bits=cellMix(key+uint(o.x)*0xd192ed03u+uint(o.y)*0x94d049bbu+uint(o.z)*0x369dea0fu),kind=bits*0x9e3779b1u;
            vec3 side=vec3(o),w=mix(1.0-E,E,side),n=D*(2.0*side-1.0);
            g+=0.022*(float(kind&255u)/127.5-1.0)*vec3(n.x*w.y*w.z,w.x*n.y*w.z,w.x*w.y*n.z);
            vec3 v=f-side+(vec3(uvec3(bits,bits>>8,bits>>16)&255u)-127.5)*0.00265;
            float r=0.17+0.0085*float(bits>>27),d2=dot(v,v);
            if(d2>=2.25*r*r)continue;
            float u=d2/(r*r)*(1.0+0.075*sin(dot(v,vec3(12.0,7.0,-15.0))));
            if(u>=2.25)continue;
            float fresh=ease1((float(kind>>24)/255.0-0.76)*5.0),worn=0.035+0.095*float((kind>>16)&255u)/255.0;
            float a=clamp((u-0.54)/0.65,0.0,1.0),b=clamp((u-1.19)/0.86,0.0,1.0),c0=clamp(u/1.26,0.0,1.0),t=(2.25-u)/1.25;
            float soft=0.21*(6.0*a*(1.0-a)/0.65*(1.0-b*b*(3.0-2.0*b))-a*a*(3.0-2.0*a)*6.0*b*(1.0-b)/0.86)+6.0*c0*(1.0-c0)/1.26;
            float crisp=u<1.0?1.2:-0.48*t*t;
            g+=v*(2.0/r*(worn*(1.0-fresh)*soft+0.25*fresh*crisp));
            light+=fresh*(0.13*ease1(t)-0.06*(1.0-ease1(u*2.5)));
        }
        slope+=part*g;
        tone*=1.0+part*light;
    }
    // The Apollo raster replaces the field around the landing point.
    float open=u_site.z>0.5?ease1((distance(p,u_site.xy)-60.0)/260.0):1.0;
    return vec3(dot(slope,u_east.xyz),dot(slope,u_south.xyz),tone-1.0)*open+vec3(0.0,0.0,1.0);
}
)";
    // Low-end GPUs cannot evaluate the cells per pixel. They read the narrow
    // octaves from one tile, three octaves deep and eight wide cells across,
    // laid at widths `reach(n)` metres. Mesh and tile split the field at the
    // same distance from the landing point, so an approach moves nothing.
    static constexpr int side=1024,layers=8;
    static double reach(int n) { return 32*finest*double(1<<(3*n)); }
    static double turn(int n) { return .7+2.3999632*n; }
    static aiverse::gfx::TextureHandle create(aiverse::gfx::Device& dev) {
        constexpr int mask=side-1;
        std::vector<float> h(size_t(side)*side,0.f),tone(h.size(),1.f);
        for(int cell=side/8,k=1;cell>=side/32;cell/=2,++k) {
            const int cells=side/cell;
            const auto bits=[&](int i,int j,int l) {
                return mix(uint32_t(i&(cells-1))*0xd192ed03u+uint32_t(j&(cells-1))*0x94d049bbu+uint32_t(l)*0x369dea0fu+uint32_t(k)*0x9e3779b9u);
            };
            const auto swell=[&](int i,int j) {
                float sum=0;
                for(int l=0;l<2;++l)sum+=.5f*(float((bits(i,j,l)*0x9e3779b1u)&255u)/127.5f-1.f);
                return .022f*cell*sum;
            };
            for(int j=0;j<cells;++j)for(int i=0;i<cells;++i) {
                const float a=swell(i,j),b=swell(i+1,j),c=swell(i,j+1),d=swell(i+1,j+1);
                for(int y=0;y<cell;++y)for(int x=0;x<cell;++x)
                    h[i*cell+x+side*(j*cell+y)]+=std::lerp(std::lerp(a,b,smooth(float(x)/cell)),std::lerp(c,d,smooth(float(x)/cell)),smooth(float(y)/cell));
                for(int l=0;l<2;++l) {
                    const auto code=bits(i,j,l),kind=code*0x9e3779b1u;
                    const float px=i-(float(code&255u)-127.5f)*.00265f,py=j-(float((code>>8)&255u)-127.5f)*.00265f;
                    const float dz=.5f-l+(float((code>>16)&255u)-127.5f)*.00265f,r=.17f+.0085f*float(code>>27);
                    const float left=2.25f*r*r-dz*dz;
                    if(left<=0)continue;
                    const float span=std::sqrt(left)*cell;
                    const float fresh=smooth((float(kind>>24)/255.f-.76f)*5.f),worn=.035f+.095f*float((kind>>16)&255u)/255.f;
                    for(int y=int(std::ceil(py*cell-span));y<=py*cell+span;++y)for(int x=int(std::ceil(px*cell-span));x<=px*cell+span;++x) {
                        const float dx=float(x)/cell-px,dy=float(y)/cell-py;
                        const float q=(dx*dx+dy*dy+dz*dz)/(r*r)*(1+.075f*std::sin(12*dx+7*dy-15*dz));
                        if(q>=2.25f)continue;
                        const float soft=.21f*smooth((q-.54f)/.65f)*(1-smooth((q-1.19f)/.86f))-(1-smooth(q/1.26f));
                        const float t=(2.25f-q)/1.25f,crisp=q<1 ? 1.2f*q-1 : .2f*t*t*t;
                        const size_t at=size_t(x&mask)+side*size_t(y&mask);
                        h[at]+=cell*r*(worn*(1-fresh)*soft+.25f*fresh*crisp);
                        tone[at]*=1+fresh*(.13f*smooth(t)-.06f*(1-smooth(q*2.5f)));
                    }
                }
            }
        }
        aiverse::gfx::TextureDesc desc{};
        desc.width=desc.height=side;
        desc.repeat=true;
        desc.mipLevels=11;
        desc.label="Lunar crater tile";
        const auto texture=dev.createTexture(desc);
        if(!texture.valid())return texture;
        struct Texel { float x,y,tone; };
        std::vector<Texel> level(h.size());
        for(int y=0;y<side;++y)for(int x=0;x<side;++x) {
            const auto at=[&](int i,int j){return h[(i&mask)+side*(j&mask)];};
            level[x+side*y]={.5f*(at(x+1,y)-at(x-1,y)),.5f*(at(x,y+1)-at(x,y-1)),tone[x+side*y]};
        }
        std::vector<float>{}.swap(h);std::vector<float>{}.swap(tone);
        std::vector<uint8_t> bytes(4*level.size());
        const auto pack=[](float v){return uint8_t(std::clamp(v,0.f,1.f)*255.f+.5f);};
        aiverse::gfx::TextureUploadDesc upload{};
        for(int n=side;n>0;n/=2,++upload.mipLevel) {
            for(int i=0;i<n*n;++i) {
                bytes[4*i]=pack(.5f+.5f*level[i].x);
                bytes[4*i+1]=pack(.5f+.5f*level[i].y);
                bytes[4*i+2]=pack(.5f*level[i].tone);
                bytes[4*i+3]=255;
            }
            upload.width=upload.height=n;
            upload.rowPitchBytes=4*n;
            upload.data=bytes.data();
            if(!dev.updateTextureRegion(texture,upload)) { dev.destroyTexture(texture);return {}; }
            for(int y=0;y<n/2;++y)for(int x=0;x<n/2;++x) {
                const int k=2*(x+n*y);
                const auto a=level[k],b=level[k+1],c=level[k+n],d=level[k+n+1];
                level[x+n/2*y]={.25f*(a.x+b.x+c.x+d.x),.25f*(a.y+b.y+c.y+d.y),.25f*(a.tone+b.tone+c.tone+d.tone)};
            }
        }
        return texture;
    }
    // Four widths in a row. The vertex shader places them and splits the field
    // with the mesh, the mips drop what a pixel cannot resolve.
    static constexpr const char* tiledVertex=R"(
out vec4 v_near;
out vec4 v_wide;
out mediump vec4 v_part;
vec2 laid(vec2 p,vec4 at,vec4 turn,float scale) { return mat2(turn.z,turn.w,-turn.w,turn.z)*p*scale+at.zw; }
void craters(vec2 p) {
    float s=u_up.w;
    v_near=vec4(laid(p,u_phase[0],u_phase[4],s),laid(p,u_phase[1],u_phase[5],s*0.125));
    v_wide=vec4(laid(p,u_phase[2],u_phase[6],s*0.015625),laid(p,u_phase[3],u_phase[7],s*0.001953125));
    // Half of the middle cell of each width over the distance of vertices.
    vec4 x=clamp((vec4(1.0,8.0,64.0,512.0)/(16.0*s*max(0.15,u_east.w*length(p)))-10.0)/15.0,0.0,1.0);
    float open=u_misc.x;
    // The Apollo raster replaces the field around the landing point.
    if(u_site.z>0.5)open*=smoothstep(60.0,320.0,distance(p,u_site.xy));
    v_part=(1.0-x*x*(3.0-2.0*x))*open;
}
)";
    static constexpr const char* tiled=R"(
uniform mediump sampler2D tex1;
in vec4 v_near;
in vec4 v_wide;
in mediump vec4 v_part;
mediump vec3 bowls(vec2 at,mediump vec2 turn,mediump float part,float lod) {
    mediump vec3 t=textureLod(tex1,at,lod).xyz;
    mediump vec2 g=t.xy*2.0-1.0;
    return vec3(g.x*turn.x+g.y*turn.y,g.y*turn.x-g.x*turn.y,2.0*t.z-1.0)*part;
}
// `foot` is the binary logarithm of the pixel footprint in metres. Up close
// only the first width is left to the pixel, and next to Apollo 11 none.
mediump vec3 craters(float foot) {
    mediump vec3 sum=vec3(0.0);
    float lod=foot+log2(u_up.w)+10.0;
    if(v_part.x>0.004 && lod<5.0)sum=bowls(v_near.xy,u_phase[4].zw,v_part.x,lod);
    if(v_part.y>0.004) {
        sum+=bowls(v_near.zw,u_phase[5].zw,v_part.y,lod-3.0);
        if(v_part.z>0.004)sum+=bowls(v_wide.xy,u_phase[6].zw,v_part.z,lod-6.0)+bowls(v_wide.zw,u_phase[7].zw,v_part.w,lod-9.0);
    }
    return sum;
}
)";
};
}
