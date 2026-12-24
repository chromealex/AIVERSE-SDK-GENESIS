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
inline constexpr const char* kNumbersGlsl="uniform highp sampler2D tex0;\nfloat rAway=0., rHole=0., rCloud=0.;\nvec4 corners(int a,int b,int s){ if(s>95) s-=64; return texelFetch(tex0,ivec2((a&127)+(s&7)*128,(b&127)+(s>>3)*128),0); }\n";
struct Given {
    vec4 rPlan;       // x: nothing yet
    float rAway=0;    // metres from the eye: small creases are left out far off, where they are finer than a pixel; the camera itself meets all of them
    float rHole=0;    // what rime() has found on its way: hole() there, or -200 where it did not matter; rCloud: metres to a frozen cloud, 1e9 where the ice is nearer
    float rCloud=0;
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
    // The ice of the glacier: broad humps like crumpled cloth, sharp creases between them that branch, fins where it is torn, thin open cracks.
    float swellFar(float x, float z, float s) { return (flat2(x*.0035f,z*.0050f,21)-.5f)*46.f+s*(150.f+260.f*s); }       // the folds add less than 10.2 m
    // Where the folds lie: x, y the place, bent and drawn out along the flow; z: how torn the ice is there, 0..1, w: a number of its own every twenty metres.
    vec4 bent(float x, float z) { float a=flat2(x*.0061f,z*.0083f,27)-.5f; float b=flat2(x*.0133f,z*.0117f,28)-.5f; float t=flat2(x*.0043f,z*.0051f,29); float c=flat2(x*.053f,z*.047f,23); vec4 q; q.x=x+44.f*a+22.f*b+5.f*(c-.5f); q.y=z-70.f*a+13.f*b-2.f*(c-.5f); q.z=smoothstep(.36f,.62f,t); q.w=c; return q; }
    // One size of folds: 0 in the creases, 1 on the tops between them; the sides are long and nearly straight.
    float fold(float x, float z, int s) { float n=1.f-min(abs(flat2(x,z,s)*2.f-1.f)*1.35f,1.f); return 1.f-n*(.42f+.58f*n); }
    // x, y, z: the three sizes at a place of bent(); w: metres above swellFar().
    vec4 folds(vec4 q) {
        vec4 f; f.x=fold(q.x*.0066f+q.y*.0035f,q.y*.0126f-q.x*.0019f,30); f.y=fold(q.x*.0108f-q.y*.0104f,q.y*.0420f+q.x*.0060f,31); f.z=fold(q.x*.0230f+q.y*.0270f,q.y*.1250f-q.x*.0190f,32);
        f.w=f.x*15.f-13.f+(f.y-.6f)*(3.4f+7.6f*q.z)*(.4f+.6f*f.x)+(f.z-.6f)*(.9f+4.2f*q.z)*(.35f+.65f*f.y); return f;
    }
    // Small creases that run into the large ones, a hand to a metre and a half deep, and thin cracks that open along some of them. x: metres, never above 0; y: 0 beside a crack, 1 in it; z: how deep in a crease.
    vec4 fine(vec4 q, vec4 f) {
        float a=flat2(q.x*.37f,q.y*.41f,34)-.5f; float u=q.x*.0480f-q.y*.0610f+a*.25f; float v=q.y*.3000f+q.x*.0330f+a*.40f; float n=abs(flat2(u,v,33)*2.f-1.f); float m=abs(flat2(u*2.7f+4.f,v*2.3f-u,35)*2.f-1.f);
        float tear=.35f+.65f*smoothstep(.25f,.65f,q.w+a*.35f); float c=max(1.f-n*1.6f,0.f); float d=max(1.f-m*1.9f,0.f); vec4 o; o.z=max(c*c*tear,d*d*(.30f+.45f*q.z)); float l=abs(flat2(q.x*.024f+q.y*.019f+a*.10f,q.y*.105f-q.x*.021f+a*.16f,37)*2.f-1.f); o.y=smoothstep(.150f,.060f,l)*smoothstep(.47f,.60f,flat2(q.x*.031f,q.y*.043f,36)+.10f*q.z); o.w=0.f;
        o.x=-c*c*tear*(.35f+.95f*q.z)-d*d*(.10f+.34f*q.z)-o.y*2.2f; return o;
    }
    float swell(float x, float z) { return swellFar(x,z,side(x,z))+folds(bent(x,z)).w; }
    float crackAt(float x, float z) { return x+44.f*sin(z*.0042f)+30.f*(flat2(x*.013f,z*.019f,24)-.5f)+15.f*(flat2(x*.041f,z*.067f,25)-.5f)+4.f*(flat2(x*.13f,z*.21f,38)-.5f); }
    // Metres into an open crack from its nearest edge, below zero beside it.
    float open(float x, float z) { float c=crackAt(x,z); float i=floor(c/47.f+.5f); float w=flat2(z*.0083f+i*7.3f,i*3.1f,26); return (w-.60f)*(2.f+9.f*flat2(z*.047f,i*5.7f,39))-abs(c-i*47.f); }
    // y: a little over the folds the small creases are left out, they only go down.
    float iceBy(float x, float z, float far, float y) { float w=open(x,z); vec4 q=bent(x,z); vec4 f=folds(q); float h=far+f.w-(w>0.f?min(w*4.f,20.f):0.f); if (y-h>2.6f || rAway>420.f) return h; return h+fine(q,f).x*(1.f-smoothstep(130.f,420.f,rAway)); }
    float ice(float x, float z) { return iceBy(x,z,swellFar(x,z,side(x,z)),-1e9f); }
    // Where the glacier has fallen in: one hole in most squares of 270 m, no two alike, and the great one at the middle. x, y: from its middle, squeezed as it is;
    // z: its radius, below zero where the ice held; w: chance, 2 for the great one.
    vec4 pit(float x, float z) {
        float a=x+34.f*sin(z*.011f); float b=z+34.f*sin(x*.013f); float i=floor(a/270.f+.5f); float k=floor(b/270.f+.5f); vec4 q; q.x=a-i*270.f; q.y=b-k*270.f; q.z=78.f; q.w=2.f; if (abs(i)+abs(k)<.5f) return q;
        q.w=corners(int(i),int(k),31).x; q.z=-300.f; if (q.w<.05f || abs(k)>6.5f) return q;
        float l=corners(int(i),int(k),32).x; q.z=24.f+50.f*l*(.55f+.45f*l); float e=.74f+.52f*corners(int(i),int(k),33).x; float free=max(132.f-q.z*1.75f,0.f)*2.f; q.x=(q.x-(corners(int(i),int(k),36).x-.5f)*free)*e; q.y=(q.y-(corners(int(i),int(k),37).x-.5f)*free)/e; return q;
    }
    // Metres from the nearest wall of a hole, above zero inside: broken edges, ledges of old layers, wider at the top and where it opens into the hollow.
    float hole(vec3 p) {
        vec4 q=pit(p.x,p.z); float d=-200.f; float r=q.z;
        if (r>0.f) {
            float x=q.x+r*.13f*sin(p.y*.017f+q.w*9.f); float z=q.y+r*.13f*sin(p.y*.013f+q.w*17.f); float far=round2(x,z); d=r-far;
            if (d>-r*1.2f-14.f) {
                float up=smoothstep(-48.f,10.f,p.y); float low=smoothstep(-220.f,-330.f,p.y); float ledge=flat2(p.y*.060f+q.w*20.f,(p.x-p.z)*.011f,38)-.5f;
                d=r*(1.f+.32f*up*up+.35f*low*low)-far+(flat2(p.x*.031f+p.y*.009f,p.z*.031f-p.y*.007f,34)-.5f)*(r*.62f+4.f)+(flat2(p.x*.105f+p.y*.021f,p.z*.105f-p.y*.034f,35)-.5f)*(5.f+r*.07f)+ledge*(5.f+r*.09f);
            }
        }
        // Wells of melt water between them: narrow, and closed a hundred metres down.
        if (p.y>-190.f) {
            float i=floor(p.x/130.f+.5f); float k=floor(p.z/130.f+.5f); float l=corners(int(i),int(k),39).x;
            if (l>.52f && abs(k)<9.5f && d<-26.f) { float w=4.f+22.f*(l-.52f); float x=p.x-i*130.f-(corners(int(i),int(k),40).x-.5f)*78.f+3.f*sin(p.y*.04f+l*50.f); float z=p.z-k*130.f-(corners(int(i),int(k),44).x-.5f)*78.f; d=max(d,w*(1.f+.2f*smoothstep(-16.f,6.f,p.y)-1.3f*smoothstep(-40.f,-180.f,p.y))-round2(x,z)+(flat2(p.x*.10f+p.y*.02f,p.z*.10f,45)-.5f)*w*1.2f); }
        }
        return d;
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
        float d=(1.62f-1.9f*low+.22f*(flat2(p.x*.4f+p.y*.31f,p.z*.4f-p.y*.27f,65)-.5f)-g)*1.7f; if (abs(d)>2.4f) return d;
        // Bubbles that open in its walls, a metre or two wide.
        float i=floor(p.x/3.4f); float j=floor(p.y/3.4f); float k=floor(p.z/3.4f); vec4 q=corners(int(i)+int(j)*17,int(k)-int(j)*29,66); float r=.45f+.85f*q.w; float free=3.4f-2.f*r;
        float bx=p.x-i*3.4f-r-q.x*free; float by=p.y-j*3.4f-r-q.y*free; float bz=p.z-k*3.4f-r-q.z*free; float b=r-sqrt(bx*bx+by*by+bz*bz); float h=max(.5f-abs(d-b),0.f)*2.f; return max(d,b)+h*h*.125f;
    }
    // Soft noise in space, 0..1.
    float solid(float x, float y, float z, int s) { float k=floor(y); int n=int(k)*13; return mix(flat2(x,z,(s+n)&63),flat2(x,z,(s+n+13)&63),ease(y-k)); }
    // Clouds that froze: masses up to a kilometre across that hang over the glacier, one in most squares of 1300 m; some lean on the ice. Broken slabs in layers below, knobs above.
    // cloudBy: it is enough to know that it is farther than far; then far comes back.
    float cloudBy(vec3 p, float far) {
        if (p.y>880.f) return min(far,p.y-840.f); float i=floor(p.x/1300.f+.5f); float k=floor(p.z/1300.f+.5f); float x=p.x-i*1300.f; float z=p.z-k*1300.f; float edge=650.f-max(abs(x),abs(z))+45.f;     // the next one is not nearer
        vec4 a=corners(int(i),int(k),72); vec4 b=corners(int(i)*5+1,int(k)*3+2,73); if (a.x<.20f) return min(far,edge); float R=250.f+190.f*a.y; float free=(600.f-R)*2.f; x-=(a.z-.5f)*free; z-=(a.w-.5f)*free;
        float H=150.f+130.f*b.x; float at=H+95.f+150.f*b.y*b.y-(b.z>.72f?120.f:0.f); float y=p.y-at; float t=b.w*6.2832f; float c=sin(t+1.5708f); float e=sin(t); float u=(x*c+z*e)/R; float v=(z*c-x*e)/(R*(.55f+.40f*b.z)); float w=y/H;
        // A blunt body, drawn in below, so that it stands over one who is beside it.
        float g=1.f+.34f*min(w,0.f)*(1.f+.5f*u); u/=g; v/=g; float l=sqrt(sqrt((u*u+v*v)*(u*u+v*v)+w*w*w*w)); float d=(l-1.f)*H; if (d*.45f-34.f>=min(far,edge)) return min(far,edge); if (d>120.f) return min(min(far,edge),d*.45f-34.f);
        // Great pieces have broken off it, along planes that lean; what is left stands in slabs, one over another.
        float s=y+.22f*x-.15f*z; d+=(flat2(p.x*.0085f+p.y*.0050f,p.z*.0085f-p.y*.0060f,74)-.5f)*78.f; d=max(d,(l-1.07f)*H); float slab=s*.030f+1.6f*flat2(p.x*.0060f,p.z*.0060f,75); float n=floor(slab); float r=slab-n; float low=smoothstep(.35f,-.25f,w); d-=(flat2(p.x*.0140f+n*7.3f,p.z*.0140f-n*4.1f,76)-.42f)*58.f*low*smoothstep(0.f,.10f,r)*smoothstep(1.f,.86f,r);
        if (abs(d)<46.f) { float q=flat2(p.x*.031f+p.y*.012f,p.z*.031f-p.y*.015f,77)-.5f; float knob=1.f-.62f*low; d+=(1.f-fold((p.x+p.z*.4f)*.0190f+p.y*.0090f+q*1.5f,p.z*.0210f-p.y*.0290f+q,78))*15.f*knob-6.f;
            if (abs(d)<16.f) d+=abs(solid(p.x*.110f+q*2.f,p.y*.125f,p.z*.110f,21)*2.f-1.f)*-7.f*(.35f+.65f*knob)+abs(solid(p.x*.310f,p.y*.350f+q*3.f,p.z*.310f,44)*2.f-1.f)*-2.6f*(.3f+.7f*knob)+3.f; }
        return min(edge,d*.45f);
    }
    float cloud(vec3 p) { return cloudBy(p,1e9f); }
    // Metres to the nearest wall, less rather than more; below zero inside it.
    float rime(vec3 p) {
        bool top=p.y>-60.f; float v=0.f; float d=0.f; bool near=false; rHole=-200.f; rCloud=1e9f;
        if (top) {
            // Far from the ice its small shapes are left out: a sixth of the way at most.
            float s=side(p.x,p.z); float far=swellFar(p.x,p.z,s); float w=p.y-far-10.2f; if (w<60.f) w=p.y-iceBy(p.x,p.z,far,p.y); d=w*.40f; near=w<30.f;
        } else { float far=dome(p.x,p.z)-p.y; v=far-29.6f; if (v<200.f) v=far+ribs(p.x,p.z); d=v*.6f; near=d<112.f; }       // no hole is wider than that
        if (near) { rHole=hole(p); d=max(d,rHole*.6f); } if (top) { float c=cloudBy(p,d); if (c>=d) return d; rCloud=c; return c; }
        if (v>-60.f && p.y<-250.f) { d=melt(d,pillar(p),58.f); float b=(p.y+1128.f)*.5f; if (b<d+34.f) d=melt(d,(p.y-bed(p.x,p.z))*.5f,34.f); if (p.y<-1160.f) d=min(d,porous(p)); } return d;
    }
)
} // namespace genesis::world::rime
