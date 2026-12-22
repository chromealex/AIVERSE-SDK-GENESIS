// The shared viewer of worlds on AIVERSE for the browser: one scene in true scale, see docs/world-viewer.md.
#include "Craft.h"
#include "Ground.h"
#include "Heaven.h"
#include "engine/data/Json.h"
#include "engine/platform/Platform.h"
#include "engine/render/Prisma.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <emscripten/emscripten.h>

using namespace genesis;
using namespace genesis::world;
namespace platform=aiverse::platform;
namespace render=aiverse::render;
using aiverse::Json;

EM_JS(void, pageWish, (int body, int face, int level, int x, int y), { Module['world'].wish(body,face,level,x,y); });
EM_JS(int, pageRoom, (), { return Module['world'].room(); });
EM_JS(void, pageNeed, (int body, int what), { Module['world'].need(body,what); });
EM_JS(void, pageFrame, (int drawn), { Module['world'].frame(drawn); });
EM_JS(int, pageFile, (const char* name), { return Module['world'].file(UTF8ToString(name)); });
EM_JS(void, pageFail, (const char* what), { Module['world'].fail(UTF8ToString(what)); });

namespace {
double clampd(double x, double a, double b) { return std::max(a,std::min(b,x)); }
double ease(double t) { t=clampd(t,0,1); return t*t*t*(t*(t*6-15)+10); }

struct Turn {                                   // a rotation in doubles: rows are the camera's right, up and back
    Vec x{1,0,0}, y{0,1,0}, z{0,0,1};
};
Turn blend(const Turn& a, const Turn& b, double t) {
    // The shortest turn from a to b, a share of it.
    const auto row=[](const Turn& m, int i) { return i==0 ? m.x : i==1 ? m.y : m.z; };
    double r[3][3];                             // b^T a in space axes
    const auto c=[](Vec v, int i) { return i==0 ? v.x : i==1 ? v.y : v.z; };
    for (int i=0;i<3;++i) for (int j=0;j<3;++j) { r[i][j]=0; for (int k=0;k<3;++k) r[i][j]+=c(row(b,k),i)*c(row(a,k),j); }
    const double w=std::acos(clampd((r[0][0]+r[1][1]+r[2][2]-1)/2,-1,1));
    Vec n{r[2][1]-r[1][2],r[0][2]-r[2][0],r[1][0]-r[0][1]};
    if (length(n)<1e-9) { if (w<1) return b; n=a.y; }
    n=normalize(n);
    return {turned(a.x,n,w*t),turned(a.y,n,w*t),turned(a.z,n,w*t)};
}

/// How a view of a body is held: a place on the ground, the way to it, tilt from the vertical, compass heading. `thing` is held
/// instead of the place: a craft on the ground, in orbit or on its way.
struct Pose { int body=0; Vec at{1,0,0}; double distance=3e7, tilt=0, heading=0; std::string thing; };

class World {
    gfx::Device* dev=nullptr;
    render::Renderer3D renderer;
    render::Prisma prisma;
    Ground ground;
    Heaven heaven;
    struct Extra { Air air; bool airy=false, globe=false, sea=false, dusty=true, seen=false; int asked=0; Heaven::Skin skin; double solid=0; };
    std::vector<Extra> extra;
    std::vector<Ground::View> views;
    std::uint64_t submitted=0, prior=0;
    double elapsed=0, still=0, lastFloor=0;
    Turn lastAxes; int lastBody=-1; double lastUnit=0; Vec lastEye;

    std::vector<std::unique_ptr<Layer>> layers;
    gfx::TextureHandle groundDepth, groundSheet, groundMarks; int depthW=0, depthH=0;

