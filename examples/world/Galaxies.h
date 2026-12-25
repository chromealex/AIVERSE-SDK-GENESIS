#pragma once
// The other galaxies: 40 thousand at their measured places and in their true sizes, the one around the goal as a body one flies into, and
// beyond the reach of the catalogue a drawn web of them. One for the whole frame, like the sky it stands in:
//
//   galaxies.init(dev, quality);  galaxies.data(dev, bytes, size);  galaxies.picture(dev, w, h, rgba);
//   each frame:  galaxies.look(space, worlds, view, goal, till, scene, h);    // scene: rows, its axes in space; goal: the body the flight goes to
//   inside the main pass, right after Sky::draw() or Holes::draw():  galaxies.draw(dev, camera, w, h, night);
//   galaxies.names(space, view, names, w, h);  galaxies.pick(x, y, w, h, slack);  galaxies.inside()   // for the page
//
// Nothing is drawn from inside the disc of our Galaxy: there the picture of the sky has them. What is measured and what is drawn: docs/galaxies.md.
// Data: tools/world/galaxies.py.
#include "Sky.h"
#include <algorithm>
#include <array>
#include <string>

namespace genesis::world {

struct GalaxyQuality {
    double share=1;             // of the catalogue, the brightest
    int far=9000;               // drawn ones beyond the catalogue, in each of two sizes
    int swarm=14000;             // stars around the eye inside a galaxy, in each of two sizes
    int steps=26;               // along a ray through a disc
    static GalaxyQuality phone() { GalaxyQuality q; q.share=.35; q.far=2500; q.swarm=3000; q.steps=12; return q; }
};

/// How much of the other galaxies is to be seen from a place, m from the Sun: nothing in the disc of our own.
inline double abroad(Vec fromSun) {
    const Vec g=Sky::toGalaxy(fromSun)*(1/course::kKpc); return std::max(course::smooth(.25,1.6,std::fabs(g.z)),course::smooth(22,40,length(g)));
}

class Galaxies {
public:
    static constexpr double kKpc=course::kKpc;
    static constexpr double kNearHole=1e5;          // radii of a black hole: from there on Holes.h draws the light of the middle of its galaxy
    static constexpr int kRow=12;                   // bytes of a galaxy in galaxies.bin
    enum Kind { Disc, Ball, Ragged, Home };         // Home: our own, drawn here only from where Sky has let go of it
    struct Galaxy { Vec at, along, across, axis; double radius=1, light=1, flat=1; int kind=Disc, tile=0; };    // at: kpc from the Sun; along, across: the plane of the disc as the picture lies in it

    bool init(gfx::Device& dev, const GalaxyQuality& quality={}) {
        quality_=quality; const std::string block=kBlock, rays=block+"#define STEPS "+std::to_string(quality.steps)+"\n"+kLight+kHostF;
        const auto shader=[&](const std::string& v, const std::string& f, int textures, const char* name) {
            gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.textureSlots=textures; d.uniformSlots=1; d.label=name;
            const auto h=dev.createShader(d); if(!h.valid()) error_=std::string(name)+": "+std::string(dev.lastError()); return h;
        };
        shaders_[0]=shader(block+kFieldV,block+kLight+kFieldF,2,"Galaxies"); shaders_[1]=shader(block+kHostV,rays,2,"Galaxy around"); shaders_[2]=shader(block+kSwarmV,block+kSwarmF,1,"Galaxy stars");
        for(const auto& s:shaders_) if(!s.valid()) return false;
        gfx::PipelineDesc p; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.depthTest=true;
        const char* names[]{"Galaxies","Galaxy around","Galaxy stars"};
        for(int i=0;i<3;++i) { p.shader=shaders_[i]; p.indexType=i==1 ? gfx::IndexType::None : gfx::IndexType::UInt16; p.label=names[i]; pipes_[i]=dev.createPipeline(p); if(!pipes_[i].valid()) { error_=names[i]; return false; } }
        const std::uint16_t quad[6]{0,1,2,2,1,3}; gfx::BufferDesc b; b.type=gfx::BufferType::Index; b.size=sizeof quad; b.data=quad; b.label="Galaxies"; quad_=dev.createBuffer(b);
        return quad_.valid();
    }
    const std::string& error() const { return error_; }

