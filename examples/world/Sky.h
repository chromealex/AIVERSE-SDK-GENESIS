#pragma once
// The sky behind everything: real stars at their distances, the Milky Way, the Galaxy from outside, lines of orbits, and
// where the page writes names. One for the whole frame, not one for each body, so the viewer calls it by itself:
//
//   sky.init(dev); sky.stars(bytes, size); sky.picture(dev, Sky::MilkyWay, w, h, rgba); sky.picture(dev, Sky::Galaxy, w, h, rgba);
//   each frame:  sky.look(space, worlds, view, date, unit, scene, h);         // before the passes; scene: rows, its axes in space
//   inside the main pass, first thing after the opaque ground:  sky.draw(dev, camera, w, h, night);
//   sky.names(worlds, view, to, from, w, h)                                   // for the page, any time after look()
//
// Data and their sources: tools/world/sky.py. Stars keep their places in parsecs: on the way to another star they pass by.
#include "Bc7.h"
#include "Course.h"
#include "Layer.h"
#include <cstring>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;
using aiverse::render::float4;
using aiverse::render::mat4;

/// A name on the page: shares of the picture from the top left corner.
struct Name {
    int body=0;                 // -1: the centre of the Galaxy
    float x=0, y=0;
    float pixels=0;             // radius of the body as drawn
    float strength=1;
    int rank=0;                 // 0 the destination, 1 where the flight began, 2 stars, 3 planets, 4 moons and craft: who gives way
};

class Sky {
public:
    double keep=1;                              // the share of the stars a phone draws, the brightest
    enum Picture { MilkyWay, Galaxy };
    static constexpr double kPc=3.0857e16;

    bool init(gfx::Device& dev) {
        const auto shader=[&](const char* v, const std::string& f, int textures, const char* name) {
            gfx::ShaderDesc d; d.glslVertex=v; d.glslFragment=f.c_str(); d.textureSlots=textures; d.uniformSlots=1; d.label=name;
            const auto h=dev.createShader(d); if(!h.valid()) error_=std::string(name)+": "+std::string(dev.lastError()); return h;
        };
        starShader_=shader(kStarV,kStarF,1,"Sky stars"); farShader_=shader(kFarV,std::string(kFarBlock)+kMilkyGlsl+kFarF,2,"Sky far light"); lineShader_=shader(kLineV,kLineF,0,"Sky orbits");
        if(!starShader_.valid() || !farShader_.valid() || !lineShader_.valid()) return false;
        gfx::PipelineDesc p; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.depthTest=true;
        p.shader=farShader_; p.indexType=gfx::IndexType::None; p.label="Sky far light"; farPipe_=dev.createPipeline(p);
        p.shader=starShader_; p.indexType=gfx::IndexType::UInt16; p.label="Sky stars"; starPipe_=dev.createPipeline(p);
        p.shader=lineShader_; p.attrs[0]={0,gfx::VertexFormat::Float4,0}; p.attrs[1]={1,gfx::VertexFormat::Float4,16}; p.attrCount=2; p.stride=32; p.label="Sky orbits"; linePipe_=dev.createPipeline(p);
        const std::uint16_t quad[6]{0,1,2,2,1,3}; quad_=buffer(dev,gfx::BufferType::Index,sizeof quad,quad,false);
        // Small: every frame the driver gives them new memory of their whole size, and a browser keeps the old. The engine makes them larger when they are full.
        lineVb_=buffer(dev,gfx::BufferType::Vertex,1<<16,nullptr,true); lineIb_=buffer(dev,gfx::BufferType::Index,1<<14,nullptr,true);
        const std::uint32_t none=0; for(auto& t:maps_) { gfx::TextureDesc d; d.width=d.height=1; d.data=&none; t=dev.createTexture(d); }
        return farPipe_.valid() && starPipe_.valid() && linePipe_.valid() && quad_.valid() && lineVb_.valid() && lineIb_.valid();
    }
    const std::string& error() const { return error_; }

    /// stars.bin as it is.
    void stars(gfx::Device& dev, const std::uint8_t* data, std::size_t size) {
        std::vector<Point> all(size/10);
        for(std::size_t i=0;i<all.size();++i) {
            const auto* b=data+i*10; std::int16_t v[3]; std::uint16_t far; std::memcpy(v,b,6); std::memcpy(&far,b+6,2);
            const double d=.5*std::exp2(far/2048.)/32767; Point& q=all[i];
            q={{float(v[0]*d),float(v[1]*d),float(v[2]*d),float(b[8])+b[9]/256.f}};
        }
        put(dev,near_,all);
    }
    void picture(gfx::Device& dev, Picture what, int w, int h, const std::uint8_t* rgba) {
        if(maps_[what].valid()) dev.destroyTexture(maps_[what]);
        maps_[what]=Bc7::picture(dev,w,h,rgba,what==MilkyWay ? "Milky Way" : "Galaxy",what==MilkyWay); have_[what]=true;
        if(what==Galaxy) giants(dev,w,h,rgba);
    }
    bool ready() const { return near_.count && have_[0] && have_[1]; }

