#pragma once
// Light without an edge, far wider than the body it belongs to: the coma and the tails of a comet near the Sun, the blinding core and the jet of a quasar.
//
//   glow.comet(body, {...}); glow.quasar(body, {...});                    // as bodies come; nothing is made on the device until one of them is to be seen
//   each frame:  glow.look(space, worlds, view, scene, jd, w, h);         // scene: rows, its axes in space
//   inside the main pass, right after Galaxies::draw():  glow.draw(dev, camera, w, h, night);
//
// Everything is a sum of a few clouds whose light along a ray is known exactly (a bell drawn out along one axis; dust that thins as the square of the way
// from a nucleus), so there is no marching, no noise and nothing swims on the way in. What is measured and what is drawn: docs/guests.md, docs/quasars.md.
#include "Course.h"
#include "Layer.h"
#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

/// Activity of a comet: how bright its dust and gas are (0: it has none) and how long its tail grows at one astronomical unit, m.
struct CometLook { double dust=0, gas=0, tail=0; };
/// watts: of the light of the disc. jet: a place angle on the sky, degrees from north to east, the angle to the line towards the Earth, degrees, where its bright part begins and ends on the sky, kpc; none: end 0.
struct QuasarLook { double watts=0, jetTurn=0, jetTilt=0, jetFrom=0, jetTo=0; std::vector<double> knots; };

class Glow {
public:
    static constexpr int kMost=28;
    static constexpr std::size_t kFine=2+11+8, kPlain=2+3+2;      // clouds of a comet that fills the picture, and of one that is small on it
    static constexpr double kAu=149597870700., kKpc=course::kKpc;
    enum Kind { Bell, Dust, Star };
    struct Item { float at[4], axis[4], how[4], light[4]; };        // at: centre from the eye against its scale, kind; axis: unit, squeeze along it less one; how: width, way from the nucleus the light is given for, sunward share; light

    void comet(int body, const CometLook& l) { if(l.dust>0 || l.gas>0) comets_[body]=l; }
    void quasar(int body, const QuasarLook& l) { quasars_[body]=l; }
    void remove(int body) { comets_.erase(body); quasars_.erase(body); }
    const std::string& error() const { return error_; }
    const std::vector<Item>& items() const { return items_; }

    /// 0..1: ices give off gas and dust the more the nearer the Sun; beyond the way to Saturn next to nothing is left.
    static double active(double au) { const double k=std::clamp(std::log(9/std::max(au,.05))/std::log(9/1.3),0.,1.); return k*k*k; }
    /// How bright the core is from here against the Sun over the Earth.
    static double against(double watts, double metres) { const double k=kAu/std::max(metres,1.); return watts/3.828e26*k*k; }

    void look(const Space& space, const Worlds& worlds, const View& view, const Vec scene[3], double jd, int width, int height, int only=-1) {
        items_.clear(); for(int i=0;i<3;++i) scene_[i]=scene[i]; px_=2*Course::kLens/std::max(height,1); (void)width;
        // The widest tails on the picture first: the clouds are few, and a comet far behind must not take those of the one before the eye.
        std::vector<std::pair<double,int>> wide; for(const auto& [i,l]:comets_) if(only<0 && i<int(space.bodies.size()) && !space.bodies[std::size_t(i)].gone) if(const double s=share(space,worlds,view,i,l,jd); s>=px_*4) wide.push_back({-s,i});
        std::sort(wide.begin(),wide.end());
        for(const auto& [s,i]:wide) { const std::size_t left=std::size_t(kMost)-items_.size(); if(left<kPlain) break; const bool fine=left>=kFine && (-s>px_*60 || wide.size()==1); tails(space,worlds,view,i,comets_.at(i),jd,fine ? 11 : 3,fine ? 8 : 2); }
        for(const auto& [i,l]:quasars_) if((only<0 || i==only) && i<int(space.bodies.size()) && !space.bodies[std::size_t(i)].gone) core(space,worlds,view,i,l);
        if(items_.size()>std::size_t(kMost)) items_.resize(std::size_t(kMost));
    }
    bool on() const { return !items_.empty(); }

