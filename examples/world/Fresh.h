#pragma once
// Fresh water in the ground's shader: rivers, brooks and lakes, whose mesh lies at the level of the water (Worker.cpp). Before `land` of Ground.h, after its noise.
//   waves    slopes of every size from two metres to three centimetres, each gone before it is finer than a pixel; what is lost makes the water rougher, not flatter.
//            Running water carries them along: two copies by turns, each let go before it is torn
//   light    the sky as it stands in the way the water throws the look, the land over the far bank, the star; under the skin the bed, dimmer and greener with every metre
//   bed      pebbles worked out from the place itself, seen where the bent ray meets the bed, with the net of light that the waves throw on it
namespace genesis::world {
// The bed of fresh water, for an eye over it (kFreshMain) and for one in it (the sheet of Ground.h). Wants yearNoise() and cragWay().
inline constexpr const char* kFreshBedGlsl=R"(
// Round stones of one size on the plane, `f` places a metre, a power of two: x how much of the pixel one covers, y how high it stands there, zw its own tone and tint. share: of the places that have one.
vec4 freshStones(vec2 p,float f,float share,int own) {
    p*=f; vec2 c=floor(p),q=p-c; vec4 o=vec4(0.0); float best=1.0; int wrap=int(64.0*f)-1;
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++) {
        ivec2 k=(ivec2(c)+ivec2(i,j))&wrap; vec3 h=cragWay(ivec3(k,own)),g=cragWay(ivec3(k,own+7)); if(g.x*0.5+0.5>share)continue;
        vec2 d=vec2(i,j)+0.5+0.30*h.xy-q,w=vec2(cos(h.z*3.14159),sin(h.z*3.14159)); d=vec2(dot(d,w),dot(d,vec2(-w.y,w.x))*(1.25+0.35*g.y)); float e=length(d)/(0.52+0.16*g.z);
        if(e<best){best=e;o=vec4(1.0,sqrt(1.0-e*e),g.y,h.x);}
    }
    o.x=smoothstep(1.0,0.86,best); return o;
}
// The bed at a place, over the colour the map knows of it: gravel, stones as a fist, some as a loaf.
vec3 freshBed(vec3 at,vec3 up,vec3 c,float px) {
    vec3 w=abs(up),own=c; vec2 p=w.y>max(w.x,w.z)?at.xz:w.x>w.z?at.yz:at.xy; float on=smoothstep(0.05,0.015,px);
    vec2 torn=vec2(yearNoise(at*4.0,256),yearNoise(at.yzx*4.0+5.0,256))*0.045+vec2(yearNoise(at*16.0,1024),yearNoise(at.zxy*16.0+3.0,1024))*0.014;       // no stone is an egg
    if(on>0.0){vec4 q=freshStones(p,16.0,0.95,71);c=mix(c,own*mix(0.42,(0.45+0.60*q.y)*(1.0+0.50*q.z),q.x),on);}
    on=smoothstep(0.12,0.035,px);
    if(on>0.0){vec4 q=freshStones(p+0.37+torn*0.6,4.0,0.62,72);c=mix(c,own*(0.40+0.70*q.y)*(1.0+0.45*q.z)*(1.0+0.16*q.w*vec3(1.0,0.1,-1.0)),q.x*on);c*=1.0-0.35*on*(1.0-q.x)*smoothstep(0.9,0.0,q.y);}
    on=smoothstep(0.40,0.12,px);
    if(on>0.0){vec4 q=freshStones(p+0.71+torn*2.2,1.0,0.22,73);c=mix(c,own*(0.66+0.42*smoothstep(0.0,0.7,q.y))*(1.0+0.40*q.z)*(1.0+0.12*q.w*vec3(1.0,0.2,-1.0))*(1.0+4.0*torn.x),q.x*on);}
    return c;
}
)";
// Those two for a shader that has nothing of the ground's; the same lattice, so that a stone stays where it was when the eye goes under.
inline constexpr const char* kFreshNoiseGlsl=R"(
uint freshHash(ivec3 c) { uvec3 u=uvec3(c); uint h=u.x*0x85EBCA77u; h^=h>>15; h=(h^u.y)*0xC2B2AE3Du; h^=h>>13; h=(h^u.z)*0x27D4EB2Fu; return h^(h>>16); }
float yearHash(ivec3 c) { return float(freshHash(c)>>8)/8388607.5-1.0; }
float yearNoise(vec3 p,int wrap) { vec3 k=floor(p),f=p-k; f=f*f*(3.0-2.0*f); ivec3 i=ivec3(k); wrap-=1;
    return mix(mix(mix(yearHash((i)&wrap),yearHash((i+ivec3(1,0,0))&wrap),f.x),mix(yearHash((i+ivec3(0,1,0))&wrap),yearHash((i+ivec3(1,1,0))&wrap),f.x),f.y),mix(mix(yearHash((i+ivec3(0,0,1))&wrap),yearHash((i+ivec3(1,0,1))&wrap),f.x),mix(yearHash((i+ivec3(0,1,1))&wrap),yearHash((i+ivec3(1,1,1))&wrap),f.x),f.y),f.z); }