    /// galaxies.bin: "GXY1", numbers of galaxies, named ones and points of the web; rows of the galaxies; sixteen letters a name; points, three uint16 each.
    bool data(gfx::Device& dev, const std::uint8_t* p, std::size_t size) {
        std::uint32_t n[3]{}; if(size<16 || std::memcmp(p,"GXY1",4)) return false;
        std::memcpy(n,p+4,12); if(size!=16+std::size_t(n[0])*kRow+std::size_t(n[1])*16+std::size_t(n[2])*6 || n[1]>n[0]) return false;
        all_.clear(); all_.reserve(n[0]); const auto* q=p+16; for(std::uint32_t i=0;i<n[0];++i) all_.push_back(read(q+i*kRow,i));
        q+=std::size_t(n[0])*kRow; ids_.clear(); for(std::uint32_t i=0;i<n[1];++i) { const char* s=reinterpret_cast<const char*>(q+i*16); ids_.emplace_back(s,strnlen(s,16)); }
        q+=std::size_t(n[1])*16; shown_=std::max(n[1],std::uint32_t(n[0]*quality_.share)); const std::uint32_t far=std::min(n[2],std::uint32_t(quality_.far));
        // Two texels a galaxy, three after them for the web: kept as floats of kpc.
        const std::uint32_t texels=shown_*2+far*2; std::vector<std::array<float,4>> t(std::size_t(kWide)*((texels+kWide-1)/kWide)); std::uint32_t at=0;
        const auto put=[&](const Galaxy& g, std::uint32_t seed) {
            Vec n=g.axis; const Vec e=canonical(n); const double turn=std::atan2(dot(cross(e,g.along),n),dot(e,g.along));
            t[at++]={float(g.at.x),float(g.at.y),float(g.at.z),float(g.radius)};
            t[at++]={float(std::floor((std::atan2(n.y,n.x)/(2*kPi)+.5)*4095)*4096+std::floor((n.z*.5+.5)*4095)),float(turn),float(g.kind*16+g.tile)+float(g.flat*.98+.01),float(g.light)}; (void)seed;
        };
        for(std::uint32_t i=0;i<shown_;++i) put(all_[i],i);
        web_.clear(); std::uint32_t s=20261223; const auto rnd=[&] { s^=s<<13; s^=s>>17; s^=s<<5; return s/4294967296.; };
        for(std::uint32_t i=0;i<far;++i) {      // the web: place in a box that repeats, the rest by chance
            std::uint16_t v[3]; std::memcpy(v,q+i*6,6); Galaxy g; g.at={v[0]/65536.,v[1]/65536.,v[2]/65536.}; const double z=rnd()*2-1, a=rnd()*2*kPi, k=std::sqrt(1-z*z);
            g.axis={k*std::cos(a),k*std::sin(a),z}; const Vec e=canonical(g.axis), f=cross(g.axis,e); const double b=rnd()*2*kPi; g.along=e*std::cos(b)+f*std::sin(b); g.across=cross(g.axis,g.along);
            g.radius=7*std::exp(1.1*std::pow(rnd(),1.6)); g.light=.1+.9*std::pow(rnd(),3.); g.kind=rnd()<.28 ? Ball : Disc; g.flat=.65+.35*rnd(); g.tile=int(rnd()*kSpirals); put(g,i); web_.push_back(g);
        }
        far_=far; ++made_; if(places_.valid()) dev.destroyTexture(places_);
        gfx::TextureDesc d; d.width=kWide; d.height=int(t.size()/kWide); d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.data=t.data(); d.label="Galaxies"; places_=dev.createTexture(d);
        return places_.valid();
    }
    /// The same file for the history of the Universe (Cosmos.h): the galaxies alone, rows of four floats, megaparsecs from the Sun and light 0..1.
    static std::vector<float> places(const std::uint8_t* p, std::size_t size) {
        std::uint32_t n=0; std::vector<float> o; if(size<16 || std::memcmp(p,"GXY1",4)) return o; std::memcpy(&n,p+4,4); if(size<16+std::size_t(n)*kRow) return o; o.reserve(4*std::size_t(n));
        for(std::uint32_t i=0;i<n;++i) { const auto g=read(p+16+i*kRow,i); for(double v:{g.at.x,g.at.y,g.at.z}) o.push_back(float(v*1e-3)); o.push_back(float(std::min(g.light/1.4,1.))); }
        return o;
    }
    /// Discs of real galaxies laid flat, kTilesX by kTilesY.
    void picture(gfx::Device& dev, int w, int h, const std::uint8_t* rgba) {
        if(discs_.valid()) dev.destroyTexture(discs_); discs_=Bc7::picture(dev,w,h,rgba,"Discs of galaxies"); tile_=float(w)/kTilesX;
    }
    /// The disc of one galaxy from a photograph of its own, laid flat as those of the common picture; no bytes: given back. Drawn while the galaxy is the one around.
    void own(gfx::Device& dev, int row, int w, int h, const std::uint8_t* rgba) {
        if(own_.valid()) dev.destroyTexture(own_); own_={}; ownRow_=-1; if(rgba) { own_=Bc7::picture(dev,w,h,rgba,"Disc of a galaxy"); ownRow_=row; ownSize_=float(w); }
    }
    /// The galaxy the flight goes to, else the one the camera is at; -1: none.
    int wanted() const { return strength_<=0 ? -1 : to_.galaxy>=0 ? to_.galaxy : host_; }
    bool ready() const { return places_.valid() && discs_.valid(); }
    std::size_t count() const { return all_.size(); }
    const Galaxy& at(std::size_t i) const { return all_[i]; }
    /// Named ones stand first in the file, in this order.
    const std::vector<std::string>& ids() const { return ids_; }

    /// The whole galaxy as a place one flies to; its black hole, where it has one, keeps the plain name.
    static bool own(const Body& b) { return b.look==Body::Place && b.id.compare(0,7,"galaxy-")==0; }
    /// The galaxy a body is in: the one named like it, else the one whose stars are around its place; -1: ours, or none that is known.
    /// middle: the body stands in the middle of it, whatever the last digit of the catalogue says.
    int home(const Space& space, const Worlds& worlds, int body, bool* middle=nullptr) const {
        if(middle) *middle=false; if(!ready() || body<0) return -1; const int root=space.root(body); const auto& b=space.bodies[std::size_t(root)]; const std::string id=own(b) ? b.id.substr(7) : b.id;
        for(std::size_t i=0;i<ids_.size();++i) if(ids_[i]==id) { if(middle) *middle=true; return int(i); }
        const Vec at=worlds.place(root)*(1/kKpc); if(abroad(at*kKpc)<=0) return -1; if(middle) *middle=own(b); return nearest(at,1.3);
    }
    /// The galaxy around a place, kpc from the Sun, or -1; within: its radii.
    int nearest(Vec at, double within) const {
        double best=within*within; int out=-1; for(std::size_t i=0;i<all_.size();++i) { const auto& g=all_[i]; const double x=at.x-g.at.x, y=at.y-g.at.y, z=at.z-g.at.z, d=(x*x+y*y+z*z)/(g.radius*g.radius); if(d<best && g.kind!=Home) { best=d; out=int(i); } }
        return out;
    }

