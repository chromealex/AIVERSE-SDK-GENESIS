#pragma once
// The ocean of Solaris (docs/film-planets.md): a thick living liquid that stirs by itself and builds from itself things kilometres long. One text for the
// processor and the card, as in InsideField.h, so nobody flies through what is drawn. Sizes of the forms are those of the novel; shapes are ours.
//
// Metres. y up, 0: the ocean at rest; the station hangs over x=z=0. pWhen: x seconds, y how far the symmetriad has grown (0..1), z how strongly all of it stirs.
#include "RimeField.h"

namespace genesis::world::solaris {
using namespace inside;
inline float atan2(float a, float b) { return std::atan2(a,b); }
struct Given {
    vec4 pWhen{0,1,1,0};
    float rPixel=0;      // metres a pixel is wide there: what is finer is left out; the camera meets all of it
    float rLoose=0;      // 1: what mimoid() said is less than the way to it, not the way itself
    static vec4 corners(int a, int b, int s) { return rime::Given::corners(a,b,s); }
};
inline constexpr const char* kNumbersGlsl="#define atan2 atan\nuniform highp sampler2D tex0;\nfloat rPixel=0., rLoose=0.;\nvec4 corners(int a,int b,int s){ if(s>95) s-=64; return texelFetch(tex0,ivec2((a&127)+(s&7)*128,(b&127)+(s>>3)*128),0); }\n";
/// Middles of what stands in the field: x, z; the same numbers as in the text below.
struct At { double x, z; };
inline constexpr At kFunnel{1500,-1900}, kMimoid{-1900,-2300}, kSymmetriad{3900,-5200}, kExtensor{-900,-4300}, kIsland{-2600,1500};

GENESIS_BOTH(Field,kSolarisGlsl,
    float ease(float t) { return t*t*(3.f-2.f*t); }
    float flat2(float x, float z, int s) { float i=floor(x); float k=floor(z); float u=ease(x-i); float v=ease(z-k); vec4 q=corners(int(i),int(k),s); return mix(mix(q.x,q.y,u),mix(q.z,q.w,u),v); }
    // Soft noise in space, 0..1.
    float solid(float x, float y, float z, int s) { float k=floor(y); int n=int(k)*13; return mix(flat2(x,z,(s+n)&63),flat2(x,z,(s+n+13)&63),ease(y-k)); }
    float long2(float x, float z) { return sqrt(x*x+z*z); }
    float melt(float a, float b, float k) { float h=max(k-abs(a-b),0.f)/k; return min(a,b)-h*h*k*.25f; }
    float cosine(float a) { return sin(a+1.5707963f); }
    // The stirring: layers of liquid slide over one another, each finer than the last and turned from it, so what floats is drawn into curls and threads and never
    // tears. x, y: where the liquid at a place has come from, in units of 230 m; z: metres of height, round folds with narrow creases between them; w: how near a crease.
    // layers: how many of them, the last one in part, so that they come and go without a seam.
    vec4 stir(vec4 q, float layers) {
        float c=.8f; float s=.6f; float f=1.f; float k=1.f;
        for (int i=0;i<20;++i) {
            float w=min(layers-float(i),1.f); if (w<=0.f) break; { float a=f*(c*q.y-s*q.x)+pWhen.x*(.050f+.021f*float(i))+float(i)*1.9f; float b=sin(a); float m=.74f*w/f; q.x+=c*m*b; q.y+=s*m*b; float e=abs(cosine(a*.5f+.6f)); q.z+=(i<3?17.f:24.f)*w*(e-.6366f)/f; q.w+=w*(1.f-e)*(1.f-e)*(i<4?.60f:1.1f*k); }
            float n=.6f*c-.8f*s; s=.8f*c+.6f*s; c=n; f*=1.46f; k*=.84f;
        }
        return q;
    }
    vec4 begin(float x, float z) { vec4 q; q.x=x/230.f; q.y=z/230.f; q.z=0.f; q.w=0.f; return q; }
    // The great funnel turns as a whole near its middle and lets go of the ocean farther out. x, y: the place turned with it; z: metres down; w: 1 in it, 0 outside.
    vec4 funnel(float x, float z) {
        float a=x-1500.f; float b=z+1900.f; float r=long2(a,b); vec4 q; q.x=x; q.y=z; q.z=0.f; q.w=0.f; if (r>1500.f) return q;
        float w=1.f-smoothstep(250.f,1500.f,r); float t=w*w*3.6f; float c=cosine(t); float s=sin(t); q.x=1500.f+a*c-b*s; q.y=-1900.f+a*s+b*c; q.w=w; q.z=210.f*exp(-r*r/67600.f)+46.f*exp(-r/330.f)-26.f*exp(-(r-640.f)*(r-640.f)/48000.f); return q;
    }
    // Height of the ocean by itself: broad slow swell, folds, the funnel. n: layers of the stirring.
    vec4 plasmAt(float x, float z, float n) {
        vec4 w=funnel(x,z); vec4 q=stir(begin(w.x,w.y),n); float t=pWhen.x; float a=x*.0061f+z*.0024f+1.1f*sin(z*.0013f+t*.02f)-t*.085f; float b=z*.0052f-x*.0031f+1.3f*sin(x*.0011f)-t*.071f; float e=sin(a); float g=sin(b);
        q.z=q.z*(1.f-.35f*w.w)+9.f*e*e*e+9.f*e+8.f*g-w.z; return q;
    }
    float plasm(float x, float z) { return plasmAt(x,z,5.f).z; }
    // An old mimoid: a mass like yeast in foam, 1200 by 420 m, domes on domes.
    // Puffs that crowd out of a mass d metres away: balls of one size, each inside its own cell of two grids that fill each other's gaps.
    float puffs(vec3 p, float d, float cell, int s) {
        if (d<-cell*.62f || cell<rPixel*2.5f) return d; float o=d; float off=max(d-cell*.12f,0.f)*2.f;
        for (int g=0;g<2;++g) {
            float x=p.x/cell+float(g)*.5f; float y=p.y/cell+float(g)*.5f+.21f; float z=p.z/cell+float(g)*.5f; float i=floor(x); float j=floor(y); float k=floor(z); vec4 q=corners(int(i)+int(j)*17,int(k)-int(j)*29,s+g);
            float r=.30f+.20f*q.w; float f=1.f-2.f*r; float a=x-i-r-q.x*f; float b=y-j-r-q.y*f; float c=z-k-r-q.z*f; o=melt(o,(sqrt(a*a+b*b+c*c)-r)*cell+off,cell*.12f);
        }
        return o;
    }
    float mimoid(vec3 p) {
        rLoose=1.f;        float x=p.x+1900.f; float z=p.z+2300.f; float u=(x*.92f+z*.39f)/600.f; float v=(z*.92f-x*.39f)/215.f; float hump=.42f+.85f*flat2(x*.0052f,z*.0061f,12); float w=(p.y+20.f)/(150.f*hump); float l=sqrt(u*u+v*v+w*w); float d=(l-1.f)*150.f*hump; float left=96.f;      // metres that the puffs still to come may stand out
        float cell=118.f; for (int i=0;i<6;++i) { if (d>left+rPixel*6.f+cell*.05f) return (d-left)*(i==0?.75f:.45f); d=puffs(p,d,cell,11+i*6); left-=cell*.48f; cell*=.40f; } rLoose=0.f; return d*.45f;
    }
    // An extensor: a trough some kilometres long between two walls thin as a skin, that ribs hold up. It creeps sideways.
    float extensor(vec3 p) {
        float x=p.x+900.f; float z=p.z+4300.f+260.f*sin(x*.00135f+pWhen.x*.006f)+90.f*sin(x*.0043f-pWhen.x*.011f); float e=smoothstep(3300.f,1500.f,abs(x)); if (e<=0.f || abs(z)>420.f) return max(abs(z)-300.f,90.f)+max(abs(x)-3300.f,0.f)*.4f;
        float H=150.f*e*(.78f+.22f*sin(x*.0062f+1.f)); float y=clamp(p.y/max(H,1.f),0.f,1.f); float lean=95.f*e-46.f*y*y+14.f*sin(x*.021f+y*2.2f); float rib=abs(sin(x*.052f+.8f*sin(p.y*.02f))); float d=abs(abs(z)-lean)-(9.f*(1.f-y)*(1.f-y)+1.4f+5.f*(1.f-smoothstep(0.f,.33f,rib)));
        float top=p.y-H-9.f*rib-12.f*flat2(x*.031f,z*.02f,9); return max(d,top)*.55f;
    }
    // A symmetriad: two halves that mirror each other, vaults inside vaults, 1300 m over the ocean at its height. It comes up as one bright ball.
    float ball(float x, float y, float z, float a, float b, float c, float r) { return sqrt((x-a)*(x-a)+(y-b)*(y-b)+(z-c)*(z-c))-r; }
    float symmetriad(vec3 p) {
        float g=pWhen.y; float x=abs(p.x-3900.f); float z=abs(p.z+5200.f); float y=p.y+(1.f-g)*1400.f; float far=sqrt(x*x+z*z+(y-300.f)*(y-300.f))-1180.f; if (far>160.f) return far;
        float h=ball(x,y*.8f,z,0.f,120.f,0.f,560.f); h=melt(h,ball(x,y*.62f,z,250.f,440.f,0.f,260.f),70.f); h=melt(h,ball(x,y*.55f,z,120.f,610.f,0.f,120.f),40.f); h=melt(h,ball(x,y,z,520.f,110.f,330.f,250.f),60.f); h=melt(h,ball(x,y*.8f,z,300.f,250.f,430.f,210.f),50.f); h=melt(h,ball(x,y,z,860.f,20.f,120.f,170.f),50.f); if (h>60.f) return h*.75f;
        float a=x/200.f; float b=z/200.f; float c=(y-60.f)/200.f; float k=1.f;
        for (int i=0;i<8;++i) { a=2.f*clamp(a,-.924f,.924f)-a; b=2.f*clamp(b,-.908f,.908f)-b; c=2.f*clamp(c,-.924f,.924f)-c; float m=max(1.05f/(a*a+b*b+c*c),1.f); a*=m; b*=m; c*=m; k*=m; }
        float r=sqrt(a*a+b*b); float d=max(r-.928f,abs(r*c)/sqrt(a*a+b*b+c*c))/k*200.f; return max(d-1.2f,h)*.72f;
    }
    // The station: a disc 200 m wide, four storeys at the middle and two at the rim, on the thrust of its gravitors. y counts from its middle floor.
    float slab(float r, float y, float R, float h, float e) { float a=r-R+e; float b=abs(y)-h+e; return min(max(a,b),0.f)+long2(max(a,0.f),max(b,0.f))-e; }
    float station(vec3 p) {
        float x=p.x; float y=p.y-640.f; float z=p.z; float r=long2(x,z); float d=slab(r,y,100.f,4.2f,2.6f); if (d>60.f) return d-20.f;
        d=melt(d,slab(r,y-3.f,47.f,8.4f,3.f),5.f); d=min(d,slab(r,y-13.f,19.f,5.5f,4.5f)); d=max(d,-slab(r,y,101.5f,.9f,.3f)*1.f+0.f-max(97.5f-r,0.f));
        d=min(d,slab(abs(r-71.f),y-5.2f,3.2f,1.6f,1.f)); d=min(d,slab(r,y+9.f,30.f,5.5f,3.5f)); d=min(d,slab(abs(r-52.f),y+6.f,5.f,2.6f,1.8f)); d=max(d,-slab(r,y+17.f,12.f,6.f,1.f));
        // Twelve ribs go out over the roof; every other one ends in a nacelle of a gravitor.
        float a=atan2(z,x)*1.9098593f; float i=floor(a+.5f); float t=(a-i)/1.9098593f*r; float ribs=max(abs(t)-1.1f,max(abs(y)-5.6f,abs(r-73.f)-27.f)); d=min(d,ribs);
        float odd=i-2.f*floor(i*.5f); if (odd<.5f) { float u=long2(t,r-88.f); d=min(d,slab(u,y+5.6f,6.2f,3.8f,1.6f)); d=max(d,-slab(u,y+10.f,4.3f,2.2f,.4f)); }
        float mast=max(long2(x-9.f,z+4.f)-.45f,abs(y-28.f)-13.f); d=min(d,mast); return d;
    }
    // Metres to the nearest thing, less rather than more. The number of what it is: 0 ocean, 1 mimoid, 2 extensor, 3 symmetriad, 4 station.
    vec4 nearestOf(vec3 p) {
        vec4 o; o.y=0.f; o.x=1e9f; o.z=0.f; o.w=0.f;
        if (p.y<340.f) { float s=(p.y>70.f?p.y-46.f:p.y-plasm(p.x,p.z))*.62f; float m=mimoid(p); float e=extensor(p); o.x=min(s,min(m,e)); if (p.y<=70.f) { o.x=melt(rLoose>.5f?min(s,m):melt(s,m,14.f),e,30.f); } if (m<s && m<e) o.y=1.f; else if (e<s) o.y=2.f; o.z=min(m,e)-s; } else o.x=(p.y-190.f)*.8f;
        float g=symmetriad(p); if (g<o.x) { if (o.y<.5f && o.x-g<14.f) o.z=o.x-g; o.x=g; o.y=3.f; } float t=station(p); if (t<o.x) { o.x=t; o.y=4.f; } return o;
    }
    float room(vec3 p) { return nearestOf(p).x; }
)
} // namespace genesis::world::solaris