vec3 cragWay(ivec3 c) { uint h=freshHash(c); return vec3(uvec3(h,h>>10,h>>20)&1023u)/511.5-1.0; }
)";
inline constexpr const char* kFreshGlsl=R"(
#if defined(WET)&&!defined(VOID)
// Of a lake at the foot of hills and of a slow river alike: red goes first, and the silt of the mountains gives back a little green.
const vec3 kFreshLost=vec3(0.46,0.17,0.23),kFreshOwn=vec3(0.013,0.034,0.031),kFreshDeep=vec3(0.006,0.021,0.034),kFreshSilt=vec3(0.115,0.092,0.052);      // silt: of water as brown as in a flood; the last where the silt has sunk, in a deep lake
// That of a bog (planet/Marsh.h), known tile by tile and so only where it is shallow and still, is brown tea: blue goes first, a little of the red and green stays for a metre.
const vec3 kPeatLost=vec3(0.80,1.15,1.95),kPeatOwn=vec3(0.0135,0.0100,0.0052);
#if !defined(ICE_LEAN)||defined(NEAR)
// at: from the lattice of 64 m, axes of the body; way: metres a second there; swift: 0 still .. 1; px: metres of a pixel. xyz: the slope, still with its part along the upright; w: noise for the foam.
// lost: the square of the slopes too fine to be drawn.
vec4 freshWaves(vec3 at,vec3 way,float swift,float broken,float wind,float px,float t,out float lost) {
    vec4 sum=vec4(0.0); lost=0.0; bool runs=swift>0.03; float k=fract(t*0.5),m=runs?1.0-abs(2.0*k-1.0):1.0,even=1.0/sqrt(m*m+(1.0-m)*(1.0-m));
    // Gusts lie on still water in patches, and between them it is a mirror.
    float gust=mix(wind*(0.45+0.75*smoothstep(-0.55,0.55,yearNoise(at*0.0625+vec3(t,0.0,t)*0.03125,4)+0.5*yearNoise(at*0.25-vec3(0.0,t,t)*0.125,16))),1.0,min(swift*1.6,1.0));
#ifdef ICE_LEAN
    const int all=3; float f=1.0;
#else
    const int all=6; float f=0.5;
#endif
    for(int i=0;i<all;i++) {
        // Wind makes them all alike; a current makes boils a metre wide and a fine shiver, more of both where it breaks.
        float s=mix(0.030,0.030+0.020*smoothstep(0.4,1.0,f)*smoothstep(8.0,2.0,f),swift)*(1.0+1.3*broken)*gust*(f<3.0?1.0:f<12.0?1.35:1.1),on=smoothstep(0.55,0.16,px*f);
        lost+=(1.0-on*on)*s*s*2.0;
        if(on>0.0) {
            vec3 drift=(i==0?vec3(9,-5,6):i==1?vec3(-6,4,7):i==2?vec3(5,6,-4):i==3?vec3(-3,-5,4):i==4?vec3(4,-2,-3):vec3(-2,3,2))*0.125*t; int wrap=int(64.0*f);
            if(runs) {
                float b=1.0-m; vec4 one=cragFold((at-way*k*2.0)*f+vec3(3.7,1.3,8.1),wrap),two=cragFold((at-way*fract(k+0.5)*2.0)*f+vec3(11.4,6.9,2.2),wrap);
                sum+=vec4((one.yzw*m+two.yzw*b)*even*s,(one.x*m+two.x*b)*even*0.4)*on;
            } else { vec4 one=cragFold((at+drift)*f,wrap); sum+=vec4(one.yzw*s,one.x*0.4)*on; }
        }
#ifdef ICE_LEAN
        f*=4.0;
#else
        f*=2.0;
#endif
    }
    return sum;
}
#endif
// The sky in one direction, light of v_sky's kind.
vec3 freshSky(vec3 d,vec3 up) {
    float h=max(dot(d,up),0.0);
#ifndef ICE_LEAN
    if(airy()){ vec3 p=v_pos*g_offset.w+aEye.xyz,L,T; airWalk(p,d,aTo.xyz,0.0,max(hit(p,d,aSize.y).y,0.0),4,L,T); return L+aTint.w*vec3(0.72,0.82,1.0)*0.31830989*(0.55+0.6*h); }
#endif
    return v_sky*mix(vec3(1.75,1.62,1.45),vec3(0.62,0.72,0.88),sqrt(h));
}
#endif
)";
// The water itself, in main() of `land`.
inline constexpr const char* kFreshMain=R"(
#ifdef WET
    if(lake>0.4) {
        // Once snow stays on the land a still lake lies under ice.
        float px=length(fwidth(v_pos))*g_offset.w,foam=0.0,lost=0.004,held=0.0,over=dot(up,aTo.xyz); vec3 wave=up,body=look.rgb*look.rgb,lit=v_sun*max(over,0.0)*shade+v_sky;
#ifndef VOID
        vec3 at=g_place.xyz+v_pos*g_offset.w*g_offset.w*turn; float swift=bedSeen>0.002?smoothstep(0.03,0.55,length(runs)):0.0;
        // Squalls on a lake, from fifty metres to a kilometre: dull streaks where they press on the water and a mirror between them, all that is left of the waves from afar.
        vec3 far=(g_cliff.xyz+v_pos*g_offset.w*g_offset.w*turn-vec3(8.0*g_place.w,0.0,0.0))*0.001953125; vec4 blow=smoothstep(vec4(256.0,64.0,16.0,4.0),vec4(64.0,16.0,4.0,1.0),vec4(px));
        float wind=clamp(0.72+0.62*(0.9*yearNoise(far,8)*blow.x+0.8*yearNoise(far*4.0,32)*blow.y+0.55*yearNoise(far*16.0,128)*blow.z),0.30,1.4); lost=mix(0.0075*wind*wind,0.012,swift);
#if !defined(ICE_LEAN)||defined(NEAR)
        if(px<2.5) {
            // Its lattice comes again after 64 m, and on a wide lake the copies would stand in rows: every one is pushed aside in its own way.
            vec3 far=(g_cliff.xyz+v_pos*g_offset.w*g_offset.w*turn)*0.015625,torn=vec3(yearNoise(far,64),yearNoise(far.yzx+17.0,64),0.0); torn.z=torn.x-torn.y; at+=torn*22.0;
            vec4 s=freshWaves(at,(a*runs.x+b*runs.y)*1.7*g_offset.w*turn,swift,breaks,wind,px,g_place.w,lost); vec3 slope=turn*s.xyz*g_offset.w; foam=s.w;
            wave=normalize(up-(slope-up*dot(slope,up)));
        }
#endif
        held=g_season.x>0.5&&g_season.x<1.5?smoothstep(0.45,0.60,v_season.x)*freezes:0.0;
        float nw=max(dot(wave,v),0.02),steep=sqrt(lost),fw=0.02+0.98*pow(1.0-nw,5.0*exp(-2.69*steep))/(1.0+22.7*steep*sqrt(steep)),deep=1e3,skin=1.0; vec3 own=kFreshOwn; float peat=g_beds.w<0.5?smoothstep(0.08,0.35,g_beds.z):0.0;
        if(bedSeen>0.002) {
            // Beside the bank a texel of the water and one of the land are mixed: there it is as deep as the edge is far.
            deep=-1.1*log(clamp((bedSeen*255.0-1.0)/254.0,0.0025,1.0))*smoothstep(0.5,0.70,lake); skin=smoothstep(0.0,0.05,deep);
            own=mix(kFreshOwn,kFreshDeep,smoothstep(3.0,6.0,deep)*(1.0-swift));
            // Silt takes every colour alike and gives back its own: one place shows its stones, the next one is opaque. After rain there is more of it.
#ifndef ICE_LEAN
            murk=min(murk*(1.0+0.9*aFall.y),1.0);
#endif
            vec3 lose=mix(kFreshLost,vec3(0.36,0.33,0.40),smoothstep(0.0,0.35,murk))*exp(2.3*murk); peat*=(1.0-smoothstep(0.03,0.2,swift))*smoothstep(3.2,1.7,deep); lose=mix(lose,kPeatLost*exp(murk),peat); own=mix(own,kPeatOwn,peat); own=mix(own,kFreshSilt,1.0-exp(-3.0*murk));
            float down=sqrt(1.0-(1.0-nw*nw)*0.565),in_=sqrt(1.0-(1.0-min(over*over,1.0))*0.565); vec3 bed=body,sun=v_sun*max(over,0.0)*shade;
#ifdef NEAR
            if(deep<5.0) {
                vec3 flat_=v-up*dot(v,up); vec3 under=v_pos*g_offset.w-flat_*0.75/down*deep-(wave-up*dot(wave,up))*0.30*deep;       // where the bent ray meets the bed
                vec3 on=g_place.xyz+under*g_offset.w*turn; bed=freshBed(on,normalize(up*turn),bed,px/max(nw,0.3)*0.6);
#ifndef ICE_LEAN
                float net=smoothstep(0.35,0.08,px)*smoothstep(0.02,0.25,deep)*smoothstep(6.0,1.5,deep); vec3 t=vec3(1.0,-1.0,1.0)*g_place.w;
                if(net>0.0&&shade>0.02){ float m=abs(cragFold(on*2.0+t*0.25,128).x)+0.7*abs(cragFold(on*4.0-t.zxy*0.5,256).x); sun*=mix(1.0,0.62+1.5*exp(-m*7.0),net); }
#endif
            }
#endif
            vec3 left=exp(-lose*deep/down),far=exp(-lose*deep/max(in_,0.7));
            body=bed*left*(sun*far+v_sky*sqrt(far))+own*(1.0-left*far)*lit;
        } else body=mix(body,kFreshSilt,0.8*(1.0-exp(-2.0*murk)))*lit;
        // The sky where the wave throws the look, and low over the far bank the land itself.
        vec3 to=reflect(-v,wave); float rise=dot(to,up); to=normalize(to-up*min(rise,0.0)*1.8+up*0.02);
        // The bank is of one tone everywhere: what the pictures of a tile say of the land around ends with the tile, and a straight line stood on the water there.
        float bank=smoothstep(0.16,0.02,abs(rise))*0.30*smoothstep(3.0,0.6,px);
        vec3 sky_=mix(freshSky(to,up),mix(vec3(0.10,0.095,0.075),vec3(0.7),min(white,1.0))*lit*0.45,bank);
        float rough_=sqrt(sqrt(2.0*lost+0.0006));
        fw*=mix(0.25,1.0,skin); vec3 w=body*(1.0-fw)+sky_*fw+glint(wave,v,rough_)*shade*skin;
        vec3 glow=deep<900.0?own:look.rgb*look.rgb;
#else
        vec3 w=body*lit*0.98+v_sky*0.05,glow=body; const float rough_=0.3;
#endif
#ifdef SUNS
        w+=glow*moreLight(v_pos,up,up,v,0.0,0.1,1.0)+moreShine(v_pos,wave,v,rough_);
#endif
#ifndef LAMPLESS
        w+=glow*torchOn(v_pos,up,up,g_offset.w)+torchShine(v_pos*g_offset.w,up,60.0);
#endif
        if(breaks>0.0){float much=smoothstep(0.55,1.0,breaks+0.30+0.55*foam);w=mix(w,vec3(0.62,0.66,0.67)*lit,much*0.85);}
        c=mix(c,w,smoothstep(0.46,0.54,lake)*(1.0-held));
    }
#endif
)";
} // namespace genesis::world
