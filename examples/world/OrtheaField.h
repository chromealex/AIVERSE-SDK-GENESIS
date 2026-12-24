#pragma once
// The ocean of Orthea, a planet of our own (docs/film-planets.md): a thick living liquid that stirs by itself and raises from itself things hundreds of metres
// tall. Their forms come from real liquids: spikes of a ferrofluid, loops of the Sun's prominences, columns of a lava lamp. One text for the processor and the card,
// as in InsideField.h, so nobody flies through what is drawn.
//
// Metres. y up, 0: the ocean at rest; the station hangs over x=z=0. pWhen: x seconds, y how far the columns have grown (0..1).
#include "RimeField.h"

namespace genesis::world::orthea {
using namespace inside;
inline float atan2(float a, float b) { return std::atan2(a,b); }
struct Given {
    vec4 pWhen{0,1,1,0};
    float rPixel=0;      // metres a pixel is wide there: what is finer is left out; the camera meets all of it
    static vec4 corners(int a, int b, int s) { return rime::Given::corners(a,b,s); }
};
inline constexpr const char* kNumbersGlsl="#define atan2 atan\nuniform highp sampler2D tex0;\nfloat rPixel=0.;\nvec4 corners(int a,int b,int s){ if(s>95) s-=64; return texelFetch(tex0,ivec2((a&127)+(s&7)*128,(b&127)+(s>>3)*128),0); }\n";
/// Middles of what stands in the field: x, z; the same numbers as in the text below.
struct At { double x, z; };
inline constexpr At kEddy{1500,-1900}, kCrown{-1900,-2300}, kColumns{3900,-5200}, kLoops{-900,-4300};

GENESIS_BOTH(Field,kOrtheaGlsl,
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
    // The great eddy turns as a whole near its middle and lets go of the ocean farther out. x, y: the place turned with it; z: metres down; w: 1 in it, 0 outside.
    vec4 eddy(float x, float z) {
        float a=x-1500.f; float b=z+1900.f; float r=long2(a,b); vec4 q; q.x=x; q.y=z; q.z=0.f; q.w=0.f; if (r>1500.f) return q;
        float w=1.f-smoothstep(250.f,1500.f,r); float t=w*w*3.6f; float c=cosine(t); float s=sin(t); q.x=1500.f+a*c-b*s; q.y=-1900.f+a*s+b*c; q.w=w; q.z=210.f*exp(-r*r/67600.f)+46.f*exp(-r/330.f)-26.f*exp(-(r-640.f)*(r-640.f)/48000.f); return q;
    }
    // Height of the ocean by itself: broad slow swell, folds, the eddy. n: layers of the stirring.
    vec4 plasmAt(float x, float z, float n) {
        vec4 w=eddy(x,z); vec4 q=stir(begin(w.x,w.y),n); float t=pWhen.x; float a=x*.0061f+z*.0024f+1.1f*sin(z*.0013f+t*.02f)-t*.085f; float b=z*.0052f-x*.0031f+1.3f*sin(x*.0011f)-t*.071f; float e=sin(a); float g=sin(b);
        q.z=q.z*(1.f-.35f*w.w)+9.f*e*e*e+9.f*e+8.f*g-w.z; return q;
    }
    float plasm(float x, float z) { return plasmAt(x,z,5.f).z; }
    // The crown: where a hidden pull is strong the liquid stands up in spikes, six round each, as a ferrofluid does over a magnet; they lean outwards and breathe.
    float spike(float x, float z, float y, float i, float k, float shift) {
        float a=(i+shift)*96.f; float b=(k+shift)*166.f; float r=long2(a,b); float w=1.f-smoothstep(60.f,560.f,r); if (w<=.02f) return 200.f; vec4 q=corners(int(i)+40,int(k)+40,shift>.2f?12:13);
        float H=34.f*w+w*(300.f+70.f*q.x)*(.86f+.14f*sin(pWhen.x*.23f-r*.012f+q.y*2.f)); float up=clamp(y/H,0.f,1.f); float lean=y*(.10f+.42f*r/560.f)/max(r,1.f);
        float d=long2(x-a-a*lean,z-b-b*lean)-(50.f*w+6.f)*(1.f-pow(up,.52f)); return max(d,(y-H)*.5f);
    }
    float crown(vec3 p) {
        float x=p.x+1900.f; float z=p.z+2300.f; float y=max(p.y+34.f,0.f); float r=long2(x,z); float far=max(r-830.f,p.y-370.f); if (far>50.f) return far;
        float back=1.f/(1.f+y*(.10f/max(r,60.f)+.00062f)); float a=x*back; float b=z*back; float d=200.f;     // where the foot of a spike that leans past here would be
        for (int s=0;s<2;++s) { float h=float(s)*.5f; float i=floor(a/96.f-h+.5f); float k=floor(b/166.f-h+.5f); d=melt(d,spike(x,z,y,i,k,h),16.f); float j=a/96.f-h>i?i+1.f:i-1.f; d=melt(d,spike(x,z,y,j,k,h),16.f); }
        return d*.62f;
    }
    // The loops: ropes of liquid that rise, arch over and sink back, one behind another, as the prominences of a star do. Beads of it run along them.
    float loop1(vec3 p, float i) {
        vec4 q=corners(int(i)+50,7,14); float e=1.f-.55f*i*i/64.f; float R=(210.f+190.f*q.x)*e; float tall=1.15f+.55f*q.y; float y=max(p.y+30.f,0.f)/tall; float z=p.z+120.f*(q.z-.5f); float l=long2(z,y); float a=atan2(y,z);
        float x=p.x-i*430.f-150.f*(q.w-.5f)-70.f*sin(a*2.f+q.x*6.f+pWhen.x*.05f)*sin(a); float twist=a*7.f+pWhen.x*.09f+q.y*6.f; float foot=1.f-smoothstep(0.f,.55f,sin(a)); float open=21.f*sin(a)*sin(a)+3.f; float c=cosine(twist)*open; float s=sin(twist)*open;
        float bead=sin(a*9.f-pWhen.x*.16f+q.z*6.f); float r=5.5f+4.f*q.w+6.f*max(bead,0.f)*bead+34.f*foot*foot; float u=l-R; return melt(long2(x-c,u-s)-r,long2(x+c,u+s)-r*.72f,14.f);
    }
    float loops(vec3 p) {
        vec3 v=p; v.x=p.x+900.f; v.z=p.z+4300.f+180.f*sin((p.x+900.f)*.0014f); float far=max(max(abs(v.x)-3700.f,abs(v.z)-620.f),p.y-790.f); if (far>60.f) return far;
        float i=clamp(floor(v.x/430.f+.5f),-8.f,8.f); float d=loop1(v,i); float j=v.x/430.f>i?i+1.f:i-1.f; if (abs(j)<8.5f) d=melt(d,loop1(v,j),18.f); return min(d*.55f,190.f);
    }
    // The columns: warm liquid rises through cold in stems and drops, neck by neck, as in a lava lamp; a drop that has come off hangs over its stem. They grow and sink back.
    float columns(vec3 p) {
        float x=p.x-3900.f; float z=p.z+5200.f; float g=pWhen.y; float far=max(long2(x,z)-760.f,p.y-1420.f); if (far>90.f) return far; float d=700.f;
        for (int n=0;n<7;++n) {
            vec4 q=corners(n*3+2,n*5+1,15); float a=float(n)*2.399f+q.x*.7f; float o=n==0?0.f:210.f+58.f*float(n); float H=(n==0?1130.f:420.f+560.f*q.y)*g; if (H<20.f) continue; float y=max(p.y,0.f); float sway=y*.05f;
            float u=x-o*cosine(a)-sway*sin(y*.0052f+pWhen.x*.04f+q.z*6.f); float v=z-o*sin(a)-sway*cosine(y*.0047f+pWhen.x*.033f+q.w*6.f); float r=long2(u,v); float wide=n==0?1.35f:.75f+.4f*q.z;
            float s=y*.0118f/wide-pWhen.x*.055f+q.w*6.f; float b=.5f+.5f*sin(s+.55f*sin(s)); float R=(17.f+46.f*b*b+74.f*exp(-y/70.f))*wide; float top=78.f*wide; float c=sqrt(r*r+(p.y-H+top)*(p.y-H+top)*.62f)-top*.98f;
            float stem=max(r-R,(p.y-H+top)*.8f); d=melt(d,melt(stem,c,44.f*wide),46.f); float k=.5f+.5f*sin(pWhen.x*.045f+q.y*6.f); float m=p.y-H-(28.f+70.f*k)*wide; d=melt(d,sqrt(r*r+m*m*.8f)-(20.f+16.f*q.x)*wide*g,30.f*(1.f-k)+4.f);
        }
        return d*.60f;
    }
    // The station, a tuning fork 330 m tall that listens to the ocean: two hollow blades joined by a bow, decks between them, a stem, a landing place, and a bell on a cable near the liquid.
    float plate(float x, float y, float z, float a, float b, float c, float e) { float u=max(abs(x)-a+e,0.f); float v=max(abs(y)-b+e,0.f); float w=max(abs(z)-c+e,0.f); return sqrt(u*u+v*v+w*w)-e+min(max(abs(x)-a+e,max(abs(y)-b+e,abs(z)-c+e)),0.f); }
    float station(vec3 p) {
        float y=p.y-640.f; float r=long2(p.x,p.z); float far=max(r-95.f,abs(y-10.f)-200.f); float cable=max(r-.35f,max(-y-590.f,y+150.f)); float bell=max(r-7.f*clamp((-y-572.f)/22.f+.25f,.1f,1.f),abs(y+586.f)-14.f)*.7f; float low=min(cable,bell); if (far>25.f) return min(far,low);
        float x=abs(p.x); float l=y<0.f?long2(p.x,y):x; float t=1.f-.52f*smoothstep(-10.f,176.f,y); float rib=.55f*smoothstep(.80f,.95f,abs(sin(y*.2618f))); float u=(l-36.f)/(7.5f*t+rib); float w=p.z/(16.f*t+rib); float k=sqrt(sqrt(u*u*u*u+w*w*w*w)); float d=(k-1.f)*7.f*t; d=max(d,y-172.f+.35f*(x-36.f));
        for (int i=0;i<3;++i) { float f=float(i); d=min(d,plate(p.x,y-22.f-f*37.f,p.z,33.f,2.4f-.3f*f,12.f-2.6f*f-x*.10f,1.1f)); }
        d=melt(d,max(r-5.f-9.f*smoothstep(-62.f,-36.f,y),max(-y-140.f,y+34.f)),3.f); d=min(d,plate(p.x,y+84.f,p.z,34.f-abs(p.z)*.35f,1.5f,26.f,1.2f)); d=min(d,max(r-10.f-5.f*sin((y+150.f)*.12f),abs(y+138.f)-13.f)*.8f);
        d=min(d,max(plate(x-60.f,y-75.f,p.z,17.f,50.f,.45f,.3f),abs(y-75.f)+x*.9f-88.f)*.7f); d=min(d,plate(x-47.f,y-52.f,p.z,7.f,.9f,.9f,.3f)); d=min(d,plate(x-47.f,y-92.f,p.z,7.f,.9f,.9f,.3f)); return min(d,low);
    }
    // Metres to the nearest thing, less rather than more. x: them, y: the number of what it is: 0 ocean, 1 crown, 2 loops, 3 columns, 4 station; z: how much farther than the ocean the next thing is.
    vec4 nearestOf(vec3 p) {
        vec4 o; o.y=0.f; o.z=1e4f; o.w=0.f; float s=p.y>70.f?(p.y-46.f)*.8f:(p.y-plasm(p.x,p.z))*.62f; o.x=s; float a=crown(p); float b=loops(p); float c=columns(p); float f=min(a,min(b,c)); o.z=f-s;
        if (f<s) o.y=a<=f?1.f:b<=f?2.f:3.f; o.x=p.y<=70.f?melt(s,f,a<=f?26.f:34.f):min(s,f); float t=station(p); if (t<o.x) { o.x=t; o.y=4.f; } return o;
    }
    float room(vec3 p) { return nearestOf(p).x; }
)
} // namespace genesis::world::orthea
