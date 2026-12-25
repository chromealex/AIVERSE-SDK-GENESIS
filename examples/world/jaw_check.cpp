// The mouths of the animals without a picture (Jaw.h): everybody with a head has one, shut it changes nothing, open its lower lip goes down and the upper
// stays, no skin hangs between them, and bodies made from the numbers of a planet part along the lips painted on them.
//   jaw_check FOLDER [FOLDER ...]      folders with .glb.gz of animals
#include "BodyFile.h"
#include "Jaw.h"
#include "../../src/Bestiary.h"
#include "../../src/CreatureFile.h"
#include <cstdio>
#include <filesystem>
#include <set>

using namespace genesis; using namespace genesis::world; using namespace genesis::world::bodyfile; namespace C=aiverse::genesis::creature;

static int bad=0;
static void must(bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what.c_str()); } }

/// The finest mesh of a file with its materials, as the engine's loader gives it once palettes are joined.
static bool whole(const std::string& glb, Model& m) {
    Read r; if (!read(glb,r)) return false; m=std::move(r.m); std::uint32_t n; std::memcpy(&n,glb.data()+12,4); const planet::Json j(std::string_view(glb).substr(20,n)); const auto id=[](int i) { return std::to_string(i); };
    for (int i=0;j.has("materials."+id(i)+".name");++i) { Material q; q.name=j.word("materials."+id(i)+".name"); m.materials.push_back(q); }
    int skinned=0; for (int i=0;j.has("nodes."+id(i)+".name");++i) if (j.has("nodes."+id(i)+".mesh")) { skinned=int(j.number("nodes."+id(i)+".mesh")); break; }
    for (const auto& p:r.points) { ModelVertex v; v.pos=p.at; v.color=0xffffffffu; int left=255, most=0; for (int c=0;c<4;++c) { v.joints[c]=std::uint8_t(p.joint[c]); v.weights[c]=std::uint8_t(std::lround(p.weight[c]*255)); left-=v.weights[c]; if (v.weights[c]>v.weights[most]) most=c; } v.weights[most]=std::uint8_t(v.weights[most]+left); m.vertices.push_back(v); }
    for (std::size_t i=0;i<r.normals.size();++i) m.vertices[i].nrm=r.normals[i]; for (int f:r.faces) m.indices.push_back(std::uint32_t(f));
    MeshDef mesh; std::uint32_t point=0, face=0; for (int k=0;j.has("meshes."+id(skinned)+".primitives."+id(k)+".indices");++k) { const auto p="meshes."+id(skinned)+".primitives."+id(k)+"."; if (!j.has(p+"attributes.JOINTS_0")) continue; const auto count=[&](const std::string& a) { return std::uint32_t(j.number("accessors."+id(int(j.number(p+a)))+".count")); };
        Primitive q; q.material=int(j.number(p+"material")); q.firstVertex=point; q.vertexCount=count("attributes.POSITION"); q.firstIndex=face; q.indexCount=count("indices"); point+=q.vertexCount; face+=q.indexCount; mesh.primitives.push_back(q); }
    m.meshes.push_back(std::move(mesh)); return point==m.vertices.size() && face==m.indices.size();
}

static bool headed(const Model& m) { for (int j:m.skins[0].joints) if (m.nodes[std::size_t(j)].name=="head") return true; return false; }