    /// till(body): m from it, from there on something else draws what is around.
    template<class Till> void look(const Space& space, const Worlds& worlds, const View& view, int goal, const Till& till, const Vec scene[3], int height) {
        using namespace course;
        for(int i=0;i<3;++i) scene_[i]=scene[i];
        px_=2*Course::kLens/std::max(height,1);
        seen_=view; eye_=(worlds.place(view.body)+view.eye)*(1/kKpc); strength_=ready() ? abroad(eye_*kKpc) : 0; host_=-1; if(strength_<=0) return;
        // One is drawn as a body: the galaxy the flight goes to, the one it comes from, or any that the eye has got into by itself.
        double best=1e30, left=1; const auto offer=[&](const Host& h) {
            if(h.galaxy<0) return; const auto& g=all_[std::size_t(h.galaxy)]; Vec e=eye_-g.at; double keep=1;
            if(h.body>=0 && std::size_t(h.body)<space.bodies.size()) {      // counted from the body itself: near it the way from the Sun has no metres left
                e=view.from(worlds,h.body)*(1/kKpc); const double m=length(e)*kKpc, t=till(h.body); if(t>0) keep=smooth(std::log(1.),std::log(12.),std::log(std::max(m/t,1.))); if(!h.middle) e=e+worlds.place(h.body)*(1/kKpc)-g.at;
            }
            const double d=length(e)/g.radius; if(d<best) { best=d; host_=h.galaxy; from_=e; left=keep; }
        };
        // Craft have numbers past the list of bodies: they are in our own galaxy.
        const auto of=[&](int body) { Host h; if(body>=0 && std::size_t(body)<space.bodies.size()) { h.body=space.root(body); h.galaxy=home(space,worlds,body,&h.middle); } return h; };
        if(goal!=goal_) { goal_=goal; to_=of(goal); } if(view.body!=here_) { here_=view.body; at_=of(here_); }
        offer(to_); offer(at_); if(best>2.5) { const int i=nearest(eye_,2.5); if(i>=0 && i!=to_.galaxy && i!=at_.galaxy) { Host h; h.galaxy=i; offer(h); } }
        inside_=best<1.05 ? host_ : -1;
        if(host_>=0 && height/(best*2*Course::kLens)<14) host_=-1;       // so small: one of the field
        else strength_*=left;
    }
    /// The brightest of them as points for the bent sky around a black hole, four floats each as Sky has its stars: a unit way in the axes of space, light and colour.
    /// As bright as draw() makes them. Beside a hole every one of them is so far that its own size does not matter.
    std::vector<float> points(std::size_t most) const {
        using namespace course; struct One { float light; Vec way; bool old; }; std::vector<One> all; const double dot_=1.5*Dot::size(int(2*Course::kLens/px_))*px_;
        const auto add=[&](const Galaxy& g, Vec p, double size, double show, bool web) {
            const double d=std::max(length(p),1e-6), wide=g.radius*size/d, dim=wide<dot_ ? std::pow(wide/dot_,web ? .5 : .62) : 1;
            show*=smooth(1.1,2.2,d/(g.radius*size))*g.light*std::max(dim,web ? .13 : .012); if(show>=.0015) all.push_back({float(show),p*(1/d),g.kind==Ball});
        };
        for(std::uint32_t i=0;i<shown_;++i) if(int(i)!=host_) add(all_[i],all_[i].at-eye_,1,all_[i].kind==Home ? smooth(4e4,4.4e4,length(all_[i].at-eye_)) : 1,false);
        for(int i=0;i<2;++i) {
            const double box=i ? 4.8e6 : 3.5e5, part=i ? smooth(std::log(1.5e5),std::log(8e5),std::log(std::max(length(eye_),1.))) : 1; if(part<=.003) continue;
            const auto near_=[&](double a, double e) { const double x=a-e/box+.5; return x-std::floor(x)-.5; };
            for(const auto& g:web_) { Vec p{near_(g.at.x,eye_.x),near_(g.at.y,eye_.y),near_(g.at.z,eye_.z)}; const double e=std::max({std::fabs(p.x),std::fabs(p.y),std::fabs(p.z)}); p=p*box; add(g,p,i ? 6 : 1,part*(i ? 3.2 : 2.6)*smooth(.5,.42,e)*smooth(1.1e5,2.6e5,length(eye_+p)),true); }
        }
        if(all.size()>most) { std::nth_element(all.begin(),all.begin()+std::ptrdiff_t(most),all.end(),[](const One& a, const One& b) { return a.light>b.light; }); all.resize(most); }
        std::vector<float> o; o.reserve(all.size()*4); for(const auto& a:all) { const double m=-std::log(.7*a.light/1.5)/.56; o.insert(o.end(),{float(a.way.x),float(a.way.y),float(a.way.z),float(std::floor((m+17)*8)+(a.old ? .237 : .29))}); }
        return o;
    }
    /// Another number for every list that data() has read.
    int made() const { return ready() ? made_ : 0; }
    Vec eye() const { return eye_; }       // kpc from the Sun
    /// 0..1: something is drawn.
    double strength() const { return strength_; }
    /// The galaxy the camera is at, index in the file; -1: none.
    int host() const { return host_; }
    /// The galaxy the camera is in; -1: none.
    int inside() const { return strength_>0 ? inside_ : -1; }
    /// The galaxy drawn at a point of the picture, x and y in shares of the page from its corner; -1: none. slack: pixels around a small one.
    int pick(double x, double y, int width, int height, double slack) const {
        using namespace course; const View& view=seen_; if(!ready() || strength_<=.05) return -1; const double th=Course::kLens, asp=double(width)/std::max(height,1), scale=height/(2*th), large=std::max(1.,height/1080.); int out=-1; double best=slack*large;
        for(std::uint32_t i=0;i<shown_;++i) {
            const auto& g=all_[i]; const Vec v=g.at-eye_; const double z=-dot(v,view.axes.z); if(z<=0 || int(i)==inside_ || g.kind==Home) continue;
            const double X=(dot(v,view.axes.x)/(z*th*asp)+view.lens[0])*.5+.5, Y=.5-(dot(v,view.axes.y)/(z*th)+view.lens[1])*.5; if(X<0 || Y<0 || X>1 || Y>1) continue;
            // As large as the picture draws it (kFieldV). One that is hardly to be seen gives way to a brighter one.
            const double one=g.radius/length(v)*scale/large, r=std::max(one,std::min(6*one,9+.4*one))*large, off=std::hypot((X-x)*width,(Y-y)*height)-r*.8, faint=one<.12 ? 1e9 : 0; if(off+faint<best) { best=off; out=int(i); }
        }
        return out;
    }

