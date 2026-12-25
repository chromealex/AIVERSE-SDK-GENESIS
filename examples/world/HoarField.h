#pragma once
// The halls under the icefall of Iven, a planet of our own invention (docs/alien-systems.md): a tunnel that melt water has left, a great hall with a salt lake and a well
// of daylight over it, a small hall under thin ice, blue all over. One text for the processor and the card, as in RimeField.h: the camera never goes through a wall
// that is drawn. Halls of this kind are known under the glaciers of Iceland and Alaska: water and moving air carve cups with sharp edges between them, clear ice lets the blue through.
//
// Metres. y up, 0: the lake; z into the glacier, x to the left of who goes in. The mouth is at z=-30.
#include "RimeField.h"

namespace genesis::world::hoar {
using inside::vec3; using inside::vec4; using inside::floor; using inside::abs; using inside::sqrt; using inside::min; using inside::max; using inside::clamp; using inside::mix; using inside::smoothstep; using inside::sin;
struct Given { float rAway=0; static vec4 corners(int a, int b, int s) { return rime::Given::corners(a,b,s); } };      // rAway: metres from the eye, small cups are left out far off

GENESIS_BOTH(Field,kHoarGlsl,
    float ease(float t) { return t*t*(3.f-2.f*t); }
    float flat2(float x, float z, int s) { float i=floor(x); float k=floor(z); float u=ease(x-i); float v=ease(z-k); vec4 q=corners(int(i),int(k),s); return mix(mix(q.x,q.y,u),mix(q.z,q.w,u),v); }
    float solid(vec3 p, int s) { float k=floor(p.y); int n=int(k)*13; return mix(flat2(p.x,p.z,(s+n)&63),flat2(p.x,p.z,(s+n+13)&63),ease(p.y-k)); }
    float more(float a, float b, float k) { float h=max(k-abs(a-b),0.f)/k; return max(a,b)+h*h*k*.25f; }
    float less(float a, float b, float k) { float h=max(k-abs(a-b),0.f)/k; return min(a,b)-h*h*k*.25f; }
    float round2(float x, float z) { return sqrt(x*x+z*z); }
    // Cups that moving air has melted: 1 in the middle of one, about 0 on the sharp edges between them.
    float cups(vec3 q, int s) {
        float i=floor(q.x-.5f); float j=floor(q.y-.5f); float k=floor(q.z-.5f); float best=9.f;
        for (int n=0;n<8;n++) { float a=i+float(n&1); float b=j+float((n>>1)&1); float c=k+float(n>>2); vec4 l=corners(int(a)+int(b)*17,int(c)-int(b)*29,s); float x=a+.2f+.6f*l.x-q.x; float y=b+.2f+.6f*l.w-q.y; float z=c+.2f+.6f*l.z-q.z; best=min(best,x*x+y*y+z*z); }
        return 1.f-min(best*1.35f,1.25f);
    }
    float axis(float z) { return 6.f*sin(z*.045f)+3.f*sin(z*.11f+1.f); }
    float base(float z) { return mix(4.2f,1.7f,smoothstep(-10.f,85.f,z)); }
    // The upper side of the glacier: thin over the mouth, some thirty metres over the great hall.
    float over(float x, float z) { return 13.f+22.f*smoothstep(-30.f,105.f,z)+7.f*(flat2(x*.045f+3.f,z*.045f,11)-.5f)-6.f*smoothstep(.62f,.80f,flat2(x*.09f,z*.031f,12))-10.f*smoothstep(40.f,58.f,x); }
    // The ground: ice and gravel, the basin of the lake.
    float bed(float x, float z) {
        float a=(x-6.f)/27.f; float b=(z-121.f)/31.f; float e=min(sqrt(a*a+b*b),1.02f); float h=-6.5f+7.9f*e*e+1.5f*(flat2(x*.13f,z*.13f,14)-.5f);
        h=mix(base(z)-1.3f,h,smoothstep(70.f,94.f,z)); float far=smoothstep(34.f,48.f,round2(x-6.f,z-121.f))*smoothstep(108.f,130.f,z); return mix(h,1.5f,far)+.40f*(flat2(x*.45f,z*.45f,15)-.5f)+.16f*(flat2(x*1.7f,z*1.7f,16)-.5f);
    }
    float egg(vec3 p, float x, float y, float z, float a, float b, float c) { float u=(p.x-x)/a; float v=(p.y-y)/b; float w=(p.z-z)/c; float l=sqrt(u*u+v*v+w*w); float g=sqrt(u*u/(a*a)+v*v/(b*b)+w*w/(c*c)); if (l<.35f) return min(a,min(b,c))*.6f; return l*(1.f-l)/max(g,1e-4f); }
    // How far from the axis of the well, above zero inside it.
    float well(vec3 p) { float x=p.x+7.f-.10f*(p.y-18.f); float z=p.z-112.f+1.2f*sin(p.y*.16f); return 2.5f+.055f*max(p.y-18.f,0.f)+.35f*sin(p.y*.8f+x*1.3f+z*.9f)-round2(x,z); }
    float column(vec3 p, float x, float z, float r) { float w=(p.y-6.f)/11.f; return (round2(p.x-x+.9f*sin(p.y*.21f+x),p.z-z+.7f*sin(p.y*.17f+z))-r*(.75f+.95f*w*w))*.85f; }
    // Metres to the nearest wall as the large forms have it, below zero in the ice.
    float forms(vec3 p) {
        float d=-60.f; float wave=(solid(p*.11f,3)-.5f);
        if (p.z<104.f) { float u=(p.x-axis(p.z))/1.28f; float v=(p.y-base(p.z)-.9f)*1.15f; float r=2.7f+.7f*sin(p.z*.19f)+2.2f*wave; d=min(r-sqrt(u*u+v*v),100.f-p.z); }
        if (p.z>60.f) {
            d=more(d,egg(p,5.f,1.5f,118.f,33.f,18.f,37.f)+6.5f*wave,3.f); d=more(d,egg(p,68.f,3.f,190.f,19.f,10.5f,21.f)+4.f*wave,2.f);
            float t=clamp(((p.x-20.f)*.7071f+(p.z-140.f)*.7071f)/56.f,0.f,1.f); float x=p.x-20.f-39.6f*t; float y=p.y-3.1f-.8f*t; float z=p.z-140.f-39.6f*t; d=more(d,2.6f+2.f*wave-sqrt(x*x+y*y*1.2f+z*z),2.f);
            if (p.y>9.f) d=more(d,well(p),1.6f);
            if (d>-3.f && p.z<158.f) { float c=min(min(column(p,-15.f,101.f,1.6f),column(p,-19.f,127.f,2.2f)),min(column(p,25.f,108.f,1.4f),column(p,2.f,147.f,1.8f))); d=less(d,c,2.4f); }
        }
        return d;
    }
    float hoar(vec3 p) {
        float d=forms(p); if (d>-1.5f && d<1.7f) { float way=p.z*.72f+1.1f*solid(p*.23f,5);
            d+=(cups(vec3(p.x*.50f,p.y*.58f,way*.50f),21)-.45f)*mix(.45f,.85f,smoothstep(76.f,96.f,p.z)); if (rAway<45.f) d+=(cups(vec3(p.x*1.5f+3.f,p.y*1.7f,way*1.4f),33)-.45f)*.17f*(1.f-smoothstep(25.f,45.f,rAway)); }
        return less(d,p.y-bed(p.x,p.z),.9f);
    }
)
} // namespace genesis::world::hoar
