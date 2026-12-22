#pragma once
// Air of a planet from the ground to space, one piece of GLSL for the ground, the sea, the clouds and the sky itself.
// Rayleigh and Mie of PRISMA's physical sky. PRISMA starts its steps at the eye and paints only empty pixels, so it knows
// neither a planet seen from outside nor haze over the land; here the light's way through the air is Chapman's function.
#include "engine/render/Math3D.h"
#include <cmath>

namespace genesis::world {

struct Air {                                    // block U2, metres and scene axes
    float centre[4]{};                          // the planet's centre from the eye; radius
    float eye[4]{};                             // up at the eye; height of the eye over the radius
    float ray[4]{};                             // Rayleigh scattering per metre; scale height
    float mie[4]{};                             // Mie scattering per metre by channel; scale height
    float sun[4]{0,1,0,1};                      // towards the light; its angular radius
    float light[4]{1,1,1,1};                    // colour and strength: a white wall facing it shines 1
    float more[4]{0,1,0,0};                     // Mie extinction per metre; metres in a scene unit; thickness; seconds
};

inline constexpr const char* kAirBlock=
    "layout(std140) uniform U2 { vec4 a_centre; vec4 a_eye; vec4 a_ray; vec4 a_mie; vec4 a_sun; vec4 a_light; vec4 a_more; };\n";
/// Directions in scene axes, distances in metres from the eye.
inline constexpr const char* kAirGlsl=R"(
// Air along the ray to the light from height h in units of scale heights: x planet radius / scale height.
float chapman(float x,float h,float mu) {
    float c=1.2533*sqrt(x+h),e=exp(-max(h,-2.0));
    if(mu>=0.0)return c/(c*mu+1.0)*e;
    float s=sqrt(max(1.0-mu*mu,0.0)),x0=s*(x+h);
    return min(2.0*1.2533*sqrt(x0)*exp(min(x-x0,40.0))-c/(1.0-c*mu)*e,1e8);
}
// Sunlight left at radius r with the sun at the cosine mu from the zenith.
vec3 airSun(float r,float mu) {
    if(a_more.z<=0.0)return vec3(1);
    float h=r-a_centre.w;
    vec3 t=a_ray.xyz*a_ray.w*chapman(a_centre.w/a_ray.w,h/a_ray.w,mu)+a_more.x*a_mie.w*chapman(a_centre.w/a_mie.w,h/a_mie.w,mu);
    return exp(-min(t,60.0));
}
// Light of the whole sky on flat ground, against the same white wall.
vec3 airSky(float mu) {
    if(a_more.z<=0.0)return vec3(0);
    vec3 d=a_ray.xyz*a_ray.w+a_mie.xyz*a_mie.w*0.5;
    vec3 gone=exp(-(d+a_more.x*a_mie.w*0.2)*0.75/(max(mu,0.0)+0.12));
    float day=smoothstep(-0.16,0.25,mu);
    return a_light.rgb*a_light.w*(vec3(1)-exp(-d*2.2))*mix(gone*0.12*smoothstep(-0.32,0.0,mu),gone*(0.35+0.65*max(mu,0.0)),day);
}
// Light L gathered between t0 and t1 metres along d and what is left of the light T from behind.
void airPath(vec3 d,float t0,float t1,int steps,out vec3 L,out vec3 T) {
    L=vec3(0);T=vec3(1);
    if(a_more.z<=0.0 || t1<=t0)return;
    float R=a_centre.w,r0=R+a_eye.w,mu=dot(a_eye.xyz,d),nu=dot(d,a_sun.xyz),k=mix(1.0,2.0,exp(-max(a_eye.w,0.0)/(3.0*a_ray.w)));
    float pr=0.0596831*(1.0+nu*nu)*3.14159,g=0.76,pm=3.14159*0.0795775*(1.0-g*g)/pow(max(1.0+g*g-2.0*g*nu,0.001),1.5);
    float a=0.0;
    for(int i=0;i<steps;++i) {
        float b=pow(float(i+1)/float(steps),k),t=t0+(t1-t0)*(a+b)*0.5,dt=(t1-t0)*(b-a);a=b;
        float q=t*(2.0*r0*mu+t),h=a_eye.w+q/(r0+sqrt(max(r0*r0+q,0.0))),r=R+h;
        vec3 up=(d*t-a_centre.xyz)/r;
        float ms=dot(up,a_sun.xyz),er=exp(-max(h,-2.0*a_ray.w)/a_ray.w),em=exp(-max(h,-2.0*a_mie.w)/a_mie.w);
        vec3 sr=a_ray.xyz*er,sm=a_mie.xyz*em,ext=sr+a_more.x*em,s=exp(-ext*dt);
        vec3 lit=airSun(r,ms)*(sr*pr+sm*pm)+airSky(ms)/max(a_light.rgb*a_light.w,1e-4)*(sr+sm)*0.25;
        L+=T*lit*(1.0-s)/max(ext,1e-9);
        T*=s;
    }
    L*=a_light.rgb*a_light.w;
}
// Where the ray runs in the air, metres; empty when y<=x.
vec2 airSpan(vec3 d) {
    float r0=a_centre.w+a_eye.w,rt=a_centre.w+a_more.z,b=dot(a_centre.xyz,d),c=(r0-rt)*(r0+rt),q=b*b-c;
    if(q<=0.0)return vec2(0);
    q=sqrt(q);
    // The small root by way of the big one, or it drowns in rounding.
    float far=b+q,near=b-q;
    if(b>0.0)near=c/far;else far=c/near;
    return vec2(max(near,0.0),max(far,0.0));
}
void airHaze(vec3 d,float t,out vec3 L,out vec3 T) {
    vec2 s=airSpan(d);
    airPath(d,s.x,min(s.y,t),8,L,T);
}
)";

} // namespace genesis::world