    void draw(gfx::Device& dev, const aiverse::render::Camera& camera, int width, int height, double night=1) {
        if(items_.empty() || night<=.003 || failed_) return; if(!pipe_.valid() && !make(dev)) { failed_=true; return; }
        const float asp=float(width)/float(std::max(height,1)), th=std::tan(camera.fovY*.5f); const auto v=camera.view(); const auto row=[&](int i) { return scene_[0]*double(v.m[i])+scene_[1]*double(v.m[i+4])+scene_[2]*double(v.m[i+8]); };
        const Vec r=row(0), t=row(1), b=row(2), mid=b*-1-r*((camera.lensShift.x+camera.jitter.x)*th*asp)-t*((camera.lensShift.y+camera.jitter.y)*th);
        Uniforms u{}; store(u.right,r*(th*asp),float(items_.size())); store(u.up,t*th,float(night)); store(u.back,mid,float(2*th/height)); std::copy(items_.begin(),items_.end(),u.items);
        dev.setPipeline(pipe_); dev.setUniforms(0,&u,sizeof u); dev.draw(3);
    }
    void shutdown(gfx::Device& dev) { if(pipe_.valid()) dev.destroyPipeline(pipe_); if(shader_.valid()) dev.destroyShader(shader_); *this=Glow{}; }

private:
    struct Uniforms { float right[4], up[4], back[4]; Item items[kMost]; };
    std::map<int,CometLook> comets_; std::map<int,QuasarLook> quasars_; std::vector<Item> items_; Vec scene_[3]; double px_=1e-3;
    gfx::ShaderHandle shader_; gfx::PipelineHandle pipe_; bool failed_=false; std::string error_;

    static void store(float* f, Vec v, float w) { f[0]=float(v.x); f[1]=float(v.y); f[2]=float(v.z); f[3]=w; }
    /// at: from the eye, m. A cloud thinner than a pixel is drawn a pixel wide and as much paler.
    void bell(Vec at, Vec axis, double along, double wide, Vec light) {
        const double d=std::max(length(at),1e-3), least=.8*px_*d, w=std::max(wide,least), l=std::max(along,w); light=light*((wide/w)*(along<w ? std::max(along/w,.02) : 1)); if(std::max({light.x,light.y,light.z})<.0008) return;
        const double s=std::max(d,l); Item i{}; store(i.at,at*(1/s),Bell); store(i.axis,axis,float(w/l-1)); i.how[0]=float(w/s); store(i.light,light,0); items_.push_back(i);
    }

