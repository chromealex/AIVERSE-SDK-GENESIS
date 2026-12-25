// The ground of genesis_wild as one blended material: grass, litter, shore and rock meet per pixel.
//
// Each surface of the engine's terrain-pbr package is packed into one RGBA map (brightness over the
// map's mean, tangent normal x and y from the height map, height), so a pixel can afford two scales of
// grass and three projections of rock inside eight samples.
// A Shader Graph (engine/render/graph) then decides by height above the sea, slope, world noise and
// the maps' own heights which surface shows: sand fills the hollows between stones first, grass gives
// way to litter blade by blade, rock breaks out of steep slopes. No surface edge follows a triangle.
//
// Colours are the planet's (Surface.h, Mineral.h), not the photographs': soil, sand, rock and frost are
// constants of the program, the grass colour is the material's base colour and the frost cover is one
// minus its alpha, so months and weather change a uniform and never compile a shader.
//
// GL ES guarantees 16 texture units and the model shader leaves three of them to a graph, so rock rides
// in the material's base colour slot. The renderer multiplies that map into the base colour at the mesh
// UV; ground tiles keep their UV at (0, 0) and whitenOrigin() makes the texel there white.
//
// Limitations: relief is shading only (no displacement); the wet band follows the mean sea level.
#pragma once
#include "engine/data/Json.h"
#include "engine/render/Model.h"
#include "engine/render/graph/ShaderGraph.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace aiverse::genesis::scene::groundblend {
using render::float3;

// A small writer of material graphs: named nodes, expressions over up to four of them.
class GraphWriter {
public:
    GraphWriter() : nodes_(Json::array()) {}
    std::string source(const char* id,const char* op) { return push(id,op,{}); }
    std::string op(const char* id,const char* name,std::vector<std::string> inputs) { return push(id,name,std::move(inputs)); }
    std::string expr(const char* id,std::vector<std::string> inputs,const std::string& code) {
        Json n=node(id,"expression",inputs);
        n.set("expr",Json::string(code));
        nodes_.push(std::move(n));
        return id;
    }
    std::string texture(const char* id,const std::string& uv,const char* name) {
        Json n=node(id,"sampleTexture",{uv});
        n.set("texture",Json::string(name));
        nodes_.push(std::move(n));
        return id;
    }
    // The material's base texture as stored: the renderer decodes that slot from sRGB, data maps want it back.
    std::string baseTexture(const char* id,const std::string& uv) {
        const std::string decoded=std::string(id)+"_linear";
        nodes_.push(node(decoded.c_str(),"texture",{uv}));
        nodes_.push(node(id,"linearToSrgb",{decoded}));
        return id;
    }
    std::shared_ptr<const render::graph::Program> compile(const std::vector<std::pair<const char*,std::string>>& outputs) {
        Json g=Json::object(), out=Json::object();
        g.set("version",Json::number(std::int64_t(1)));
        g.set("domain",Json::string("material"));
        g.set("nodes",nodes_);
        for (const auto& [port,id]:outputs) out.set(port,Json::string(id));
        g.set("outputs",out);
        return std::make_shared<const render::graph::Program>(render::graph::compile(g,"material"));
    }
    static std::string num(double v) { char b[32]; std::snprintf(b,sizeof b,"%.5f",v); return v<0 ? "("+std::string(b)+")" : b; }
    static std::string rgb(float3 c) { return "vec4("+num(c.x)+","+num(c.y)+","+num(c.z)+",1)"; }

private:
    static Json node(const char* id,const char* op,const std::vector<std::string>& inputs) {
        Json n=Json::object(), in=Json::array();
        n.set("id",Json::string(id));
        n.set("op",Json::string(op));
        for (const auto& i:inputs) in.push(Json::string(i));
        n.set("inputs",in);
        return n;
    }
    std::string push(const char* id,const char* op,std::vector<std::string> inputs) {
        nodes_.push(node(id,op,inputs));
        return id;
    }
    Json nodes_;
};

