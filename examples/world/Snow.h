#pragma once
// Snow under the eye: what the wind and the sun make of it. Long drifts, ledges cut by the wind (sastrugi), a crust with lumps, grains, and single
// crystals that flash as one moves. The ground's shader calls it where snow lies, on any planet with air; docs/seasons.md.
//
// The shapes are drawn, no planet's snow is measured so finely. Sizes: S. Filhol, M. Sturm, "Snow bedforms", J. Geophys. Res. Earth Surface 120 (2015).

namespace genesis::world {
/// snowSkin(): at, the place on the lattice of 64 m, planet's axes, metres; wide: on that of 4096 m, block: which copy of it, for drifts and ledges, which
/// are seen from far enough to show a pattern that repeats; turn: from those axes to the scene's; much: share of snow; px: width of a
/// pixel, metres. Changed in place: base, n, rough. Returns how open to the sky the place is. snowSpark(): the light of the flashing crystals.
/// Under SNOW_LEAN (phones) only drifts and ledges are drawn.
inline constexpr const char* kSnowGlsl=R"(
float snowHash(ivec3 c) { uvec3 u=uvec3(c); uint h=u.x*0x85EBCA77u; h^=h>>15; h=(h^u.y)*0xC2B2AE3Du; h^=h>>13; h=(h^u.z)*0x27D4EB2Fu; h^=h>>16; return float(h>>8)/8388607.5-1.0; }
// Slope and value; it repeats after `wrap` cells, powers of two. snowWide() never does: `from` is the cell the place is counted from.
vec4 snowMix(vec3 f,ivec3 i,ivec3 j) {
    vec3 u=f*f*(3.0-2.0*f),d=6.0*f*(1.0-f);
    float a=snowHash(i),b=snowHash(ivec3(j.x,i.yz)),c=snowHash(ivec3(i.x,j.y,i.z)),e=snowHash(ivec3(j.xy,i.z)),g=snowHash(ivec3(i.xy,j.z)),h=snowHash(ivec3(j.x,i.y,j.z)),l=snowHash(ivec3(i.x,j.yz)),m=snowHash(j);
    vec4 x0=vec4(a,c,g,l),x1=vec4(b,e,h,m),x=mix(x0,x1,u.x),s=x1-x0; vec2 y=mix(x.xz,x.yw,u.y),t=x.yw-x.xz,q=mix(s.xz,s.yw,u.y);
    return vec4(mix(q.x,q.y,u.z)*d.x,mix(t.x,t.y,u.z)*d.y,(y.y-y.x)*d.z,mix(y.x,y.y,u.z));
}
vec4 snowNoise(vec3 p,ivec3 wrap) { vec3 k=floor(p); ivec3 i=ivec3(k)&(wrap-1); return snowMix(p-k,i,(i+1)&(wrap-1)); }
vec4 snowWide(vec3 p,ivec3 from) { vec3 k=floor(p); ivec3 i=ivec3(k)+from; return snowMix(p-k,i,i+1); }
float snowSkin(vec3 at,vec3 wide,ivec3 block,mat3 turn,vec3 up,float much,float px,inout vec3 base,inout vec3 n,inout float rough) {
    float on=smoothstep(0.25,0.7,much)*smoothstep(0.9,0.3,px),open=1.0; if(on<=0.0)return 1.0;
    // Drifts a metre wide and four long; ledges run along them, thick where the wind has laid most.
    vec3 slope=vec3(0.0); vec4 a=snowWide(wide*vec3(1.0,0.25,1.0),block*ivec3(4096,1024,4096)); slope+=a.xyz*vec3(1.0,0.25,1.0)*0.13;
    float w=smoothstep(0.30,0.09,px);
    if(w>0.0) {
        vec3 k=vec3(4.0,0.5,4.0); vec4 b=snowWide(wide*k+vec3(a.w*2.0,a.x*0.3,a.w*1.5),block*ivec3(16384,2048,16384));
        float e=clamp((b.w-0.02+a.w*0.35)/0.34,0.0,1.0),high=e*e*(3.0-2.0*e); slope+=b.xyz*k*(6.0*e*(1.0-e)/0.34*0.020*w); open-=0.34*w*(1.0-high);
    }
#ifndef SNOW_LEAN
    w=smoothstep(0.035,0.010,px);
    // The lattices of the small ones are turned by the angle of a triangle 3, 4, 5, or lumps would stand in rows.
    const mat3 A=mat3(3.0,-4.0,0.0,4.0,3.0,0.0,0.0,0.0,5.0),B=mat3(5.0,0.0,0.0,0.0,3.0,-4.0,0.0,4.0,3.0);
    if(w>0.0) {
        vec4 c=snowNoise(A*at*2.0,ivec3(128)); slope+=c.xyz*A*2.0*0.0105*w; open+=0.10*c.w*w;
        float f=w*smoothstep(0.009,0.003,px); if(f>0.0) { vec4 e=snowNoise(B*(A*at)*2.0+c.zxy*0.45,ivec3(128)); slope+=e.xyz*B*A*2.0*0.0016*f; open+=0.05*e.w*f; }
    }
    w=smoothstep(0.0022,0.0007,px);
    if(w>0.0) { vec4 g=snowNoise(B*at*64.0,ivec3(4096)),h=snowNoise(A*(B*at)*32.0+g.yzx*0.4,ivec3(2048)); slope+=(g.xyz*B*64.0*0.00030+h.xyz*A*B*32.0*0.00013)*w; open+=(0.07*g.w+0.05*h.w)*w; }
#endif
    vec3 s=turn*slope; s-=up*dot(s,up);
    n=normalize(n-s*on); open=mix(1.0,open,on);
    base*=mix(vec3(1.0),mix(vec3(0.42,0.52,0.66),vec3(0.80),open),on);      // light that comes out of a hollow has gone a longer way through ice, which takes the red
    rough=mix(rough,0.85,on); return open;
}
#ifndef SNOW_LEAN
// Faces of single crystals: one in a cell, as wide as a pixel or two whatever the height, turned at random. It flashes when it throws the star at the eye.
vec3 snowSpark(vec3 at,vec3 n,vec3 v,vec3 sun,float much,float px) {
    float l=max(log2(max(px*3.0,0.0008)*1024.0),0.0),k=floor(l),on=smoothstep(0.3,0.8,much)*smoothstep(0.02,0.004,px)*smoothstep(0.0,0.1,dot(n,sun)); if(on<=0.0)return vec3(0.0);
    vec3 h=normalize(v+sun),sum=vec3(0.0);
    for(int o=0;o<2;o++) {
        float size=exp2(k+float(o))/1024.0,part=o==0?1.0-(l-k):l-k; vec3 q=at/size,c=floor(q),f=q-c-0.5; ivec3 i=ivec3(c)&(int(64.0/size+0.5)-1);
        vec3 r=vec3(snowHash(i),snowHash(i.yzx+17),snowHash(i.zxy+31)),face=normalize(n*0.8+r); float hit=smoothstep(0.985,0.998,dot(face,h)),near=smoothstep(0.42,0.12,length(f-r.zxy*0.25));
        sum+=hit*near*part*mix(vec3(1.0),clamp(1.0+r*0.35,0.0,2.0),0.6);
    }
    return sum*on;
}
#endif
)";
} // namespace genesis::world
