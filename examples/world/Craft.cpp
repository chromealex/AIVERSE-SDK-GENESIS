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
constexpr int kCells=4, kFinishes=7, kFinishMaps=3;           // mylar, the eighth, is foil of another colour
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
// True anomaly from the mean one.
double anomaly(double e, double m) {
    if (e<1) {
        m=std::remainder(m,2*kPi);
        double E=e<.8 ? m : std::copysign(kPi*.9,m);
        for (int k=0;k<30;++k) E-=(E-e*std::sin(E)-m)/(1-e*std::cos(E));
        return 2*std::atan(std::sqrt((1+e)/(1-e))*std::tan(E/2));
    }
    double H=std::asinh(m/e);
    for (int k=0;k<40;++k) H-=(e*std::sinh(H)-H-m)/(e*std::cosh(H)-1);
    return 2*std::atan(std::sqrt((e+1)/(e-1))*std::tanh(H/2));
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
        if (pole.size()<2) return;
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
        const double f=anomaly(e,m);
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

/// Of a picture, linear.
float3 mean(const render::Image& image, bool colour) {
    double all[3]{}; std::size_t n=0;
    for (std::size_t i=0;i+3<image.rgba.size();i+=4*37) {
        for (int c=0;c<3;++c) { const double x=image.rgba[i+std::size_t(c)]/255.; all[c]+=!colour ? x : x<=.04045 ? x/12.92 : std::pow((x+.055)/1.055,2.4); }
        ++n;
    }
    const double k=n ? 1./double(n) : 0;
    return {float(all[0]*k),float(all[1]*k),float(all[2]*k)};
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

Craft::Craft(Want want, Read read, Height height, Own own)
    : want_(std::move(want)), read_(std::move(read)), height_(std::move(height)), own_(std::move(own)) {}

bool Craft::init(gfx::Device& device) { device_=&device; return true; }

void Craft::add(int index, double radius, double gm, const std::string& cards, bool star, bool airless) {
    Body body; body.radius=radius; body.star=star; body.airless=airless;
    const Json all=Json::parse(cards);
    const Turn own(all["pole"]);
    int card=-1;
    for (const Json& c:all["craft"].items()) {
        Item it; it.card=++card;
        it.id=c.getStr("id"); it.live=c.getStr("live"); it.model=c.getStr("model"); it.size=number(c,"viewM",number(c,"sizeM",3));
        const std::string kind=c.getStr("kind");
        const Json& at=c["at"];
        it.passes=kind=="flyby" || (star && !at.isObject());
        if (kind=="orbiter" || it.passes) it.hasWay=orbitOf(c,it.id,radius,gm,own,it.way);
        else if (at.isObject()) {
            it.lat=number(at,"lat"); it.lon=number(at,"lon"); it.heading=number(at,"heading"); it.altitude=number(at,"altitudeKm")*1000;
            it.onGround=!(it.altitude>0);
            if (const double tilt=number(at,"tilt"); tilt!=0 && !it.model.empty()) it.model+="@"+std::to_string(int(std::lround(tilt)));    // a shape of its own
        } else continue;
        const Json& path=c["path"];     // a silent craft of the Sun goes on along its last orbit; past a planet the moment of the card stays
        if (star && it.live.empty() && path["els"].size()==6) it.track={number(path,"jd"),1,gm,false,{six(path["els"])}};
        it.direction=planet::direction(it.lat,it.lon);
        it.up=it.direction;
        if (it.hasWay || it.onGround || it.altitude>0 || !it.live.empty()) body.items.push_back(std::move(it));
    }
    bodies_[index]=std::move(body);
}

void Craft::track(int body, const std::string& live, Track track) {
    if (track.rows.empty()) return;
    if (Item* it=find(body,live)) { it->track=std::move(track); it->tracked=0; }
}

// The nearest row of the feed carried on to the moment: Kepler, and the slow turn of node and pericentre at the Earth.
void Craft::fly(int index, const Body&, Item& it, double jd) {
    const Track& t=it.track;
    if (t.rows.empty() || it.tracked==jd) return;
    it.tracked=jd;
    const int i=int(std::clamp(std::round((jd-t.from)/t.step),0.,double(t.rows.size()-1)));
    const double dt=jd-t.from-i*t.step;
    const auto [a,e,inc,node,peri,mean]=t.rows[std::size_t(i)];
    const double n=std::sqrt(t.gm/std::pow(std::fabs(a)*1000,3))*86400, c=std::cos(inc*kRad), s=std::sin(inc*kRad);
    const double drag=t.oblate ? 1.5*1.08262668e-3*std::pow(6378.137/(a*(1-e*e)),2)*n : 0;
    const double N=node*kRad-drag*c*dt, w=peri*kRad+drag*(2-2.5*s*s)*dt;
    const Vec X{std::cos(N),std::sin(N),0}, Y{-std::sin(N)*c,std::cos(N)*c,s};
    it.way={std::fabs(a)*1000*std::fabs(1-e),e,own_(index,jd,X*std::cos(w)+Y*std::sin(w)),own_(index,jd,Y*std::cos(w)-X*std::sin(w)),
            anomaly(e,mean*kRad+n*dt)};
    it.hasWay=true;
}

Craft::Item* Craft::find(int body, const std::string& id) {
    const auto b=bodies_.find(body);
    if (b==bodies_.end() || id.empty()) return nullptr;
    for (auto& it:b->second.items) if (it.id==id || it.live==id) return &it;
    return nullptr;
}

// Four points round the craft and one below it. Near the eye asked again: finer tiles of the ground are still coming.
bool Craft::settle(int index, const Body& body, Item& it, double reach) {
    if (it.settled && !it.fine) return true;
    const Vec d=it.direction, N=north(d), E=cross(N,d);
    const double r=std::clamp(reach*.3,.1,4.), R=body.radius;
    const auto at=[&](double n, double e) { return height_(index,normalize(d+N*(n/R)+E*(e/R)),.02); };
    // The plane that lies best under wheels or feet, a ring of eight places. Down until none of them hangs in the air: a wheel sinks into the soil, it does not hover.
    double ring[8], mean=0, slopeN=0, slopeE=0; const double c=at(0,0);
    for (int i=0;i<8;++i) { const double a=i*3.14159265358979/4; ring[i]=at(r*std::cos(a),r*std::sin(a)); mean+=ring[i]/8; slopeN+=ring[i]*std::cos(a)/(4*r); slopeE+=ring[i]*std::sin(a)/(4*r); }
    if (!std::isfinite(c+mean)) return it.settled;
    slopeN=std::clamp(slopeN,-.45,.45); slopeE=std::clamp(slopeE,-.45,.45);
    double low=0; for (int i=0;i<8;++i) { const double a=i*3.14159265358979/4; low=std::min(low,ring[i]-mean-r*(slopeN*std::cos(a)+slopeE*std::sin(a))); }
    it.ground=std::min(mean+std::max(low,-.1*r),c+.04*r);
    it.up=normalize(d-N*slopeN-E*slopeE);
    return it.settled=true;
}

bool Craft::pose(int index, const Body& body, Item& it, const Shape* shape, Place& p) {
    p.size=shape ? shape->size : it.size; p.middle=shape ? shape->middle : 0; p.stands=it.onGround; p.hangs=!it.hasWay && it.altitude>0;
    if (it.hasWay) {
        const Way& w=it.way;
        p.at=onWay(w,w.anomaly);
        const Vec r=normalize(p.at);
        const Vec t=w.e<0 ? w.along : normalize(w.low*-std::sin(w.anomaly)+w.along*(std::cos(w.anomaly)+w.e));
        if (body.star) {        // panels and dishes to the Sun, whatever the way
            const Vec sun=r*-1, side=t-sun*dot(t,sun);
            const Vec s=length(side)>1e-6 ? normalize(side) : normalize(cross(sun,{0,1,.1}));
            const int face=shape ? shape->face : 2, k=face/2;
            Vec axes[3];
            axes[k]=face%2 ? sun*-1 : sun; axes[(k+1)%3]=s; axes[(k+2)%3]=cross(axes[k],s);
            p.x=axes[0]; p.y=axes[1]; p.z=axes[2];
            return true;
        }
        p.y=normalize(r-t*dot(r,t)); p.z=t; p.x=cross(p.y,t);
        return true;
    }
    if (!it.onGround && !(it.altitude>0)) return false;     // a working craft whose orbit has not come yet
    if (it.onGround) settle(index,body,it,p.size);     // until it answers, the mean height will do for a camera on its way
    p.at=it.direction*(body.radius+(it.onGround ? it.ground : rise(index,it)));
    const Vec n=north(it.direction), e=cross(n,it.direction), y=it.up;
    const Vec f=n*std::cos(it.heading*kRad)+e*std::sin(it.heading*kRad);
    p.y=y; p.z=normalize(f-y*dot(f,y)); p.x=cross(y,p.z);
    return true;
}

double Craft::rise(int body, const Item& it) const { return it.altitude+(level ? level(body,it.direction) : 0); }

void Craft::marks(int index, double jd, std::vector<Mark>& out) {
    const auto b=bodies_.find(index);
    if (b==bodies_.end()) return;
    for (auto& it:b->second.items) {
        if (it.passes && !b->second.star) continue;
        fly(index,b->second,it,jd);
        if (!it.hasWay && !it.onGround && !(it.altitude>0)) continue;
        const Vec at=it.hasWay ? onWay(it.way,it.way.anomaly) : it.direction*(b->second.radius+(it.onGround ? it.ground : rise(index,it)));
        out.push_back({it.card,at,it.hasWay ? &it.way : nullptr,it.size,!it.live.empty(),&it.id,&it.live});
    }
}

bool Craft::place(int body, const std::string& id, double jd, Place& p) {
    Item* it=find(body,id);
    if (!it) return false;
    fly(body,bodies_[body],*it,jd);
    const auto s=shapes_.find(it->model);
    if (!pose(body,bodies_[body],*it,s!=shapes_.end() && s->second.model ? &s->second : nullptr,p)) return false;
    if (s==shapes_.end() || !s->second.model) return true;
    if (it->size<p.size) p.size=it->size;       // thin booms longer than the craft itself
    return true;
}

// Only what is drawn as a model can be come close to.
double Craft::nearest(int index, Vec eye, double jd) {
    double best=1e300;
    const auto b=bodies_.find(index);
    if (b==bodies_.end()) return best;
    for (auto& it:b->second.items) {
        const auto s=shapes_.find(it.model);
        if (s==shapes_.end() || !s->second.model || (it.passes && !(index==aimBody_ && it.id==aim_))) continue;
        fly(index,b->second,it,jd);
        const Vec at=it.hasWay ? onWay(it.way,it.way.anomaly) : it.direction*(b->second.radius+(it.onGround ? it.ground : rise(index,it)));
        best=std::min(best,std::max(length(at-eye)-s->second.size*.55,.02));
    }
    return best;
}

double Craft::huddle(int index, Vec eye, double jd, double within, Vec& middle) {
    double radius=0;
    const auto b=bodies_.find(index);
    if (b==bodies_.end()) return 0;
    for (auto& it:b->second.items) {
        const auto s=shapes_.find(it.model);
        if (s==shapes_.end() || !s->second.model || (it.passes && !(index==aimBody_ && it.id==aim_))) continue;
        fly(index,b->second,it,jd);
        Place p; if (!pose(index,b->second,it,&s->second,p)) continue;
        const Vec at=p.at+p.y*s->second.middle; const double r=s->second.size*.75;     // half the diagonal of a flat box, and some more
        if (length(p.at-eye)-s->second.size*.55>=within) continue;
        if (!(radius>0)) { middle=at; radius=r; continue; }
        const Vec way=at-middle; const double far=length(way);
        if (far+r<=radius) continue;
        if (far+radius<=r) { middle=at; radius=r; continue; }
        const double both=(far+r+radius)*.5; middle=middle+way*((both-radius)/far); radius=both;
    }
    return radius;
}

double Craft::touch(int body, const std::string& id, Vec eye, Vec dir) {
    const Item* it=find(body,id); if (!it) return NAN;
    const auto s=shapes_.find(it->model); if (s==shapes_.end() || !s->second.model || s->second.skin.empty()) return NAN;
    double best=-1;
    const auto wide=[](float3 v) { return Vec{v.x,v.y,v.z}; };
    for (const auto& t:s->second.skin) {
        const Vec a=wide(t.a), u=wide(t.b)-a, v=wide(t.c)-a, p=cross(dir,v); const double det=dot(u,p); if (std::fabs(det)<1e-12) continue;
        const Vec o=eye-a; const double x=dot(o,p)/det; if (x<0 || x>1) continue;
        const Vec q=cross(o,u); const double y=dot(dir,q)/det; if (y<0 || x+y>1) continue;
        const double z=dot(v,q)/det; if (z>1e-3 && (best<0 || z<best)) best=z;
    }
    return best;
}

void Craft::aim(int body, const std::string& id) { aimBody_=body; aim_=id; }

/// The card has the picture now: its pixels in the heap, a hundred megabytes of a rover, are of no more use.
static void spare(render::Image& image) { if (image.tex.valid()) { std::vector<std::uint8_t>().swap(image.rgba); image.sharedRgba.reset(); } }

bool Craft::finishes(gfx::Device& device) {
    if (dressed_) return true;
    bool here=true;
    const auto file=[](int i) { return "finish/"+std::to_string(i/kFinishMaps)+std::string(1,"cnr"[i%kFinishMaps])+".jpg"; };
    for (int i=0;i<kFinishes*kFinishMaps;++i) here=want_(file(i))!=0 && here;
    if (!here) return false;
    for (int i=0;i<kFinishes*kFinishMaps;++i) {
        render::Image image; std::string bytes;
        const bool good=read_(file(i),bytes) && render::decodeImage(bytes,image);
        if (good) means_.push_back(mean(image,i%kFinishMaps==0)); else means_.push_back({.5f,.5f,.5f});
        if (!good || !render::uploadStandaloneImage(device,image)) image={};
        spare(image); finish_.push_back(std::move(image));
    }
    return dressed_=true;
}

// kit.py leaves out what can be derived: the chart of a finish is the plane its triangle faces, one repeat in 1.44 m.
bool Craft::dress(render::Model& m, const std::string& glb, Shape& shape, double tilt) {
    std::uint32_t words=0;
    if (glb.size()<20) return false;
    std::memcpy(&words,glb.data()+12,4);
    const Json doc=Json::parse(glb.substr(20,words));
    const Json& materials=doc["materials"];
    std::vector<int> finish(m.materials.size(),-1);
    for (auto& mat:m.materials) mat.occlusionTex=-1;      // no painted shade: the light of the scene makes its own
    for (std::size_t i=0;i<finish.size() && i<materials.size();++i) {
        const Json& x=materials[i]["extras"];
        if (!x["finish"].isNumber()) continue;
        finish[i]=int(x.getInt("finish"))%kFinishes;
        auto& mat=m.materials[i];
        const Json& tint=x["tint"];
        mat.baseColor={float(tint[std::size_t(0)].toDouble(1)),float(tint[1].toDouble(1)),float(tint[2].toDouble(1)),1};
        mat.metallic=mat.roughness=1; mat.doubleSided=true;
        if (finish[i]==kCells) mat.metallic=.35f;       // the glass has no sky to mirror here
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
    double up=0, on=0, cells[6]={};
    struct Box { render::float3 lo{1e9f,1e9f,1e9f}, hi{-1e9f,-1e9f,-1e9f}; };
    std::vector<Box> boxes(m.materials.size());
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
            if (p.material>=0) for (const auto& v:{a,b,c}) {
                Box& box=boxes[p.material];
                box.lo={std::min(box.lo.x,v.x),std::min(box.lo.y,v.y),std::min(box.lo.z,v.z)};
                box.hi={std::max(box.hi.x,v.x),std::max(box.hi.y,v.y),std::max(box.hi.z,v.z)};
            }
            if (p.material>=0 && finish[p.material]==kCells) {
                const float side[3]={n.x,n.y,n.z};
                for (int k=0;k<3;++k) cells[k*2+(side[k]<0)]+=std::fabs(side[k]);
            }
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
    // A painted one keeps its node, which also moves it: to lean it over, everything has to be in metres.
    if (tilt!=0) for (auto& node:m.nodes) if (node.mesh>=0) {
        for (const auto& p:m.meshes[node.mesh].primitives) for (std::uint32_t i=0;i<p.vertexCount;++i) {
            auto& v=vertices[p.firstVertex+i].pos; v={v.x*node.s.x+node.t.x,v.y*node.s.y+node.t.y,v.z*node.s.z+node.t.z};
        }
        node.s={1,1,1}; node.t={0,0,0};
    }
    // One that has fallen lies over towards its heading: its lowest point on the ground, its middle over the spot.
    if (tilt!=0) {
        const float cs=float(std::cos(tilt*kRad)), sn=float(std::sin(tilt*kRad));
        render::float3 lo{1e9f,1e9f,1e9f}, hi{-1e9f,-1e9f,-1e9f};
        const auto turn=[&](float& y, float& z) { const float was=y; y=was*cs-z*sn; z=was*sn+z*cs; };
        for (auto& v:vertices) {
            turn(v.pos.y,v.pos.z); turn(v.nrm.y,v.nrm.z); turn(v.tangent.y,v.tangent.z);
            lo={std::min(lo.x,v.pos.x),std::min(lo.y,v.pos.y),std::min(lo.z,v.pos.z)};
            hi={std::max(hi.x,v.pos.x),std::max(hi.y,v.pos.y),std::max(hi.z,v.pos.z)};
        }
        const render::float3 off{(lo.x+hi.x)/2,lo.y,(lo.z+hi.z)/2};
        for (auto& v:vertices) v.pos=v.pos-off;
    }
    // The rays between the craft and its ground see a colour a triangle.
    for (std::size_t mesh=0;mesh<m.meshes.size();++mesh) for (const auto& p:m.meshes[mesh].primitives) {
        if (p.material<0) continue;
        const auto& mat=m.materials[std::size_t(p.material)]; const int own=finish[std::size_t(p.material)];
        const float3 tint{mat.baseColor.x,mat.baseColor.y,mat.baseColor.z};
        render::mat4 place; if (scale[mesh]<=0) for (std::size_t n=0;n<m.nodes.size();++n) if (m.nodes[n].mesh==int(mesh)) { place=m.bindWorld[n]; break; }
        const auto texel=[&](int image, render::float2 uv, bool colour) {
            const auto* t=image>=0 && image<int(m.images.size()) ? &m.images[std::size_t(image)] : nullptr;
            if (!t || t->width<1 || t->rgba.size()<std::size_t(t->width)*std::size_t(t->height)*4) return float3{1,1,1};
            const auto at=[](float x, int n) { return std::size_t(std::clamp(int((x-std::floor(x))*float(n)),0,n-1)); };
            const auto* q=&t->rgba[(at(uv.y,t->height)*std::size_t(t->width)+at(uv.x,t->width))*4];
            const auto f=[&](int c) { const float x=q[c]/255.f; return colour ? x*x : x; };
            return float3{f(0),f(1),f(2)};
        };
        std::map<int,std::uint32_t> known;
        for (std::uint32_t t=0;t+2<p.indexCount;t+=3) {
            const auto &a=vertices[indices[p.firstIndex+t]], &b=vertices[indices[p.firstIndex+t+1]], &c=vertices[indices[p.firstIndex+t+2]];
            const auto A=place.transformPoint(a.pos), B=place.transformPoint(b.pos), C=place.transformPoint(c.pos), n=render::cross(B-A,C-A);
            if (render::dot(n,n)<1e-8f) continue;           // half a square centimetre: no ray finds less
            float3 colour; float metal=mat.metallic;
            if (own>=0) { colour=means_[std::size_t(own*kFinishMaps)]; metal*=means_[std::size_t(own*kFinishMaps+2)].z; }
            else { const render::float2 uv{(a.uv.x+b.uv.x+c.uv.x)/3,(a.uv.y+b.uv.y+c.uv.y)/3}; colour=texel(mat.baseTex,uv,true); metal*=texel(mat.mrTex,uv,false).z; }
            const float k=1-.35f*std::clamp(metal,0.f,1.f);     // metal gives light back too, only not to all sides alike
            colour={std::clamp(colour.x*tint.x*k,0.f,1.f),std::clamp(colour.y*tint.y*k,0.f,1.f),std::clamp(colour.z*tint.z*k,0.f,1.f)};
            const int shade=int(colour.x*15+.5f)*256+int(colour.y*15+.5f)*16+int(colour.z*15+.5f);
            const auto [at,fresh]=known.try_emplace(shade,std::uint32_t(shape.albedos.size()));
            if (fresh) shape.albedos.push_back(colour);
            shape.skin.push_back({A,B,C,at->second});
        }
    }
    m.vertices=std::move(vertices); m.indices=std::move(indices);
    m.markGeometryChanged(); m.markMaterialChanged();
    m.finalize();
    m.batching.autoLod=false;       // drawn only when close; the far one is a point
    shape.broad=on>2*up;
    // The side with the solar cells: it looks at the Sun on a craft that goes round the Sun.
    int best=int(std::max_element(cells,cells+6)-cells);
    if (cells[best]<=1.2*cells[best^1]) {       // closed plates: the side on which they stand out of the frame below
        const int k=best/2;
        const auto at=[](const render::float3& v,int i) { return i==0 ? v.x : i==1 ? v.y : v.z; };
        best=shape.broad ? 4 : 2;
        for (std::size_t c=0;c<boxes.size();++c) if (finish[c]==kCells) for (std::size_t o=0;o<boxes.size();++o) {
            const Box &p=boxes[c], &q=boxes[o];
            if (finish[o]==kCells || q.hi.x<q.lo.x || p.hi.x<p.lo.x) continue;
            bool same=true;
            for (int i=0;i<3;++i) if (i!=k) {
                const float slack=.03f*(at(p.hi,i)-at(p.lo,i));
                same&=std::fabs(at(p.lo,i)-at(q.lo,i))<slack && std::fabs(at(p.hi,i)-at(q.hi,i))<slack;
            }
            if (same) best=k*2+(at(p.lo,k)+at(p.hi,k)<at(q.lo,k)+at(q.hi,k));
        }
    }
    shape.face=best;
    const auto size=m.boundsMax-m.boundsMin;
    shape.size=std::max({size.x,size.y,size.z}); shape.middle=(m.boundsMin.y+m.boundsMax.y)/2;
    double all=0, out=0, high=0;
    for (const auto& t:shape.skin) {
        const auto c=(t.a+t.b+t.c)*(1/3.f), n=render::cross(t.b-t.a,t.c-t.a); const double area=std::sqrt(double(render::dot(n,n)));
        all+=area; out+=area*(double(c.x)*c.x+double(c.z)*c.z); high+=area*c.y;
    }
    if (all>0) { shape.wide=std::sqrt(2*out/all); shape.mean=high/all; }
    return true;
}

Craft::Shape* Craft::shape(gfx::Device& device, const std::string& model) {
    Shape& s=shapes_[model];
    s.seen=now_;
    if (s.model || s.failed) return s.model ? &s : nullptr;
    ++waiting_;
    const auto mark=model.find('@');
    const std::string file="models/"+model.substr(0,mark)+".glb";
    const int here=want_(file);
    if (here<0) { s.failed=true; --waiting_; return nullptr; }
    if (!here || !finishes(device) || loaded_) return nullptr;
    loaded_=true;
    std::string bytes;
    std::unique_ptr<render::Model> m;
    if (read_(file,bytes)) m=render::loadModel(file,read_);
    if (!m || !dress(*m,bytes,s,mark==std::string::npos ? 0 : std::atof(model.c_str()+mark+1)) || !render::uploadModel(device,*m)) { s.failed=true; --waiting_; return nullptr; }
    for (auto& image:m->images) spare(image);
    s.model=std::move(m); --waiting_;
    return &s;
}

void Craft::foot(int index, const Frame& f, float4 out[2]) {
    out[0]=out[1]={};
    const auto b=bodies_.find(index);
    if (b==bodies_.end()) return;
    double best=600;
    for (auto& it:b->second.items) {
        const auto s=shapes_.find(it.model);
        if (!it.onGround || !it.settled || s==shapes_.end() || !s->second.model) continue;
        Place p; if (!pose(index,b->second,it,&s->second,p)) continue;
        const Vec to=p.at-f.eye; const double d=length(to);
        if (d>=best) continue;
        best=d; const auto at=f.toSceneAxis(to);
        out[0]={at.x,at.y,at.z,float(s->second.wide)}; out[1]={float(s->second.mean),0,0,0};
    }
}

// The craft at hand decides about the light of the models and, off the ground, about the sun's map: it is alone there.
/// How deep a place is in the shadow of its body, 0..1.
static float behind(Vec at, Vec sun, double radius) {
    const double along=dot(at,sun);
    return along<0 ? float(1-std::clamp((length(at-sun*along)/radius-.995)/.01,0.,1.)) : 0.f;
}

// The rays between the craft at hand and its ground: traced once in metres and axes of the scene, which near it do not turn.
void Craft::glow(int index, const Body& body, const Item& it, std::size_t number, const Shape& s, const Place& p, const Frame& f, const Daylight::Light& l) {
    glows_=false;
    if (tracing_<=0 || s.skin.empty() || !it.settled || length(p.at-f.eye)>s.size*20) return;
    const std::uint64_t key=(std::uint64_t(index+1)<<32)|(number+1);
    const auto scene=[&](Vec v) { return float3{float(dot(f.turn[0],v)),float(dot(f.turn[1],v)),float(dot(f.turn[2],v))}; };
    if (key!=standing_ || length(p.at-stood_)>s.size*.01) { standing_=key; stood_=p.at; since_=f.seconds; }       // the ground under it still gets its details
    const bool other=!bounce_.holds(key), moved=length(foot_-p.at)>s.size*.01 || dot(east_,f.turn[0])<.9998;
    if (other || (moved && f.seconds-since_>.5)) {
        Bounce::Thing t; t.triangles=s.skin; t.albedos=s.albedos;
        const float3 x=scene(p.x), y=scene(p.y), z=scene(p.z);
        t.low={1e9f,1e9f,1e9f}; t.high={-1e9f,-1e9f,-1e9f};
        for (auto& q:t.triangles) for (auto* v:{&q.a,&q.b,&q.c}) {
            *v=x*v->x+y*v->y+z*v->z;
            t.low={std::min(t.low.x,v->x),std::min(t.low.y,v->y),std::min(t.low.z,v->z)}; t.high={std::max(t.high.x,v->x),std::max(t.high.y,v->y),std::max(t.high.z,v->z)};
        }
        const Vec d=it.direction, N=north(d), E=cross(N,d);
        constexpr int kKnots=17; std::array<float3,kKnots*kKnots> knots;
        for (int j=0;j<kKnots;++j) for (int i=0;i<kKnots;++i) {
            const auto far=[&](int k) { const double t=2.*k/(kKnots-1)-1; return t*std::fabs(t)*s.size*4; };
            const double n=far(j), e=far(i); const Vec to=normalize(d+N*(n/body.radius)+E*(e/body.radius)); const double h=height_(index,to,.02);
            knots[std::size_t(j*kKnots+i)]=scene(to*(body.radius+(std::isfinite(h) ? h : it.ground))-p.at);
        }
        t.albedos.push_back(under_[index].soil); const auto soil=std::uint32_t(t.albedos.size()-1);
        for (int j=0;j+1<kKnots;++j) for (int i=0;i+1<kKnots;++i) {
            const auto k=std::size_t(j*kKnots+i);
            t.triangles.push_back({knots[k],knots[k+1],knots[k+kKnots],soil}); t.triangles.push_back({knots[k+1],knots[k+kKnots+1],knots[k+kKnots],soil});
        }
        if (!bounce_.take(*device_,key,std::move(t))) { broken_=true; tracing_=0; return; }
        foot_=p.at; east_=f.turn[0];
    }
    bounce_.shine(f.sun,l.sun,l.sky);
    bounce_.trace(tracing_);
    glows_=true;
}

void Craft::light(render::Renderer3D& renderer, const Frame& f) {
    const auto b=bodies_.find(f.body);
    if (b==bodies_.end()) return;
    const Body& body=b->second;
    for (Item& it:b->second.items) {
        const auto known=shapes_.find(it.model);
        if (known==shapes_.end() || !known->second.model) continue;
        const Shape& s=known->second;
        Place p;
        fly(f.body,body,it,f.julianDay);
        if (!pose(f.body,body,it,&s,p)) continue;
        const double d=length(p.at-f.eye);
        if (d>s.size*60) continue;
        auto& light=renderer.lighting;
        const Vec sun=body.star ? normalize(p.at)*-1 : f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z);
        // The engine has one lamp for its models: in the dark the searchlight takes the place of the star, shadows and all.
        const auto lamp=[&] {
            if (!f.torch.on() || body.star) return false;
            const auto c=f.toScene(p.at+p.y*s.middle);       // the model is lit as a whole
            light.sunDir=render::normalize(f.torch.at*float(1/f.unit)-c); light.sunIntensity=1.9f*f.torch.colour.x*float(f.torch.beam(c*float(f.unit)));
            light.skyColor={.05f,.055f,.065f}; light.groundColor={.04f,.04f,.04f};
            return true;
        };
        if (it.onGround) {
            if (dot(it.direction,sun)<-.02 && lamp()) return;
            const Under& u=under_[f.body];
            const double high=dot(it.direction,sun);
            const auto l=day_.at(u.air,u.airy,f.sunColor,high);
            glow(f.body,body,it,std::size_t(&it-b->second.items.data()),s,p,f,l);
            const float up=float(std::max(high,0.)), left=glows_ ? 1-.85f*bounce_.ready() : 1.f;     // what is traced must not come twice; a rest is for the metals, which mirror only this
            light.sunIntensity=1; light.sunColor=authored(l.sun);
            light.skyColor=authored(l.sky);
            light.groundColor=authored({u.soil.x*(l.sun.x*up+l.sky.x)*left,u.soil.y*(l.sun.y*up+l.sky.y)*left,u.soil.z*(l.sun.z*up+l.sky.z)*left});
            return;
        }
        light.sunDir=f.toSceneAxis(sun);
        light.sunIntensity=1.9f*(body.star ? 1 : f.sunColor.x);     // exposed for the craft, not for the bright ground below
        light.sunColor=authored({1,.985f,.96f});
        const float lit=body.star ? 0.f : float(std::pow(body.radius/length(p.at),2));
        light.skyColor={.05f,.055f,.065f};
        light.groundColor={.05f+.2f*lit,.05f+.19f*lit,.055f+.17f*lit};
        if (behind(p.at,sun,body.radius)>.5f) lamp();
        if (f.altitude>s.size*8) {
            const float r=float(s.size*.62/f.unit);
            const auto c=f.toScene(p.at+p.y*s.middle);
            renderer.setShadowQuality(render::ShadowQuality::Medium); shaded_=true;
            renderer.setShadowBounds(c-render::float3{r,r,r},c+render::float3{r,r,r});
        }
        return;
    }
}

void Craft::tend(double seconds) {
    if (now_==seconds || !device_) return;
    now_=seconds; loaded_=false; wanted_=waiting_=0;
    for (auto s=shapes_.begin();s!=shapes_.end();)
        if (s->second.model && now_-s->second.seen>keep_) { render::releaseModel(*device_,*s->second.model); s=shapes_.erase(s); }
        else ++s;
    if (keep_<20 && dressed_ && !resident()) strip(*device_);
}

void Craft::submit(render::Renderer3D& renderer, const Frame& f) {
    const auto b=bodies_.find(f.body);
    tend(f.seconds);
    if (b==bodies_.end()) return;
    if (glows_ && int(standing_>>32)==f.body+1) bounce_.attach(renderer,f.toScene(foot_),f.unit);
    const double focal=f.height/2./std::tan(f.camera.fovY/2.);
    for (std::size_t i=0;i<b->second.items.size();++i) {
        Item& it=b->second.items[i];
        const bool aimed=f.body==aimBody_ && !aim_.empty() && (it.id==aim_ || it.live==aim_);
        if (it.model.empty() || (it.passes && !aimed)) continue;
        const auto known=shapes_.find(it.model);
        const Shape* have=known!=shapes_.end() && known->second.model ? &known->second : nullptr;
        fly(f.body,b->second,it,f.julianDay);
        // Before the ground has answered the distance comes from the radius alone.
        const Vec rough=it.hasWay ? onWay(it.way,it.way.anomaly) : it.direction*(b->second.radius+rise(f.body,it));
        const double size=have ? have->size : it.size;
        it.fine=it.onGround && length(rough-f.eye)<2e4;
        const double about=std::max(length(rough-f.eye)-(it.onGround ? 9e3 : 0),size);
        if (!aimed && size/about*focal<kPoint) continue;
        ++wanted_;
        const Shape* s=shape(*device_,it.model);
        Place p;
        if (!s || !pose(f.body,b->second,it,s,p) || (it.onGround && !it.settled)) continue;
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
        // The body stands between the craft and the Sun: what is left is the light of its edge.
        if (!b->second.star && !it.onGround) {
            const Vec sun=f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z);
            const float hid=behind(p.at,sun,b->second.radius), dark=f.torch.on() && hid>.5f ? 0.f : hid*.85f;
            draw.tint={1-dark,1-dark,1-dark,1};
        }
        // At the 460 C of Venus white paint has long been baked brown and dusted over: as white as at the start it glared on that dark ground.
        if (it.onGround && under_[f.body].air.hot.x>.005f) draw.tint={.40f,.355f,.31f,1};
        renderer.drawModel(draw);
    }
}

double Craft::ready() const { return wanted_ ? 1-double(waiting_)/double(std::max(wanted_,waiting_)) : 1; }
std::size_t Craft::resident() const {
    return std::size_t(std::count_if(shapes_.begin(),shapes_.end(),[](const auto& s) { return bool(s.second.model); }));
}

void Craft::strip(gfx::Device& device) {
    for (auto& image:finish_) if (image.tex.valid()) device.destroyTexture(image.tex);
    finish_.clear(); means_.clear(); dressed_=false;
}

void Craft::shutdown(gfx::Device& device) {
    for (auto& [name,s]:shapes_) if (s.model) render::releaseModel(device,*s.model);
    strip(device);
    bounce_.drop();
    shapes_.clear();
}

} // namespace genesis::world