    /// A body has been carried to another place: which galaxy it is in is asked again.
    void moved() { goal_=here_=-9; }
    void draw(gfx::Device& dev, const aiverse::render::Camera& camera, int width, int height, double night=1) {
        using namespace course; const double k=strength_*night; if(k<=.003 || !ready()) return;
        const float asp=float(width)/float(std::max(height,1)), th=std::tan(camera.fovY*.5f); const mat4 clip=camera.proj(asp,dev.info().clipDepthZeroToOne)*camera.view(), v=camera.view();
        Uniforms u{}; const Vec axis[3]{{1,0,0},{0,1,0},{0,0,1}};
        for(int i=0;i<3;++i) store(u.turn[i],clip*float4{float(dot(scene_[0],axis[i])),float(dot(scene_[1],axis[i])),float(dot(scene_[2],axis[i])),0});
        const double px=2*th/height; store(u.eye,eye_,float(px)); u.more[0]=float(k); u.more[1]=float(host_); u.more[2]=float(Dot::size(height)); u.more[3]=tile_;
        dev.setPipeline(pipes_[0]); dev.setTexture(0,places_); dev.setTexture(1,discs_); dev.setIndexBuffer(quad_);
        dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(6,0,0,shown_);
        // Farther than the catalogue goes, and around whoever has gone farther still.
        for(int i=0;i<2;++i) {
            const double box=i ? 4.8e6 : 3.5e5, part=i ? smooth(std::log(1.5e5),std::log(8e5),std::log(std::max(length(eye_),1.))) : 1; if(part<=.003 || !far_) continue;
            const auto wrap=[&](double x) { x/=box; return float((x-std::floor(x))*box); }; u.eye[0]=wrap(eye_.x); u.eye[1]=wrap(eye_.y); u.eye[2]=wrap(eye_.z);
            store(u.box,eye_,float(box)); u.more[0]=float(k*part); u.first[0]=float(shown_); u.first[1]=i ? 6.f : 1.f; dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(6,0,0,far_);
        }
        if(host_<0) return;
        const auto& g=all_[std::size_t(host_)]; const Vec e=Vec{dot(from_,g.along),dot(from_,g.across),dot(from_,g.axis)}*(1/g.radius); const double out=length(e);
        const auto row=[&](int i) { const Vec s=scene_[0]*double(v.m[i])+scene_[1]*double(v.m[i+4])+scene_[2]*double(v.m[i+8]); return Vec{dot(s,g.along),dot(s,g.across),dot(s,g.axis)}; };
        const Vec r=row(0), t=row(1), b=row(2), mid=b*-1-r*((camera.lensShift.x+camera.jitter.x)*th*asp)-t*((camera.lensShift.y+camera.jitter.y)*th);
        store(u.right,r*(th*asp),float(g.kind)); store(u.up,t*th,float(g.tile)); store(u.back,mid,float(px)); store(u.home,e,float(g.flat)); u.more[0]=float(k);
        const std::string& id=std::size_t(host_)<ids_.size() ? ids_[std::size_t(host_)] : none_; u.first[2]=id=="cen-a" ? 1.f : id=="m82" ? 2.f : id=="m104" ? 3.f : 0.f; u.first[3]=id=="m87" ? float(kJet/g.radius) : 0.f; if(id=="m87") store(u.box,jet(g),0);
        const bool mine=host_==ownRow_ && own_.valid(); u.box[3]=mine ? 1.f : 0.f; if(mine) u.more[3]=ownSize_;
        dev.setPipeline(pipes_[1]); dev.setTexture(0,places_); dev.setTexture(1,mine ? own_ : discs_); dev.setUniforms(0,&u,sizeof u); dev.draw(3);
        // Stars pass by on the way in: each size of the swarm lives while its box is about as large as the way to the middle.
        const double in=smooth(1.1,.35,out)*k; if(in<=.003 || !quality_.swarm) return;
        const double level=std::log2(std::max(length(from_),1e-9))/2; for(int i=0;i<2;++i) {
            const double n=std::floor(level)+i, part=1-std::fabs(level-n); const double box=std::exp2(n*2)*.5; const auto wrap=[&](double x) { x/=box; return float(x-std::floor(x)); };
            u.box[0]=wrap(from_.x); u.box[1]=wrap(from_.y); u.box[2]=wrap(from_.z); u.box[3]=float(std::fmod(std::fabs(n),64.)); u.more[0]=float(in*part); dev.setPipeline(pipes_[2]); dev.setTexture(0,places_); dev.setUniforms(0,&u,sizeof u); dev.setIndexBuffer(quad_); dev.drawIndexed(6,0,0,std::uint32_t(quality_.swarm));
        }
    }