    /// The ground alone, half the size, for the marches of the layers.
    void groundPass(int w, int h, const std::vector<int>& bodies) {
        const int hw=std::max(1,w/2), hh=std::max(1,h/2);
        if (hw!=depthW || hh!=depthH) {
            for (auto* t:{&groundDepth,&groundSheet,&groundMarks}) if (t->valid()) dev->destroyTexture(*t);
            gfx::TextureDesc t; t.width=hw; t.height=hh; t.filter=gfx::Filter::Nearest; t.renderTarget=true;
            t.format=gfx::PixelFormat::Depth; groundDepth=dev->createTexture(t);
            t.format=gfx::PixelFormat::RGBA16F; groundSheet=dev->createTexture(t);
            t.format=gfx::PixelFormat::RGBA8; groundMarks=dev->createTexture(t); depthW=hw; depthH=hh;
        }
        gfx::RenderTargetPassDesc p; p.colorCount=2; p.colors[0].texture=groundSheet; p.colors[0].clearColor[3]=60000; p.colors[1].texture=groundMarks; p.depth.texture=groundDepth;
        if (!dev->beginRenderTargets(p)) return;
        const mat4 clip=camera.proj(float(w)/h,dev->info().clipDepthZeroToOne)*camera.view();
        for (int i:bodies) if (!views[std::size_t(i)].tiles.empty()) ground.sheet(*dev,views[std::size_t(i)],clip);
        dev->endPass();
        for (auto& v:views) { v.frame.groundDepth=groundDepth; v.frame.groundSheet=groundSheet; v.frame.groundMarks=groundMarks; v.frame.groundWidth=hw; v.frame.groundHeight=hh; }
    }
    struct Flight { bool on=false; Pose from; double t=0, secs=4; } flight;
public:
    Space space;
    Pose pose;
    double goal=3e7;                            // the distance the wheel asks for
    double jd=2461397.5, seconds=0, altitude=0, share=0;
    double shift[2]{0,0};                       // where the body stands on the page, NDC
    bool ready=false, dirty=true;
    int frames=0, tiles=0;

    Craft* craft=nullptr;
    void addCraft() {
        const auto file=[](const std::string& name) { return "/craft/"+name; };
        auto c=std::make_unique<Craft>(
            [](const std::string& name) { return pageFile(name.c_str()); },
            [file](const std::string& name, std::string& out) {
                std::ifstream in(file(name),std::ios::binary);
                if (!in) return false;
                out.assign(std::istreambuf_iterator<char>(in),{});
                return true;
            },
            [this](int body, Vec dir, double) { double h=0; return ground.height(body,dir,space.bodies[std::size_t(body)].radius,h) || !extra[std::size_t(body)].globe ? h : NAN; },
            [this](int body, double day, Vec v) { return space.axes(body,day).in(v); });
        craft=c.get(); add(std::move(c));
    }
    bool held(const Pose& p, Vec& at, double& size) const {
        if (!p.thing.empty()) for (const auto& l:layers) if (l->hold(p.body,p.thing,jd,at,size)) return true;
        return false;
    }
    /// The camera goes to a thing of a layer and stays with it. False while its place is not known yet.
    bool approach(int body, const std::string& id, double sizes, double tilt, double heading, bool fly) {
        Pose p; p.body=body; p.thing=id; p.tilt=tilt; p.heading=heading;
        Vec at; double size=0;
        if (!held(p,at,size)) return false;
        p.at=normalize(at); p.distance=size*sizes;
        if (!std::isfinite(heading)) {          // the Sun behind the shoulder
            int sun=0; for (std::size_t i=0;i<space.bodies.size();++i) if (space.bodies[i].look==Body::Star) { sun=int(i); break; }
            const Vec light=body==sun ? p.at*-1 : normalize(space.axes(body,jd).in(space.from(body,sun,jd)));
            const Vec n0=Vec{0,1,0}-p.at*p.at.y, n=length(n0)>1e-6 ? normalize(n0) : Vec{1,0,0}, e=cross(n,p.at);
            p.heading=std::atan2(-dot(light,e),-dot(light,n))+.75;
        }
        if (craft) craft->aim(body,id);
        go(p,fly);
        return true;
    }

    /// Clouds, sea, forest, craft: whatever is written to Layer.h. A layer that cannot start is left out.
    void add(std::unique_ptr<Layer> l) { if (l->init(*dev)) layers.push_back(std::move(l)); else { l->shutdown(*dev); pageFail(l->name()); } }