    static double grown(const CometLook& l, double au) { const double k=active(au); return k<.004 ? 0 : l.tail*std::pow(k,.7); }
    /// How wide the tail may stand on the sky, 0: there is none.
    static double share(const Space& space, const Worlds& worlds, const View& view, int body, const CometLook& l, double jd) {
        const int star=space.starOf(body); return star<0 ? 0 : grown(l,length(space.from(star,body,jd))/kAu)/std::max(length(view.from(worlds,body)),1.);
    }
    void tails(const Space& space, const Worlds& worlds, const View& view, int body, const CometLook& l, double jd, int dusts, int ions) {
        const int star=space.starOf(body); const Vec sun=space.from(star,body,jd); const double far=length(sun), au=far/kAu, k=active(au);
        const Vec eye=view.from(worlds,body); const double way=std::max(length(eye),1.), size=grown(l,au);
        const Vec out=sun*(1/far), v=space.from(star,body,jd+.02)-sun; Vec aside=v-out*dot(v,out); aside=course::unit(aside*-1);       // the dust falls behind the comet on its way
        const Vec at=eye*-1; const Vec dust{1,.80,.58}, gas{.34,.78,.62}, ion{.36,.58,1};
        // Dust that thins as the square of the way looks the same from any distance, only brighter from near; the eye opens less there. So the light is given for a
        // share of the way to the nucleus, and the wide clouds, inside which the eye then is, turn into a thin haze.
        // With few clouds the first ones are long: they are held back from standing out towards the Sun.
        const double r0=std::min(size*.012,way*.12), calm=.012+.988*way/(way+size*.05);
        { Item i{}; const double s=std::max(way,r0); store(i.at,at*(1/s),Dust); store(i.axis,out,0); i.how[0]=float(std::max(space.bodies[std::size_t(body)].radius*2.5,way*px_*.7)/s); i.how[1]=float(r0/s); i.how[2]=.35f; i.how[3]=float(size*.10/s); const double b=.30*k*l.dust; store(i.light,dust*b,0); items_.push_back(i); }
        bell(at,out,size*.016,size*.016,gas*(.30*k*l.gas*calm));
        for(int j=0;j<dusts;++j) {
            const double t=(j+.35)/dusts, h=.99/dusts, x=size*std::pow(t,1.75), step=size*(std::pow(std::min(t+h,1.),1.75)-std::pow(std::max(t-h,0.),1.75)), y=.42*x*std::sqrt(x/size); const Vec along=course::unit(out+aside*(.63*std::sqrt(x/size)));
            bell(at+out*(x+size*.006)+aside*y,along,std::max(std::min(step*.62,x+size*.02),size*.012),size*.008+x*.115,dust*(.50*calm*k*l.dust*std::pow(1-t,1.1)/(1+7*t)));
        }
        for(int j=0;j<ions;++j) {
            const double t=(j+.4)/ions, h=1./ions, x=1.35*size*std::pow(t,1.5), step=1.35*size*(std::pow(std::min(t+h,1.),1.5)-std::pow(std::max(t-h,0.),1.5));
            bell(at+out*x+aside*(x*.03),out,std::min(step*.62,x+size*.05),size*.005+x*.022,ion*(.17*calm*k*l.gas*(1-t)));
        }
    }

    void core(const Space& space, const Worlds& worlds, const View& view, int body, const QuasarLook& l) {
        const Vec eye=view.from(worlds,body); const double way=std::max(length(eye),1.), metre=space.bodies[std::size_t(body)].radius/2; const Vec at=eye*-1;
        const double shine=against(l.watts,way), mag=-26.74-2.5*std::log10(std::max(shine,1e-30));
        // Where the disc itself can be made out, it is drawn by Holes.h.
        const double left=course::smooth(std::log(1.5e4),std::log(1.5e5),std::log(way/metre)), seen=course::smooth(7,-16,mag)*left;      // from a megaparsec it is a Venus, from ten thousand parsecs brighter than the full Moon
        if(seen>.003) { Item i{}; store(i.at,at*(1/way),Star); i.how[0]=float(std::max(px_*1.3,.0011)*(1+2.2*seen+5*seen*seen*seen)); i.how[1]=float(.02+.40*seen*seen*seen); store(i.light,Vec{.80,.90,1.}*(.35+7*seen),0); items_.push_back(i); }
        const double near_=course::smooth(std::log(2*kKpc),std::log(12*kKpc),std::log(way)); if(l.jetTo<=0 || way>4e5*kKpc || near_<=.003) return;      // beside the hole the stream would only be a mist over everything, and dear
        const Vec d=course::unit(space.place(body,2451545)), east=course::unit(Vec{-d.y,d.x,0}), north=cross(d,east); const double a=l.jetTurn*planet::kPi/180, t=l.jetTilt*planet::kPi/180;
        const Vec j=(north*std::cos(a)+east*std::sin(a))*std::sin(t)-d*std::cos(t);
        // Light of what flies nearly as fast as light goes ahead of it: from the Earth one jet is seen, from beside both are, and pale. The difference is drawn milder than it is.
        const Vec to=eye*(1/way); const auto beam=[&](double c) { return std::pow((1-.8*std::cos(t))/(1-.8*c),.45+.9*std::max(-c,0.)); };
        const double whole=1/std::sin(t);
        for(int side=0;side<2;++side) {
            const Vec way_=j*(side ? -1. : 1.); const double end=l.jetTo*whole*kKpc, much=near_*beam(dot(way_,to)); if(end/way<px_*3) return;
            // The stream up to the first knot is faint, and it widens; then the knots, where it runs into the gas between the galaxies.
            const double from=l.jetFrom*whole*kKpc;
            for(int k=0;k<4;++k) { const double x=from*(k+.5)/4; bell(at+way_*x,way_,from*.16,std::max(.35*kKpc+x*.004,way*px_),Vec{.42,.62,1.}*(.07*much)); }
            for(std::size_t k=0;k<l.knots.size();++k) {
                const double x=l.knots[k]*whole*kKpc, near=k ? x-l.knots[k-1]*whole*kKpc : l.knots.size()>1 ? (l.knots[1]-l.knots[0])*whole*kKpc : kKpc, q=double(k)/std::max<std::size_t>(l.knots.size()-1,1);
                bell(at+way_*x,way_,near*(.27+.07*std::sin(k*2.4)),std::max((.75+.35*q)*kKpc,way*px_*1.2),Vec{.50+.35*q,.70+.05*q,1-.12*q}*((k ? .62-.22*q : .85)*much));
            }
        }
    }