    /// The moment to draw. lines: strength of the orbits, below zero for the usual: on the way and from far above.
    void look(const Space& space, const Worlds& worlds, const View& view, double date, double unit, const Vec scene[3], int height, double lines=-1) {
        using namespace course;
        for(int i=0;i<3;++i) scene_[i]=scene[i];
        const int top=space.root(view.body); own_=top>=0 && space.breadth(top)>0 ? worlds.place(top)*(1/kPc) : Vec{};
        crowd_=top>=0 ? space.bodies[std::size_t(top)].crowd : 0; if(crowd_>0) around_=view.from(worlds,top)*(1/kPc);
        eye_=worlds.place(view.body)+view.eye; galaxy_=view.galaxy; vertices_.clear(); indices_.clear(); orbits_=0;
        const double radius=worlds.anchor(view.body).radius; if(lines<0) lines=std::max(view.between,smooth(std::log(6.),std::log(20.),std::log(view.focus/radius)));
        lines*=1-smooth(.02,.3,view.galaxy); if(lines<=.003) return;
        for(const auto& z:zones_) zone(space,worlds,view,z,unit,height,lines);
        for(std::size_t i=0;i<space.bodies.size();++i) orbit(space,worlds,view,int(i),date,unit,height,lines);
    }
    /// Where water can be liquid around a star: four distances, m, the light grows between the first two and fades between the last two; all zero: no zone.
    void zone(int star, const double at[4]) {
        std::erase_if(zones_,[&](const Zone& z) { return z.star==star; }); if(at[3]>0) zones_.push_back({star,{at[0],at[1],at[2],at[3]}});
    }
    /// After look(): the orbit of a craft. eye: from the centre of its host; low, along: the pericentre's direction and the
    /// one of the motion there, all in space. Straight ways (e<0) have no line.
    void way(const View& view, Vec eye, double lowest, double e, Vec low, Vec along, double anomaly, double unit, double strength) {
        if(strength<=.003 || e<0 || std::fabs(e-1)<1e-6) return;
        const double a=lowest/std::fabs(1-e), b=a*std::sqrt(std::fabs(1-e*e)), h=std::tan(anomaly/2)*std::sqrt(std::fabs((1-e)/(1+e)));
        const Vec p=low*a, q=along*b;
        if(e<1) { const double E=2*std::atan(h); curve<180>(view,[&](double t, double step) { const double x=E-2*kPi*t+step; return p*(std::cos(x)-e)+q*std::sin(x)-eye; },unit,strength); }
        else { const double H=2*std::atanh(std::clamp(h,-.999999,.999999)), start=std::min(H,0.)-1.5; curve<180>(view,[&](double t, double step) { const double x=course::mix(H,start,t)+step; return p*(e-std::cosh(x))+q*std::sinh(x)-eye; },unit,strength); }
    }
    /// camera: of the scene, jittered like everything else. night: 0 under a blue sky, 1 in space and in the dark. lines: only the orbits,
    /// the stars are drawn by somebody else.
    void draw(gfx::Device& dev, const aiverse::render::Camera& camera, int width, int height, double night=1, bool lines=false) {
        using namespace course;
        const float asp=float(width)/float(std::max(height,1)), th=std::tan(camera.fovY*.5f); const mat4 clip=camera.proj(asp,dev.info().clipDepthZeroToOne)*camera.view();
        Uniforms u{};
        const auto turned=[&](Vec v) { return float4{float(dot(scene_[0],v)),float(dot(scene_[1],v)),float(dot(scene_[2],v)),0}; };
        const Vec axis[3]{{1,0,0},{0,1,0},{0,0,1}}; for(int i=0;i<3;++i) store(u.turn[i],clip*turned(axis[i]));
        const double kpc=1/(1000*kPc); const Vec g=galactic(eye_)*kpc;       // from the Sun: to the centre, along the rotation, up
        // The picture of the Milky Way was taken from the Sun: far from it in the disc, where a system has been put, its light is counted from the picture of the Galaxy instead.
        const double out=have_[Galaxy] ? std::max(smooth(.25,1.6,std::fabs(g.z)),crowd_>0 ? smooth(.8,3,std::hypot(g.x,g.y)) : 0.) : 0; const bool gone=length(g)>4e4;       // the Galaxy is less than a dot
        for(int i=0;i<3;++i) u.eye[i]=float(at(eye_,i)/kPc);
        u.eye[3]=float(Dot::size(height)*2/height); u.more[0]=asp; u.more[1]=float(night); u.more[2]=float(out); u.more[3]=float(night*(1-smooth(1,6,length(g))));
        // Rays: the camera's axes in the Galaxy.
        const mat4 v=camera.view(); const auto row=[&](int k) { const Vec s{v.m[k],v.m[k+4],v.m[k+8]}; return galactic(scene_[0]*s.x+scene_[1]*s.y+scene_[2]*s.z); };
        const Vec r=row(0), t=row(1), b=row(2); const Vec mid=b*-1-r*((camera.lensShift.x+camera.jitter.x)*th*asp)-t*((camera.lensShift.y+camera.jitter.y)*th);
        store(u.right,r*(th*asp),float(own_.x)); store(u.up,t*th,float(own_.y)); store(u.back,mid,float(2*th*Dot::part/height)); store(u.home,g,float(own_.z));
        if((have_[MilkyWay] || have_[Galaxy]) && night>.003 && !lines && !gone) {
            dev.setPipeline(farPipe_); dev.setTexture(0,maps_[MilkyWay]); dev.setTexture(1,maps_[Galaxy]); dev.setUniforms(0,&u,sizeof u); dev.draw(3);
        }
        const auto cloud=[&](const Cloud& c, float strength, bool home) {
            if(!c.count || strength<=.003f) return;
            u.more[3]=strength; dev.setPipeline(starPipe_); dev.setUniforms(0,&u,sizeof u); dev.setTexture(0,c.places); dev.setIndexBuffer(quad_); dev.drawIndexed(6,0,0,std::max(1u,std::uint32_t(c.count*(keep<1 && home ? keep*.4 : keep))));      // at home the brightest seventh is all an eye sees in a small picture
        };
        if(!lines && !gone) { cloud(near_,u.more[3],length(eye_)<kPc); cloud(giants_,float(out*night*9),false); }
        if(!lines && crowd_>0) {      // Its neighbours nobody has measured. They are drawn: those of the Sun, turned about, nearer to one another where stars stand closer.
            const Vec t[3]{{.36,-.8,-.48},{.48,.6,-.64},{.8,0,.6}}; const double k=std::cbrt(crowd_); const Uniforms was=u;      // t: where the axes of the catalogue lie here
            for(int i=0;i<3;++i) { store(u.turn[i],clip*turned(t[i])); u.eye[i]=float(dot(t[i],around_)*k); }
            u.right[3]=u.up[3]=u.home[3]=0; cloud(near_,float(night*std::pow(k,1.216)),length(around_)<.05); u=was;
        }
        if(!indices_.empty()) {
            for(int i=0;i<3;++i) for(int k=0;k<4;++k) u.turn[i][k]=clip.m[i*4+k];
            for(int k=0;k<4;++k) u.home[k]=clip.m[12+k];
            u.eye[0]=float(2*Dot::part/width); u.eye[1]=float(2*Dot::part/height); if(indices_.size()&1) indices_.push_back(0);
            dev.updateBuffer(lineVb_,vertices_.data(),vertices_.size()*sizeof(Vertex)); dev.updateBuffer(lineIb_,indices_.data(),indices_.size()*2);
            dev.setPipeline(linePipe_); dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(lineVb_); dev.setIndexBuffer(lineIb_); dev.drawIndexed(std::uint32_t(indices_.size()/3*3));
        }
    }

