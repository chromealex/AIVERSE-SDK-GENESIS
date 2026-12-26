#pragma once
// The hide of an animal under the lens. A picture of a whole body gives a hair a hundredth of a texel, so from half a metre down it is a blur, and what is there is
// drawn from numbers instead: single hairs that lie the way the coat lies, polygons and cracks of leather, scales, feathers with their barbs, pores of a shell.
//   Colour, spots and stripes stay those of the picture: this only says how light, how deep and how steep the hide is at a point.
//   Everything is a function of the place on the body at rest, in metres: it walks with the skin, knows no seams of the picture and needs no memory.
//   Each detail comes in when it is wider than a pixel and not before, so nothing flickers, and an animal farther than some metres costs one comparison.
#include "Pelt.h"
#include <algorithm>
#include <string>

namespace genesis::world {

struct Hide {
    enum Kind { none=0, fur=1, skin=2, scales=3, feathers=4, shell=5, fish=6, leaf=7 };       // scales: side by side, as on a lizard; fish: in rows, one over the other, hideFish()
    int kind=none; float size=0, much=1; // metres: width of a hair; a polygon of leather, a scale, a pit of a shell; length of a feather; a mesh of the widest veins of a leaf
    float smooth=.45f;  // what is smoother than this roughness has no hide: tusks, claws, eyes. The skin of many an invented body shines as a whole, and so does a leaf

    static Hide hair(float lock) { return {fur,std::clamp(lock*.028f,.00010f,.00022f)}; }