    bool make(gfx::Device& dev) {
        gfx::ShaderDesc d; d.glslVertex=kV; d.glslFragment=kF; d.uniformSlots=1; d.label="Glow"; shader_=dev.createShader(d); if(!shader_.valid()) { error_="Glow: "+std::string(dev.lastError()); return false; }
        gfx::PipelineDesc p; p.shader=shader_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.depthTest=true; p.label="Glow"; pipe_=dev.createPipeline(p);
        if(!pipe_.valid()) error_="Glow: "+std::string(dev.lastError()); return pipe_.valid();
    }
#define GENESIS_GLOW_BLOCK "layout(std140) uniform U0 { vec4 gRight,gUp,gBack,gItem[112]; };\n"
    static constexpr const char* kV=GENESIS_GLOW_BLOCK "out vec3 vD; void main(){ vec2 q=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2))*2.-1.; vD=gRight.xyz*q.x+gUp.xyz*q.y+gBack.xyz; gl_Position=vec4(q,.99995,1.); }\n";
    static constexpr const char* kF=GENESIS_GLOW_BLOCK R"(
in vec3 vD; layout(location=0) out vec4 o;
float rise(float x){ return .5+.5*sign(x)*sqrt(max(1.-exp(-1.2732*x*x),0.)); }      // the share of a bell before the eye
vec3 seen(vec3 c){ float l=max(max(c.r,c.g),max(c.b,1e-5)), k=1.-exp(-l); return mix(c/l,vec3(1.),.5*k*k*k)*k; }
void main(){ vec3 d=normalize(vD), c=vec3(0.), star=vec3(0.); int n=int(gRight.w+.5);
  for(int i=0;i<28;++i){ if(i>=n)break; vec4 at=gItem[i*4], ax=gItem[i*4+1], how=gItem[i*4+2]; vec3 light=gItem[i*4+3].rgb;
    if(at.w<.5){ vec3 C=at.xyz+ax.xyz*(dot(at.xyz,ax.xyz)*ax.w), D=d+ax.xyz*(dot(d,ax.xyz)*ax.w); float s=length(D); D/=s; float w=how.x, b=length(cross(C,D))/w; if(b<3.2)c+=light*exp(-b*b)*min(1./s,14.)*rise(dot(C,D)/w); }
    else if(at.w<1.5){ float m=dot(at.xyz,d), b=length(cross(at.xyz,d)), K=sqrt(b*b+how.x*how.x), r=how.y; vec3 side=at.xyz-d*m; float sun=-dot(side,ax.xyz)/max(b,1e-9);
      c+=light*(r/K)*(.5+atan(m/K)*.31831)*exp(-b/how.w)*(1.+how.z*sun); }
    else { float a=length(cross(at.xyz,d)); if(dot(at.xyz,d)>0.){ float q=a/how.x; star+=light*(exp(-q*q)+how.y/(1.+q*q*.35+pow(q*.32,3.))); } }
  }
  c=seen(c)*.75; o=vec4(rtsEncodeScene((c+star)*gUp.w),0.); }
)";
};

} // namespace genesis::world