// Brightness over the mean (.5 = the mean), normal x and y (.5 = flat; +x and +y of the image are +u and
// +v) and height stretched over the map's own range. relief: height of the map's range over its width.
inline render::Image pack(const render::Image& colour,const render::Image& height,float relief,const std::string& name) {
    render::Image out;
    out.name=name; out.width=colour.width; out.height=colour.height; out.repeat=true;
    const int w=colour.width, h=colour.height;
    const std::size_t count=std::size_t(w)*std::size_t(h);
    if (count==0 || colour.rgba.size()<count*4) return out;
    std::array<float,256> linear;
    for (int v=0;v<256;++v) linear[std::size_t(v)]=std::pow(float(v)/255.f,2.2f);
    std::vector<float> lum(count), hs(count,.5f);
    double sum=0;
    for (std::size_t i=0;i<count;++i) {
        lum[i]=.2126f*linear[colour.rgba[i*4]]+.7152f*linear[colour.rgba[i*4+1]]+.0722f*linear[colour.rgba[i*4+2]];
        sum+=lum[i];
    }
    const float mean=std::max(float(sum/double(count)),1e-4f);
    const bool heights=height.width==w && height.height==h && height.rgba.size()>=count*4;
    std::array<std::size_t,256> histogram{};
    if (heights) for (std::size_t i=0;i<count;++i) ++histogram[height.rgba[i*4]];
    // One stray pebble must not flatten the rest: the range is the middle 98 %.
    const auto at=[&](double share) {
        std::size_t seen=0;
        for (int v=0;v<256;++v) { seen+=histogram[std::size_t(v)]; if (double(seen)>=share*double(count)) return float(v); }
        return 255.f;
    };
    const float lo=heights ? at(.01) : 0.f, hi=heights ? std::max(at(.99),lo+1.f) : 1.f;
    // Height maps of 256 steps terrace; a 3x3 mean gives the gradient back its fractions.
    if (heights) for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
        float s=0;
        for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx)
            s+=float(height.rgba[(std::size_t((y+dy+h)%h)*std::size_t(w)+std::size_t((x+dx+w)%w))*4])*(dx==0 && dy==0 ? 4.f : dx==0 || dy==0 ? 2.f : 1.f);
        hs[std::size_t(y)*std::size_t(w)+std::size_t(x)]=(s/16.f-lo)/(hi-lo);
    }
    const auto H=[&](int x,int y) { return hs[std::size_t((y+h)%h)*std::size_t(w)+std::size_t((x+w)%w)]; };
    const auto byte=[](float v) { return std::uint8_t(std::lround(std::clamp(v,0.f,1.f)*255.f)); };
    out.rgba.resize(count*4);
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
        const std::size_t i=std::size_t(y)*std::size_t(w)+std::size_t(x);
        const float gx=(H(x+1,y)-H(x-1,y))*.5f*float(w)*relief, gy=(H(x,y+1)-H(x,y-1))*.5f*float(h)*relief;
        const float k=1.f/std::sqrt(1.f+gx*gx+gy*gy);
        out.rgba[i*4]=byte(lum[i]/mean*.5f);
        out.rgba[i*4+1]=byte(.5f-.5f*gx*k);
        out.rgba[i*4+2]=byte(.5f-.5f*gy*k);
        out.rgba[i*4+3]=byte(hs[i]);
    }
    return out;
}

inline void whitenOrigin(render::Image& i) {
    if (i.width<2 || i.height<2) return;
    for (int y:{0,i.height-1}) for (int x:{0,i.width-1})
        for (std::size_t k=0;k<4;++k) i.rgba[(std::size_t(y)*std::size_t(i.width)+std::size_t(x))*4+k]=255;
}

struct Look {
    float sea=0, ice=-1e4f;            // metres: shore materials start from here, frozen ground lies below `ice`
    float3 soil{.1f,.07f,.05f}, sand{.4f,.35f,.27f}, rock{.18f,.17f,.16f}, frost{.8f,.8f,.82f};   // linear
    float green=1;                     // share of the ground under plants: litter and dry patches fade with it
    std::array<float,4> repeatM{1.9f,2.6f,2.2f,6.f};   // grass, litter, shore, rock
    bool wet=true;                     // a sea of water darkens the shore
};
inline constexpr const char* kSlots[4]={"ground/grass","ground/litter","ground/shore","ground/rock"};