    /// Bodies whose names fit now. Hidden behind another body, lost in the light of its host or filling the picture: no name.
    std::vector<Name> names(const Space& space, const Worlds& worlds, const View& view, int to, int from, int width, int height) const {
        using namespace course;
        const double th=Course::kLens, asp=double(width)/std::max(height,1), scale=height/(2*th); const std::size_t n=space.bodies.size();
        struct Seen { double x=0, y=0, far=0, px=0; bool in=false; Vec at; }; std::vector<Seen> seen(n); std::vector<Name> out;
        const auto project=[&](Vec v, double radius) {
            Seen s; s.at=v; const double z=-dot(v,view.axes.z); s.far=length(v); if(z<=0) return s;
            s.x=dot(v,view.axes.x)/(z*th*asp)+view.lens[0]; s.y=dot(v,view.axes.y)/(z*th)+view.lens[1]; s.px=radius/s.far*scale; s.in=std::fabs(s.x)<1 && std::fabs(s.y)<1; return s;
        };
        std::vector<int> large;
        for(std::size_t i=0;i<n;++i) { seen[i]=project(view.from(worlds,int(i))*-1,space.bodies[i].radius); if(!space.airy(int(i)) && (seen[i].px>3 || seen[i].far<space.bodies[i].radius*300)) large.push_back(int(i)); }
        const auto gap=[&](const Seen& a, const Seen& b) { return std::hypot((a.x-b.x)*width/2,(a.y-b.y)*height/2); };
        for(std::size_t i=0;i<n;++i) {
            const Seen& s=seen[i]; const auto& b=space.bodies[i]; const bool end=int(i)==to || int(i)==from; if(!s.in || b.gone) continue;
            double k=space.airy(int(i)) ? 1-smooth(height*.25,height*.6,s.px*b.fit) : space.heavy(int(i)) ? 1-smooth(1.5,4,s.px*2.6) : 1-smooth(height*.1,height*.2,s.px);       // nothing is written over the shadow of a hole once it is seen
            for(const int j:large) if(j!=int(i) && seen[std::size_t(j)].far<s.far) {    // close to a body its outline is wider than its radius: ask the ray
                const Vec& c=seen[std::size_t(j)].at; const double t=dot(c,s.at)/s.far; if(t>0 && length(c-s.at*(t/s.far))<space.bodies[std::size_t(j)].radius) k=0;
            }
            // Another star's planets have no names here, and the star itself has one only on a flight through the Galaxy.
            if(!end && view.galaxy<.02 && space.root(int(i))!=space.root(from) && space.root(int(i))!=space.root(to)) continue;
            if(!end) {
                const bool sun=b.look==world::Body::Star && b.parent>=0;
                const auto apart=[&](int j) { if(j>=0 && j!=int(i) && seen[std::size_t(j)].in) { const Seen& q=seen[std::size_t(j)]; if(sun && (q.px<6 || s.far<q.far)) return; k*=smooth(12,30,gap(s,q)-q.px); } };      // suns that fall together keep their names: the page makes one of them, and so does a star in front of its neighbour
                apart(b.parent); apart(to); apart(from); if(view.galaxy>.01 && b.parent>=0) k=0;
            }
            if(k<=.01) continue;
            const bool star=b.look==world::Body::Star || space.heavy(int(i)) || space.airy(int(i)), planet=!star && b.look!=world::Body::Point && (b.parent<0 || world::Space::shines(space.bodies[std::size_t(b.parent)]));
            out.push_back({int(i),float(s.x*.5+.5),float(.5-s.y*.5),float(s.px),float(k),int(i)==to ? 0 : int(i)==from ? 1 : star ? 2 : planet ? 3 : 4});
        }
        if(view.galaxy>.2) { const Seen s=project(kGalaxyCentre*(kHub*1000*kPc)-eye_,0); if(s.in) out.push_back({-1,float(s.x*.5+.5),float(.5-s.y*.5),0,float(smooth(.2,.6,view.galaxy)),2}); }
        return out;
    }
    int orbits() const { return orbits_; }
    /// Asked for every point of an orbit, m from the eye in the axes of space: true, something the picture of lines knows nothing of stands before it.
    std::function<bool(Vec)> hidden;
    /// For the sky around a black hole (Holes.h): the picture, the near stars and how many. Any may be missing yet.
    gfx::TextureHandle picture(Picture p) const { return maps_[p]; }
    gfx::TextureHandle places() const { return near_.places; }
    std::uint32_t count() const { return near_.count; }
    static Vec toGalaxy(Vec v) { return galactic(v); }
    static const char* milky() { return kMilkyGlsl; }

