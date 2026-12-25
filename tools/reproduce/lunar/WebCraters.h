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
    // Gradient noise of a crater's own, about one bump per unit of `p`.
    static float noise(float x,float y,float z,uint32_t seed) {
        const float X=std::floor(x),Y=std::floor(y),Z=std::floor(z),u=x-X,v=y-Y,w=z-Z,U=smooth(u),V=smooth(v),W=smooth(w);
        const uint32_t key=uint32_t(int(X))*0xd192ed03u+uint32_t(int(Y))*0x94d049bbu+uint32_t(int(Z))*0x369dea0fu+seed;
        float sum=0;
        for(int i=0;i<8;++i) {
            const int a=i&1,b=(i>>1)&1,c=i>>2;
            const auto h=mix(key+a*0xd192ed03u+b*0x94d049bbu+c*0x369dea0fu);
            sum+=(a?U:1-U)*(b?V:1-V)*(c?W:1-W)*((float(h&255u)/127.5f-1)*(u-a)+(float((h>>8)&255u)/127.5f-1)*(v-b)+(float((h>>16)&255u)/127.5f-1)*(w-c));
        }
        return 1.8f*sum;
    }
    // A bent sine on the same axes, for the widest bends.
    static float wave(const float* p,float a,float b,float c,float d,float e,float f,float phase) {
        return std::sin(p[0]*a+p[1]*b+p[2]*c+phase+1.3f*std::sin(p[0]*d+p[1]*e+p[2]*f-2*phase));
    }
    // One crater in units of its radius, `p` from its centre and `R` its random
    // place in the cell. No rim is a circle: two wide waves bend it and every
    // eighth crater is oval. `detail` adds what needs many samples: a broken
    // rim, slides on the walls and hummocky ejecta of a fresh crater. An old
    // one is worn smooth. Returns the height and the change of tone.
    static Relief crater(const float* p,const float* R,uint32_t kind,float detail) {
        Relief out{0,0};
        const float q0=p[0]*p[0]+p[1]*p[1]+p[2]*p[2];
        if(q0>=2.25f)return out;
        const float fresh=smooth((float(kind>>24)/255.f-.76f)*5.f),worn=.035f+.095f*float((kind>>16)&255u)/255.f;
        const float phase=31*R[0]+17*R[1]+23*R[2],oval=((kind>>8)&255u)<32u ? .6f : 0.f;
        const float along=.577f*(p[0]*(R[1]<0?-1:1)+p[1]*(R[2]<0?-1:1)+p[2]);
        float bend=.17f*wave(p,1.7f+1.2f*R[1],-1.2f+1.2f*R[2],1.5f+1.2f*R[0],-1.1f,1.9f,1.3f,phase)
                  +.09f*wave(p,4.1f+2*R[2],3.3f+2*R[0],-3.7f+2*R[1],2.6f,-3.9f,3.1f,2*phase);
        float lumps=0,slide=0;
        if(detail>0 && fresh>0) {
            const float a=detail*noise(3.1f*p[0],3.1f*p[1],3.1f*p[2],kind+1),b=detail*noise(7.3f*p[0],7.3f*p[1],7.3f*p[2],kind+2);
            bend+=fresh*(.16f*a+.07f*b);
            lumps=.5f*a+.4f*b;
            const float l=1/std::sqrt(std::max(q0,1e-6f)),e[3]{p[0]*l,p[1]*l,p[2]*l};
            slide=detail*noise(6*e[0]+p[0],6*e[1]+p[1],6*e[2]+p[2],kind+3);
        }
        // The bend fades out where the neighbouring cells stop looking.
        const float q=q0+(1-q0*q0/5.0625f)*(q0*bend+oval*along*along);
        if(q>=2.25f)return out;
        const float soft=.21f*smooth((q-.54f)/.65f)*(1-smooth((q-1.19f)/.86f))-(1-smooth(q/1.26f));
        const float t=(2.25f-q)/1.25f,bowl=1.2f*q-1+(q<1 ? .2f*slide*q*(1-q) : 0.f),apron=.2f*t*t*t*(1+lumps);
        const float m=std::max(.12f-std::abs(bowl-apron),0.f)/.12f;
        out.height=worn*(1-fresh)*soft+.25f*fresh*(std::min(bowl,apron)-.03f*m*m);
        out.tone=fresh*(.13f*smooth(t)*(1+.7f*slide)-.06f*(1-smooth(q*2.5f)));
        return out;
    }
    // Detail the vertices can carry. The fragment shader adds the rest.
    static float detail(double cell,double spacing) { return smooth(float((cell/spacing-25.)/35.)); }
    // `x,y,z` is a unit vector in the lunar frame.
    static Relief at(double x,double y,double z,double spacing) {
        Relief sum;
        double size=finest;
        for(int k=0;k<octaves;++k,size*=2) {
            const float part=share(size,spacing);
            if(part<=0)continue;
            const float fine=detail(size,spacing);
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
                if(dx*dx+dy*dy+dz*dz>=2.25f*r*r)continue;
                const float p[3]{dx/r,dy/r,dz/r},R[3]{float(bits&255u)/127.5f-1,float((bits>>8)&255u)/127.5f-1,float((bits>>16)&255u)/127.5f-1};
                const auto one=crater(p,R,kind,fine);
                h+=r*one.height;
                tone+=one.tone;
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
// Slope and value of WebCraters::wave.
vec4 wave(vec3 p,vec3 a,vec3 b,float phase) {
    float w=dot(p,b)-2.0*phase,u=dot(p,a)+phase+1.3*sin(w);
    return vec4(cos(u)*(a+1.3*cos(w)*b),sin(u));
}
// Slope and value of WebCraters::noise.
vec4 noise(vec3 x,uint seed) {
    vec3 l=floor(x),f=x-l,E=ease3(f),D=6.0*f*(1.0-f),g=vec3(0.0);
    uvec3 c=uvec3(ivec3(l));
    uint key=c.x*0xd192ed03u+c.y*0x94d049bbu+c.z*0x369dea0fu+seed;
    float sum=0.0;
    for(int i=0;i<8;++i) {
        uvec3 o=uvec3(i&1,(i>>1)&1,i>>2);
        uint h=cellMix(key+o.x*0xd192ed03u+o.y*0x94d049bbu+o.z*0x369dea0fu);
        vec3 s=vec3(o),w=mix(1.0-E,E,s),n=D*(2.0*s-1.0),t=vec3(uvec3(h,h>>8,h>>16)&255u)/127.5-1.0;
        float v=dot(t,f-s),k=w.x*w.y*w.z;
        sum+=k*v;
        g+=k*t+v*vec3(n.x*w.y*w.z,w.x*n.y*w.z,w.x*w.y*n.z);
    }
    return 1.8*vec4(g,sum);
}
// Slope and squared radius of WebCraters::crater with the detail `d` of the
// broken rim and of the finer bumps.
vec4 rim(vec3 p,float q0,vec4 bend,vec4 a,vec4 b,vec4 slide,vec4 oval,float fresh,float worn,vec2 d) {
    a*=d.x;b*=d.y;slide*=d.x;
    bend+=fresh*(0.16*a+0.07*b);
    vec4 lumps=0.5*a+0.4*b;
    float along=dot(p,oval.xyz),fade=1.0-q0*q0/5.0625,wide=q0*bend.w+oval.w*along*along,q=q0+fade*wide;
    if(q>=2.25)return vec4(0.0,0.0,0.0,2.25);
    vec3 dq=2.0*p*(1.0+fade*bend.w-0.3950617*q0*wide)+fade*(q0*bend.xyz+2.0*oval.w*along*oval.xyz);
    float e=clamp((q-0.54)/0.65,0.0,1.0),f=clamp((q-1.19)/0.86,0.0,1.0),c=clamp(q/1.26,0.0,1.0),t=(2.25-q)/1.25;
    float soft=0.21*(6.0*e*(1.0-e)/0.65*(1.0-f*f*(3.0-2.0*f))-e*e*(3.0-2.0*e)*6.0*f*(1.0-f)/0.86)+6.0*c*(1.0-c)/1.26;
    vec3 g=dq*(worn*(1.0-fresh)*soft);
    if(fresh>0.0) {
        float in1=q<1.0?0.2:0.0,bowl=1.2*q-1.0+in1*slide.w*q*(1.0-q),t3=0.2*t*t*t,apron=t3*(1.0+lumps.w);
        vec3 B=dq*(1.2+in1*slide.w*(1.0-2.0*q))+in1*q*(1.0-q)*slide.xyz,A=dq*(-0.48*t*t*(1.0+lumps.w))+t3*lumps.xyz;
        float m=0.5*max(0.12-abs(bowl-apron),0.0)/0.12;
        g+=0.25*fresh*mix(B,A,bowl<apron?m:1.0-m);
    }
    return vec4(g,q);
}
vec3 craters(vec2 p,float foot) {
    float r2=dot(p,p),pitch=max(0.15,u_east.w*sqrt(r2)),tone=1.0;
    vec3 d=u_east.xyz*p.x+u_south.xyz*p.y-u_up.xyz*(r2/(1737400.0+sqrt(max(0.0,3.01855876e12-r2)))),slope=vec3(0.0);
    int k=max(0,int(floor(log2(foot*6.0))));
    for(;k<14;++k) {
        float size=0.75*float(1<<k),mesh=ease1((size/pitch-10.0)/15.0),held=ease1((size/pitch-25.0)/35.0),wide=0.3*size/foot;
        if(held>=1.0)break;
        float part=smoothstep(1.2,3.6,wide);
        // The mesh has the bent rim first and the detail when it is near.
        vec2 fine=smoothstep(vec2(3.0,8.0),vec2(8.0,20.0),vec2(wide));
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
            g+=(1.0-mesh)*0.022*(float(kind&255u)/127.5-1.0)*vec3(n.x*w.y*w.z,w.x*n.y*w.z,w.x*w.y*n.z);
            vec3 v=f-side+(vec3(uvec3(bits,bits>>8,bits>>16)&255u)-127.5)*0.00265;
            float r=0.17+0.0085*float(bits>>27),d2=dot(v,v);
            if(d2>=2.25*r*r)continue;
            float fresh=ease1((float(kind>>24)/255.0-0.76)*5.0),worn=0.035+0.095*float((kind>>16)&255u)/255.0;
            if(mesh>=1.0 && fresh<=0.0)continue;
            vec3 R=vec3(uvec3(bits,bits>>8,bits>>16)&255u)/127.5-1.0,P=v/r;
            float q0=d2/(r*r),phase=dot(R,vec3(31.0,17.0,23.0));
            vec4 bend=0.17*wave(P,vec3(1.7,-1.2,1.5)+1.2*R.yzx,vec3(-1.1,1.9,1.3),phase)
                     +0.09*wave(P,vec3(4.1,3.3,-3.7)+2.0*R.zxy,vec3(2.6,-3.9,3.1),2.0*phase);
            vec4 oval=vec4(0.577*vec3(R.y<0.0?-1.0:1.0,R.z<0.0?-1.0:1.0,1.0),((kind>>8)&255u)<32u?0.6:0.0),a=vec4(0.0),b=a,slide=a;
            bool sharp=fine.x>0.0 && fresh>0.0;
            if(sharp) {
                a=noise(3.1*P,kind+1u);
                a.xyz*=3.1;
                b=noise(7.3*P,kind+2u);
                b.xyz*=7.3;
                float l=inversesqrt(max(q0,1e-6));
                vec3 e=P*l;
                slide=noise(6.0*e+P,kind+3u);
                slide.xyz=slide.xyz+6.0*l*(slide.xyz-e*dot(e,slide.xyz));
            }
            vec4 full=rim(P,q0,bend,a,b,slide,oval,fresh,worn,fine);
            // Without detail the mesh holds its share of the same slope.
            g+=sharp?full.xyz:(1.0-mesh)*full.xyz;
            if(sharp && mesh>0.0)g-=mesh*rim(P,q0,bend,a,b,slide,oval,fresh,worn,vec2(held)).xyz;
            light+=(1.0-mesh)*fresh*(0.13*ease1((2.25-full.w)/1.25)*(1.0+0.7*fine.x*slide.w)-0.06*(1.0-ease1(full.w*2.5)));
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
                    const float R[3]{float(code&255u)/127.5f-1,float((code>>8)&255u)/127.5f-1,float((code>>16)&255u)/127.5f-1};
                    for(int y=int(std::ceil(py*cell-span));y<=py*cell+span;++y)for(int x=int(std::ceil(px*cell-span));x<=px*cell+span;++x) {
                        const float at3[3]{(float(x)/cell-px)/r,(float(y)/cell-py)/r,dz/r};
                        const auto one=crater(at3,R,kind,smooth(float(cell)/128));
                        const size_t at=size_t(x&mask)+side*size_t(y&mask);
                        h[at]+=cell*r*one.height;
                        tone[at]*=1+one.tone;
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
