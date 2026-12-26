#pragma once
// The mat of flattened grass on a meadow, blade by blade, for the shader of the ground on a computer. The sheets of turf and straw (Macro.h) are pictures of this very mat
// (tools/macro/sward.py), so from a metre down to a centimetre the same blades lie at the same places; near by they only get what a picture of 512 dots cannot hold: sharp rims,
// a height of their own over the soil, shadows on each other, ribs and the long cells between them. The blades and a table of who lies where stand in a layer of
// their own behind the sheets of the forms. Whoever changes a formula here changes it in sward.py too. Needs Grains.h.
#include "engine/data/Json.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
namespace genesis::world {
struct Sward {
    static constexpr int kSize=512, kCells=128, kEach=8, kRow=170;       // table: kCells x kCells, four dots each with two numbers in a dot; from the row kCells on three dots a blade
    float side=0, high=0; std::vector<std::uint8_t> bytes;
    bool read(const aiverse::Json& j) {
        const std::string s=j.getStr("blades"); if (s.empty() || s.size()%24 || s.size()/24>std::size_t(kRow*(kSize-kCells))) return false;
        side=float(j["side"].toDouble(.32)); high=float(j["high"].toDouble(.006)); const double longest=j["long"].toDouble(.13), widest=j["wide"].toDouble(.004), kTurn=6.283185307179586; const int n=int(s.size()/24);
        bytes.assign(std::size_t(kSize*kSize*4),0); struct Blade { double x, y, c, s, half, wide, bend, top; }; std::vector<Blade> all; const auto digit=[](char c) { return c<='9' ? c-'0' : c-'a'+10; };
        for (int i=0;i<n;++i) {
            auto* b=&bytes[std::size_t(((kCells+i/kRow)*kSize+i%kRow*3)*4)]; for (int k=0;k<12;++k) b[k]=std::uint8_t(digit(s[std::size_t(i*24+k*2)])*16+digit(s[std::size_t(i*24+k*2+1)]));
            const double a=(b[4]*256+b[5])/65536.*kTurn; all.push_back({(b[0]*256+b[1])/65536.*side,(b[2]*256+b[3])/65536.*side,std::cos(a),std::sin(a),b[6]/255.*longest,b[7]/255.*widest,b[10]/255.-.5,(b[8]/255.+std::fabs(b[9]/255.-.5))*high});
        }
        // Who may be met over a cell, the highest first; a little wider than the cell, for a slanting ray is asked for only here and there. Below the eighth nobody is seen.
        std::vector<std::vector<int>> at(std::size_t(kCells*kCells)); const double cell=side/kCells;
        for (int i=0;i<n;++i) { const auto& b=all[std::size_t(i)]; const double step=cell*.4, wide=b.wide+cell*.5;
            for (double l=-1;l<=1.0001;l+=step/b.half) for (double k=-1;k<=1.0001;k+=std::min(1.,step/wide)) { const double u=l*b.half, v=k*wide+b.bend*l*l*b.half, x=b.x+u*b.c-v*b.s, y=b.y+u*b.s+v*b.c;
                auto& c=at[std::size_t((int(std::floor(y/cell))&(kCells-1))*kCells+(int(std::floor(x/cell))&(kCells-1)))]; if (c.empty() || c.back()!=i) c.push_back(i); } }
        for (std::size_t c=0;c<at.size();++c) { auto& v=at[c]; std::sort(v.begin(),v.end()); v.erase(std::unique(v.begin(),v.end()),v.end()); std::sort(v.begin(),v.end(),[&](int p, int q) { return all[std::size_t(p)].top!=all[std::size_t(q)].top ? all[std::size_t(p)].top>all[std::size_t(q)].top : p<q; });
            most=std::max(most,int(v.size())); auto* to=&bytes[(c/kCells*kSize+c%kCells*4)*4]; for (std::size_t k=0;k<std::min<std::size_t>(v.size(),kEach);++k) { to[k*2]=std::uint8_t((v[k]+1)&255); to[k*2+1]=std::uint8_t((v[k]+1)>>8); } }
        return true;
    }
    int most=0;
};
inline constexpr const char* kSwardGlsl=R"glsl(
// mcSward: layer, height of the mat, side of the sheet, metres, half a blade's greatest length; mcSwardB: its greatest half width, 0, 0, 0; then the three colours of the palette over the light of the material.
uvec4 mcRaw(int x,int y){ return uvec4(texelFetch(MC_FORM,ivec3(x,y,int(mcSward.x)),0)*255.+.5); }
// The highest blade over `low` on the line q + slip z of the sheet, z over the soil, metres; any: the first one met will do; but: not this one. at: height, place along it -1..1, across it -1..1, half its width there. 0: none.
int mcTop(vec2 q,vec2 slip,float low,int but,bool any_,out vec4 at){
  float side=mcSward.z,high=mcSward.y,cell=side/128.; int best=0,n=clamp(int(ceil(length(slip)*(high-low)/cell-.2)),1,4); at=vec4(low,0,0,0); ivec2 was=ivec2(-1);
  for(int s=0;s<n;s++){ if(best>0&&at.x>mix(high,low,float(s)/float(n))) break; ivec2 c=ivec2(floor((q+slip*mix(high,low,(float(s)+.5)/float(n)))/cell))&127; if(c==was) continue; was=c; bool on=true;
    for(int j=0;j<8&&on;j++){ uvec4 e=mcRaw(c.x*4+(j>>1),c.y); int id=int((j&1)==0?e.x|e.y<<8:e.z|e.w<<8); if(id==0) break; if(id==best||id==but) continue; int x=(id-1)%170*3,y=128+(id-1)/170;
      vec4 h=vec4(mcRaw(x+2,y))/255.; float mid=h.x*high,rise=(h.y-.5)*high; if(mid+abs(rise)<=at.x){ on=false; continue; }
      uvec4 a=mcRaw(x,y),t=mcRaw(x+1,y); float w=float(t.x*256u+t.y)*9.58738e-5,len=float(t.z)/255.*mcSward.w; vec2 X=vec2(cos(w),sin(w)),m=q+slip*mid-vec2(a.x*256u+a.y,a.z*256u+a.w)/65536.*side; m-=side*round(m/side);
      float g=rise/len; m+=slip*(g*dot(m,X)/max(1.-g*dot(slip,X),.4)); float l=dot(m,X)/len; if(abs(l)>=1.) continue;
      float edge=float(t.w)/255.*mcSwardB.x*min(1.,(1.-l)*2.4+.06),k=(dot(m,vec2(-X.y,X.x))-(h.z-.5)*l*l*len)/edge; if(abs(k)>=1.) continue; float z=mid+rise*l; if(z>at.x){ at=vec4(z,l,k,edge); best=id; if(any_) return id; } } }
  return best; }
// One mat under the line q + slip z: form: slopes along the sheet, height, openness; look: colour, roughness; lit: of the star; 0 back: bare soil.
int mcMat(vec2 q,vec2 slip,vec2 sun,float px,out vec4 form,out vec4 look,out float lit){
  vec4 at; int id=mcTop(q,slip,0.,0,false,at); lit=1.; float high=mcSward.y,shade=mcSunny>.004&&mcThrift.y>0?1.-smoothstep(.0005,.0011,px):0.; vec2 spot=q+slip*at.x;
  float high_=clamp(at.x/high,0.,1.),dim=.52+.48*high_;      // what the shadows of the others leave of the light at such a height, on the whole: told by the picture and, before the shadows themselves are seen, here
  if(shade>0.){ vec4 z; if(mcTop(spot-sun*at.x,sun,at.x+.0002,id,true,z)>0) lit=1.-.80*shade; }
  dim=mix(dim,1.,shade); float t=clamp((at.x+.0004)/(high*.75+.0004),0.,1.),sky=.42+.58*t*t*(3.-2.*t);
  if(id==0){ float s=.5+.25*mcNoise(ivec2(3),q,.02,31u)+.25*mcNoise(ivec2(3),q,.005,32u); form=vec4(0,0,0,sky); look=vec4(mix(mcSwardC[0].rgb,mcSwardC[1].rgb,.36*s)*(.62+.76*s)*dim,.95); return 0; }
  int x=(id-1)%170*3,y=128+(id-1)/170; vec4 h=vec4(mcRaw(x+2,y))/255.; uvec4 b=mcRaw(x+1,y); uint own=uint(id)*0x9E3779B1u; float w=float(b.x*256u+b.y)*9.58738e-5,len=float(b.z)/255.*mcSward.w,l=at.y,k=at.z,v=k*at.w,sway=atan(2.*(h.z-.5)*l);
  vec2 X=vec2(cos(w+sway),sin(w+sway)),Y=vec2(-X.y,X.x); uint pal=uint(h.w*255.+.5); float place=clamp(float(pal>>4)/15.+.10*l,0.,1.)*2.,bright=.5+.06*float(pal&15u),a=abs(k),rim=smoothstep(.80,1.,a),across=.34*k-.9*sign(k)*rim;
  vec3 c=place<1.?mix(mcSwardC[0].rgb,mcSwardC[1].rgb,place):mix(mcSwardC[1].rgb,mcSwardC[2].rgb,place-1.); c*=bright; float rough=.5;
  float whole=float(b.w)/255.*mcSwardB.x; if(whole>.0006&&px<.0004){      // not on a root: ribs a fifth of a millimetre apart, the middle one stronger; between them cells five times as long as wide, in rows
    float along=l*len,many=floor(whole/.00021+.5),r=k*many,on=1.-smoothstep(.00005,.00016,px),rib=cos(r*6.2831853),mid=1.-smoothstep(.00010,.00026,abs(v)); float deep_=.55+.45*mcNoise(ivec2(own>>16&1023u,5),vec2(along*.0625,v)+3.,.000244140625,37u); across-=on*(.24*deep_*sin(r*6.2831853)*(1.-mid)+.40*mid*sign(v)*smoothstep(0.,.00012,abs(v))); c*=1.+on*(.09*deep_*rib+.20*mid);
    vec2 u=vec2(along*.03125,v)+vec2(own&255u,own>>8&255u)*.01+1.; float fibre=mcNoise(ivec2(own>>16&1023u,7),u,.0000625,33u),spot=mcNoise(ivec2(own>>16&1023u,9),vec2(along*.25,v)+2.,.0009765625,34u); c*=1.+.16*fibre*(1.-smoothstep(.00002,.00007,px)); c=mix(c,c*vec3(1.05,.72,.55),.55*smoothstep(.45,.75,spot));
    float hair=1.-smoothstep(.000013,.000032,px); if(hair>0.){ float row=floor(v/.000028),f=v/.000028-row; vec4 e=mcBytes(mcDice(ivec2(int(row),id),35u).x); c*=1.+hair*(.26*(e.y-.5)-.10*smoothstep(.25,.5,abs(f-.5))); across+=hair*(f-.5)*.35;
      float fine=1.-smoothstep(.000009,.000021,px); if(fine>0.){ float n=along/(.00012+.00008*e.z)+e.x*7.,g=fract(n); vec4 o=mcBytes(mcDice(ivec2(int(row)+id*64,int(floor(n))),36u).x); float wall=max(smoothstep(.33,.46,abs(f-.5)),smoothstep(.462,.488,abs(g-.5))); c*=1.+fine*(.20*(o.y-.5)-.34*wall); across+=fine*(f-.5)*.5; rough+=fine*.12*wall; } } }
  c*=(1.-.22*rim)*dim; form=vec4(X*((h.y-.5)*high/len)+Y*across,at.x-high*.5,sky); look=vec4(c,rough); return id; }
// The mat over a plane of the chart, laid as mcCoat() lays its picture. Where copies meet they lie into each other: at a dot the higher blade is seen, and the copy that ends sinks.
float mcSwardLit=1.; bool mcSoil=false;
void mcSwards(ivec2 b,vec2 p,mat2 fit,vec2 slip,vec2 sun,float px,out vec4 form,out vec4 look){
  float n=max(1.,floor(8./(mcForm[4].x*.62)+.5)),cell=8./n,best=-9.; vec2 q=p/cell,c=floor(q),f=q-c; ivec2 a=b*int(n)+ivec2(c); form=look=vec4(0);
  bool low=f.x+f.y<1.; vec3 w=low?vec3(1.-f.x-f.y,f.x,f.y):vec3(f.x+f.y-1.,1.-f.x,1.-f.y); ivec2 o=low?ivec2(0):ivec2(1),u=low?ivec2(1,0):ivec2(0,1),v=low?ivec2(0,1):ivec2(1,0); w=pow(w,vec3(12.)); w/=w.x+w.y+w.z; float top=max(w.x,max(w.y,w.z));
  for(int k=0;k<2+mcBlock.w;k++){ if(w[k]<top-.35) continue; ivec2 e=k==0?o:k==1?u:v,id=a+e; vec3 own=vec3(mcHash(id,71u),mcHash(id,72u),mcHash(id,73u)); float g=own.x*6.2831853,co=cos(g),si=sin(g); mat2 R=mat2(co,-si,-si,-co)*fit;
    vec4 F,L; float lit; int hit=mcMat(R*((f-vec2(e))*cell)+own.yz*mcSward.z,R*slip,R*sun,px,F,L,lit); float score=(hit>0?F.z:-.5*mcSward.y)+2.86*mcSward.y*w[k]; if(score<=best) continue; best=score; form=vec4(co*F.x-si*F.y,-si*F.x-co*F.y,F.zw); look=L; mcSwardLit=lit; mcSoil=hit==0; } }
)glsl";
} // namespace genesis::world