    void shutdown(gfx::Device& dev) {
        for(auto* p:{&starPipe_,&farPipe_,&linePipe_}) if(p->valid()) dev.destroyPipeline(*p);
        for(auto* s:{&starShader_,&farShader_,&lineShader_}) if(s->valid()) dev.destroyShader(*s);
        for(auto* b:{&quad_,&lineVb_,&lineIb_}) if(b->valid()) dev.destroyBuffer(*b);
        for(const auto& t:{maps_[0],maps_[1],near_.places,giants_.places}) if(t.valid()) dev.destroyTexture(t);
        *this=Sky{};
    }

private:
    struct Point { float at[4]; };       // parsecs from the Sun; (absolute magnitude + 12) * 8, its fraction the temperature
    struct Vertex { float at[4], edge[4]; };        // scene; strength; to the edge of the line, pixels; which edge; 1: not a line but the zone of a star
    struct Zone { int star; double at[4]; };
    struct Cloud { gfx::TextureHandle places; std::uint32_t count=0; };    // a texture: not every backend steps a vertex stream by instances
    struct Uniforms { float turn[3][4], eye[4], more[4], right[4], up[4], back[4], home[4]; };
    gfx::ShaderHandle starShader_, farShader_, lineShader_;
    gfx::PipelineHandle starPipe_, farPipe_, linePipe_;
    gfx::BufferHandle quad_, lineVb_, lineIb_;
    gfx::TextureHandle maps_[2];
    bool have_[2]{false,false};
    Cloud near_, giants_;
    std::string error_;
    Vec scene_[3]{{1,0,0},{0,1,0},{0,0,1}}, eye_;
    Vec own_;               // parsecs: the system of several stars the eye is at. Seen from outside of it they would stand there twice, as bodies and in the catalogue
    double galaxy_=0;
    double crowd_=0; Vec around_;       // of the star the eye is at, see Body::crowd; the eye from it, parsecs
    int orbits_=0;
    std::vector<Zone> zones_;
    std::vector<Vertex> vertices_;
    std::vector<std::uint16_t> indices_;