    /// Names of the known ones: those that are not too far for the picture, the larger first. body: -2 and below, the number in ids().
    /// At a galaxy itself its neighbours have names too: a press leads on. So they have when the camera has only drawn back, out of our Galaxy and farther.
    void names(const Space& space, const View& view, std::vector<Name>& out, int width, int height) const {
        using namespace course; const bool here=view.body>=0 && std::size_t(view.body)<space.bodies.size() && own(space.bodies[std::size_t(view.body)]); const double drawn=length(view.eye)/kKpc, back=smooth(5,20,drawn)*(1-view.between), part=strength_*std::max({view.between*smooth(.3,.8,view.galaxy),here ? 1-view.between : 0.,back}); if(part<=.02) return;
        const double th=Course::kLens, asp=double(width)/std::max(height,1), wide=std::max({view.focus/kKpc,here || back>0 ? 1500. : 0.,back*drawn});
        for(std::size_t i=0;i<ids_.size();++i) {
            const auto& g=all_[i]; if(g.kind==Home) continue; const auto named=[&](const Body& b) { return b.id==ids_[i] || own(b) && b.id.compare(7,std::string::npos,ids_[i])==0; }; if(std::any_of(space.bodies.begin(),space.bodies.end(),named)) continue;        // the body there has a name of its own
            const Vec v=g.at-eye_; const double z=-dot(v,view.axes.z), d=length(v); if(z<=0) continue;
            const double x=dot(v,view.axes.x)/(z*th*asp)+view.lens[0], y=dot(v,view.axes.y)/(z*th)+view.lens[1]; if(std::fabs(x)>1 || std::fabs(y)>1) continue;
            const double px=g.radius/d*height/(2*th), seen=smooth(back>0 ? .3 : 1.2,back>0 ? .7 : 2.6,px)*(1-smooth(height*.3,height*.6,px))*smooth(2.5,1.6,d/wide); if(seen<=.02) continue;
            out.push_back({-2-int(i),float(x*.5+.5),float(.5-y*.5),float(px),float(part*seen*.8),3});
        }
    }

    void shutdown(gfx::Device& dev) {
        for(auto& p:pipes_) if(p.valid()) dev.destroyPipeline(p);
        for(auto& s:shaders_) if(s.valid()) dev.destroyShader(s);
        for(const auto& t:{places_,discs_,own_}) if(t.valid()) dev.destroyTexture(t);
        if(quad_.valid()) dev.destroyBuffer(quad_);
        *this=Galaxies{};
    }

    static constexpr int kTilesX=4, kTilesY=4, kSpirals=14;     // the last two pictures are of ragged galaxies

private:
    static constexpr int kWide=1024;
    static constexpr double kPi=planet::kPi, kJet=1.5;          // kpc: the jet of M87 as it is seen in visible light
    struct Host { int body=-1, galaxy=-1; bool middle=false; };
    struct Uniforms { float turn[3][4], eye[4], more[4], box[4], first[4], right[4], up[4], back[4], home[4]; };
    GalaxyQuality quality_; std::vector<Galaxy> all_, web_; int made_=0; double px_=1e-3; std::vector<std::string> ids_; Host to_, at_; View seen_; std::string none_;
    std::uint32_t shown_=0, far_=0; int host_=-1, inside_=-1, goal_=-9, here_=-9; double strength_=0; float tile_=512;
    Vec scene_[3]{{1,0,0},{0,1,0},{0,0,1}}, eye_, from_;
    gfx::ShaderHandle shaders_[3]; gfx::PipelineHandle pipes_[3]; gfx::BufferHandle quad_; gfx::TextureHandle places_, discs_, own_; int ownRow_=-1; float ownSize_=1; std::string error_;

    static void store(float* f, float4 v) { f[0]=v.x; f[1]=v.y; f[2]=v.z; f[3]=v.w; }
    static void store(float* f, Vec v, float w) { f[0]=float(v.x); f[1]=float(v.y); f[2]=float(v.z); f[3]=w; }
    static Vec canonical(Vec n) { return course::unit(cross(n,std::fabs(n.z)<.9 ? Vec{0,0,1} : Vec{1,0,0})); }
    /// int16 direction of 3, uint16 distance, uint8 of radius, of light, of the kind and picture, of the tilt with its side; the place angle hides in the low bits of the kind row.
    static Galaxy read(const std::uint8_t* b, std::uint32_t) {
        std::int16_t v[3]; std::uint16_t far; std::memcpy(v,b,6); std::memcpy(&far,b+6,2); Galaxy g; const Vec d=course::unit(Vec{double(v[0]),double(v[1]),double(v[2])});
        g.at=d*(std::exp2(far/1950.)*.5e-3); g.radius=.05*std::exp2(b[8]/24.); g.kind=b[9]>>6; g.tile=b[9]&15; constexpr double kShine[4]{.22,.5,.85,1.4}; g.light=kShine[(b[9]>>4)&3];
        const double q=(b[10]&127)/127., side=b[10]&128 ? -1 : 1, a=b[11]*kPi/256; g.flat=std::max(q,.3);
        // On the sky: north, east and the way of the longer axis from the first to the second.
        const Vec east=course::unit(Vec{-d.y,d.x,0}), north=cross(d,east), one=north*std::cos(a)+east*std::sin(a), two=east*std::cos(a)-north*std::sin(a);
        const double thin=g.kind==Ragged ? .35 : .13, c=g.kind==Ball ? 0 : std::sqrt(std::clamp((q*q-thin*thin)/(1-thin*thin),0.,1.)), s=std::sqrt(1-c*c)*side;
        g.along=one; g.across=two*c+d*s; g.axis=cross(g.along,g.across); return g;
    }
    static Vec jet(const Galaxy& g) {       // 288 degrees on the sky, 17 degrees from the line to us
        const Vec d=course::unit(g.at), east=course::unit(Vec{-d.y,d.x,0}), north=cross(d,east); const double a=288*kPi/180, t=17*kPi/180;
        const Vec j=(north*std::cos(a)+east*std::sin(a))*std::sin(t)-d*std::cos(t); return {dot(j,g.along),dot(j,g.across),dot(j,g.axis)};
    }

    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uTurn[3],uEye,uMore,uBox,uFirst,uRight,uUp,uBack,uHome; };\n";
    // tex0: two texels a galaxy: place and radius, kpc; axis, turn of the picture, kind*16+picture and flatness, light.
    static constexpr const char* kFieldV=R"(
uniform highp sampler2D tex0;
out vec3 vP; flat out vec3 vF; flat out vec3 vE1; flat out vec3 vE2; flat out vec4 vK;
void main(){ bool web=uBox.w>0.; int i=gl_InstanceID+(web?int(uFirst.x):0), k=i*2; vec4 a=texelFetch(tex0,ivec2(k&1023,k>>10),0), b=texelFetch(tex0,ivec2((k+1)&1023,k>>10),0);
  vec3 p; float show=uMore.x, R=a.w;
  if(web){ p=fract(a.xyz-uEye.xyz/uBox.w+.5)-.5; float e=max(abs(p.x),max(abs(p.y),abs(p.z))); p*=uBox.w; show*=smoothstep(.5,.42,e)*smoothstep(1.1e5,2.6e5,length(uBox.xyz+p)); R*=uFirst.y; }
  else { p=a.xyz-uEye.xyz; if(float(i)==uMore.y)show=0.; if(b.z>=48.)show*=smoothstep(4e4,4.4e4,length(p)); }
  float d=max(length(p),1e-6); vec3 f=p/d; show*=smoothstep(1.1,2.2,d/R);
  float hx=floor(b.x/4096.), hz=b.x-hx*4096.; hz=hz/4095.*2.-1.; hx=(hx/4095.-.5)*6.2831853; vec3 n=vec3(sqrt(max(1.-hz*hz,0.))*vec2(cos(hx),sin(hx)),hz), e1=normalize(cross(n,abs(n.z)<.9?vec3(0.,0.,1.):vec3(1.,0.,0.))), e2=cross(n,e1); float c=cos(b.y), s=sin(b.y);
  vE1=e1*c+e2*s; vE2=cross(n,vE1); vF=f;
  // Smaller than a dot it stays a dot: an eye that has got used to the dark sees more than its due.
  float half_=R/(d*uEye.w), one=half_/uMore.z, big=max(one,min(6.*one,9.+.4*one))/one; half_*=big; R*=big; float least=1.5*uMore.z, S=max(half_*1.18,least), dim=(half_<least?pow(half_/least,web?.5:.62):1.)*mix(1.,.72,smoothstep(1.,4.,big));
  show*=b.w*max(dim,web?.13:.012)*(web?uFirst.y>1.?3.2:2.6:1.);
  vec3 r=normalize(cross(f,abs(f.z)<.95?vec3(0.,0.,1.):vec3(1.,0.,0.))), u=cross(r,f); vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vec3 o=(r*q.x+u*q.y)*(S*uEye.w*d);
  vP=o/R; vec3 w=p+o; vec4 clip=uTurn[0]*w.x+uTurn[1]*w.y+uTurn[2]*w.z; if(show<.0015)clip=vec4(0.,0.,-2.,1.); gl_Position=vec4(clip.xy,clip.w*.99996,clip.w);
  float kind=floor(b.z); vK=vec4(kind,fract(b.z),show,half_); }
)";
    static constexpr const char* kLight=R"(