    /// By the name of the file. Whoever is not here has a thin finely wrinkled skin.
    static Hide of(const std::string& name) {
        struct One { const char* name; Hide hide; };
        static constexpr One known[]{
            {"clinker",{none,.001f}}, {"tapir",{fur,.00014f}}, {"elephant",{skin,.0075f}}, {"ostrich",{feathers,.034f}}, {"macaw",{feathers,.021f}}, {"kite",{feathers,.022f}}, {"vulture",{feathers,.030f}},
            {"quartz",{shell,.0030f}}, {"nox.dish",{leaf,.0420f,1,.25f}}, {"grava",{shell,.0040f,1,.30f}}, {"vihor.salt",{skin,.0040f}}, {"vihor",{skin,.0040f,1,.30f}}, {"lethe",{skin,.0060f,1,.25f}}, {"aera",{skin,.0040f,1,.25f}}, {"pandora",{skin,.0050f,1,.30f}},
            {"coelophysis",{scales,.0040f}}, {"lystrosaurus",{skin,.0040f}}, {"dimetrodon",{scales,.0090f}}, {"plateosaurus",{scales,.0110f}}, {"iguanodon",{scales,.0120f}}, {"edmontosaurus",{scales,.0110f}}, {"tyrannosaurus",{scales,.0130f}}, {"allosaurus",{scales,.0110f}},
            {"triceratops",{scales,.0190f}}, {"stegosaurus",{scales,.0140f}}, {"ankylosaurus",{scales,.0170f}}, {"diplodocus",{scales,.0170f}}, {"brachiosaurus",{scales,.0200f}} };
        for (const auto& k:known) if (const std::string n=k.name;name.rfind(n,0)==0) return k.hide;
        const auto ends=[&](const char* q) { const std::string t=q; return name.size()>t.size() && name.compare(name.size()-t.size(),t.size(),t)==0; };      // of the planets of catalogue stars, tools/blender/beast_kin.py
        if (ends(".browser") || ends(".prowler") || ends(".woolly")) return {fur,.00014f}; if (ends(".grazer") || ends(".predator") || ends(".horned")) return {scales,.0090f};
        return {skin,.0022f};
    }
    /// Of the sea: by the name of the model, a made body by the way it swims (LifeModel::move) and its length, metres.
    static Hide sea(const std::string& file, int move, float length) {
        struct One { const char* name; Hide hide; };
        static constexpr One known[]{
            {"reefshark",{skin,.0040f,.18f}}, {"blueshark",{skin,.0040f,.18f}}, {"manta",{skin,.0050f,.20f}}, {"anglerfish",{skin,.0016f,.8f}}, {"oarfish",{skin,.0040f,.5f}}, {"snailfish",{skin,.0014f,.35f}},      // a shark has teeth of a fifth of a millimetre instead
            {"tuna",{fish,.0070f,.35f}}, {"cod",{fish,.0060f,.6f}}, {"wreckfish",{fish,.0110f,.9f}}, {"rattail",{fish,.0070f,.9f}}, {"bluetang",{fish,.0024f,.4f}}, {"dolphin",{skin,.0022f,.18f}}, {"humpback",{skin,.0120f,.40f}}, {"spermwhale",{skin,.0200f,.55f}},
            {"turtle",{scales,.0130f,.55f}}, {"isopod",{shell,.0030f,.8f}}, {"amphipod",{shell,.0016f,.6f}}, {"seapig",{skin,.0035f,.22f}}, {"vampire",{skin,.0022f,.5f}}, {"dumbo",{skin,.0030f,.4f}}, {"squid",{skin,.0060f,.45f}},
            {"seastar",{scales,.0022f,.9f}}, {"giantclam",{skin,.0050f,.7f}}, {"staghorn",{shell,.0032f,1.f}}, {"tablecoral",{shell,.0030f,1.f}}, {"braincoral",{shell,.0022f,.6f}}, {"barrelsponge",{shell,.0060f,.9f}}, {"seafan",{shell,.0014f,.7f}},
            {"ventcrab",{shell,.0024f,.7f}}, {"ventshrimp",{shell,.0014f,.5f}}, {"ventbarnacle",{shell,.0018f,.6f}}, {"ventmussel",{shell,.0022f,.4f}} };
        for (const auto& k:known) if (file==k.name) return k.hide;
        const bool made=file.rfind("sea:",0)==0 || file.rfind("plan_",0)==0; if (move==1) return {fish,std::clamp(length*.016f,.0012f,.0160f),made ? .8f : .7f}; if (!made) return {};
        if (move==2 || move==3) return {skin,std::clamp(length*.004f,.0020f,.0160f),.5f}; if (move==5 || move==10 || move==15) return {scales,std::clamp(length*.012f,.0030f,.0160f),.6f};
        if (move==7 || move==9 || move==11 || move==12) return {skin,std::clamp(length*.006f,.0015f,.0070f),.5f}; if (move==8 || move==13) return {shell,std::clamp(length*.010f,.0014f,.0050f),.8f}; return {};
    }
    /// What a made body says of itself (src/CreatureFile.h): a material called "hide COVER SIZE".
    static Hide in(const std::string& material) {
        if (material.rfind("hide ",0)!=0) return {}; const auto cut=material.find(' ',5); if (cut==std::string::npos) return {}; const std::string w=material.substr(5,cut-5); Hide h; h.size=std::strtof(material.c_str()+cut,nullptr);
        h.kind=w=="fur" ? fur : w=="skin" ? skin : w=="scales" ? scales : w=="feathers" ? feathers : w=="shell" ? shell : w=="leaf" ? leaf : none; h.smooth=.17f; if (!(h.size>1e-5f && h.size<1)) h={}; return h;      // a made skin may be wet and shine, only its tusks are smoother, src/CreatureSkin.h
    }