inline std::shared_ptr<const render::graph::Program> program(const Look& k) {
    GraphWriter g;
    const auto n=[](double v) { return GraphWriter::num(v); };
    const auto P=g.source("P","worldPosition"), N=g.source("N","normal"), I=g.source("I","input"), V=g.source("V","vertexColor");
    // World noise: patches of 60 m, 11 m and 2.3 m, each octave turned against the others.
    const auto n1=g.op("n1","gradientNoise",{g.expr("p1",{P},"vec4(a.x*.0166+a.z*.0041,a.z*.0166-a.x*.0041,0,0)")});
    const auto n2=g.op("n2","gradientNoise",{g.expr("p2",{P},"vec4(a.x*.071-a.z*.055,a.z*.071+a.x*.055,0,0)")});
    const auto n3=g.op("n3","gradientNoise",{g.expr("p3",{P},"vec4(a.x*.41+a.z*.15,a.z*.41-a.x*.15,0,0)")});
    const auto M=g.expr("M",{n1,n2,n3},"vec4(a.x-.5,b.x-.5,c.x-.5,1)*vec4(1.6,1.6,1.6,1)");   // -.5..5
    // Samples: grass at two scales (the far one turned, so the tile does not show), litter, shore, rock on three planes.
    const auto flat=[&](const char* id,float repeat) { return g.expr(id,{P},"vec4(a.x/"+n(repeat)+",a.z/"+n(repeat)+",0,0)"); };
    const auto g1=g.texture("g1",flat("ug1",k.repeatM[0]),kSlots[0]);
    const auto g2=g.texture("g2",g.expr("ug2",{P},"vec4((a.x*.8+a.z*.6)/"+n(k.repeatM[0]*6.3f)+",(a.z*.8-a.x*.6)/"+n(k.repeatM[0]*6.3f)+",0,0)"),kSlots[0]);
    const auto f1=g.texture("f1",flat("uf1",k.repeatM[1]),kSlots[1]);
    const auto s1=g.texture("s1",flat("us1",k.repeatM[2]),kSlots[2]);
    const auto rt=g.baseTexture("rt",flat("urt",k.repeatM[3]));
    const auto rx=g.baseTexture("rx",g.expr("urx",{P},"vec4(a.z/"+n(k.repeatM[3])+",a.y/"+n(k.repeatM[3])+",0,0)"));
    const auto rz=g.baseTexture("rz",g.expr("urz",{P},"vec4(a.x/"+n(k.repeatM[3])+",a.y/"+n(k.repeatM[3])+",0,0)"));
    const auto W=g.expr("W",{N},"pow(abs(a),vec4(4))/dot(pow(abs(a),vec4(4)),vec4(1,1,1,0))");
    // One grass sample: the near scale's detail, the far scale's shading.
    const auto G=g.expr("G",{g1,g2},"vec4(a.x*mix(.6,1.4,b.x),(a.y-.5)+(b.y-.5)*.5,(a.z-.5)+(b.z-.5)*.5,a.w*.7+b.w*.3)");
    const auto R=g.expr("R",{rt,rx,rz,W},"a*d.y+b*d.x+c*d.z");
    // Masks. x litter, y shore, z rock, w frost.
    const auto litter=g.expr("litter",{M,f1,G},"smoothstep(.06,.2,a.x*.5+a.y*.55+a.z*.3+(b.w-c.w)*.22)");
    const auto shore=g.expr("shore",{P,M,s1,G},"max(smoothstep(-.35,.35,"+n(k.sea+.8)+"+b.y*1.1+b.z*.7-a.y+(c.w-d.w)*.5),1-step("+n(k.ice+.05)+",a.y))");
    const auto rock=g.expr("rock",{N,M,R},"smoothstep(-.05,.05,.815-a.y+b.y*.1+b.z*.05+(c.w-.5)*.12)");
    const auto frost=g.expr("frost",{I,N,M,R},"smoothstep(-.12,.34,(1-a.w)*1.45-.62+b.y*.42+b.x*.22+(c.y+c.z)*.22*a.w)*min((1-a.w)*8,1)");
    // Colour. The grass is the month's; dry and lush patches of it, tips paler than roots.
    const std::string soil=GraphWriter::rgb(k.soil), sand=GraphWriter::rgb(k.sand), rockC=GraphWriter::rgb(k.rock);
    const auto grassC=g.expr("grassC",{I,M,G,V},
        "mix(mix(a*vec4(.82,.95,.8,1),mix(a,"+soil+"*d,.38)*vec4(1.32,1.16,.9,1),smoothstep(-.35,.45,b.x+b.y*.7)),mix(a,"+soil+"*d,.5),smoothstep(.1,.6,b.y+b.z)*.55)*(c.x*1.5+.25)");
    const auto litterC=g.expr("litterC",{I,V,f1,M},"mix("+soil+"*b,a,"+n(.18*k.green)+"+d.z*.1)*(c.x*1.8+.1)*vec4(1,.97,.92,1)");
    const auto shoreC=g.expr("shoreC",{V,s1,M},sand+"*a*(b.x*1.7+.15)*(1+c.y*.22+c.z*.1)");
    const auto rockCol=g.expr("rockC",{V,R,M,P},rockC+"*a*(b.x*1.9+.05)*mix(vec4(.86,.9,.94,1),vec4(1.14,1.05,.92,1),smoothstep(-.4,.4,c.y+sin(d.y*1.7+c.x*6)*.18))");
    const auto c1=g.expr("c1",{grassC,litterC,litter},"mix(a,b,c.x*.92)");
    const auto c2=g.expr("c2",{c1,shoreC,shore},"mix(a,b,c.x)");
    // The wet band: up to the reach of the waves and everything below.
    const auto wet=k.wet ? g.expr("wet",{P,M},"1-smoothstep("+n(k.sea+.12)+","+n(k.sea+.42)+",a.y+b.y*.25+b.z*.1)") : g.expr("wet",{P},"a*0");
    const auto c3=g.expr("c3",{c2,rockCol,rock,wet},"mix(a,b,c.x)*mix(1,.52,d.x)");
    // Height of what shows, for the hollows' shade.
    const auto h1=g.expr("h1",{G,f1,litter},"mix(a.w,b.w,c.x)");
    const auto h2=g.expr("h2",{h1,s1,shore},"mix(a,b.w,c.x)");
    const auto h3=g.expr("h3",{h2,R,rock},"mix(a,b.w,c.x)");
    const auto colour=g.expr("colour",{c3,frost,h3,V},"mix(a*mix(.72,1.08,c.x),"+GraphWriter::rgb(k.frost)+"*d*mix(.86,1.04,c.x),b.x)*vec4(1,1,1,0)+vec4(0,0,0,1)");
    // Normals: slopes in the ground plane for the flat surfaces, on their own planes for rock.
    const auto nf=g.expr("nf",{G,f1,litter},"vec4(mix(a.y,(b.y-.5)*1.2,c.x),0,mix(a.z,(b.z-.5)*1.2,c.x),0)");
    const auto ns=g.expr("ns",{nf,s1,shore},"mix(a,vec4(b.y-.5,0,b.z-.5,0),c.x)");
    const auto nr=g.expr("nr",{rt,rx,rz,W},"vec4(a.y-.5,0,a.z-.5,0)*d.y+vec4(0,b.z-.5,b.y-.5,0)*d.x+vec4(c.y-.5,c.z-.5,0,0)*d.z");
    const auto nw=g.expr("nw",{ns,nr,rock,frost},"mix(a*1.7,b*2.4,c.x)*mix(1,.35,d.x)");
    const auto normal=g.op("normalOut","normalize3",{g.expr("bent",{N,nw,wet},"a+b*mix(1,.5,c.x)")});
    const auto rough=g.expr("rough",{rock,wet,frost,h3},"mix(mix(mix(.96,.82,a.x)-d.x*.06,.34,b.x*.85),.72,c.x)");
    const auto ao=g.expr("ao",{h3},"mix(.62,1,smoothstep(.1,.65,a.x))");
    return g.compile({{"color",colour},{"normal",normal},{"roughness",rough},{"occlusion",ao}});
}

} // namespace aiverse::genesis::scene::groundblend
