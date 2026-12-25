// The fur of animals (Pelt.h) on a barrel with four bones: every lock stands on the skin, lies the way it should, walks with the bone
// under it, leaves eyes and bare places free, and the first locks already cover the body evenly.
//   pelt_check BODY.bin NAME OUT.bin   grows the coat of a real animal instead: tools/world/pelt_look.py makes the one and draws the other
#include "examples/world/Grain.h"
#include "examples/world/Hide.h"
#include "src/Pelage.h"
#include <cstdio>
#include <fstream>
#include <iostream>
using genesis::world::Pelt; using genesis::world::peltOf; using genesis::world::peltBone; using V=Pelt::Vertex; using F=Pelt::float3;
static int faults=0;
static void check(bool ok, const std::string& what) { if (!ok) { ++faults; std::cerr<<"fault: "<<what<<"\n"; } }

static int look(const char* from, const char* name, const char* to) {
    std::ifstream in(from,std::ios::binary); std::uint32_t n[4]; in.read(reinterpret_cast<char*>(n),16); std::vector<V> skin(n[0]); std::vector<std::uint32_t> faces(n[1]); std::vector<std::uint8_t> rough(std::size_t(n[3])*n[3]);
    in.read(reinterpret_cast<char*>(skin.data()),std::streamsize(n[0]*sizeof(V))); in.read(reinterpret_cast<char*>(faces.data()),std::streamsize(n[1]*4)); in.read(reinterpret_cast<char*>(rough.data()),std::streamsize(rough.size()));
    F far[4]; in.read(reinterpret_cast<char*>(far),48); std::vector<Pelt::Bone> bones; for (std::uint32_t i=0;i<n[2];++i) { char text[32]; F at; in.read(text,32); in.read(reinterpret_cast<char*>(&at),12); bones.push_back(peltBone(text,at,far[0],far[1])); }
    if (!in) { std::cerr<<"short file\n"; return 1; }
    Pelt pelt(peltOf(name),std::move(skin),std::move(faces),std::move(bones),{{far[2],far[3].x},{{-far[2].x,far[2].y,far[2].z},far[3].x}}); const int side=int(n[3]);
    pelt.grow(1<<20,[&](float u, float v) { const auto at=[&](float t) { return std::size_t(std::clamp(int((t-std::floor(t))*float(side)),0,side-1)); }; return rough[at(v)*std::size_t(side)+at(u)]<200; });
    std::ofstream(to,std::ios::binary).write(reinterpret_cast<const char*>(pelt.vertices.data()),std::streamsize(pelt.vertices.size()*sizeof(V))); std::cout<<pelt.vertices.size()/9<<" locks\n"; return 0;
}