    static double at(Vec v, int i) { return i==0 ? v.x : i==1 ? v.y : v.z; }
    static void store(float* f, float4 v) { f[0]=v.x; f[1]=v.y; f[2]=v.z; f[3]=v.w; }
    static void store(float* f, Vec v, float w) { f[0]=float(v.x); f[1]=float(v.y); f[2]=float(v.z); f[3]=w; }
    static Vec galactic(Vec v) {
        static const Vec x=course::kGalaxyCentre, z=course::unit(course::kGalaxyPole-x*dot(course::kGalaxyPole,x)), y=cross(z,x);
        return {dot(x,v),dot(y,v),dot(z,v)};
    }
    static gfx::BufferHandle buffer(gfx::Device& dev, gfx::BufferType type, std::size_t size, const void* data, bool dynamic) {
        gfx::BufferDesc b; b.type=type; b.size=size; b.data=data; b.usage=dynamic ? gfx::Usage::Dynamic : gfx::Usage::Immutable; b.discardOnUpdate=dynamic; b.label="Sky"; return dev.createBuffer(b);
    }
    static void put(gfx::Device& dev, Cloud& c, std::vector<Point> all) {
        if(c.places.valid()) dev.destroyTexture(c.places);
        c.count=std::uint32_t(all.size()); if(!c.count) return;
        gfx::TextureDesc t; t.width=512; t.height=int((all.size()+511)/512); all.resize(std::size_t(t.width)*std::size_t(t.height));
        t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.data=all.data(); t.label="Stars"; c.places=dev.createTexture(t);
    }
    /// Bright stars of the whole Galaxy, seen only from outside. Drawn, not measured: more of them where the picture is brighter.
    void giants(gfx::Device& dev, int w, int h, const std::uint8_t* rgba) {
        std::uint32_t s=20261222; const auto rnd=[&] { s^=s<<13; s^=s>>17; s^=s<<5; return s/4294967296.; };
        const Vec x=course::kGalaxyCentre, z=course::unit(course::kGalaxyPole-x*dot(course::kGalaxyPole,x)), y=cross(z,x); std::vector<Point> all;
        for(int i=0;i<1500000 && all.size()<65000;++i) {
            const double a=rnd(), b=rnd(); const auto* p=rgba+4*(std::size_t(b*h)*std::size_t(w)+std::size_t(a*w)); const double light=std::max({p[0],p[1],p[2]})/255.;
            if(rnd()>light*light) continue;
            const double u=(a*2-1)*18, v=(1-b*2)*18, up=(rnd()+rnd()-1)*.25; const Vec q=(x*(v+course::kHub)-y*u+z*up)*1000.;
            all.push_back({{float(q.x),float(q.y),float(q.z),float(std::floor((7.6-4.4*std::pow(rnd(),4.))*8)+(rnd()<.35 ? .22+rnd()*.07 : .46+rnd()*.33))}});
        }
        put(dev,giants_,all);
    }