static void look(Model& m, const std::string& name) {
    const auto area=[&](const Model& q) { double a=0; for (const auto& p:q.meshes[0].primitives) if (q.materials[std::size_t(p.material)].name=="skin") for (std::uint32_t i=0;i+2<p.indexCount;i+=3) { const auto at=[&](std::uint32_t k) { return q.vertices[q.indices[p.firstIndex+i+k]].pos; }; a+=double(length(cross(at(1)-at(0),at(2)-at(0))))*.5; } return a; };
    const double before=area(m); const auto parts=m.meshes[0].primitives.size(); const Jaw jaw=Jaw::make(m,name); must(jaw.node>=0,name+" has no mouth"); if (jaw.node<0) return;
    must(m.meshes[0].primitives.size()==parts+1 && m.materials[std::size_t(m.meshes[0].primitives.back().material)].name=="mouth",name+": nothing inside its mouth"); must(std::fabs(area(m)/before-1)<1e-3,name+": the shut skin has changed, "+std::to_string(area(m)/before));
    Pose pose; bindPose(m,pose); std::vector<mat4> world; const auto& skin=m.skins[0]; const auto placed=[&](const ModelVertex& v) { float3 o{0,0,0}; for (int c=0;c<4;++c) if (v.weights[c]) o=o+modelSkinJointMatrix(skin,v.joints[c],world).transformPoint(v.pos)*(v.weights[c]/255.f); return o; };
    worldMatrices(m,pose,world); double moved=0; for (const auto& v:m.vertices) { moved=std::max(moved,double(length(placed(v)-v.pos))); int sum=0; for (int c=0;c<4;++c) { sum+=v.weights[c]; must(v.joints[c]<skin.joints.size() || !v.weights[c],name+": a joint out of the skin"); } if (sum!=255) { must(false,name+": weights of "+std::to_string(sum)); break; } } must(moved<2e-3*jaw.length+1e-5,name+": shut, it moves by "+std::to_string(moved));
    // As Herd.h opens it.
    const quat own=rotationOf(world[std::size_t(jaw.node)]), back{-own.x,-own.y,-own.z,own.w}; auto& r=pose[std::size_t(jaw.node)].r; r=qnormalize(r*back*quat::axisAngle({1,0,0},jaw.wide)*own); worldMatrices(m,pose,world);
    const int lower=int(skin.joints.size())-1; double drop=0, held=0; int strings=0; const auto share=[&](const ModelVertex& v) { int s=0; for (int c=0;c<4;++c) if (v.joints[c]==lower) s+=v.weights[c]; return s; };
    for (const auto& p:m.meshes[0].primitives) for (std::uint32_t i=0;i+2<p.indexCount;i+=3) { int least=255, most=0; double ahead=1e9; for (std::uint32_t k=0;k<3;++k) { const auto& v=m.vertices[m.indices[p.firstIndex+i+k]]; const int s=share(v); least=std::min(least,s); most=std::max(most,s); const double a=((v.pos.y-jaw.at[0])*jaw.along[0]+(v.pos.z-jaw.at[1])*jaw.along[1])/jaw.length; ahead=std::min(ahead,a);
            const double way=double(length(placed(v)-v.pos)); if (s>=250 && a>.7 && a<1.3) drop=std::max(drop,way); if (!s) held=std::max(held,way); } strings+=ahead>.25 && least<25 && most>230; }
    must(drop>.3*jaw.length,name+": it hardly opens, "+std::to_string(drop/jaw.length)); must(held<1e-4,name+": the skull moves with the jaw"); must(!strings,name+": "+std::to_string(strings)+" pieces of skin hang between the lips");
}

int main(int argc, char** argv) {
    int seen=0, made=0; const std::set<std::string> dumb{"okalina.scaler","okalina.ashwing","clinker.ink","clinker.slate"};      // a head without a mouth to be seen
    for (int i=1;i<argc;++i) for (const auto& e:std::filesystem::directory_iterator(argv[i])) { std::string name=e.path().filename().string(); if (name.size()<8 || name.compare(name.size()-7,7,".glb.gz")) continue; name.resize(name.size()-7);
        Model m; const bool ok=whole(body(e.path().string()),m); must(ok,name+" cannot be read"); if (!ok || !headed(m) || dumb.contains(name)) continue; ++seen; look(m,name); }
    must(seen>50,"only "+std::to_string(seen)+" heads");
    std::set<int> heads; for (int s=1;s<40 && heads.size()<4;++s) { aiverse::genesis::bestiary::Input in; in.seed=std::uint64_t(s)*7919; auto& e=in.planet.env; e.gravity_mg=600+s*7; e.pressure_Pa=90000; e.oxygen_permille=210; e.temperature_C=15; e.light_permille=1000; e.red_permille=300; e.ocean_permille=500; e.rain_mm=900; e.carbon_ppm=400; in.planet.dayHours=24;
        for (const auto& k:aiverse::genesis::bestiary::make(in,14)) { const auto& g=k.genome; if ((g.plan!=C::Plan::walker && g.plan!=C::Plan::flyer) || g.guise || g.cover==C::Cover::chitin || g.head==C::Head::hammer || g.head==C::Head::trunk || !heads.insert(int(g.head)).second) continue;
            Model m; const std::string name="made "+std::to_string(int(g.head)); const bool ok=whole(C::glb(C::make(g,true,1)),m); must(ok,name+" cannot be read"); if (ok) { ++made; look(m,name); } } }
    must(made>=4,"only "+std::to_string(made)+" kinds of heads were made"); std::printf("%d heads open their mouths, %d made ones, %d faults\n",seen,made,bad); return bad!=0;
}