int main(int argc, char** argv) {
    static_assert(sizeof(V)==48); if (argc==4) return look(argv[1],argv[2],argv[3]);
    // A barrel two metres long along z, forty centimetres in radius, a metre above the ground; the bones follow each other along it.
    constexpr int A=48, B=40; constexpr float R=.4f; std::vector<V> skin; std::vector<std::uint32_t> faces; std::vector<Pelt::Bone> bones; const char* names[4]{"pelvis","chest","neck1","nose1"};
    for (int i=0;i<4;++i) bones.push_back(peltBone(names[i],{0,1,-.75f+.5f*float(i)},{0,1,.6f},{0,1,1}));
    for (int j=0;j<=B;++j) for (int i=0;i<=A;++i) { const float a=6.2831853f*float(i)/A; V v; v.nrm={std::cos(a),std::sin(a),0}; v.pos={R*v.nrm.x,1+R*v.nrm.y,-1+2*float(j)/B}; v.uv={float(i)/A,float(j)/B}; v.joints[0]=std::uint8_t(std::min(3,j*4/B)); v.weights[0]=255; skin.push_back(v); }
    for (int j=0;j<B;++j) for (int i=0;i<A;++i) { const auto k=std::uint32_t(j*(A+1)+i); for (std::uint32_t q:{k,k+1,k+A+1,k+1,k+A+2,k+A+1}) faces.push_back(q); }
    const Pelt::Style style{.03f,.008f,12000}; const Pelt::Ball eye{{R,1,.2f},.03f}; const auto bare=[](float u, float) { return u>.5f && u<.6f; };
    Pelt pelt(style,skin,faces,bones,{eye}); int calls=0; while (!pelt.grow(500,bare)) ++calls; const auto& v=pelt.vertices; const int n=int(v.size())/Pelt::kVertices;
    check(calls>=20,"grows at once"); check(v.size()%Pelt::kVertices==0 && n>6000 && n<=style.locks,"locks: "+std::to_string(n));
    int sector[2][8][3]{}; double back=0;
    for (int i=0;i<n;++i) { const V* l=v.data()+std::size_t(i)*Pelt::kVertices; const F foot=(l[0].pos+l[1].pos)*.5f, tip=l[7].pos; const auto high=[](F p) { return std::hypot(p.x,p.y-1)-R; };
        bool finite=true; for (int k=0;k<9;++k) { const V& q=l[k]; finite=finite && std::isfinite(q.pos.x+q.pos.y+q.pos.z+q.nrm.x+q.uv.x); check(std::fabs(length(q.nrm)-1)<1e-3f,"normal"); check(q.weights[0]==255 && q.joints[0]==l[0].joints[0],"a lock hangs on two bones"); check(high(q.pos)<style.length*.95f,"stands up "+std::to_string(high(q.pos))); }
        check(finite,"not a number"); check(high(foot)<.0005f && high(foot)>-.008f,"root off the skin "+std::to_string(high(foot))); check(high(tip)>-.0015f,"tip in the body"); check(length(tip-foot)<style.length*2.1f,"too long");
        check(length(foot-eye.at)>eye.r*1.5f,"on the eye"); check(!bare(l[0].uv.x,0),"on a bare place"); check(foot.z<.52f,"on the nose"); back+=foot.z>tip.z;
        for (int part=0;part<2;++part) if (part || i<Pelt::kPack) ++sector[part][std::min(7,int((std::atan2(foot.y-1,foot.x)/6.2831853f+1)*8)%8)][std::clamp(int((foot.z+1)/.5f),0,2)]; }
    check(back>n*.97,"lies forward"); double shares[2]{double(Pelt::kPack),double(n)};
    for (auto& a:sector[0]) for (int z=0;z<3;++z) { const auto k=&a-sector[0]; const double few=a[z]/shares[0], all=sector[1][k][z]/shares[1]; check(std::fabs(few-all)<.008,"the first locks are not spread evenly: "+std::to_string(few)+" "+std::to_string(all)); }
    Pelt again(style,skin,faces,bones,{eye}); again.grow(1<<20,bare); check(again.vertices.size()==v.size() && again.vertices[777].pos.x==v[777].pos.x,"another coat the second time");
    const auto f=Pelt::faces(3); check(f.size()==63 && *std::max_element(f.begin(),f.end())==26,"faces");
    check(peltOf("lion.lioness").locks>0 && peltOf("elephant").locks==0 && peltOf("macaw").locks==0 && peltOf("deer").length<peltOf("reindeer").length,"coats by name");
    // A coat that hangs: from the flanks and the belly down past the body, never into it nor to the ground, short on the muzzle, on one bone each.
    { const auto told=genesis::world::peltIn("coat 0.10 0.03 hang 0.5 0.4 0.2"); check(told.hang==.5f && told.girth==.4f && told.low==.2f && told.points()==Pelt::kLongVertices,"a hanging coat a body names"); check(genesis::world::peltIn("coat 0.10 0.03 round").hang==0 && genesis::world::peltIn("coat 0.10 0.03 hang 90 1 1").hang==0,"hangs though it should not");
      auto own=bones; for (int i=0;i<4;++i) own[std::size_t(i)]=genesis::world::peltHang(names[i],bones[std::size_t(i)],nullptr); Pelt w(told,skin,faces,own,{eye},{{0,1,1},.4f}); w.grow(1<<20,bare); const auto& q=w.vertices; constexpr int N=Pelt::kLongVertices; const int many=int(q.size())/N; check(q.size()%N==0 && many>12000,"hanging locks: "+std::to_string(many));
      double lowest=9, flank=0, muzzle=0; int flanks=0, muzzles=0, inside=0, up=0; for (int i=0;i<many;++i) { const V* l=q.data()+std::size_t(i)*N; const F foot=(l[0].pos+l[1].pos)*.5f, tip=l[13].pos; bool finite=true; for (int k=0;k<N;++k) { finite=finite && std::isfinite(l[k].pos.x+l[k].pos.y+l[k].pos.z+l[k].nrm.x); lowest=std::min(lowest,double(l[k].pos.y)); check(l[k].joints[0]==l[0].joints[0],"a hanging lock on two bones"); }
          check(finite,"a hanging lock is not a number"); inside+=std::hypot(tip.x,tip.y-1)<R-.03f; up+=tip.y>foot.y+.12f; if (l[0].joints[0]<2 && std::fabs(foot.y-1)<.15f) { flank+=foot.y-tip.y; ++flanks; } if (l[0].joints[0]==3) { muzzle+=length(tip-foot); ++muzzles; } }
      check(flanks && flank/flanks>.15,"does not hang: "+std::to_string(flank/std::max(1,flanks))); check(muzzles && muzzle/muzzles<.09,"a long beard on the nose: "+std::to_string(muzzle/std::max(1,muzzles))); check(inside<many*.02,"tips in the body: "+std::to_string(inside)); check(up<many*.01,"stands on end: "+std::to_string(up)); check(lowest>.12,"to the ground: "+std::to_string(lowest));
      const auto g=Pelt::longFaces(2); check(g.size()==2*Pelt::kLongIndices && *std::max_element(g.begin(),g.end())==2*N-1,"faces of a hanging lock"); }
    // The colour of fur follows from the place (src/Pelage.h), and no two beasts of a kind are quite alike.
    { namespace pg=aiverse::genesis::pelage; using C=aiverse::genesis::creature::V; const C soil{.20,.14,.09}, sand{.45,.36,.24}; const pg::World sun{5772,1,soil,sand,{.06,.12,.03}}, red{3100,.8,soil,sand,{.05,.04,.06}}; pg::Home wood, snow, bare, big, spiny;
      wood.woods=true; wood.npp=1500; wood.warmC=24; snow.snow=true; snow.warmC=-14; snow.massKg=30; bare.dry=true; bare.warmC=26; bare.npp=100; big.massKg=5000; big.warmC=-14; big.snow=true; spiny.shown=true;
      double w=0, s=0, d=0, g=0, blue=0, rust=0; int turn=0; const int n=400; for (int i=0;i<n;++i) { const auto a=pg::of(sun,wood,std::uint64_t(i)), b=pg::of(sun,snow,std::uint64_t(i)), c=pg::of(sun,bare,std::uint64_t(i)), e=pg::of(sun,big,std::uint64_t(i)), r=pg::of(red,wood,std::uint64_t(i)), q=pg::of(sun,spiny,std::uint64_t(i));
          w+=pg::grey(a.back)/n; s+=pg::grey(b.back)*(b.winter<=0); turn+=b.winter>0; d+=pg::grey(c.back)/n; g+=pg::grey(e.back)/n; blue+=(r.back.z-r.back.x)/n; rust+=(a.back.x-a.back.z)/n; check(e.winter==0 && pg::grey(q.mark)>pg::grey(q.back)*1.8,"a giant turns white, or quills are not shown");
          for (const auto& o:{a,b,c,e,r,q}) for (const C& x:{o.back,o.belly,o.mark,o.dye}) check(x.x>0 && x.y>0 && x.z>0 && x.x<.9 && x.y<.9 && x.z<.9,"no colour of a hair"); check(pg::grey(a.belly)>pg::grey(a.back)*.9 && pg::grey(c.belly)>pg::grey(c.back),"a belly darker than the back"); }
      s/=std::max(1,n-turn); check(s>d*1.3 && d>w*1.5 && g<w*2 && g<.09,"snow, desert, wood, giant: "+std::to_string(s)+" "+std::to_string(d)+" "+std::to_string(w)+" "+std::to_string(g)); check(turn>n*.4 && turn<n*.7,"white in winter: "+std::to_string(turn)); check(blue>0 && rust>0,"the second pigment of a red star is not blue");
      using namespace genesis::world; Dye y; check(dyeIn("dye 0.4 0.17 0.05 0.12 0.88",y) && y.take[2]>y.take[0] && y.winter==.88f && !dyeIn("skin",y) && !dyeIn("dye 0 1 1 0 0",y),"the dye a body names");
      double low=9, high=0; int old=0, rare=0; for (int i=0;i<20000;++i) { const float size=.82f+.26f*float(i)/20000; const Paint p=paintOf(y,size), again=paintOf(y,size); check(p.tint[0]==again.tint[0] && p.grey==again.grey,"it changes its colour"); if (p.grey>.5f || p.tint[1]<.5f) { ++rare; continue; } old+=p.grey>0; low=std::min(low,double(p.tint[1])); high=std::max(high,double(p.tint[1])); }
      check(high/low>1.5 && high/low<4.5,"a herd of one colour or of all: "+std::to_string(high/low)); check(old>1500 && old<4500 && rare>80 && rare<900,"old and rare: "+std::to_string(old)+" "+std::to_string(rare)); }
    using genesis::world::Hide; using K=Hide;
    check(Hide::in("hide scales 0.012").kind==K::scales && std::fabs(Hide::in("hide scales 0.012").size-.012f)<1e-6f && Hide::in("hide skin 0.004").kind==K::skin,"a hide a body names");
    for (const char* bad:{"coat 0.05 0.01","hide","hide ","hide fur","hide wool 0.01","hide shell 0","hide shell 7","hide skin x"}) check(Hide::in(bad).kind==K::none,std::string("not a hide: ")+bad);
    check(Hide::of("elephant").kind==K::skin && Hide::of("macaw").kind==K::feathers && Hide::of("triceratops").kind==K::scales && Hide::of("tapir").kind==K::fur && Hide::of("nobody").kind==K::skin,"hides by name");
    check(Hide::in("hide leaf 0.04").kind==K::leaf && Hide::of("nox.dish").kind==K::leaf && Hide::of("nox.dish").smooth<.35f && Hide::of("lion").smooth>.4f,"the glossy leaf of a creature that is a plant is no claw");
    check(Hide::hair(.008f).size>=.0001f && Hide::hair(1).size<=.00022f,"a hair is as wide as a hair");
    check(Hide::sea("sea:Lethe:2",1,2).kind==K::fish && Hide::sea("kelp",6,20).kind==K::none && Hide::sea("moonjelly",4,.3f).kind==K::none && Hide::sea("reefshark",1,1.8f).kind==K::skin && Hide::sea("sardine",1,.2f).size<Hide::sea("sergeant",1,9).size,"hides of the sea");
    // The relief of the skin: on every side of the barrel the picture's right goes round it and its top to the back, and what has tangents of its own keeps them.
    std::vector<aiverse::render::ModelVertex> plain; for (const auto& q:skin) { plain.emplace_back(); plain.back().pos=q.pos; plain.back().nrm=q.nrm; plain.back().uv=q.uv; }
    auto lit=plain; genesis::world::grain(lit,faces,0,std::uint32_t(faces.size())); int wrong=0;
    for (const auto& q:lit) { const F t{q.tangent.x,q.tangent.y,q.tangent.z}, up=aiverse::render::cross(q.nrm,t)*q.tangent.w; wrong+=!(aiverse::render::dot(t,F{-q.nrm.y,q.nrm.x,0})>.99f && up.z<-.99f); }
    check(!wrong,"the relief lies askew at "+std::to_string(wrong)+" places"); auto own=plain; own[0].tangent={0,0,1,-1}; genesis::world::grain(own,faces,0,std::uint32_t(faces.size())); check(own[0].tangent.z==1 && own[1].tangent.x==1,"tangents of its own are lost");
    std::cout<<n<<" locks, "<<faults<<" faults\n"; return faults!=0;
}