uniform sampler2D tex1;
// A picture of a disc: q in radii, lod so that no light comes over from the next one.
vec3 disc(vec2 q,float tile,float lod){ vec2 t=clamp(q/2.36+.5,.012,.988); vec3 c=textureLod(tex1,(vec2(mod(tile,4.),floor(tile/4.))+t)*.25,min(lod,5.5)).rgb; return c*max(c.r,max(c.g,c.b))*smoothstep(1.17,1.02,length(q)); }
const vec3 OLD=vec3(1.,.77,.52);
// Light too bright for the picture keeps its colour, only the brightest turns pale.
vec3 seen(vec3 c){ float l=max(max(c.r,c.g),max(c.b,1e-5)), k=1.-exp(-l); return mix(c/l,vec3(1.),.45*k*k*k)*k; }
)";
    static constexpr const char* kFieldF=R"(
in vec3 vP; flat in vec3 vF; flat in vec3 vE1; flat in vec3 vE2; flat in vec4 vK; layout(location=0) out vec4 o;
void main(){ vec3 n=cross(vE1,vE2); float kind=floor(vK.x/16.), tile=vK.x-kind*16., h=vK.w; vec3 c;
  if(h<2.2){ float s=abs(dot(vF,n)); vec3 a=normalize(cross(vF,n)+1e-5), b=cross(a,vF); float x=dot(vP,a)*h, y=dot(vP,b)*h, w=kind==1.?.8:mix(.42,1.,s); x/=uMore.z; y/=uMore.z*w; float r=length(vec2(x,y)); vec3 t=kind==1.?OLD:mix(OLD,vec3(.72,.84,1.),kind==2.?.9:.25+.05*tile); o=vec4(rtsEncodeScene(t*.7*exp(-r*r*1.5)*vK.z),0.); return; }
  float x=dot(vP,vE1), y=length(vP-vE1*x)/max(vK.y,.3), re=length(vec2(x,y));
  if(kind==1.) c=OLD*(.0135/(re*re+.0065)-.0095)*smoothstep(1.16,.7,re);
  else { float s=dot(vF,n), z0=dot(vP,n), t=-z0*s/(s*s+.0036); vec3 X=vP+vF*t; vec2 q=vec2(dot(X,vE1),dot(X,vE2)); float z=dot(X,n), lean=1./sqrt(s*s+.02);
    float lod=log2(uMore.w/(2.36*h)*mix(1.,1.6,1.-abs(s))); vec3 m=disc(q,kind==3.?0.:tile,max(lod,0.)); c=m*min(lean,1.7)*(kind==2.?.55:1.)*exp(-abs(z)/.035);
    float b=dot(vP,vP); if(kind!=2.)c+=OLD*(.0011/(b+.0022)-.0012)*smoothstep(.95,.4,sqrt(b));
    c*=1.-.72*exp(-z0*z0/.00022)*smoothstep(.35,.08,abs(s))*smoothstep(.9,.5,length(q)); }
  c=max(c,0.); o=vec4(rtsEncodeScene(seen(c*1.5)*vK.z*.8),0.); }
)";
    static constexpr const char* kHostV="out vec3 vD; void main(){ vec2 q=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2))*2.-1.; vD=uRight.xyz*q.x+uUp.xyz*q.y+uBack.xyz; gl_Position=vec4(q,.99996,1.); }\n";
    // Inside and around one galaxy; lengths in its radii, its own axes: the picture lies in x and y.
    static constexpr const char* kHostF=R"(