    /// hideAt(): p, n, t: place, normal and lie of the coat in the axes of the body at rest, metres; eye: to the eye along t, b=cross(n,t) and n; px: metres in a pixel.
    /// HIDE_WET: for a shader of the sea, which knows no hairs and no feathers but fishes; a shorter text is built sooner. HIDE_LAYERS: of hairs.
    /// Gives how light the hide is (1: as in the picture), how much of the open sky comes down to it, and its slope along t and b.
    static constexpr const char* kGlsl=R"(
struct Hide { float tone, open; vec2 slope; float rough; };
vec3 hideDice(ivec3 c){ uvec3 v=uvec3(c)*1664525u+1013904223u; v.x+=v.y*v.z; v.y+=v.z*v.x; v.z+=v.x*v.y; v^=v>>16u; v.x+=v.y*v.z; v.y+=v.z*v.x; v.z+=v.x*v.y; return vec3(v>>8u)/16777215.0; }
#ifndef HIDE_WET
// Hairs in a few layers, the upper ones sparse. A layer is made of patches; within one all hairs are parallel, the next lies a little otherwise: tufts.
// x: tone, y: height 0..1, z: slope across.
vec3 hideHairs(vec3 p,vec3 n,vec3 t,vec2 slide,vec3 b,float w,float len,float sway,int layers,float patches){
  for(int i=0;i<layers;i++){ float deep=float(i)/float(layers), lift=deep*w*7.0; vec3 q=p-(t*slide.x+b*slide.y)*lift;
    vec3 bent=sin(q.yzx*patches+1.9*sin(q.zxy*patches*0.57+float(i)*2.3)+float(i)*1.7);
    vec3 nn=normalize(floor(n*3.0+bent*0.35+0.5)+n*0.02), tt=floor(t*4.0+bent.zxy*0.62+0.5)+t*0.02; vec3 across=normalize(cross(nn,tt)), along=cross(across,nn);
    float wide=w*(i==0?1.7:i==1?1.25:1.0), v=dot(q,along)/len, u=dot(q,across)/wide; u+=sway*(1.1*sin(v*4.3+u*0.021)+0.5*sin(v*9.1+u*0.05));
    ivec3 cell=ivec3(int(floor(u)),0,i*7+int(dot(floor(tt+0.5),vec3(1.0,9.0,81.0)))); v+=hideDice(cell).x*7.0; cell.y=int(floor(v)); vec3 d=hideDice(cell); float s=fract(v);
    if(d.z>(i==0?0.34:0.86)) continue;
    float r=0.5*(1.0-0.92*s*s)*smoothstep(0.0,0.06,s), x=(fract(u)-0.5-(d.x-0.5)*0.36)/max(r,1e-3); if(abs(x)>=1.0) continue;
    return vec3((0.74+0.34*s+0.42*(d.y-0.5))*(1.0-0.42*deep)*(1.0-0.22*x*x),1.0-deep,x*0.8); }
  return vec3(0.40,0.0,0.0); }
#endif
// The nearest two of scattered points, one near the middle of every cube: edge: how far the border between their cells is; slope of that; mid: distance to the nearest.
void hideCells(vec3 p,int seed,out float mid,out float edge,out vec3 away,out vec3 from,out float who){
  vec3 c=floor(p-0.5); float a=9.0, b=9.0; vec3 va=vec3(0.0), vb=vec3(0.0); who=0.0;
  for(int i=0;i<8;i++){ vec3 g=c+vec3(float(i&1),float((i>>1)&1),float(i>>2)), r=hideDice(ivec3(g)+ivec3(0,0,seed*977)), v=p-(g+0.20+0.60*r); float d=dot(v,v); if(d<a){ b=a; vb=va; a=d; va=v; who=fract(r.x*7.3+r.y*3.1); } else if(d<b){ b=d; vb=v; } }
  a=sqrt(a); b=sqrt(b); mid=a; edge=b-a; away=vb/max(b,1e-3)-va/max(a,1e-3); from=va; }
Hide hideAt(int kind,float size,vec3 p,vec3 n,vec3 t,vec3 eye,float px){
  Hide h; h.tone=1.0; h.open=1.0; h.slope=vec2(0.0); h.rough=0.0; vec3 b=cross(n,t); vec2 slide=eye.xy/max(eye.z,0.35);
#ifndef HIDE_WET
  if(kind==1){
    float one=1.0-smoothstep(0.45,1.1,px/size), many=1.0-smoothstep(0.35,1.0,px/(size*5.0)); if(many<=0.0) return h;
    vec3 m=hideHairs(p,n,t,vec2(0.0),b,size*5.0,size*230.0,0.30,3,60.0); h.tone=mix(1.0,0.62+0.44*m.x,many*mix(1.0,0.60,one)); h.slope.y+=m.z*0.40*many*(1.0-0.5*one); h.open=mix(1.0,0.75+0.25*m.y,many);
    if(one>0.0){ vec3 f=hideHairs(p,n,t,slide,b,size,size*95.0,1.0,HIDE_LAYERS,95.0); h.tone*=mix(1.0,0.12+1.05*f.x,one); h.slope.y+=f.z*one; h.open*=mix(1.0,0.45+0.55*f.y,one); h.rough=-0.16*f.y*one;
      // Under the hairs of the coat stands the wool, a third as thick, short and crimped; on a hair the edges of its cells lie like tiles.
      float near=1.0-smoothstep(0.10,0.28,px/size); if(near>0.0){ if(f.y<0.01){ vec3 u=hideHairs(p+n*0.0007,n,t,slide*0.4,b,size*0.36,size*26.0,2.6,2,210.0); h.tone*=mix(1.0,u.y>0.0?1.10+1.25*u.x:0.70,near); h.slope.y+=u.z*0.8*near; h.open*=mix(1.0,0.75+0.35*u.y,near); }
        else h.tone*=1.0+0.16*near*(fract(dot(p,t)/(size*0.42)+0.35*sin(dot(p,b)/size*5.0))-0.5); } }
    return h; }
  if(kind==4){
    float k=1.0-smoothstep(0.08,0.30,px/size); if(k<=0.0) return h; vec3 q=p/(size*0.42), c=floor(q), at=vec3(0.0), dice=vec3(0.0); float first=9.0, under=1.0; vec2 own=vec2(0.0);
    for(int i=0;i<27;i++){ vec3 g=c+vec3(float(i%3),float((i/3)%3),float(i/9))-1.0, r=hideDice(ivec3(g)), v=(q-(g+0.15+0.7*r))*0.42; if(abs(dot(v,n))>0.26) continue; float x=dot(v,t)+0.30, y=dot(v,b)+0.10*(r.x-0.5)*x; float rim=0.36*sqrt(max(x*(1.0-x)*3.2,0.0))*(1.0-0.25*x), in_=rim-abs(y); if(x<=0.0||x>=1.0||in_<=0.0) continue;
      float order=dot(v,t)+0.02*r.z; if(order<first){ if(first<9.0) under=min(under,1.0); first=order; own=vec2(x,y); dice=r; at=vec3(in_,rim,0.0); } }
    if(first>8.0){ h.tone=mix(1.0,0.55,k); h.open=mix(1.0,0.5,k); return h; }
    float barb=0.00042*(0.7+size*14.0), fine=1.0-smoothstep(0.35,0.9,px/barb), side=own.y<0.0?-1.0:1.0, u=(own.x-abs(own.y)*1.15)*size/barb+3.0*sin(own.x*9.0+dice.y*20.0)*abs(own.y), id=floor(u); vec3 e=hideDice(ivec3(int(id),int(side)+int(dice.x*4000.0),5)); float w=(fract(u)-0.5)*2.0;
    float shaft=1.0-smoothstep(0.006,0.014,abs(own.y)), lip=smoothstep(0.0,0.05,at.x), old=smoothstep(0.02,0.30,own.x);
    h.tone=mix(1.0,mix(0.78,1.04,old)*mix(1.07,1.0,lip)*(0.90+0.20*dice.z),k); h.open=mix(1.0,mix(0.68,1.0,old),k); h.slope=vec2(-0.14+0.26*(1.0-lip),own.y*0.9)*k;
    float gap=step(e.x,0.10)*smoothstep(0.25,0.9,abs(own.y)/max(at.y,1e-3)); float on=fine*k*(1.0-shaft); h.tone*=mix(1.0,(1.0-0.38*w*w)*(0.88+0.24*e.y)*(1.0-0.4*gap),on); h.slope+=vec2(w,-side*w*0.9)*0.42*on; h.tone*=mix(1.0,1.35,shaft*k); h.slope.y+=shaft*k*sign(own.y)*0.6; h.rough=-0.12*fine*k;
    float near=1.0-smoothstep(0.05,0.12,px/barb); if(near>0.0&&shaft<0.5){ float hook=fract((abs(own.y)*size*1.4+w*barb*0.35*sign(w))/(barb*0.17)); h.tone*=1.0-0.30*near*smoothstep(0.55,0.95,abs(hook-0.5)*2.0)*smoothstep(0.15,0.45,abs(w)); }      // the hooks by which one barb holds the next
    return h; }
#endif
  // Leather, scales and shell are one drawing: cells with a groove between them, flat, domed or hollow, and finer ones on them.
  float mid, edge, who; vec3 away, from; bool scaly=kind==3, hard=kind==5, leafy=kind==7; float s=size; vec2 sum=vec2(0.0);
  for(int j=0;j<(hard?3:4);j++){ float k=1.0-smoothstep(0.10,0.34,px/s); if(k<=0.0) break; vec3 q=p/s+float(j)*7.7; q+=(scaly?0.10:0.42)*sin(q.yzx*1.3+float(j)+1.4*sin(q.zxy*0.47)); hideCells(q,j+1,mid,edge,away,from,who);
    float wide=scaly&&j==0?0.24:0.26, g=clamp(edge/wide,0.0,1.0), groove=1.0-g*g*(3.0-2.0*g), much=j==0?1.0:scaly?0.30:0.60; vec2 a=vec2(dot(away,t),dot(away,b));
    if(hard){ float pit=1.0-smoothstep(0.10,0.30,mid); pit*=step(who,j==0?0.75:0.5); h.tone*=(1.0-k*much*0.45*pit)*(1.0+k*0.10*(who-0.5)); h.open*=1.0-k*0.4*pit; sum+=vec2(dot(from,t),dot(from,b))*k*much*3.0*pit; }
    // A leaf: a net of veins that stand up and are paler, a finer net in each of its meshes, at last single cells; a mesh bulges a little between its veins.
    else if(leafy){ float vein=1.0-smoothstep(0.0,j==0?0.13:0.20,edge), deep=j==0?1.0:j==1?0.75:0.55; h.tone*=mix(1.0,(1.0+0.55*vein*deep)*(1.0+0.30*(who-0.5)*deep)*(1.0-0.16*deep*smoothstep(0.35,0.10,edge)*(1.0-vein)),k); h.open*=mix(1.0,1.0-0.25*deep*smoothstep(0.35,0.10,edge)*(1.0-vein),k);
      float side=smoothstep(0.0,0.05,edge)*vein; sum+=a*side*0.42*deep*k; sum+=vec2(dot(from,t),dot(from,b))*0.15*deep*k*(1.0-vein); h.rough+=k*deep*(0.07+0.08*(who-0.5)); }
    // The folds of a skin are not all as deep: here two polygons have grown together, there a crease runs on over many.
    else if(!scaly){ float fold=0.62+0.38*sin(q.x*0.41+1.9*sin(q.z*0.33)+float(j)*2.0)*sin(q.y*0.37+1.7*sin(q.x*0.29)); much*=fold; h.tone*=mix(1.0,(1.0-0.36*groove*much)*(1.0+0.16*(who-0.5)),k); h.open*=mix(1.0,1.0-0.50*groove*much,k); sum-=a*(6.0*g*(1.0-g)*0.34+0.06)*much*k; sum+=vec2(dot(from,t),dot(from,b))*0.26*much*k; }
    else { h.tone*=mix(1.0,(1.0-0.50*groove*much)*(1.0+0.24*(who-0.5)*much)*(1.06-0.20*mid*much),k); h.open*=mix(1.0,1.0-0.55*groove*much,k); sum-=a*2.0*g*(1.0-g)*much*k; sum+=vec2(dot(from,t)*1.35-0.10,dot(from,b)*1.35)*(j==0?1.0:0.35)*k; if(j==0) h.rough=-0.16*k*(1.0-groove); }
    s*=scaly&&j==0?0.20:0.27; }
  // Pores of a bare skin, each in its dimple. GIVEN(pores): one to a square millimetre, as on a large mammal.
  if(kind==2){ float k=1.0-smoothstep(0.03,0.10,px/0.0010); if(k>0.0){ hideCells(p/0.0010+3.1,9,mid,edge,away,from,who); float pit=1.0-smoothstep(0.05,0.17+0.10*who,mid); h.tone*=1.0-0.45*k*pit; h.open*=1.0-0.45*k*pit; sum+=vec2(dot(from,t),dot(from,b))*k*pit*3.5; h.rough-=0.05*k*(1.0-pit); } }
  h.slope+=sum; return h; }
#ifdef HIDE_WET
// Scales of a fish: at: along the body and round it, in scales. Every second row stands half a scale lower; the round hind edge of each lies over the next. x: tone, y: slope to the tail, z: across, w: open.
vec4 hideFish(vec2 at,float px){
  float k=1.0-smoothstep(0.12,0.40,px); if(k<=0.0) return vec4(1.0,0.0,0.0,1.0); vec3 d=vec3(0.0); float x=0.0, y=0.0, rim=1.0, c=floor(at.x)-1.0;
  for(int i=0;i<2;i++){ float v=at.y+0.5*mod(c,2.0), row=floor(v); y=(v-row-0.5)*2.0; d=hideDice(ivec3(int(c),int(row),11)); rim=1.02+0.80*sqrt(max(1.0-y*y*0.96,0.0))+0.05*(d.x-0.5); x=at.x-c; if(x<rim) break; c+=1.0; }
  float edge=rim-x, back=edge, lip=smoothstep(0.0,0.13,edge), under=smoothstep(0.35,0.95,edge), fine=1.0-smoothstep(0.03,0.09,px);      // under: where the scale before it lies over it
  float rings=sin(length(vec2(back*1.1,y*0.55))*62.0+d.y*6.0), rays=sin(y*17.0+d.z*4.0)*under;
  return vec4(mix(1.0,(1.0+0.24*(d.y-0.5))*(0.70+0.30*lip)*(1.12-0.34*under)*(1.0+fine*(0.07*rings+0.05*rays)),k),k*(0.10-0.75*(1.0-lip)+0.10*fine*rings),k*(y*0.30+0.08*fine*rays),mix(1.0,1.0-0.40*under,k)); }
#endif
#ifndef HIDE_WET
// Hairs of one lock: across -1..1, along 0..1. Off its hairs there is no lock. n: how many hairs side by side; wide: of them in a pixel. x: tone, y: slope across; below zero: nothing here.
vec2 hideLock(vec2 at,float seed,float n,float wide,float split){
  vec2 o=vec2(1.0,0.0); int own=int(seed*8191.0);
  for(int j=0;j<2;j++){ float m=j==0?max(5.0,floor(n*0.16)):n, pixel=2.0*wide*m/n, k=1.0-smoothstep(0.7,1.9,pixel); if(k<=0.0) break; float u=(at.x*0.5+0.5)*m+(j==0?0.45:0.9)*sin(at.y*5.0+seed*40.0+at.x*2.0); vec3 d=hideDice(ivec3(int(floor(u)),own,j)); float x=(fract(u)-0.5)*2.0;
    float from=0.40*d.x, to=j==0?0.70+0.36*d.y:0.62+0.42*d.y, r=1.0-(j==0?0.80:0.62)*smoothstep(-0.25,1.0,at.y/max(to,0.1)); r*=smoothstep(0.0,0.09,at.y-from+0.012);
    float gap=1.0-r, wide_=pixel*1.6; if(k>0.4&&(at.y<from||at.y>to||(abs(x)>r&&gap>wide_))) return vec2(-1.0,0.0);      // a gap thinner than a pixel or two would be a row of dots: there the hairs between only darken
    if(abs(x)>r) o.x*=mix(1.0,0.72,k*smoothstep(0.0,0.3,gap)); x=clamp(x/r,-1.0,1.0); o.x*=mix(1.0,(0.62+0.76*d.z)*(1.0-(j==0?0.26:0.36)*x*x),k); o.y+=x*(j==0?0.34:0.55)*k; }
  // Nearer still each strand of a broad lock turns out to be a few hairs that lie side by side.
  if(split>1.5){ float m=n*split, k=1.0-smoothstep(0.25,0.7,2.0*wide*split); if(k>0.0){ float u=((at.x*0.5+0.5)*n+0.9*sin(at.y*5.0+seed*40.0+at.x*2.0))*split+1.3*sin(at.y*11.0+at.x*3.0+seed*9.0); vec3 d=hideDice(ivec3(int(floor(u)),own,2)); float x=(fract(u)-0.5)*2.0; o.x*=mix(1.0,(0.58+0.80*d.z)*(1.15-0.80*x*x*x*x),k); o.y=o.y*mix(1.0,0.6,k)+x*0.7*k; } }
  return o; }
#endif
)";
};

} // namespace genesis::world