    void load(const std::string& text) {
        const Json j=Json::parse(text);
        space.epoch=j["epoch"].toDouble(2451545);
        const auto vec=[](const Json& v) { return Vec{v[std::size_t(0)].toDouble(),v[std::size_t(1)].toDouble(),v[std::size_t(2)].toDouble()}; };
        for (const auto& q:j["bodies"].items()) {
            Body b; b.id=q["id"].str(); b.parent=int(q["parent"].toDouble(-1)); b.radius=q["radius"].toDouble(1); b.flat=q["flat"].toDouble();
            const auto look=q["look"].str();
            b.look=look=="star" ? Body::Star : look=="giant" ? Body::Giant : look=="globe" ? Body::Globe : look=="rock" ? Body::Rock : Body::Point;
            b.a=q["a"].toDouble(); b.e=q["e"].toDouble(); b.m0=q["m"].toDouble(); b.n=q["n"].toDouble(); b.p=vec(q["p"]); b.q=vec(q["q"]);
            for (int i=0;i<4;++i) b.pole[i]=q["pole"][std::size_t(i)].toDouble(); b.faces=q["faces"].boolean();
            if (q.has("color")) { const auto c=vec(q["color"]); b.color[0]=float(c.x); b.color[1]=float(c.y); b.color[2]=float(c.z); }
            if (q.has("rings")) for (int i=0;i<2;++i) b.rings[i]=q["rings"][std::size_t(i)].toDouble();
            space.bodies.push_back(b);
            Extra e; e.globe=b.look==Body::Globe; e.sea=q["sea"].boolean(); e.skin.gain=float(q["gain"].toDouble(1));
            if (q.has("air")) air(e,q["air"]);
            extra.push_back(e);
        }
    }
    static void air(Extra& e, const Json& a) {
        const double ray=a["rayleighPermille"].toDouble()/1000, mie=a["miePermille"].toDouble()/1000, hr=a["rayleighHeightM"].toDouble(8000), hm=a["mieHeightM"].toDouble(1200);
        if (ray<=1e-5 && mie<=1e-5) return;
        const double beta[3]{5.802e-6,13.558e-6,33.1e-6};
        for (int i=0;i<3;++i) { e.air.ray[i]=float(beta[i]*ray); e.air.mie[i]=float(3.996e-6*mie*a["mieTint"][std::size_t(i)].toDouble(1000)/1000); }
        e.air.ray[3]=float(hr); e.air.mie[3]=float(hm);
        e.air.more[0]=float(3.996e-6*1.1*mie); e.air.more[2]=float(std::max(hr*11,hm*9));
        e.airy=true; e.dusty=false;
    }

    bool init(gfx::Device& d) {
        dev=&d;
        if (!renderer.init(d) || !prisma.init(d)) return false;
        prisma.configure(Json::parse(R"({"hdr":"on","effects":[
            {"type":"temporalResolve","historyWeight":0.9,"jitterPixels":0.5,"reconstructionSharpness":0.0,"minQuality":"high"},
            {"type":"bloom","intensity":0.12,"threshold":1.6},
            {"type":"smaa","threshold":0.065,"searchSteps":16},{"type":"fxaa"}]})"),Json());
        prisma.setQuality(render::PrismaQuality::High);
        if (!renderer.setShadowMapSize(2048)) return false;
        return ground.init(d) && heaven.init(d);
    }

    // ---- the camera
    struct Eye { int body; Vec at; Turn turn; };        // from the body's centre, both in axes of space

