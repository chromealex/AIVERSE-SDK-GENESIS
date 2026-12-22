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
    const double c=at(0,0), n=at(r,0), s=at(-r,0), e=at(0,r), w=at(0,-r);
    if (!std::isfinite(c+n+s+e+w)) return it.settled;
    it.ground=std::min((n+s+e+w)/4,c+.04*r);
    it.up=normalize(d+N*std::clamp((s-n)/(2*r),-.45,.45)+E*std::clamp((w-e)/(2*r),-.45,.45));
    return it.settled=true;
}

bool Craft::pose(int index, const Body& body, Item& it, const Shape* shape, Place& p) {
    p.size=shape ? shape->size : it.size; p.middle=shape ? shape->middle : 0; p.stands=it.onGround;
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
    p.at=it.direction*(body.radius+(it.onGround ? it.ground : it.altitude));
    const Vec n=north(it.direction), e=cross(n,it.direction), y=it.up;
    const Vec f=n*std::cos(it.heading*kRad)+e*std::sin(it.heading*kRad);
    p.y=y; p.z=normalize(f-y*dot(f,y)); p.x=cross(y,p.z);
    return true;
}

void Craft::marks(int index, double jd, std::vector<Mark>& out) {
    const auto b=bodies_.find(index);
    if (b==bodies_.end()) return;
    for (auto& it:b->second.items) {
        if (it.passes && !b->second.star) continue;
        fly(index,b->second,it,jd);
        if (!it.hasWay && !it.onGround && !(it.altitude>0)) continue;
        const Vec at=it.hasWay ? onWay(it.way,it.way.anomaly) : it.direction*(b->second.radius+(it.onGround ? it.ground : it.altitude));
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
        const Vec at=it.hasWay ? onWay(it.way,it.way.anomaly) : it.direction*(b->second.radius+(it.onGround ? it.ground : it.altitude));
        best=std::min(best,std::max(length(at-eye)-s->second.size*.55,.02));
    }
    return best;
}

void Craft::aim(int body, const std::string& id) { aimBody_=body; aim_=id; }

bool Craft::finishes(gfx::Device& device) {
    if (dressed_) return true;
    bool here=true;
    const auto file=[](int i) { return "finish/"+std::to_string(i/kFinishMaps)+std::string(1,"cnr"[i%kFinishMaps])+".jpg"; };
    for (int i=0;i<kFinishes*kFinishMaps;++i) here=want_(file(i))!=0 && here;
    if (!here) return false;
    for (int i=0;i<kFinishes*kFinishMaps;++i) {
        render::Image image; std::string bytes;
        if (!read_(file(i),bytes) || !render::decodeImage(bytes,image) || !render::uploadStandaloneImage(device,image)) image={};
        finish_.push_back(std::move(image));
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
    s.model=std::move(m); --waiting_;
    return &s;
}

// The craft at hand decides about the light of the models and, off the ground, about the sun's map: it is alone there.
/// How deep a place is in the shadow of its body, 0..1.
static float behind(Vec at, Vec sun, double radius) {
    const double along=dot(at,sun);
    return along<0 ? float(1-std::clamp((length(at-sun*along)/radius-.995)/.01,0.,1.)) : 0.f;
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
            const auto c=f.toScene(p.at+p.y*s.middle), v=f.torch.at*float(1/f.unit)-c; const float d=render::length(v)*float(f.unit), way=render::dot(render::normalize(c),f.torch.to);
            const float edge=std::clamp((way-f.torch.rim)/std::max(f.torch.full-f.torch.rim,1e-4f),0.f,1.f);
            light.sunDir=render::normalize(v); light.sunIntensity=1.9f*f.torch.colour.x*edge*edge*(3-2*edge)*std::min(f.torch.reach*f.torch.reach/std::max(d*d,1e-6f),2.2f);
            light.skyColor={.05f,.055f,.065f}; light.groundColor={.04f,.04f,.04f};
            return true;
        };
        if (it.onGround) {
            if (dot(it.direction,sun)<-.02 && lamp()) return;
            const float day=float(std::clamp((dot(it.direction,sun)+.1)/.4,0.,1.)), sky=body.airless ? .05f : .04f+.4f*day, low=.03f+.2f*day;
            light.sunIntensity*=float(std::clamp(dot(it.direction,sun)*12+.1,0.,1.));      // the ground hides it
            light.skyColor={sky,sky,sky};
            light.groundColor={low,low*.95f,low*.88f};
            return;
        }
        light.sunDir=f.toSceneAxis(sun);
        light.sunIntensity=1.9f*(body.star ? 1 : f.sunColor.x);     // exposed for the craft, not for the bright ground below
        const float lit=body.star ? 0.f : float(std::pow(body.radius/length(p.at),2));
        light.skyColor={.05f,.055f,.065f};
        light.groundColor={.05f+.2f*lit,.05f+.19f*lit,.055f+.17f*lit};
        if (behind(p.at,sun,body.radius)>.5f) lamp();
        if (f.altitude>s.size*8) {
            const float r=float(s.size*.62/f.unit);
            const auto c=f.toScene(p.at+p.y*s.middle);
            renderer.setShadowQuality(render::ShadowQuality::Medium);
            renderer.setShadowBounds(c-render::float3{r,r,r},c+render::float3{r,r,r});
        }
        return;
    }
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
        fly(f.body,b->second,it,f.julianDay);
        // Before the ground has answered the distance comes from the radius alone.
        const Vec rough=it.hasWay ? onWay(it.way,it.way.anomaly) : it.direction*(b->second.radius+it.altitude);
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