    /// A flat ring of light in the plane of the star's equator, where the orbits of a drawn system lie.
    void zone(const Space& space, const Worlds& worlds, const View& view, const Zone& z, double unit, int height, double lines) {
        const Vec eye=view.from(worlds,z.star); const double px=z.at[3]/std::max(length(eye),z.at[3]*.05)*height/(2*Course::kLens), all=lines*course::smooth(14,60,px)*course::smooth(.9,1.6,length(eye)/z.at[3]); if(all<=.003) return;      // from inside, beside a planet, it would only tint the sky
        const Axes host=Space::still(space.bodies[std::size_t(z.star)]); constexpr int N=160; const auto first=vertices_.size();
        for(int k=0;k<=N;++k) for(int i=0;i<4;++i) {
            const double a=2*kPi*k/N; const Vec r=(host.x*std::cos(a)+host.z*std::sin(a))*z.at[i]-eye;
            const double d=length(r)/unit, squeeze=d>kPlain ? kPlain*(1+std::log(d/kPlain))/d : 1; const Vec s=r*(squeeze/unit);
            vertices_.push_back({{float(dot(scene_[0],s)),float(dot(scene_[1],s)),float(dot(scene_[2],s)),float(i==1 || i==2 ? all : 0)},{0,0,0,1}});
            if(k && i) { const int v=int(first)+k*4+i; for(const int o:{-5,-4,-1,-1,-4,0}) indices_.push_back(std::uint16_t(v+o)); }
        }
    }
    void orbit(const Space& space, const Worlds& worlds, const View& view, int i, double date, double unit, int height, double lines) {
        using namespace course;
        const auto& b=space.bodies[std::size_t(i)]; if(b.a<=0 || b.n==0 || b.e==1 || b.parent<0) return;
        Vec eye=view.from(worlds,b.parent); if (const auto& h=space.bodies[std::size_t(b.parent)]; b.round && h.paired) eye=eye+Space::still(h).out(Space::ellipse(h,date-space.epoch));      // the point between two stars
        const double scale=height/(2*Course::kLens), size=b.e>1 ? length(view.from(worlds,i)-eye) : b.a, px=size/std::max(length(eye),size*.05)*scale;
        // A hundred asteroids would cover the picture with lines: theirs shows only when the camera is with them.
        const double all=lines*smooth(10,45,px)*(i==view.body ? .7 : .04+.46*smooth(150e3,1200e3,b.radius))*(b.look==world::Body::Neutron ? smooth(100,1000,length(view.from(worlds,i))/b.radius) : 1); if(all<=.003) return;     // beside a neutron star a line would pass for one more beam
        const Axes host=Space::still(space.bodies[std::size_t(b.parent)]); const Vec p=host.out(b.p)*b.a, q=host.out(b.q)*(b.a*std::sqrt(std::fabs(1-b.e*b.e)));
        if(b.e>1) {     // a guest from another star: back along its way, past the Sun and as far out on the other side
            const double H=Space::open(b,date-space.epoch), start=-std::max(std::fabs(H),1.)-.25;
            curve<280>(view,[&](double t, double step) { const double x=mix(H,start,t)-step; return p*(b.e-std::cosh(x))+q*std::sinh(x)-eye; },unit,all); return;
        }
        double m=std::remainder(b.m0+b.n*(date-space.epoch),2*kPi), e0=b.e<.8 ? m : std::copysign(kPi*.9,m); for(int k=0;k<12;++k) e0-=(e0-b.e*std::sin(e0)-m)/(1-b.e*std::cos(e0));
        // Backwards from where it is. A step against the motion turns the ribbon over, nothing more.
        const double way=b.n>0 ? 1 : -1;
        curve<280>(view,[&](double t, double step) { const double E=e0-way*2*kPi*t+step; return p*(std::cos(E)-b.e)+q*std::sin(E)-eye; },unit,all);
    }
    /// A line from the body back along its way: point(t, step) from the eye, t from 0 to 1, step a little further on.
    template<int N, class Point> void curve(const View& view, const Point& point, double unit, double strength) {
        if(vertices_.size()+std::size_t(N+1)*2>65000) return;
        ++orbits_; bool had=false; const auto first=vertices_.size();
        // Steps grow with the way from the body: at it they are a small part of its distance from the eye, be the orbit a billion times as long.
        const Vec body=point(0,0); const double tight=std::clamp(std::asinh(length(point(.5,0)-body)/std::max(length(body),1e-3)),2.,24.), whole=2*std::sinh(tight);
        for(int k=0;k<=N;++k) {
            // Behind the body the line fades.
            const double t=double(k)/N, back=t<.5 ? std::sinh(tight*2*t)/whole : 1-std::sinh(tight*2*(1-t))/whole, worn=back<.5 ? std::sqrt(back/2) : 1-std::sqrt((1-back)/2);
            const Vec r=point(back,0), c{dot(r,view.axes.x),dot(r,view.axes.y),-dot(r,view.axes.z)};
            const bool seen=c.z>length(r)*.02 && !(hidden && hidden(r));
            // The direction on the screen, from the neighbours on the ellipse.
            const Vec r2=point(back,1e-3), c2{dot(r2,view.axes.x),dot(r2,view.axes.y),-dot(r2,view.axes.z)};
            double dx=c2.x*c.z-c.x*c2.z, dy=c2.y*c.z-c.y*c2.z; const double l=std::hypot(dx,dy); if(l>0) { dx/=l; dy/=l; }
            const double d=length(r)/unit, squeeze=d>kPlain ? kPlain*(1+std::log(d/kPlain))/d : 1; const Vec s=r*(squeeze/unit);
            const double fade=strength*(seen ? 1 : 0)*course::mix(1.,.12,std::sqrt(worn));
            const float at[3]{float(dot(scene_[0],s)),float(dot(scene_[1],s)),float(dot(scene_[2],s))};
            for(const float side:{-1.f,1.f}) vertices_.push_back({{at[0],at[1],at[2],float(fade)},{float(-dy)*side,float(dx)*side,side,0}});
            if(k && seen && had) { const auto v=std::uint16_t(first+std::size_t(k)*2); for(const int o:{-2,-1,0,0,-1,1}) indices_.push_back(std::uint16_t(v+o)); }
            had=seen;
        }
    }

#define GENESIS_SKY_BLOCK "layout(std140) uniform U0 { vec4 uTurn[3]; vec4 uEye; vec4 uMore; vec4 uRight; vec4 uUp; vec4 uBack; vec4 uHome; };\n"
    static constexpr const char* kFarBlock=GENESIS_SKY_BLOCK;
    static constexpr const char* kStarV=GENESIS_SKY_BLOCK R"(
uniform highp sampler2D tex0;
out vec2 vQ; out vec3 vC;
void main(){ vec4 a=texelFetch(tex0,ivec2(gl_InstanceID&511,gl_InstanceID>>9),0); vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vec3 p=a.xyz-uEye.xyz; float d=max(length(p),1e-6), m=floor(a.w)*.125-12.+5.*log(d)/2.302585-5.;
  // Against the Sun, which is white here as in star.js; paler than on paper, the eye sees little of it.
  float x=fract(a.w)*2.99573-1.05987; vec3 tint=min(vec3(exp(-.95*x),exp(-.75*abs(x)),exp(1.9*x)),1.);
  // The eye answers to the logarithm of light; a bright star is wider, not only brighter. One's own star is drawn by the scene.
  float light=1.5*exp(-.56*m)*uMore.w*smoothstep(.01,.04,d), size=1.+.34*max(3.-m,0.);
  vec3 own=vec3(uRight.w,uUp.w,uHome.w); if(dot(own,own)>0.)light*=step(.12,distance(a.xyz,own));
  p/=d; vec4 c=uTurn[0]*p.x+uTurn[1]*p.y+uTurn[2]*p.z; if(light<.002)c=vec4(0.,0.,-2.,1.);
  gl_Position=vec4(c.xy+q*2.6*size*uEye.w*vec2(1./uMore.x,1.)*c.w,c.w*.99998,c.w); vQ=q*2.6; vC=tint*min(light,2.4); }
)";
    static constexpr const char* kStarF=R"(