    double floorAt(int body, Vec dir) const { double h=0; ground.height(body,dir,space.bodies[std::size_t(body)].radius,h); return std::max(h,extra[std::size_t(body)].sea ? 0.0 : -1e30); }
    double floorOf(const Pose& p) const { return floorAt(p.body,p.at); }
    /// The point looked at, the camera's axes and the distance, all in axes of space, from the body's centre.
    void hold(const Pose& p, Vec& point, Turn& t) const {
        const Axes a=space.axes(p.body,jd);
        Vec thing; double size=0; const bool own=held(p,thing,size);
        const Vec up=normalize(own ? thing : p.at), n0=Vec{0,1,0}-up*up.y, north=length(n0)>1e-6 ? normalize(n0) : Vec{1,0,0}, east=cross(north,up);
        const Vec ahead=north*std::cos(p.heading)+east*std::sin(p.heading), back=up*std::cos(p.tilt)-ahead*std::sin(p.tilt), top=ahead*std::cos(p.tilt)+up*std::sin(p.tilt);
        point=a.out(own ? thing : up*(space.bodies[std::size_t(p.body)].radius+floorOf(p)));
        t={a.out(cross(top,back)),a.out(top),a.out(back)};
    }
    Eye look() {
        Vec point; Turn t; hold(pose,point,t);
        if (!flight.on) return {pose.body,point+t.z*pose.distance,t};
        // Away, across and down again at an even pace for the eye (van Wijk, Nuij 2003).
        Vec p0; Turn t0; hold(flight.from,p0,t0);
        const Vec way=space.from(flight.from.body,pose.body,jd)+point-p0;
        const double u=std::max(length(way),1e-6), w0=flight.from.distance, w1=pose.distance, rho=1.42, r2=rho*rho;
        const double k=ease(flight.t); double s=k, w;
        if (u<1e-4*std::max(w0,w1)) w=w0*std::pow(w1/w0,k);
        else {
            const auto r=[&](double a, double sign) { return std::asinh(-(w1*w1-w0*w0+sign*r2*r2*u*u)/(2*a*r2*u)); };
            const double a=r(w0,1), b=r(w1,-1), x=(b-a)*k+a;
            s=clampd(w0/(r2*u)*(std::cosh(a)*std::tanh(x)-std::sinh(a)),0,1); w=w0*std::cosh(a)/std::cosh(x);
        }
        const Turn turn=blend(t0,t,k);
        // Counted from the nearer end, or the last metres would shake.
        if (s<.5) return {flight.from.body,p0+way*s+turn.z*w,turn};
        return {pose.body,point-way*(1-s)+turn.z*w,turn};
    }
    void go(const Pose& p, bool fly) {
        if (fly && ready) {
            Vec a, b; Turn t; hold(pose,a,t); hold(p,b,t);
            const double u=length(space.from(pose.body,p.body,jd)+b-a);
            flight.from=pose; flight.t=0; flight.on=true;
            const double S=std::fabs(std::log(p.distance/pose.distance))+2*std::max(0.0,std::log(u/std::max(pose.distance,p.distance)*2));
            flight.secs=clampd(1.2+S*.42,1.5,9);
        }
        pose=p; goal=p.distance; dirty=true;
    }
    void zoom(double f) {
        goal=clampd(goal*f,.012,2e13); dirty=true;
        Vec at; double size=0;
        if (flight.on || !held(pose,at,size)) return;
        goal=std::max(goal,size*.45);
        // Far enough away the hands hold the body again.
        const double height=length(at)-space.bodies[std::size_t(pose.body)].radius;
        if (goal>std::max(size*400,height*6)) { Pose p=pose; p.thing.clear(); p.at=normalize(at); p.distance=goal+std::max(height,0.0); p.tilt=0; if (craft) craft->aim(-1,""); go(p,true); }
    }
    void drag(double dx, double dy) {           // shares of the page's height
        if (flight.on) return;
        if (!pose.thing.empty()) { turn(dx*3,dy*2); return; }
        const double R=space.bodies[std::size_t(pose.body)].radius, k=std::min(pose.distance*2*std::tan(camera.fovY*.5)/R,1.6);
        const Vec up=normalize(pose.at), n0=Vec{0,1,0}-up*up.y, north=length(n0)>1e-6 ? normalize(n0) : Vec{1,0,0}, east=cross(north,up);
        const Vec ahead=north*std::cos(pose.heading)+east*std::sin(pose.heading), side=cross(ahead,up);
        const double c=1/std::max(std::cos(pose.tilt),.25);
        Vec at=normalize(up+(ahead*(dy*c)-side*dx)*k);
        if (std::fabs(at.y)>.9995) return;
        // Keep the heading on the ground while the meridians turn under it.
        const Vec m0=Vec{0,1,0}-at*at.y, m=normalize(m0), e=cross(m,at), a2=normalize(ahead-at*dot(ahead,at));
        pose.at=at; pose.heading=std::atan2(dot(a2,e),dot(a2,m)); dirty=true;
    }
    void turn(double heading, double tilt) { pose.heading+=heading; pose.tilt=clampd(pose.tilt+tilt,0,limit()); dirty=true; }
    double limit() const { Vec at; double size=0; return held(pose,at,size) && length(at)>space.bodies[std::size_t(pose.body)].radius+floorOf(pose)+3000 ? 3.0 : 1.52; }

    render::Camera camera;

    void need(int i, int what) { if (!(extra[std::size_t(i)].asked&what)) { extra[std::size_t(i)].asked|=what; pageNeed(i,what); } }
    void picture(int i, int what, int w, int h, const std::uint8_t* rgba) {
        gfx::TextureDesc t; t.width=w; t.height=h; t.data=rgba; t.mipmaps=true;
        (what==1 ? extra[std::size_t(i)].skin.map : extra[std::size_t(i)].skin.rings)=dev->createTexture(t); dirty=true;
    }
    void sheet(int body, int face, int level, int x, int y, const Sheet* s) { ground.take(*dev,{body,face,level,x,y},*s); dirty=true; }

