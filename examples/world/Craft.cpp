// GPU-TWIN: exempt: catalogue, placement and lifetime of Renderer3D models.
#include "Craft.h"
#include "engine/data/Json.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <unordered_map>

namespace genesis::world {
using namespace aiverse;
using planet::cross; using planet::dot; using planet::length; using planet::normalize; using planet::kPi;

namespace {
constexpr double kRad=kPi/180;
constexpr float kTile=1.44f;                        // metres of one repeat of a finish (kit.py, web_craft.py)
constexpr int kFinishes=7, kFinishMaps=3;           // mylar, the eighth, is foil of another colour
constexpr double kKeep=20;                          // seconds a model stays after it was last seen
constexpr double kPoint=1.2;                        // pixels: smaller is a point of the page

Vec north(Vec d) {
    if (std::fabs(d.y)>.9999) return cross(d,Vec{0,0,1});
    return cross(d,normalize(cross({0,1,0},d)));
}
// The same fixed "chance" as the page: an orbit whose plane nobody published always lies the same way.
double chance(const std::string& s) {
    std::uint32_t h=2166136261u;
    for (unsigned char c:s) h=(h^c)*16777619u;
    return h/4294967296.0;
}
double number(const Json& j, const char* key, double none=0) { return j[key].toDouble(none); }
std::array<double,6> six(const Json& j) {
    std::array<double,6> v{};
    for (std::size_t i=0;i<6 && i<j.size();++i) v[i]=j[i].toDouble();
    return v;
}

// Axes of the turning body from the direction of its pole: right ascension, declination, prime meridian.
struct Turn {
    Vec x,y,z; bool known=false;
    explicit Turn(const Json& pole) {
        if (pole.size()<3) return;
        const double a=pole[std::size_t(0)].toDouble()*kRad, d=pole[1].toDouble()*kRad;
        z={std::cos(d)*std::cos(a),std::cos(d)*std::sin(a),std::sin(d)};
        x={-std::sin(a),std::cos(a),0}; y=cross(z,x); known=true;
    }
    Vec operator()(Vec v) const { return {dot(v,x),dot(v,z),-dot(v,y)}; }
};

bool orbitOf(const Json& c, const std::string& id, double R, double gm, const Turn& own, Way& w) {
    const Json& path=c["path"];
    if (own.known && path["line"].size()==6) {
        const auto v=six(path["line"]);
        const Vec p=own({v[0],v[1],v[2]}), along=normalize(own({v[3],v[4],v[5]})), q=p-along*dot(p,along);
        w={length(q)*1000,-1,normalize(q),along,0};
        return true;
    }
    if (own.known && path["els"].size()==6) {
        const auto [a,e,inc,node,peri,mean]=six(path["els"]);
        const double N=node*kRad, i=inc*kRad, u=peri*kRad, m=mean*kRad;
        const Vec X{std::cos(N),std::sin(N),0}, Y{-std::sin(N)*std::cos(i),std::cos(N)*std::cos(i),std::sin(i)};
        double f=0;
        if (e<1) {
            double E=m;
            for (int k=0;k<30;++k) E-=(E-e*std::sin(E)-m)/(1-e*std::cos(E));
            f=2*std::atan(std::sqrt((1+e)/(1-e))*std::tan(E/2));
        } else {
            double H=std::asinh(m/e);
            for (int k=0;k<40;++k) H-=(e*std::sinh(H)-H-m)/(e*std::cosh(H)-1);
            f=2*std::atan(std::sqrt((e+1)/(e-1))*std::tanh(H/2));
        }
        w={a*(1-e)*1000,e,own(X*std::cos(u)+Y*std::sin(u)),own(Y*std::cos(u)-X*std::sin(u)),f};
        return true;
    }
    const double h=chance(id), g=chance(id+"g");
    if (const Json& o=c["orbit"]; o.isObject()) {
        const double low=R+number(o,"periKm")*1000, high=R+number(o,"apoKm")*1000, i=number(o,"inc")*kRad, N=h*2*kPi, u=(g-.5)*1.4;
        const Vec n{std::cos(N),0,-std::sin(N)}, t{std::sin(N)*std::cos(i),std::sin(i),std::cos(N)*std::cos(i)};
        w={low,(high-low)/(high+low),n*std::cos(u)+t*std::sin(u),t*std::cos(u)-n*std::sin(u),(g-.5)*.5};
        return true;
    }
    if (const Json& p=c["pass"]; p.isObject()) {
        const double low=R+number(p,"km")*1000, v=number(p,"kmS")*1000;
        const Vec d=p["lat"].isNumber() ? planet::direction(number(p,"lat"),number(p,"lon")) : planet::direction((h-.5)*40,g*360);
        const Vec E=normalize(cross({0,1,0},d));
        w={low,v>0 && gm>0 ? std::max(1.02,low*v*v/gm-1) : 3,d,normalize(E*(h>.5 ? 1. : -1.)+cross(d,E)*((g-.5)*.8)),0};
        return true;
    }
    return false;
}

render::mat4 matrix(const Frame& f, const Craft::Place& p, double grow) {
    render::mat4 m;
    const Vec axes[3]={p.x,p.y,p.z};
    for (int c=0;c<3;++c) for (int r=0;r<3;++r) m.at(r,c)=float(dot(f.turn[r],axes[c])*grow/f.unit);
    for (int r=0;r<3;++r) m.at(r,3)=float(dot(f.turn[r],p.at-f.eye)*grow/f.unit);
    return m;
}
} // namespace

Vec onWay(const Way& w, double f) {
    if (w.e<0) return w.low*w.lowest+w.along*(w.lowest*std::tan(f));
    const double r=w.lowest*(1+w.e)/(1+w.e*std::cos(f));
    return w.low*(r*std::cos(f))+w.along*(r*std::sin(f));
}

Craft::Craft(Want want, Read read, Height height) : want_(std::move(want)), read_(std::move(read)), height_(std::move(height)) {}

bool Craft::init(gfx::Device& device) { device_=&device; return true; }

void Craft::add(int index, double radius, double gm, const std::string& cards, bool star, bool airless) {
    Body body; body.radius=radius; body.star=star; body.airless=airless;
    const Json all=Json::parse(cards);
    const Turn own(all["pole"]);
    for (const Json& c:all["craft"].items()) {
        Item it;
        it.id=c.getStr("id"); it.live=c.getStr("live"); it.model=c.getStr("model"); it.size=number(c,"viewM",number(c,"sizeM",3));
        const std::string kind=c.getStr("kind");
        const Json& at=c["at"];
        it.passes=kind=="flyby" || (star && !at.isObject());
        if (kind=="orbiter" || it.passes) it.hasWay=orbitOf(c,it.id,radius,gm,own,it.way);
        else if (at.isObject()) {
            it.lat=number(at,"lat"); it.lon=number(at,"lon"); it.heading=number(at,"heading"); it.altitude=number(at,"altitudeKm")*1000;
            it.onGround=!(it.altitude>0);
        } else continue;
        it.direction=planet::direction(it.lat,it.lon);
        it.up=it.direction;
        if (it.hasWay || it.onGround || it.altitude>0 || !it.live.empty()) body.items.push_back(std::move(it));
    }
    bodies_[index]=std::move(body);
}

void Craft::track(const std::string& live, const Way& way) {
    for (auto& [index,body]:bodies_) for (auto& it:body.items) if (it.live==live) { it.way=way; it.hasWay=true; }
}

Craft::Item* Craft::find(int body, const std::string& id) {
    const auto b=bodies_.find(body);
    if (b==bodies_.end() || id.empty()) return nullptr;
    for (auto& it:b->second.items) if (it.id==id || it.live==id) return &it;
    return nullptr;
}

// Four points round the craft and one below it, asked once: the ground never changes under it.
bool Craft::settle(int index, const Body& body, Item& it, double reach) {
    if (it.settled) return true;
    const Vec d=it.direction, N=north(d), E=cross(N,d);
    const double r=std::clamp(reach*.3,.1,4.), R=body.radius;
    const auto at=[&](double n, double e) { return height_(index,normalize(d+N*(n/R)+E*(e/R)),.02); };
    const double c=at(0,0), n=at(r,0), s=at(-r,0), e=at(0,r), w=at(0,-r);
    if (!std::isfinite(c+n+s+e+w)) return false;
    it.ground=std::min((n+s+e+w)/4,c+.04*r);
    it.up=normalize(d+N*std::clamp((s-n)/(2*r),-.45,.45)+E*std::clamp((w-e)/(2*r),-.45,.45));
    return it.settled=true;
}

bool Craft::pose(int index, const Body& body, Item& it, const Shape* shape, Place& p) {
    p.size=shape ? shape->size : it.size; p.middle=shape ? shape->middle : 0; p.stands=it.onGround;
    if (it.hasWay) {
        const Way& w=it.way;
        p.at=onWay(w,w.anomaly);
        const Vec r=normalize(p.at)*(body.star ? -1. : 1.);
        const Vec t=w.e<0 ? w.along : normalize(w.low*-std::sin(w.anomaly)+w.along*(std::cos(w.anomaly)+w.e));
        const Vec y=normalize(r-t*dot(r,t));
        if (body.star && shape && shape->broad) { p.x=cross(t,y); p.y=t; p.z=y; }   // panels to the Sun
        else { p.x=cross(y,t); p.y=y; p.z=t; }
        return true;
    }
    if (!it.onGround && !(it.altitude>0)) return false;     // a working craft whose orbit has not come yet
    if (it.onGround && !settle(index,body,it,p.size)) return false;
    p.at=it.direction*(body.radius+(it.onGround ? it.ground : it.altitude));
    const Vec n=north(it.direction), e=cross(n,it.direction), y=it.up;
    const Vec f=n*std::cos(it.heading*kRad)+e*std::sin(it.heading*kRad);
    p.y=y; p.z=normalize(f-y*dot(f,y)); p.x=cross(y,p.z);
    return true;
}

bool Craft::place(int body, const std::string& id, Place& p) {
    Item* it=find(body,id);
    if (!it) return false;
    const auto s=shapes_.find(it->model);
    if (!pose(body,bodies_[body],*it,s!=shapes_.end() && s->second.model ? &s->second : nullptr,p)) return false;
    if (s==shapes_.end() || !s->second.model) return true;
    if (it->size<p.size) p.size=it->size;       // thin booms longer than the craft itself
    return true;
}

void Craft::aim(int body, const std::string& id) { aimBody_=body; aim_=id; }

bool Craft::finishes(gfx::Device& device) {
    if (dressed_) return true;
    bool here=true;
    const auto file=[](int i) { return "finish/"+std::to_string(i/kFinishMaps)+std::string(1,"cnr"[i%kFinishMaps])+".jpg"; };
    for (int i=0;i<kFinishes*kFinishMaps;++i) here=want_(file(i)) && here;
    if (!here) return false;
    for (int i=0;i<kFinishes*kFinishMaps;++i) {
        render::Image image; std::string bytes;
        if (!read_(file(i),bytes) || !render::decodeImage(bytes,image) || !render::uploadStandaloneImage(device,image)) image={};
        finish_.push_back(std::move(image));
    }
    return dressed_=true;
}

// kit.py leaves out what can be derived: the chart of a finish is the plane its triangle faces, one repeat in 1.44 m.
bool Craft::dress(render::Model& m, const std::string& glb, Shape& shape) {
    std::uint32_t words=0;
    if (glb.size()<20) return false;
    std::memcpy(&words,glb.data()+12,4);
    const Json doc=Json::parse(glb.substr(20,words));
    const Json& materials=doc["materials"];
    std::vector<int> finish(m.materials.size(),-1);
    for (std::size_t i=0;i<finish.size() && i<materials.size();++i) {
        const Json& x=materials[i]["extras"];
        if (!x["finish"].isNumber()) continue;
        finish[i]=int(x.getInt("finish"))%kFinishes;
        auto& mat=m.materials[i];
        const Json& tint=x["tint"];
        mat.baseColor={float(tint[std::size_t(0)].toDouble(1)),float(tint[1].toDouble(1)),float(tint[2].toDouble(1)),1};
        mat.metallic=mat.roughness=1; mat.doubleSided=true;
        const int first=int(m.images.size());
        for (int k=0;k<kFinishMaps;++k) {
            render::Image image=finish_[finish[i]*kFinishMaps+k];
            image.borrowedTexture=true;
            m.images.push_back(std::move(image));
        }
        if (!m.images[first].tex.valid()) continue;
        mat.baseTex=first; mat.normalTex=first+1; mat.mrTex=first+2;
    }
    // One mesh under one scaled node: bring it to metres. Others keep their nodes.
    std::vector<render::ModelVertex> vertices;
    std::vector<std::uint32_t> indices;
    std::vector<float> scale(m.meshes.size(),1);
    for (auto& node:m.nodes) if (node.mesh>=0 && node.s.x>0) {
        scale[node.mesh]=node.s.x;
        bool plain=false;
        for (const auto& p:m.meshes[node.mesh].primitives) plain|=finish[p.material]>=0;
        if (!plain) scale[node.mesh]=0;     // has charts of its own
        else node.s={1,1,1};
    }
    double up=0, on=0;
    for (std::size_t mesh=0;mesh<m.meshes.size();++mesh) for (auto& p:m.meshes[mesh].primitives) {
        const std::uint32_t first=std::uint32_t(vertices.size()), firstIndex=std::uint32_t(indices.size());
        const float k=scale[mesh]>0 ? scale[mesh] : 1;
        const bool chart=scale[mesh]>0 && finish[p.material]>=0;
        std::unordered_map<std::uint64_t,std::uint32_t> copies;
        for (std::uint32_t t=0;t+2<p.indexCount;t+=3) {
            const std::uint32_t* corner=&m.indices[p.firstIndex+t];
            const auto a=m.vertices[corner[0]].pos*k, b=m.vertices[corner[1]].pos*k, c=m.vertices[corner[2]].pos*k;
            const auto n=render::cross(b-a,c-a);
            const float x=std::fabs(n.x), y=std::fabs(n.y), z=std::fabs(n.z);
            up+=y; on+=z;
            const int axis=y>=x && y>=z ? 1 : x>=z ? 0 : 2;     // the side it faces
            for (int j=0;j<3;++j) {
                const std::uint64_t key=std::uint64_t(corner[j])<<2|(chart ? axis : 3);
                auto [slot,fresh]=copies.try_emplace(key,std::uint32_t(vertices.size()));
                if (fresh) {
                    auto v=m.vertices[corner[j]];
                    v.pos=v.pos*k;
                    if (chart) {
                        const render::float3 u=axis==0 ? render::float3{0,0,1} : render::float3{1,0,0};
                        const render::float3 w=axis==1 ? render::float3{0,0,1} : render::float3{0,1,0};
                        v.uv={render::dot(v.pos,u)/kTile,render::dot(v.pos,w)/kTile};
                        auto s=render::cross(w,v.nrm);
                        const float l=render::length(s);
                        s=l>1e-5f ? s*(1/l) : u;
                        const float hand=render::dot(s,u)<0 ? -1.f : 1.f;
                        v.tangent={s.x*hand,s.y*hand,s.z*hand,hand};
                    }
                    vertices.push_back(v);
                }
                indices.push_back(slot->second);
            }
        }
        p.firstVertex=first; p.vertexCount=std::uint32_t(vertices.size())-first;
        p.firstIndex=firstIndex; p.indexCount=std::uint32_t(indices.size())-firstIndex;
    }
    m.vertices=std::move(vertices); m.indices=std::move(indices);
    m.markGeometryChanged(); m.markMaterialChanged();
    m.finalize();
    m.batching.autoLod=false;       // drawn only when close; the far one is a point
    shape.broad=on>2*up;
    const auto size=m.boundsMax-m.boundsMin;
    shape.size=std::max({size.x,size.y,size.z}); shape.middle=(m.boundsMin.y+m.boundsMax.y)/2;
    return true;
}

Craft::Shape* Craft::shape(gfx::Device& device, const std::string& model) {
    Shape& s=shapes_[model];
    s.seen=now_;
    if (s.model || s.failed) return s.model ? &s : nullptr;
    ++waiting_;
    const std::string file="models/"+model+".glb";
    if (!want_(file) || !finishes(device) || loaded_) return nullptr;
    loaded_=true;
    std::string bytes;
    std::unique_ptr<render::Model> m;
    if (read_(file,bytes)) m=render::loadModel(file,read_);
    if (!m || !dress(*m,bytes,s) || !render::uploadModel(device,*m)) { s.failed=true; return nullptr; }
    s.model=std::move(m); --waiting_;
    return &s;
}

void Craft::submit(render::Renderer3D& renderer, const Frame& f) {
    const auto b=bodies_.find(f.body);
    if (now_!=f.seconds) {              // the first body of a frame
        now_=f.seconds; loaded_=false; wanted_=waiting_=0;
        for (auto s=shapes_.begin();s!=shapes_.end();)
            if (s->second.model && now_-s->second.seen>kKeep) { render::releaseModel(*device_,*s->second.model); s=shapes_.erase(s); }
            else ++s;
    }
    if (b==bodies_.end()) return;
    const double focal=f.height/2./std::tan(f.camera.fovY/2.);
    for (std::size_t i=0;i<b->second.items.size();++i) {
        Item& it=b->second.items[i];
        const bool aimed=f.body==aimBody_ && !aim_.empty() && (it.id==aim_ || it.live==aim_);
        if (it.model.empty() || (it.passes && !aimed)) continue;
        const auto known=shapes_.find(it.model);
        const Shape* have=known!=shapes_.end() && known->second.model ? &known->second : nullptr;
        // Before the ground has answered the distance comes from the radius alone.
        const Vec rough=it.hasWay ? onWay(it.way,it.way.anomaly) : it.direction*(b->second.radius+it.altitude);
        const double size=have ? have->size : it.size;
        const double about=std::max(length(rough-f.eye)-(it.onGround ? 9e3 : 0),size);
        if (!aimed && size/about*focal<kPoint) continue;
        ++wanted_;
        const Shape* s=shape(*device_,it.model);
        Place p;
        if (!s || !pose(f.body,b->second,it,s,p)) continue;
        const Vec to=p.at-f.eye;
        const double d=length(to);
        if (s->size/d*focal<kPoint) continue;
        // drawModel does not know place(): slide the whole craft along its ray instead, the picture is the same.
        const double units=d/f.unit, grow=units>kPlain ? kPlain*(1+std::log(units/kPlain))/units : 1;
        render::ModelDraw draw;
        draw.model=s->model.get();
        draw.world=matrix(f,p,grow);
        draw.persistentId=(std::uint64_t(f.body+1)<<32|i)+(std::uint64_t(0xC4AF)<<48);
        if (units>kPlain) draw.flags=render::kDrawNoCastShadow;
        renderer.drawModel(draw);
    }
}

double Craft::ready() const { return wanted_ ? 1-double(waiting_)/double(std::max(wanted_,waiting_)) : 1; }
std::size_t Craft::resident() const {
    return std::size_t(std::count_if(shapes_.begin(),shapes_.end(),[](const auto& s) { return bool(s.second.model); }));
}

void Craft::shutdown(gfx::Device& device) {
    for (auto& [name,s]:shapes_) if (s.model) render::releaseModel(device,*s.model);
    for (auto& image:finish_) if (image.tex.valid()) device.destroyTexture(image.tex);
    shapes_.clear(); finish_.clear(); dressed_=false;
}

} // namespace genesis::world
