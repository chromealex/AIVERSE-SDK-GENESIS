#pragma once
// A place on the planet Mann (docs/film-planets.md): a wide glacier with bands of ash between black mountains, frozen clouds that stand on them, holes through the
// ice, a hollow under it a kilometre deep that rests on rock, and brine at its bottom. One text for the processor and the card, as in InsideField.h: the camera
// never goes through a wall that is drawn. From the film only the name and the thought of clouds that froze; the glaciers it was shot on are of this kind.
//
// Metres. y up, 0: the ice in the middle of the glacier; x along the way it flows, z across it. The great hole is at x=z=0.
#include "InsideField.h"
#include <cstdint>
#include <vector>

namespace genesis::world::rime {
using inside::vec3; using inside::vec4; using inside::floor; using inside::abs; using inside::sqrt; using inside::min; using inside::max; using inside::clamp; using inside::mix; using inside::smoothstep; using inside::exp; using inside::sin; using uint=std::uint32_t;
// Numbers by chance for the soft noise come from a table, a third of the price of working them out in the shader: 96 fields of 128 x 128, each repeats after 128
// steps, one byte a number. A texel holds the four at the corners of a cell.
struct Numbers {
    static constexpr int kSide=128, kFields=96, kAcross=8, kWide=kSide*kAcross, kHigh=kSide*(kFields/kAcross);
    static int field(int s) { return s<kFields ? s : s-64; }
    static std::uint8_t one(int a, int s, int b) {
        const auto w=[](int v) { return ((v+kSide/2)&(kSide-1))-kSide/2; };
        uint h=(uint(w(a))*0x8da6b343u)^(uint(field(s))*0xd8163841u)^(uint(w(b))*0xcb1ab31fu); h^=h>>13; h*=0x5bd1e995u; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; return std::uint8_t(float(h>>8)*5.9604645e-8f*255.f+.5f);
    }
    /// RGBA8, kWide x kHigh.
    static std::vector<std::uint8_t> texels() {
        std::vector<std::uint8_t> t(std::size_t(kWide)*kHigh*4), n(std::size_t(kSide)*kSide);
        for (int s=0;s<kFields;++s) {
            for (int b=0;b<kSide;++b) for (int a=0;a<kSide;++a) n[std::size_t(b*kSide+a)]=one(a,s,b);
            for (int b=0;b<kSide;++b) for (int a=0;a<kSide;++a) {
                const int a1=(a+1)%kSide, b1=(b+1)%kSide; std::uint8_t* o=&t[(std::size_t(s/kAcross*kSide+b)*kWide+std::size_t(s%kAcross*kSide+a))*4];
                o[0]=n[std::size_t(b*kSide+a)]; o[1]=n[std::size_t(b*kSide+a1)]; o[2]=n[std::size_t(b1*kSide+a)]; o[3]=n[std::size_t(b1*kSide+a1)];
            }
        }
        return t;
    }
};
inline constexpr const char* kNumbersGlsl="uniform highp sampler2D tex0;\nvec4 corners(int a,int b,int s){ if(s>95) s-=64; return texelFetch(tex0,ivec2((a&127)+(s&7)*128,(b&127)+(s>>3)*128),0); }\n";
struct Given {
    vec4 rPlan;       // x: nothing yet
    static vec4 corners(int a, int b, int s) { return {Numbers::one(a,s,b)/255.f,Numbers::one(a+1,s,b)/255.f,Numbers::one(a,s,b+1)/255.f,Numbers::one(a+1,s,b+1)/255.f}; }
};

GENESIS_BOTH(Field,kRimeGlsl,
    float luck(int x, int y, int z) { uint h=(uint(x)*0x8da6b343u)^(uint(y)*0xd8163841u)^(uint(z)*0xcb1ab31fu); h^=h>>13; h*=0x5bd1e995u; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; return float(h>>8)*5.9604645e-8f; }
    float ease(float t) { return t*t*(3.f-2.f*t); }
    // Soft noise, 0..1.
    float flat2(float x, float z, int s) { float i=floor(x); float k=floor(z); float u=ease(x-i); float v=ease(z-k); vec4 q=corners(int(i),int(k),s); return mix(mix(q.x,q.y,u),mix(q.z,q.w,u),v); }
    float every(float x, float s) { return x-s*floor(x/s+.5f); }
    float round2(float x, float z) { return sqrt(x*x+z*z); }
    // The smaller of two, rounded where they meet over k metres.
    float melt(float a, float b, float k) { float h=max(k-abs(a-b),0.f)/k; return min(a,b)-h*h*k*.25f; }
    // How far up the sides of the valley: 0 on the glacier, 1 where the mountains begin.
    float side(float x, float z) { return smoothstep(420.f,1500.f,abs(z+160.f*sin(x*.0011f)+(flat2(x*.0016f,z*.0016f,3)-.5f)*420.f)); }
    // Rock: sharp ridges, black; lower than the ice in the middle of the valley.
    // rockBy: s from side(); from the height y it is enough to know that it is farther than d (as rime() counts it), then a height above the true one comes back.
    float rockBy(float x, float z, float s, float y, float d) {
        if (s<=0.f) return -90.f; float top=-90.f+s*895.f; if ((y-top)*.34f>=d) return top; float h=0.f; float a=1.f; float f=.0011f; float px=x+90.f*flat2(x*.004f,z*.004f,5); float pz=z+90.f*flat2(x*.004f,z*.004f,6);
        for (int i=0;i<5;i++) { float q=flat2(px*f,pz*f,10+i)*2.f-1.f; float n=1.f-sqrt(q*q+(i<2?.003f:.0006f)); h+=a*n*n; a*=.50f; f*=2.17f; top=-90.f+s*((h+2.f*a)*560.f-190.f); if ((y-top)*.34f>=d) return top; }
        return -90.f+s*(h*560.f-190.f);
    }
    float rock(float x, float z) { return rockBy(x,z,side(x,z),-1e9f,0.f); }
    // The ice of the glacier: long swells, steps where it breaks, open cracks across its way.
    float swellFar(float x, float z, float s) { return (flat2(x*.0035f,z*.0050f,21)-.5f)*46.f+s*150.f; }       // less than 8.3 m off
    float ripple(float x, float z) { return (flat2(x*.017f,z*.011f,22)-.5f)*13.f+(flat2(x*.06f,z*.035f,23)-.5f)*3.6f; }
    float swell(float x, float z) { return swellFar(x,z,side(x,z))+ripple(x,z); }
    float crackAt(float x, float z) { return x+44.f*sin(z*.0042f)+26.f*(flat2(x*.009f,z*.013f,24)-.5f)+5.f*(flat2(x*.07f,z*.09f,25)-.5f); }
    // Metres into an open crack from its nearest edge, below zero beside it.
    float open(float x, float z) { float c=crackAt(x,z); float i=floor(c/38.f+.5f); float w=flat2(z*.0061f+i*7.3f,i*3.1f,26); return (w-.41f)*15.f-abs(c-i*38.f); }
    float iceBy(float x, float z, float far) { float w=open(x,z); float d=w>0.f?min(w*5.5f,34.f):0.f; return far+ripple(x,z)-d-(w>-7.f?.045f*(w+7.f)*(w+7.f)*.3f:0.f); }
    float ice(float x, float z) { return iceBy(x,z,swellFar(x,z,side(x,z))); }
    // The holes: the great one at the middle, one in a square of 620 m elsewhere. Metres from the nearest wall of one, above zero inside.
    float hole(vec3 p) {
        float i=floor(p.x/620.f+.5f); float k=floor(p.z/620.f+.5f); float mid=abs(i)+abs(k)<.5f?1.f:0.f; float l=corners(int(i),int(k),31).x; if (mid<.5f && (l<.45f || abs(k)>1.5f)) return -200.f;
        float x=p.x-i*620.f; float z=p.z-k*620.f; if (mid<.5f) { x-=(corners(int(i),int(k),32).x-.5f)*260.f; z-=(corners(int(i),int(k),33).x-.5f)*260.f; }
        x+=9.f*sin(p.y*.013f+l*9.f); z+=11.f*sin(p.y*.010f+l*17.f); float r=mid>.5f?38.f:9.f+17.f*l; float up=smoothstep(-70.f,12.f,p.y); float low=smoothstep(-230.f,-330.f,p.y);
        float far=round2(x,z)+.01f; float u=x/far; float v=z/far; float flute=(flat2(u*3.1f+p.y*.009f,v*3.1f-p.y*.011f,34)-.5f)*13.f+(flat2(u*9.f+p.y*.031f,v*9.f-p.y*.024f,35)-.5f)*4.f; return r*(1.f+.45f*up*up+.7f*low*low)+flute-round2(x*.88f,z*1.1f);
    }
    // The lower side of the ice: domes of some hundred metres, their ribs between them.
    float dome(float x, float z) { float a=flat2(x*.0052f,z*.0052f,41)*2.f-1.f; return -300.f-105.f*(1.f-sqrt(a*a+.012f)); }
    float ribs(float x, float z) { float b=flat2(x*.0151f+3.f,z*.0151f,42)*2.f-1.f; return -26.f*(1.f-sqrt(b*b+.01f))-(flat2(x*.07f,z*.07f,43)-.5f)*7.f; }      // 0 to 29.5 m down
    float vault(float x, float z) { return dome(x,z)+ribs(x,z); }
    // Pillars of rock that carry it, wide at both ends. A dome of ice presses at its crown with rho g L^2 / (16 f), L its span and f its rise; at .5 MPa, .8 of the
    // Earth's weight and f=.4 L it may span 445 m (VaultShape::widest gives half of that, for a vault that leans on two sides only). Here the widest circle free of them is 444 m.
    // Metres to the nearest one.
    float pillar(vec3 p) {
        float i=floor(p.x/560.f-.5f); float k=floor(p.z/560.f-.5f); float best=250.f; float y=clamp((p.y+1240.f)/860.f,0.f,1.f); float w=90.f*(1.f-y)*(1.f-y)+165.f*y*y*y*y;
        vec4 ax=corners(int(i),int(k),51); vec4 az=corners(int(i),int(k),52); vec4 r=corners(int(i),int(k),55); float x=p.x-(i+.5f)*560.f+85.f; float z=p.z-(k+.5f)*560.f+85.f;      // the four around: the next ones are farther than the bound above
        best=min(best,round2(x-ax.x*170.f,z-az.x*170.f)-36.f-52.f*r.x); best=min(best,round2(x-560.f-ax.y*170.f,z-az.y*170.f)-36.f-52.f*r.y);
        best=min(best,round2(x-ax.z*170.f,z-560.f-az.z*170.f)-36.f-52.f*r.z); best=min(best,round2(x-560.f-ax.w*170.f,z-560.f-az.w*170.f)-36.f-52.f*r.w);
        if (best-w>70.f) return (best-w-32.f)*.6f; return (best-w-(flat2(p.x*.021f+p.y*.013f,p.z*.021f-p.y*.009f,53)-.5f)*46.f-(flat2(p.x*.09f+p.y*.05f,p.z*.09f,54)-.5f)*13.f)*.6f;
    }
    // The bed of the hollow: rock that stands out of the brine as islands.
    float bed(float x, float z) { float q=flat2(x*.0043f,z*.0043f,61)*2.f-1.f; float a=1.f-sqrt(q*q+.012f); return -1290.f+150.f*a*a+34.f*flat2(x*.021f,z*.021f,62)+9.f*flat2(x*.09f,z*.09f,63); }
    // What the brine turns into on the way down: ice full of pores, first a few bridges, then walls with holes, at last nothing but ice. Metres to the nearest wall.
    float porous(vec3 p) {
        float x=p.x*.21f+.8f*sin(p.z*.047f); float y=p.y*.26f+.7f*sin(p.x*.05f); float z=p.z*.21f; float g=sin(x)*sin(y+1.57f)+sin(y)*sin(z+1.57f)+sin(z)*sin(x+1.57f); float low=(-1172.f-p.y)/70.f;
        return (1.62f-1.9f*low+.22f*(flat2(p.x*.4f+p.y*.31f,p.z*.4f-p.y*.27f,65)-.5f)-g)*1.7f;
    }
    // Clouds that froze: heaps of rime that grew out from the ridges over the valley; flat above, hanging in folds below.
    // cloudBy: it is enough to know that it is farther than far; then far comes back.
    float cloudBy(vec3 p, float far) {
        if (p.y<125.f && 165.f-p.y>=far) return far; float s=abs(p.z+160.f*sin(p.x*.0011f)); float at=360.f+90.f*(flat2(p.x*.0016f,p.z*.0016f,71)-.5f); if (p.y<at-190.f) return at-150.f-p.y; if (p.y>at+190.f) return p.y-at-150.f;
        float t=flat2(p.x*.0024f,p.z*.0024f,72)*.78f+.75f*smoothstep(420.f,950.f,s)-1.02f; float mid=p.y-at; float most=t+.15f; if (max((mid>0.f?mid-most*341.f-17.5f:-mid-most*198.4f-29.f)*.5f,-most*260.f)*.8f>=far) return far;
        t+=flat2(p.x*.0071f,p.z*.0071f,73)*.10f+flat2(p.x*.021f,p.z*.021f,74)*.05f;
        float under=(flat2(p.x*.018f,p.z*.018f,75))*20.f+(1.f-abs(flat2(p.x*.045f,p.z*.045f,76)*2.f-1.f))*9.f; float thick=t*620.f; float d=mid>0.f?mid-thick*.55f-under*.6f:-mid-thick*.32f-under; return max(d*.5f,-t*260.f)*.8f;
    }
    float cloud(vec3 p) { return cloudBy(p,1e9f); }
    // Metres to the nearest wall, less rather than more; below zero inside it.
    float rime(vec3 p) {
        if (p.y>-60.f) {
            // Far from the ice its small shapes are left out: a sixth of the way at most.
            float s=side(p.x,p.z); float far=swellFar(p.x,p.z,s); float w=p.y-far-8.4f; if (w<110.f) w=p.y-iceBy(p.x,p.z,far);
            float d=w*.42f; if (w<30.f) d=max(d,hole(p)*.7f); if (p.y<900.f) d=min(d,(p.y-rockBy(p.x,p.z,s,p.y,d))*.34f); return min(d,cloudBy(p,d));
        }
        float far=dome(p.x,p.z)-p.y; float v=far-29.6f; if (v<200.f) v=far+ribs(p.x,p.z); float d=v*.6f; if (d<52.f) d=max(d,hole(p)*.7f);       // no hole is wider than that
        if (v>-60.f && p.y<-250.f) { d=melt(d,pillar(p),58.f); float b=(p.y+1128.f)*.5f; if (b<d+34.f) d=melt(d,(p.y-bed(p.x,p.z))*.5f,34.f); if (p.y<-1160.f) d=min(d,porous(p)); } return d;
    }
)
} // namespace genesis::world::rime