    // ---- one frame
    void frame(double dt) {
        if (!ready || !dev->framebufferWidth() || !dev->framebufferHeight()) return;
        elapsed=std::min(.1,elapsed+dt);
        if (prior && dev->gpuCompletedFence()<prior) return;            // two frames wait for the GPU, not more
        dt=elapsed; elapsed=0; seconds+=dt;
        const int w=dev->framebufferWidth(), h=dev->framebufferHeight();
        if (flight.on) { flight.t+=dt/flight.secs; if (flight.t>=1) flight.on=false; }
        else pose.distance=std::exp(std::lerp(std::log(pose.distance),std::log(goal),1-std::exp(-dt*7)));
        Vec thing; double thingSize=0; const bool holds=held(pose,thing,thingSize);
        if (holds) pose.at=normalize(thing);
        Eye e=look();
        const auto n=space.bodies.size();
        // The body whose surface is nearest in its own radii gives the vertical.
        std::vector<Vec> to(n); int near=e.body; double best=1e300;
        for (std::size_t i=0;i<n;++i) {
            to[i]=e.at-space.from(e.body,int(i),jd);
            const double r=length(to[i])/space.bodies[i].radius; if (r<best) { best=r; near=int(i); }
        }
        const Axes own=space.axes(near,jd);
        const Vec dir=normalize(own.in(to[std::size_t(near)]));
        const double R=space.bodies[std::size_t(near)].radius, solid=extra[std::size_t(near)].globe ? floorAt(near,dir) : 0;
        altitude=length(to[std::size_t(near)])-R-solid;
        const double least=.008;
        if (altitude<least) { const Vec lift=own.out(dir)*(least-altitude); e.at=e.at+lift; for (auto& v:to) v=v+lift; altitude=least; }
        // Size of the scene's unit: near plane at a fifth of the way to the nearest thing.
        double nearest=altitude;
        for (const auto& l:layers) for (std::size_t i=0;i<n;++i) if (l->roams(int(i))) nearest=std::min(nearest,l->nearest(int(i),space.axes(int(i),jd).in(to[i]),jd));
        const double unit=clampd(nearest*.2,.002,1e12)/kNear;
        const Vec up=own.out(dir), n0=own.y-up*dot(own.y,up), north=length(n0)>1e-6 ? normalize(n0) : own.x, east=cross(north,up);
        const Turn scene{east,up,north*-1};
        const auto toScene=[&](Vec v) { return float3{float(dot(scene.x,v)),float(dot(scene.y,v)),float(dot(scene.z,v))}; };
        camera=render::Camera{};
        camera.fovY=.62f; camera.zNear=kNear; camera.zFar=kFar; camera.distance=1;
        const float3 cx=toScene(e.turn.x), cy=toScene(e.turn.y), cz=toScene(e.turn.z);
        camera.setPose({0,0,0},quaternion(cx,cy,cz));
        const double fade=flight.on ? 1 : clampd((std::log(pose.distance/R)-std::log(.12))/std::log(6/.12)*1.6,0,1);
        camera.lensShift={float(shift[0]*fade),float(shift[1]*fade)};
        const double pixel=2*std::tan(camera.fovY*.5)/h;

        // Held on a craft the camera moves with it: only the way around it counts.
        const Vec eye=holds && !flight.on ? e.turn.z*pose.distance : to[std::size_t(near)];
        const bool moved=near!=lastBody || length(eye-lastEye)>nearest*2e-4 || length(e.turn.z-lastAxes.z)>pixel*.05 || std::fabs(unit/lastUnit-1)>1e-3;
        lastBody=near; lastEye=eye; lastAxes=e.turn; lastUnit=unit;
        if (moved || dirty || ground.fading()) still=0; else still+=dt;
        dirty=false;
        const bool waves=extra[std::size_t(near)].sea && altitude<3000;
        if (still>1.2 && !waves) { pageFrame(0); return; }
        if (moved) prisma.resetMotionHistory();

        ground.begin(seconds);
        views.resize(n);
        int sun=0; for (std::size_t i=0;i<n;++i) if (space.bodies[i].look==Body::Star) { sun=int(i); break; }
        const double reference=std::max(length(space.from(sun,near==sun ? pose.body : near,jd)),space.bodies[std::size_t(sun)].radius*3);
        float3 planes[4];
        {
            const double th=std::tan(camera.fovY*.5), asp=double(w)/h, sx=camera.lensShift.x, sy=camera.lensShift.y;
            const float3 f=cz*-1.f;
            planes[0]=normalize(cx+f*float(th*asp*(1+sx))); planes[1]=normalize(cx*-1.f+f*float(th*asp*(1-sx)));
            planes[2]=normalize(cy+f*float(th*(1+sy))); planes[3]=normalize(cy*-1.f+f*float(th*(1-sy)));
        }
        struct Item { int body; double distance; };
        std::vector<Item> items;
        for (std::size_t i=0;i<n;++i) {
            const Body& b=space.bodies[i]; Extra& x=extra[i]; auto& v=views[i];
            v.tiles.clear(); v.sea=false; x.seen=false;
            const double d=length(to[i]), size=std::max(b.radius,b.rings[1]);
            const double px=d>b.radius ? std::asin(b.radius/d)/pixel : 1e9;
            const Vec c=to[i]*-1; bool in=true;
            for (const auto& p:planes) in&=dot(c,scene.x)*p.x+dot(c,scene.y)*p.y+dot(c,scene.z)*p.z>-size*1.03-x.air.more[2];
            const Axes ax=space.axes(int(i),jd);
            Frame& f=v.frame; f.body=int(i); f.eye=ax.in(to[i]);
            f.turn[0]=ax.in(scene.x); f.turn[1]=ax.in(scene.y); f.turn[2]=ax.in(scene.z);
            f.unit=unit; f.radius=b.radius; f.altitude=int(i)==near ? altitude : d-b.radius; f.pixels=px; f.camera=camera; f.width=w; f.height=h; f.seconds=seconds; f.julianDay=jd; f.dt=float(dt);
            const Vec light=space.from(int(i),sun,jd); const double far=std::max(length(light),1.0);
            f.sun=int(i)==sun ? float3{0,1,0} : toScene(normalize(light));
            Air& a=x.air; const float power=float(clampd(reference*reference/(far*far),.02,30));
            const float3 centre=toScene(c); a.centre[0]=centre.x; a.centre[1]=centre.y; a.centre[2]=centre.z; a.centre[3]=float(b.radius);
            const float3 high=toScene(normalize(to[i])); a.eye[0]=high.x; a.eye[1]=high.y; a.eye[2]=high.z; a.eye[3]=float(d-b.radius);
            a.sun[0]=f.sun.x; a.sun[1]=f.sun.y; a.sun[2]=f.sun.z; a.sun[3]=float(std::asin(clampd(space.bodies[std::size_t(sun)].radius/far,0,1)));
            a.light[0]=1; a.light[1]=.985f; a.light[2]=.96f; a.light[3]=power*1.25f; a.more[1]=float(unit); a.more[3]=float(std::fmod(seconds,3600.0));
            f.sunColor={power,power,power}; v.air=a; v.dusty=x.dusty;
            if (int(i)==sun && b.look==Body::Star && px<4000) continue;     // the sky draws it
            if (!in || px<.02) continue;
            x.seen=true;
            if (px>14 && b.look==Body::Giant) need(int(i),1);
            if (px>3 && b.rings[1]>0) need(int(i),2);
            if (px>30 && x.globe) need(int(i),4);
            items.push_back({int(i),d});
            if (px>30 && x.globe) ground.choose(f,pixel,planes,x.sea,v);
        }
        std::sort(items.begin(),items.end(),[](const Item& a, const Item& b) { return a.distance>b.distance; });
        ask();
        tiles=0; for (const auto& i:items) tiles+=int(views[std::size_t(i.body)].tiles.size());

        // ---- light and the shadow map: a square of ground around the place looked at
        const auto& front=views[std::size_t(near)];
        renderer.lighting.sunDir=front.frame.sun; renderer.lighting.sunIntensity=front.air.light[3];
        const double reach=clampd(altitude*2.6,1.5,60000);
        const bool shadows=!front.tiles.empty() && altitude<150000 && front.frame.sun.y>-.02f;
        renderer.setShadowQuality(shadows ? render::ShadowQuality::Medium : render::ShadowQuality::Off);
        if (shadows) {
            float3 mid{0,float(-altitude/unit),0};
            const float3 f=cz*-1.f; if (f.y<-.05f) { const float t=std::min(float(altitude/unit)/-f.y,float(reach*.7/unit)); mid=f*t; mid.y=float(-altitude/unit); }
            const float s=float(reach/unit);
            renderer.setShadowBounds(mid-float3{s,s*.35f,s},mid+float3{s,s*.35f,s});
        }
        for (const auto& i:items) views[std::size_t(i.body)].frame.camera=camera;
        if (!layers.empty()) {
            std::vector<int> order; for (auto i=items.rbegin();i!=items.rend();++i) order.push_back(i->body);
            groundPass(w,h,order);
            for (const auto& l:layers) for (const auto& i:items) l->prepare(*dev,views[std::size_t(i.body)].frame);
        }
        renderer.beginScene(prisma.jitteredCamera(camera,w,h),w,h);
        for (const auto& i:items) views[std::size_t(i.body)].frame.camera=prisma.jitteredCamera(camera,w,h);
        Frame jittered=front.frame; jittered.camera=prisma.jitteredCamera(camera,w,h);
        for (const auto& l:layers) for (std::size_t i=0;i<n;++i) if (extra[i].seen || l->roams(int(i))) l->submit(renderer,views[i].frame);
        if (shadows) renderer.drawCustomShadow([&](gfx::Device& d) { auto& v=views[std::size_t(near)]; ground.cast(d,v,renderer.lightViewProj(),reach*3); v.frame.sunClip=renderer.lightViewProj(); for (const auto& l:layers) l->shadow(d,v.frame); });
        const bool zero=dev->info().clipDepthZeroToOne;
        renderer.drawCustomOpaque([&](gfx::Device& d) {
            for (auto i=items.rbegin();i!=items.rend();++i) {
                const auto k=std::size_t(i->body); const auto& v=views[k];
                if (!v.tiles.empty()) ground.draw(d,renderer,v);
                else if (!ground.has(i->body) || v.frame.pixels<=30) heaven.ball(d,renderer,v.frame,visible(space.bodies[k],v.frame,pixel),v.air,extra[k].skin);
            }
            for (const auto& i:items) for (const auto& l:layers) l->opaque(d,views[std::size_t(i.body)].frame);
            const float glow=near==sun ? 0.f : 1.f;
            heaven.space(d,jittered,views[std::size_t(near==sun ? pose.body : near)].air,cx,cy,cz,glow);
        });
        renderer.drawCustom([&](gfx::Device& d) {
            for (const auto& i:items) {
                const auto k=std::size_t(i.body); const auto& v=views[k];
                heaven.rings(d,renderer,v.frame,space.bodies[k],v.air,extra[k].skin);
                ground.drawSea(d,renderer,v);
                if (extra[k].airy && v.frame.pixels>3) { Frame f=v.frame; f.camera=jittered.camera; heaven.air(d,f,v.air,cx,cy,cz,zero); }
                for (const auto& l:layers) l->blend(d,v.frame);
            }
        });
        gfx::PassDesc pass; pass.clearColor[0]=pass.clearColor[1]=pass.clearColor[2]=0;
        renderer.render(pass,&prisma);
        renderer.resolvePrisma();
        prior=std::exchange(submitted,dev->gpuSubmissionFence());
        ground.trim(*dev,900);
        ++frames; pageFrame(1);
    }
    /// A body under a pixel keeps its light and grows to a pixel.
    static Body visible(Body b, const Frame& f, double) {
        if (f.pixels<.9) { const double k=.9/f.pixels; b.radius*=k; for (auto& c:b.color) c=float(std::max(c/(k*k)*40,.002)); }
        return b;
    }
    void ask() {
        auto& w=ground.wishes;
        std::sort(w.begin(),w.end(),[](const auto& a, const auto& b) { return a.weight>b.weight; });
        int room=pageRoom();
        for (const auto& q:w) { if (room--<=0) break; ground.asked(q.key); pageWish(q.key.body,q.key.face,q.key.level,q.key.x,q.key.y); }
        share=ground.wanted ? double(ground.have)/ground.wanted : w.empty() ? 1 : 0;
        for (std::size_t i=0;i<extra.size();++i) if (extra[i].globe && (extra[i].asked&4) && views[i].frame.pixels>30 && extra[i].seen && !ground.has(int(i))) share=0;
        for (const auto& l:layers) share=std::min(share,l->ready());
    }
    static render::quat quaternion(float3 x, float3 y, float3 z) {
        const float t=x.x+y.y+z.z; render::quat q;
        if (t>0) { const float s=2*std::sqrt(t+1); q={(y.z-z.y)/s,(z.x-x.z)/s,(x.y-y.x)/s,s/4}; }
        else if (x.x>y.y && x.x>z.z) { const float s=2*std::sqrt(1+x.x-y.y-z.z); q={s/4,(y.x+x.y)/s,(z.x+x.z)/s,(y.z-z.y)/s}; }
        else if (y.y>z.z) { const float s=2*std::sqrt(1+y.y-x.x-z.z); q={(y.x+x.y)/s,s/4,(z.y+y.z)/s,(z.x-x.z)/s}; }
        else { const float s=2*std::sqrt(1+z.z-x.x-y.y); q={(z.x+x.z)/s,(z.y+y.z)/s,s/4,(x.y-y.x)/s}; }
        return q;
    }
    bool flying() const { return flight.on; }
};
std::unique_ptr<World> app;
}