in vec3 vD; layout(location=0) out vec4 o;
uint mixed(uvec2 p,uint s){ uint h=s*0x9E3779B1u; h=(h^p.x)*0x85EBCA77u; h^=h>>15; h=(h^p.y)*0xC2B2AE3Du; h^=h>>13; return h*0x165667B1u^h>>16; }
float value(vec2 p,uint s){ vec2 i=floor(p),f=p-i; f=f*f*(3.-2.*f); uvec2 k=uvec2(ivec2(i)); vec4 h=vec4(mixed(k,s),mixed(k+uvec2(1u,0u),s),mixed(k+uvec2(0u,1u),s),mixed(k+uvec2(1u,1u),s))/4294967295.; return mix(mix(h.x,h.y,f.x),mix(h.z,h.w,f.x),f.y)*2.-1.; }
float cloudy(vec2 p,float w,float first){ float k=0.,g=1.; for(int i=0;i<7;++i){ float f=first*exp2(float(i)); k+=g*value(p*f+64.,uint(i))*smoothstep(.5,.15,w*f); g*=.72; } return k; }
// Light of a ball of old stars, (r*r+c*c)^-1.5 a volume, gathered between two points of a ray: exact, so nothing swims on the way in.
float gathered(float t,float K){ return t/(K*sqrt(t*t+K)); }
// The disc around: a photograph of its own fills the whole picture.
vec3 laid(vec2 q,float tile,float lod){ if(uBox.w<.5)return disc(q,tile,lod); vec3 c=textureLod(tex1,clamp(q/2.36+.5,.004,.996),lod).rgb; return c*max(c.r,max(c.g,c.b))*1.6*smoothstep(1.17,1.02,length(q)); }
void main(){ vec3 d=normalize(vD), e=uHome.xyz; bool wind=uFirst.z>1.5 && uFirst.z<2.5, hat=uFirst.z>2.5; float kind=uRight.w, tile=uUp.w, px=uBack.w, away=length(e); vec3 c=vec3(0.);
  float flat_=kind==1.?max(uHome.w,.4):hat?.72:.62; vec3 S=kind==1.?vec3(1.,1./flat_,1./flat_):vec3(1.,1.,1./flat_), E=e*S, D=d*S; float dl=length(D); D/=dl;
  float core=kind==1.?.003:.004, m=-dot(E,D), K=max(dot(E,E)-m*m,0.)+core*core, reach=1.25, q=reach*reach-(K-core*core);
  // An eye close to the middle narrows: the light there is thousands of times that of the edge.
  float near=dot(E,E)+core*core, eye=1./(1.+(kind==1.?.9:.35)/near);
  float ga=0., gall=0.;
  if(q>0.){ float w=sqrt(q), a=max(-w,-m), b=w; if(b>a){ float all=gathered(b,K)-gathered(a,K); ga=gathered(a,K); gall=all;
      if(uFirst.z>.5 && uFirst.z<1.5){ // Centaurus A: a warped disc of dust across the middle
        vec3 n=normalize(vec3(.95,.10,.28)); float s=dot(d,n), z=dot(e,n), t=max((-z*s-dot(e,d)*.02)/(s*s+.02),0.); vec3 u=normalize(cross(n,vec3(0.,1.,0.))), v=cross(n,u), p=e+d*t; vec2 h=vec2(dot(p,u),dot(p,v)); float r=length(h), warp=.03*sin(atan(h.y,h.x)*2.+r*14.)*smoothstep(.02,.25,r); z=(dot(p,n)-warp)/(.012+.05*r);
        float k=cloudy(h*1.6+z*.13,t*px*1.6/max(abs(s),.2),7.), thick=smoothstep(.36,.2,r+.04*k)*smoothstep(.0,.02,r)*exp(-z*z)*max(1.2+.8*k,0.)/max(abs(s),.4), at=clamp(t*dl-m,a,b), front=gathered(at,K)-gathered(a,K); vec3 T=exp(-thick*vec3(1.3,1.8,2.5)); float edge=smoothstep(0.,1.2,q);
        c+=(OLD*(front+(all-front)*T)*(kind==1.?.0066:.0012)+vec3(.55,.68,1.)*pow(max(k,0.),3.)*.12*exp(-z*z)*smoothstep(.34,.2,r)*step(1e-4,t))*edge; all=0.; }
      c+=OLD*all*(kind==1.?.0066:hat?.0052:uBox.w>.5?.0005:.0012)*smoothstep(0.,1.2,q); } }
  if(kind!=1.){ const float H=.034, R=1.17; float z=abs(d.z)<1e-5?1e-5:d.z, a=(-H-e.z)/z, b=(H-e.z)/z, t0=max(min(a,b),0.), t1=max(a,b), A=max(dot(d.xy,d.xy),1e-6), B=dot(e.xy,d.xy), Q=B*B-A*(dot(e.xy,e.xy)-R*R); t0=max(t0,(-B-sqrt(max(Q,0.)))/A); t1=min(t1,(-B+sqrt(max(Q,0.)))/A);
    if(Q>0. && t1>t0){ float s=(t1-t0)/float(STEPS), j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))); vec3 L=vec3(0.), T=vec3(1.), V=vec3(1.); float per=uMore.w/2.36;
      for(int i=0;i<STEPS;++i){ float t=t0+s*(float(i)+j); vec3 p=e+d*t; vec3 l=laid(p.xy,kind==3.?0.:tile,max(log2(max(t*px,s*length(d.xy)*.35)*per),0.)); float dust=1., far=length(p.xy);
        if(hat){ float ring=exp(-pow((far-.80)/.075,2.))*(.75+.5*value(p.xy*9.+64.,3u)); l=OLD*(.30*exp(-2.2*far)+.05*ring)*smoothstep(1.12,.9,far); dust=5.*ring; } if(wind){ l=mix(vec3(max(l.r,max(l.g,l.b))),l,.5)*vec3(1.25,1.05,.88)*2.6; dust=1.+2.2*smoothstep(.45,.05,far); } float lum=max(l.r,max(l.g,l.b)), up=abs(p.z);
        L+=T*l*exp(-up/.009)*17.*s; vec3 veil=vec3(.75,1.,1.35)*s*exp(-up/.004)*55.*(hat?dust:dust*smoothstep(.0,.03,lum))*smoothstep(1.05,.75,length(p.xy))*step(.02,far); T*=exp(-veil); if(gall>0.)V*=exp(-veil*clamp(1.-(gathered(t*dl-m,K)-ga)/gall,0.,1.)); }     // dust takes of the ball only what shines behind it
      float t=clamp(-e.z/z,t0,t1), w=max(t*px,.03*length(d.xy)/abs(z)-.03), k=cloudy(e.xy+d.xy*t,w,26.); c=c*mix(vec3(1.),V,hat?.97:.6)+L*exp(.42*k)*clamp(2.*abs(d.z),.16,1.)*(kind==2.?.55:1.); } }
  if(wind){ // M82: gas blown out of the middle both ways, red in the light of hydrogen; threads run along the flow
    const float Z=.75; float z=abs(d.z)<1e-4?1e-4:d.z, a=(-Z-e.z)/z, b=(Z-e.z)/z, A=max(dot(d.xy,d.xy),1e-6), B=dot(e.xy,d.xy), Q=B*B-A*(dot(e.xy,e.xy)-.2), t0=max(max(min(a,b),0.),(-B-sqrt(max(Q,0.)))/A), t1=min(max(a,b),(-B+sqrt(max(Q,0.)))/A);
    if(Q>0. && t1>t0){ float s=(t1-t0)/float(STEPS), j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))), sum=0.;
      for(int i=0;i<STEPS;++i){ float t=t0+s*(float(i)+j); vec3 p=e+d*t; float h=abs(p.z), wide=.075+.30*h, w=length(p.xy)/wide; if(w>1.25)continue; vec2 q=p.xy/wide+(p.z>0.?7.:23.); float k=1.-abs(value(q*3.2+h*1.5+32.,1u)), m=1.-abs(value(q*7.+h*4.+32.,2u)); sum+=s*exp(-h/.17)*smoothstep(1.25,.7,w)*(.25+.75*smoothstep(.25,.85,w))*(pow(k,5.)*1.3+pow(m,7.)*.9)/(wide*7.); }
      c+=vec3(1.,.20,.17)*sum*1.9; } }
  if(uFirst.w>0.){ // the jet of M87, blue light of fast electrons in knots
    vec3 J=uBox.xyz; float L=uFirst.w, dj=dot(d,J), ej=dot(e,J), ed=dot(e,d), g=max(1.-dj*dj,1e-5), t=max((dj*ej-ed)/g,0.), s=clamp(ej+dj*t,0.,L); t=max(dot(J*s-e,d),0.); vec3 p=e+d*t-J*s; float w=.0007+.045*s*.35, x=s/L, r2=dot(p,p); c+=vec3(.42,.66,1.)*exp(-r2/(w*w))*(.35+.65*pow(.5+.5*sin(x*37.+sin(x*11.)*2.),3.))*smoothstep(0.,.06,x)*smoothstep(1.,.75,x)*2.2; }
  c*=eye*mix(1.35,1.,smoothstep(.2,2.,away)); c=seen(max(c,0.)*1.5)*uMore.x*.8; o=vec4(rtsEncodeScene(c),min(max(c.r,max(c.g,c.b))*1.2,.96)); }      // what is behind the light does not shine through it
)";
    // Stars around the eye in a box that repeats, all of them drawn; they thin out away from the middle as the light does.
    static constexpr const char* kSwarmV=R"(
