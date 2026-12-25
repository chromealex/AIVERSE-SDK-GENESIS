// Landing sites: spacecraft and tracks at their LROC positions on the
// whole-Moon base grid.
// GPU-TWIN: exempt — presentation placement on a static mesh, no simulation.
//
// Data: docs/lunar/sites.json (tools/reproduce/lunar/sites.py). Each modelled
// object is an ECS entity with a Craft component; each track is an entity
// with a Trail. A site frame puts the chosen landing at the origin with east
// +X, outward +Y and south +Z, the same axes as the Copernicus anchor, so the
// camera, lighting and renderer work unchanged.
#pragma once
#include "Craft.h"
#include "engine/core/ECS.h"
#include "engine/data/Json.h"
#include "engine/render/Renderer3D.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>
#if defined(__APPLE__) || defined(__unix__)
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace lunar::sites {
namespace fs=std::filesystem;
namespace r=aiverse::render;
namespace gfx=aiverse::gfx;
using aiverse::World;
using aiverse::Entity;

constexpr double degree=3.14159265358979323846/180.,radius=1737400.;
struct D3 {
    double x=0,y=0,z=0;
    D3 operator+(D3 o) const { return {x+o.x,y+o.y,z+o.z}; }
    D3 operator-(D3 o) const { return {x-o.x,y-o.y,z-o.z}; }
    D3 operator*(double s) const { return {x*s,y*s,z*s}; }
    double dot(D3 o) const { return x*o.x+y*o.y+z*o.z; }
    D3 cross(D3 o) const { return {y*o.z-z*o.y,z*o.x-x*o.z,x*o.y-y*o.x}; }
    D3 unit() const { const double l=std::sqrt(dot(*this)); return {x/l,y/l,z/l}; }
};
// Planet frame of moon.glb and the base grid: +Y north pole, longitude 0 on +X.
inline D3 planet(double lat,double lon) {
    return {std::cos(lon)*std::cos(lat),std::sin(lat),-std::sin(lon)*std::cos(lat)};
}

// Components. Placement is derived from Craft and the current site frame.
struct Craft {
    craft::Kind kind;
    int mission;   // index into the mission names; a site draws its missions
    double lat,lon;
    float tilt,heading;
};
struct Trail {
    int mission;
    float width,gauge;   // one lane per wheel row; gauge 0 is a single path
    std::vector<std::array<double,2>> points;   // latitude, longitude in radians
    bool boots=false;
};
// A path pressed into the ground patch around the site, in site metres.
struct Carve {
    bool boots;
    float width,gauge;
    std::vector<std::array<float,2>> points;   // east, south
};
struct Placement { r::mat4 local; bool visible=false; };

// Exact surface of the base grid: radial ray against the same two triangles
// per cell that the flight renders (globe.i16, LDEM_16 cell centres).
class Ground {
    static constexpr int rows=2880,cols=5760;
    static constexpr size_t cells=size_t(rows)*cols,bytes=cells*sizeof(int16_t);
    std::vector<int16_t> fallback;
#if defined(__APPLE__) || defined(__unix__)
    struct Unmap {
        void operator()(int16_t* data) const noexcept { ::munmap(data,bytes); }
    };
    // Only the two pole rows and cells queried by active missions need
    // resident pages. The backing data is immutable during the flight.
    std::unique_ptr<int16_t[],Unmap> mapped;
    bool map(const fs::path& path) {
        const int fd=::open(path.c_str(),O_RDONLY);
        if (fd<0) return false;
        struct stat info{};
        void* data=MAP_FAILED;
        if (::fstat(fd,&info)==0 && S_ISREG(info.st_mode) && info.st_size==off_t(bytes))
            data=::mmap(nullptr,bytes,PROT_READ,MAP_PRIVATE,fd,0);
        ::close(fd);
        if (data==MAP_FAILED) return false;
        mapped.reset(static_cast<int16_t*>(data));
        return true;
    }
#endif
    const int16_t* samples() const {
#if defined(__APPLE__) || defined(__unix__)
        if (mapped) return mapped.get();
#endif
        return fallback.data();
    }
    double pole[2]{};
    double elevation(int i,int j) const {
        if (j<=0) return pole[0];
        if (j>=rows+1) return pole[1];
        return .5*samples()[size_t(j-1)*cols+size_t(((i%cols)+cols)%cols)];
    }
    D3 vertex(int i,int j) const {
        const double phi=j<=0 ? 90*degree : j>=rows+1 ? -90*degree : (90-(j-.5)/16.)*degree;
        const double lambda=(-180+(i+.5)/16.)*degree;
        return planet(phi,lambda)*(radius+elevation(i,j));
    }
public:
    bool load(const fs::path& path) {
        *this=Ground{};
#if defined(__APPLE__) || defined(__unix__)
        if (!map(path))
#endif
        {
            std::ifstream f(path,std::ios::binary);
            if (!f) return false;
            fallback.resize(cells);
            if (!f.read(reinterpret_cast<char*>(fallback.data()),std::streamsize(bytes)) || f.peek()!=EOF) return false;
        }
        const auto* z=samples();
        double n=0,s=0;
        for (int i=0;i<cols;++i) { n+=z[size_t(i)]; s+=z[size_t(rows-1)*cols+size_t(i)]; }
        pole[0]=.5*n/cols; pole[1]=.5*s/cols;
        return true;
    }
    // Surface point and facet normal (planet frame, metres).
    void surface(double lat,double lon,D3& point,D3& normal) const {
        const double x=(lon/degree+180)*16-.5,y=(90-lat/degree)*16+.5;
        const int i=int(std::floor(x)),j=std::clamp(int(std::floor(y)),0,rows);
        const double fx=x-i,fy=y-j;
        D3 a,b,c;
        if (fx+fy<=1) { a=vertex(i,j); b=vertex(i,j+1); c=vertex(i+1,j); }
        else { a=vertex(i+1,j); b=vertex(i,j+1); c=vertex(i+1,j+1); }
        normal=(b-a).cross(c-a).unit();
        const D3 s=planet(lat,lon);
        if (normal.dot(s)<0) normal=normal*-1;
        point=s*(normal.dot(a)/normal.dot(s));
    }
};

struct Site { std::string id,name; double lat,lon; std::vector<int> missions; };

class Sites {
    Ground ground;
    fs::path data;
    std::vector<Site> list;
    std::array<std::unique_ptr<r::Model>,size_t(craft::Kind::Count)> models;
    std::unique_ptr<r::Model> trails,overview;
    std::vector<std::string> missionNames;
    gfx::Device* device=nullptr;
    int current=-1;
    std::vector<Carve> carved;
    D3 origin,east,up,south;
    r::mat4 frame;
    bool uploaded=false;

    D3 toLocal(D3 p) const { const D3 q=p-origin; return {east.dot(q),up.dot(q),south.dot(q)}; }
    bool here(int mission) const {
        if (current<0) return false;
        const auto& m=list[size_t(current)].missions;
        return std::find(m.begin(),m.end(),mission)!=m.end();
    }
    int missionIndex(const std::string& name) {
        for (size_t i=0;i<missionNames.size();++i) if (missionNames[i]==name) return int(i);
        missionNames.push_back(name);
        return int(missionNames.size())-1;
    }
    static r::float3 f3(D3 v) { return {float(v.x),float(v.y),float(v.z)}; }

    // Ribbons for every trail of the site, in site-local metres. Tracks are
    // resampled at most 8 m apart, so they follow each 1.9 km facet. The
    // overview draws each vehicle route as one 6 m band for distant views,
    // where the true 0.2 m wheel tracks are far below a pixel.
    std::unique_ptr<r::Model> ribbons(World& ecs,bool wide) {
        auto m=std::make_unique<r::Model>();
        m->path=wide ? "genesis/lunar/routes" : "genesis/lunar/trails";
        m->batching.autoLod=false;
        m->meshes.emplace_back();
        r::Material mat;
        mat.name="Disturbed regolith";
        mat.baseColor={0,0,0,wide ? .22f : .30f};
        mat.roughness=1;
        mat.alpha=r::AlphaMode::Blend;
        mat.transparent=true;
        mat.doubleSided=true;
        mat.castShadow=false;
        m->materials.push_back(mat);
        // The base grid's vertices are float metres about 1.7e6 from the
        // anchor; their transformed surface is within about 0.3 m of the
        // exact one, so the ribbons ride just above it.
        // The globe is drawn 0.5 m below the exact plane (SitePatch.h).
        constexpr float lift=-.2f;
        ecs.each<Trail>([&](Entity,const Trail& t) {
            if (!here(t.mission) || t.points.size()<2 || (wide && t.gauge==0)) return;
            std::vector<D3> path;
            for (size_t k=0;k+1<t.points.size();++k) {
                const auto& a=t.points[k];
                const auto& b=t.points[k+1];
                D3 pa,pb,n;
                ground.surface(a[0],a[1],pa,n);
                ground.surface(b[0],b[1],pb,n);
                const int steps=std::max(1,int(std::ceil(std::sqrt((pb-pa).dot(pb-pa))/8)));
                for (int s=0;s<steps;++s) {
                    const double f=double(s)/steps;
                    D3 p;
                    ground.surface(a[0]+(b[0]-a[0])*f,a[1]+(b[1]-a[1])*f,p,n);
                    path.push_back(toLocal(p));
                }
            }
            D3 last,n;
            ground.surface(t.points.back()[0],t.points.back()[1],last,n);
            path.push_back(toLocal(last));
            // Inside the ground patch the paths are real relief, not ribbons.
            std::vector<std::vector<D3>> runs{{}};
            if (wide) runs.back()=path;
            else for (const auto& q:path) {
                if (std::max(std::abs(q.x),std::abs(q.z))<patchHalf+1) { if (!runs.back().empty()) runs.emplace_back(); }
                else runs.back().push_back(q);
            }
            for (const auto& run:runs) {
            const auto& path=run;
            if (path.size()<2) continue;
            const int lanes=t.gauge>0 && !wide ? 2 : 1;
            const double width=wide ? 6 : t.width;
            for (int lane=0;lane<lanes;++lane) {
                const double centre=lanes==2 ? (lane ? .5 : -.5)*t.gauge : 0;
                const auto first=uint32_t(m->vertices.size());
                for (size_t k=0;k<path.size();++k) {
                    D3 d=path[std::min(k+1,path.size()-1)]-path[k ? k-1 : 0];
                    d.y=0;
                    if (d.dot(d)<1e-12) d={1,0,0};
                    d=d.unit();
                    const D3 side{-d.z,0,d.x};
                    for (int e=0;e<2;++e) {
                        const D3 p=path[k]+side*(centre+(e ? .5 : -.5)*width);
                        r::ModelVertex v;
                        v.pos={float(p.x),float(p.y)+lift,float(p.z)};
                        v.nrm={0,1,0};
                        v.uv={float(k),float(e)};
                        m->vertices.push_back(v);
                    }
                }
                for (uint32_t k=0;k+1<path.size();++k) {
                    const uint32_t a=first+2*k;
                    m->indices.insert(m->indices.end(),{a,a+2,a+1,a+1,a+2,a+3});
                }
            }
            }
        });
        if (m->indices.empty()) return nullptr;
        r::Primitive prim;
        prim.vertexCount=uint32_t(m->vertices.size());
        prim.indexCount=uint32_t(m->indices.size());
        m->meshes[0].primitives.push_back(prim);
        m->nodes.emplace_back().mesh=0;
        m->finalize();
        if (!r::uploadModel(*device,*m)) return nullptr;
        return m;
    }
public:
    // Detailed published models replace the procedural ones where they exist:
    // docs/lunar/craft/<kind>.glb, baked in metres with footpads at y=0
    // (tools/reproduce/lunar/nasa_lm.py for the Apollo LM descent stage).
    static std::unique_ptr<r::Model> detailed(const fs::path& folder,craft::Kind kind) {
        craft::tex::foilDir=folder/"craft"/"foil";
        if (kind!=craft::Kind::Lm) return nullptr;
        const auto path=folder/"craft"/"lm.glb";
        if (!fs::exists(path)) return nullptr;
        auto read=[](const std::string& file,std::string& out) {
            std::ifstream in(file,std::ios::binary);
            if (!in) return false;
            in.seekg(0,std::ios::end);
            const auto length=in.tellg();
            if (length<0) return false;
            out.resize(size_t(length));
            in.seekg(0);
            return bool(in.read(out.data(),length));
        };
        std::vector<std::string> warnings;
        auto model=r::loadModel(path.string(),read,&warnings);
        if (!model || model->meshes.empty()) return nullptr;
        craft::texturize(*model);
        size_t pixels=0;
        for (const auto& image:model->images) pixels+=image.rgba.size();
        std::printf("Lunar module: %zu vertices %zu meshBytes %zu decalBytes\n",
            model->vertices.size(),model->vertices.size()*sizeof(r::ModelVertex)+model->indices.size()*sizeof(uint32_t),pixels);
        for (const auto& w:warnings) std::printf("Lunar sites: %s\n",w.c_str());
        return model;
    }
    bool init(gfx::Device& dev,World& ecs,const fs::path& folder) {
        device=&dev;
        data=folder;
        aiverse::Json doc;
        try { doc=aiverse::Json::parseFile((folder/"sites.json").string()); } catch (...) { return false; }
        for (const auto& s:doc["sites"].items())
        {
            list.push_back({s["id"].str(),s["name"].str(),s["lat"].toDouble()*degree,s["lon"].toDouble()*degree,{}});
            for (const auto& m:s["missions"].items()) list.back().missions.push_back(missionIndex(m.str()));
        }
        for (const auto& o:doc["objects"].items()) {
            craft::Kind kind;
            if (!craft::parse(o["kind"].str(),kind)) continue;
            // Apollo LMs face west, along the approach; the rest are unknown.
            uint32_t h=2166136261u;
            for (char c:o["id"].str()) h=(h^uint8_t(c))*16777619u;
            const float heading=kind==craft::Kind::Lm ? -1.5707963f : float(h%6283)/1000.f;
            ecs.add<Craft>(ecs.create(),Craft{kind,missionIndex(o["mission"].str()),o["lat"].toDouble()*degree,o["lon"].toDouble()*degree,
                                              float(o["tilt"].toDouble()*degree),heading});
        }
        for (const auto& t:doc["tracks"].items()) {
            const auto kind=t["kind"].str();
            Trail trail{missionIndex(t["mission"].str()),.55f,0,{}};
            if (kind=="lrv") { trail.width=.23f; trail.gauge=1.83f; }
            else if (kind=="lunokhod") { trail.width=.30f; trail.gauge=1.60f; }
            else if (kind=="yutu") { trail.width=.15f; trail.gauge=1.16f; }
            else if (kind=="pragyan") { trail.width=.08f; trail.gauge=.58f; }
            else if (kind=="boots") trail.boots=true;
            for (const auto& p:t["points"].items())
                trail.points.push_back({p[size_t(0)].toDouble()*degree,p[size_t(1)].toDouble()*degree});
            ecs.add<Trail>(ecs.create(),std::move(trail));
        }
        std::printf("Lunar sites: %zu sites\n",list.size());
        return !list.empty();
    }
    int count() const { return int(list.size()); }
    int active() const { return current; }
    const Site* site() const { return current>=0 ? &list[size_t(current)] : nullptr; }
    int find(const std::string& id) const {
        for (size_t i=0;i<list.size();++i) if (list[i].id==id) return int(i);
        return -1;
    }
    // World transform from the Copernicus anchor frame (planet rotation L,
    // origin `centre` metres above the reference sphere) into this site.
    const r::mat4& anchorToSite() const { return frame; }
    // Half width of the relief patch drawn around the site (SitePatch.h).
    static constexpr float patchHalf=14;
    const std::vector<Carve>& carves() const { return carved; }
    // Exact height of the base grid above the site's tangent plane at site
    // metres (east, south): curvature and the 1.9 km facets included.
    float heightAt(double x,double z) const {
        const D3 p=origin+east*x+south*z;
        const double l=std::sqrt(p.dot(p));
        const double lat=std::asin(std::clamp(p.y/l,-1.,1.)),lon=std::atan2(-p.z,p.x);
        D3 q,n;
        ground.surface(lat,lon,q,n);
        return float(toLocal(q).y);
    }

    bool select(World& ecs,int index,double anchorLat,double anchorLon,double centre) {
        for (auto* m:{&trails,&overview}) if (*m) { r::releaseModel(*device,**m); m->reset(); }
        // The global camera only needs the catalogue. Materialize meshes
        // for the active missions, retaining shared vehicle types across
        // visits. The caller has stopped all readers of the old elevation grid.
        const bool hadGround=current>=0;
        current=index;
        uploaded=false;
        std::array<bool,size_t(craft::Kind::Count)> needed{};
        ecs.each<Craft>([&](Entity,const Craft& k) {
            if (here(k.mission)) needed[size_t(k.kind)]=true;
        });
        for (size_t k=0;k<models.size();++k) if (!needed[k] && models[k]) {
            r::releaseModel(*device,*models[k]);
            models[k].reset();
        }
        if (index<0) {
            shared::Library::get().releaseCraft(*device);
            ground={};
            carved.clear();
            return true;
        }
        if (!hadGround && !ground.load(data/"v5"/"globe.i16")) return false;
        size_t activeTypes=0;
        for (size_t k=0;k<models.size();++k) if (needed[k]) {
            ++activeTypes;
            if (models[k]) continue;
            models[k]=detailed(data,craft::Kind(k));
            if (!models[k]) models[k]=craft::build(craft::Kind(k));
            if (!models[k] || !shared::Library::get().upload(*device,*models[k])) return false;
        }
        std::printf("Lunar spacecraft: %zu active model types\n",activeTypes);
        uploaded=true;
        const auto& s=list[size_t(index)];
        // Up is the facet normal under the landing, so the local ground is
        // level at the origin however steep the slope (polar sites reach 20°+).
        ground.surface(s.lat,s.lon,origin,up);
        const D3 radial=planet(s.lat,s.lon);
        east=D3{-std::sin(s.lon),0,-std::cos(s.lon)};
        east=(east-up*east.dot(up)).unit();
        south=east.cross(up);
        std::printf("Lunar site slope: %.1f deg\n",std::acos(std::min(1.,up.dot(radial)))/degree);
        // L rows map planet to anchor axes; the site matrix is B^T L^T.
        const double sa=std::sin(anchorLat),ca=std::cos(anchorLat),so=std::sin(anchorLon),co=std::cos(anchorLon);
        const D3 L[3]={{-so,0,-co},{ca*co,sa,-ca*so},{sa*co,-ca,-sa*so}};
        const D3 B[3]={east,up,south};
        double M[3][3];
        for (int a=0;a<3;++a) for (int b=0;b<3;++b)
            M[a][b]=B[a].x*L[b].x+B[a].y*L[b].y+B[a].z*L[b].z;
        // Anchor vertex q = L P - (0, R + centre, 0), so P = L^T (q + c).
        const double c=radius+centre;
        frame={};
        for (int a=0;a<3;++a) {
            for (int b=0;b<3;++b) frame.at(a,b)=float(M[a][b]);
            frame.at(a,3)=float(M[a][1]*c-B[a].dot(origin));
        }
        carved.clear();
        ecs.each<Trail>([&](Entity,const Trail& t) {
            if (!here(t.mission) || t.points.size()<2) return;
            Carve c{t.boots,t.width,t.gauge,{}};
            bool near=false;
            for (const auto& a:t.points) {
                D3 p,n;
                ground.surface(a[0],a[1],p,n);
                const D3 q=toLocal(p);
                c.points.push_back({float(q.x),float(q.z)});
                near=near || std::max(std::abs(q.x),std::abs(q.z))<patchHalf+3;
            }
            if (near) carved.push_back(std::move(c));
        });
        ecs.each<Craft>([&](Entity e,const Craft& k) {
            auto* placed=ecs.tryGet<Placement>(e);
            if (!placed) placed=&ecs.add<Placement>(e);
            placed->visible=here(k.mission);
            if (!placed->visible) return;
            D3 p,normal;
            ground.surface(k.lat,k.lon,p,normal);
            const D3 y=D3{east.dot(normal),up.dot(normal),south.dot(normal)}.unit();
            D3 fwd{std::sin(k.heading),0,std::cos(k.heading)};
            fwd=(fwd-y*fwd.dot(y)).unit();
            const D3 x=y.cross(fwd);
            r::mat4 m;
            const D3 axes[3]={x,y,fwd};
            for (int a=0;a<3;++a) {
                m.at(0,a)=float(axes[a].x); m.at(1,a)=float(axes[a].y); m.at(2,a)=float(axes[a].z);
            }
            // A craft on its side rests on its lowest corner.
            r::mat4 tip=r::mat4::rotateX(k.tilt);
            const auto& prim=models[size_t(k.kind)]->meshes[0].primitives;
            float low=0;
            if (k.tilt!=0) {
                low=1e9f;
                for (const auto& q:prim) for (int c8=0;c8<8;++c8) {
                    const r::float3 corner{c8&1 ? q.boundsMax.x : q.boundsMin.x,c8&2 ? q.boundsMax.y : q.boundsMin.y,
                                           c8&4 ? q.boundsMax.z : q.boundsMin.z};
                    low=std::min(low,tip.transformPoint(corner).y);
                }
            }
            const D3 at=toLocal(p);
            placed->local=r::mat4::translate(f3(at))*m*r::mat4::translate({0,-low,0})*tip;
        });
        trails=ribbons(ecs,false);
        overview=ribbons(ecs,true);
        return true;
    }
    void draw(World& ecs,r::Renderer3D& renderer,float units,double distance) {
        if (current<0 || !uploaded || distance>250000) return;
        const auto scale=r::mat4::scale({units,units,units});
        ecs.each<Craft,Placement>([&](Entity e,const Craft& k,const Placement& p) {
            if (!p.visible) return;
            r::ModelDraw d;
            d.model=models[size_t(k.kind)].get();
            d.persistentId=e.packed();
            d.world=scale*p.local;
            renderer.drawModel(d);
        });
        if (trails && distance>150) {   // close up the ground patch carries them as relief
            r::ModelDraw d;
            d.model=trails.get();
            d.world=scale;
            renderer.drawModel(d);
        }
        // Fade the route bands in between 300 m and 1.5 km.
        const double f=std::clamp(std::log(distance/300)/std::log(5.),0.,1.);
        if (overview && f>0) {
            r::ModelDraw d;
            d.model=overview.get();
            d.world=scale;
            d.tint.w=float(f*f*(3-2*f));
            renderer.drawModel(d);
        }
    }
    void shutdown() {
        if (!device) return;
        for (auto* m:{&trails,&overview}) if (*m) { r::releaseModel(*device,**m); m->reset(); }
        for (auto& m:models) if (m) r::releaseModel(*device,*m);
        trails.reset();
        uploaded=false;
    }
};
} // namespace lunar::sites