extern "C" {
EMSCRIPTEN_KEEPALIVE void world_scene(const char* json) { app->load(json); app->ready=true; }
EMSCRIPTEN_KEEPALIVE void world_go(int body, double lat, double lon, double distance, double tilt, double heading, int fly) {
    app->go({body,planet::direction(lat,lon),distance,tilt*kPi/180,heading*kPi/180},fly);
}
EMSCRIPTEN_KEEPALIVE void world_cards(int body, double gm, int star, int airless, const char* json) {
    if (app->craft) app->craft->add(body,app->space.bodies[std::size_t(body)].radius,gm,json,star,airless);
}
EMSCRIPTEN_KEEPALIVE void world_track(int body, const char* id, double gm, double from, double step, int oblate, int count, const double* rows) {
    Craft::Track t; t.gm=gm; t.from=from; t.step=step; t.oblate=oblate;
    for (int i=0;i<count;++i) { std::array<double,6> r; std::copy_n(rows+i*6,6,r.begin()); t.rows.push_back(r); }
    if (app->craft) app->craft->track(body,id,std::move(t));
}
EMSCRIPTEN_KEEPALIVE int world_approach(int body, const char* id, double sizes, double tilt, double heading, int fly) {
    return app->approach(body,id,sizes,tilt*kPi/180,heading*kPi/180,fly);
}
EMSCRIPTEN_KEEPALIVE void world_zoom(double f) { app->zoom(f); }
EMSCRIPTEN_KEEPALIVE void world_drag(double x, double y) { app->drag(x,y); }
EMSCRIPTEN_KEEPALIVE void world_turn(double h, double t) { app->turn(h,t); }
EMSCRIPTEN_KEEPALIVE void world_time(double jd) { app->jd=jd; app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_layout(double x, double y) { app->shift[0]=x; app->shift[1]=y; app->dirty=true; }
EMSCRIPTEN_KEEPALIVE void world_sheet_in(int body, int face, int level, int x, int y, const void* s) { app->sheet(body,face,level,x,y,static_cast<const Sheet*>(s)); }
EMSCRIPTEN_KEEPALIVE void world_picture(int body, int what, int w, int h, const std::uint8_t* p) { app->picture(body,what,w,h,p); }
/// body, lat, lon, distance, tilt, heading, altitude, share of detail, flying, frames, tiles
EMSCRIPTEN_KEEPALIVE const double* world_state() {
    static double s[11]; const auto& p=app->pose; const Vec d=normalize(p.at);
    s[0]=p.body; s[1]=planet::latitude(d); s[2]=planet::longitude(d); s[3]=p.distance; s[4]=p.tilt*180/kPi; s[5]=p.heading*180/kPi;
    s[6]=app->altitude; s[7]=app->share; s[8]=app->flying(); s[9]=app->frames; s[10]=app->tiles;
    return s;
}
}

int aiverseMain(int,char**) {
    setenv("AIVERSE_PRISMA_TEMPORAL","1",1);
    setenv("AIVERSE_PRISMA_JITTER","1",1);
    setenv("AIVERSE_WEB_MAX_PIXELS","4200000",1);
    platform::AppConfig cfg; cfg.title="GENESIS"; cfg.highDpi=true; cfg.graphics="webgl2";
    platform::AppCallbacks cb;
    cb.init=[](gfx::Device& d) {
        app=std::make_unique<World>();
        if (!app->init(d)) { const std::string e="init: "+std::string(d.lastError()); pageFail(e.c_str()); return; }
        app->addCraft();
        EM_ASM({ Module['world'].started(); });
    };
    cb.frame=[](gfx::Device&,double dt) { if (app) app->frame(dt); };
    cb.shutdown=[] { app.reset(); };
    return platform::run(cfg,cb);
}