in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o;
void main(){ float r=dot(vQ,vQ); o=vec4(rtsEncodeScene(vC*exp(-r*1.15)*smoothstep(6.8,4.,r)),0.); }
)";
    static constexpr const char* kFarV=GENESIS_SKY_BLOCK R"(
out vec3 vD;
void main(){ vec2 q=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2))*2.-1.; vD=uRight.xyz*q.x+uUp.xyz*q.y+uBack.xyz; gl_Position=vec4(q,.99997,1.); }
)";
    /// tex0: the picture of the Milky Way. d: galactic axes, px: radians in a pixel. crowd: below zero the faint stars melt into their glow, -1 all of them.
    static constexpr const char* kMilkyGlsl=R"(
uniform sampler2D tex0;
uint mixed(uvec2 p,uint s){ uint h=s*0x9E3779B1u; h=(h^p.x)*0x85EBCA77u; h^=h>>15; h=(h^p.y)*0xC2B2AE3Du; h^=h>>13; return h*0x165667B1u^h>>16; }
float value(vec2 p,uint s){ vec2 i=floor(p),f=p-i; f=f*f*(3.-2.*f); uvec2 k=uvec2(ivec2(i)); vec4 h=vec4(mixed(k,s),mixed(k+uvec2(1u,0u),s),mixed(k+uvec2(0u,1u),s),mixed(k+uvec2(1u,1u),s))/4294967295.; return mix(mix(h.x,h.y,f.x),mix(h.z,h.w,f.x),f.y)*2.-1.; }
// The Milky Way by four samples of a smooth kernel: no squares when a pixel of the picture is wider than one of the screen.
vec3 band(vec2 uv,float px){ vec2 n=vec2(textureSize(tex0,0)); float lod=log2(max(px*n.x*.159154943,1e-4)); if(lod>0.) return textureLod(tex0,uv,lod).rgb;
  vec2 p=uv*n-.5, f=fract(p), f2=f*f, f3=f2*f; p-=f; vec2 w0=(1.-f)*(1.-f)*(1.-f)/6., w1=(4.-6.*f2+3.*f3)/6., w3=f3/6., w2=1.-w0-w1-w3, a=w0+w1, b=w2+w3, s=(p-.5+w1/a)/n, t=(p+1.5+w3/b)/n;
  return a.y*(a.x*textureLod(tex0,s,0.).rgb+b.x*textureLod(tex0,vec2(t.x,s.y),0.).rgb)+b.y*(a.x*textureLod(tex0,vec2(s.x,t.y),0.).rgb+b.x*textureLod(tex0,t,0.).rgb); }
vec3 milky(vec3 d,float px,float crowd){ vec2 uv=vec2(.5-atan(d.y,d.x)*.159154943,.5-asin(clamp(d.z,-1.,1.))*.318309886); vec3 m; { m=band(uv,px); m*=m*mix(vec3(1.),m,.2); }
    // Closer than the picture is sharp, its light falls apart into faint stars: drawn, as many as there is light.
    float l=max(m.r,max(m.g,m.b)), g=0.; for(int k=0;k<2;++k){ vec2 n=vec2(2600.,1300.)*(k==0?1.:2.3), q=uv*n; uvec2 i=uvec2(q); uint h=mixed(i,50u+uint(k)); vec2 a=vec2(h&1023u,h>>10&1023u)/1023.*.7+.15, e=(fract(q)-a)/n*vec2(6.2831853*sqrt(max(1.-d.z*d.z,0.)),3.14159265)/px;
      float r=float(h>>20)/4095.; g+=exp(-dot(e,e)*1.6)*step(r,.75*sqrt(l))*(.25+r*r*2.); }
    return m*.065+(m/max(l,.02)*.5+.5)*g*.07*min(1.,.0007/px)*(1.+crowd)+m*.03*-crowd; }
)";
    // Galactic axes at the Sun: x to the centre, y along the rotation, z north. The picture of the Galaxy: 36 kpc, the Sun below the centre.
    static constexpr const char* kFarF=R"(