uniform highp sampler2D tex0;
out vec2 vQ; out vec3 vC;
uint mixed(uint x){ x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^x>>16; }
float part(uint x){ return float(x>>8)/16777216.; }
void main(){ uint h=mixed(uint(gl_InstanceID)*7u+uint(uBox.w)*65537u+1u); vec3 a; a.x=part(h); h=mixed(h+1u); a.y=part(h); h=mixed(h+1u); a.z=part(h); h=mixed(h+1u); float l=part(h), t=part(mixed(h+1u));
  vec3 p=fract(a-uBox.xyz+.5)-.5; float d=length(p); vec4 c=uTurn[0]*p.x+uTurn[1]*p.y+uTurn[2]*p.z;
  float light=uMore.x*smoothstep(.5,.3,d)*smoothstep(.004,.02,d)*(.35+4.*pow(l,7.))*min(.22/d,2.5); if(light<.004)c=vec4(0.,0.,-2.,1.);
  vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vec4 one=vec4(uTurn[0].y,uTurn[1].y,uTurn[2].y,0.); float sy=length(one.xyz), sx=length(vec3(uTurn[0].x,uTurn[1].x,uTurn[2].x));
  gl_Position=vec4(c.xy+q*2.5*uMore.z*uEye.w*vec2(sx,sy)*c.w,c.w*.99996,c.w); vQ=q*2.5; vC=mix(vec3(1.,.72,.45),vec3(.8,.88,1.),t*t*t)*min(light,1.6); }
)";
    static constexpr const char* kSwarmF="in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o; void main(){ float r=dot(vQ,vQ); o=vec4(rtsEncodeScene(vC*exp(-r*1.2)),0.); }\n";
};

} // namespace genesis::world