uniform sampler2D tex1; in vec3 vD; layout(location=0) out vec4 o;
void main(){ vec3 d=normalize(vD), c=vec3(0.); float px=uBack.w;
  if(uMore.z<1.)c+=milky(d,px,0.)*(1.-uMore.z);
  if(uMore.z>0.){ const float H=.55, R=17.5; vec3 e=vec3(-uHome.y,uHome.x-8.15,uHome.z), r=vec3(-d.y,d.x,d.z);
    float z=abs(r.z)<1e-5?1e-5:r.z, a=(-H-e.z)/z, b=(H-e.z)/z, t0=max(min(a,b),0.), t1=max(a,b);
    float A=max(dot(r.xy,r.xy),1e-6), B=dot(e.xy,r.xy), D=B*B-A*(dot(e.xy,e.xy)-R*R); t0=max(t0,(-B-sqrt(max(D,0.)))/A); t1=min(t1,(-B+sqrt(max(D,0.)))/A);
    if(D>0. && t1>t0){ const int N=26; float in_=smoothstep(1.2,.3,abs(e.z)), dust=0.; float s=(t1-t0)/float(N), j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))); vec3 L=vec3(0.);
      for(int i=0;i<N;++i){ float t=t0+s*(float(i)+j); vec3 p=e+r*t; float q=length(p.xy);
        vec3 m=textureLod(tex1,p.xy*vec2(1.,-1.)/36.+.5,max(log2(max(t*px,s*length(r.xy)*.35)*42.7),0.)).rgb; m=m*m;
        dust+=in_*exp(-abs(p.z)/.07)*(.8+2.2*exp(-q/.35))*s; L+=(m*exp(-abs(p.z)/.12)*4.2*s + vec3(1.,.80,.56)*exp(-length(vec3(p.xy,p.z*1.7))*1.9)*1.1*s*smoothstep(3.,1.,q))*exp(-vec3(.8,1.,1.25)*dust*(.6+.8*value(vec2(atan(r.y,r.x)*14.,r.z*30.)+vec2(0.,t*.3),9u))); }      // inside the disc its dust hides what is far, as along the Milky Way of our own sky
      // Where the picture is stretched, clouds of its own go on inside it: each size appears only when it is wider than a pixel
      // and than the way of the ray through the disc: seen from its edge the pattern of a plane would lie in stripes.
      float t=clamp(-e.z/z,t0,t1), w=t*px, k=0., g=1.; vec2 p=e.xy+r.xy*t+64.; w=max(w,.03*length(r.xy)/abs(z)-.03); for(int i=0;i<7;++i){ float f=8.*exp2(float(i)); k+=g*value(p*f,uint(i))*smoothstep(.5,.15,w*f); g*=.75; }
      L*=exp(.26*k)*mix(.09,.42,smoothstep(3.,34.,length(e)));
      // Among the stars the eye gets used to their light: the thin glow of the near ones over and under the disc gives way to the band, and the old stars of the middle are yellow.
      { float l=max(L.r,max(L.g,L.b)); L*=mix(vec3(1.),l/(l+.14-.09*exp(-length(e)/1.6))*mix(vec3(1.),vec3(.95,.72,.46),exp(-length(e)/1.6)),in_); } c+=(1.-exp(-L))*uMore.z; } }
  o=vec4(rtsEncodeScene(c*uMore.y),0.); }
)";
    static constexpr const char* kLineV=GENESIS_SKY_BLOCK R"(
layout(location=0) in vec4 a_at; layout(location=1) in vec4 a_edge; out vec3 vE;
void main(){ vec4 c=uTurn[0]*a_at.x+uTurn[1]*a_at.y+uTurn[2]*a_at.z+uHome; c.xy+=a_edge.xy*uEye.xy*1.6*c.w; gl_Position=c; vE=vec3(a_edge.z*1.6,a_at.w,a_edge.w); }
)";
    static constexpr const char* kLineF=R"(
in vec3 vE; layout(location=0) out vec4 o;
void main(){ if(vE.z>.5){ o=vec4(rtsEncodeScene(vec3(.05,.34,.17)*vE.y*.24),vE.y*.06); return; } float a=vE.y*smoothstep(1.5,.3,abs(vE.x))*.55; o=vec4(rtsEncodeScene(vec3(.42,.55,.85)*a),a*.5); }
)";
#undef GENESIS_SKY_BLOCK
};

} // namespace genesis::world
