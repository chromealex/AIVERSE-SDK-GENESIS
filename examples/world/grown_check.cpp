// Bodies that grew (Descended.h): every living kind of a planet gets a whole skin, a place to live and movements the scene can play, the same on every run; and those of the water a line and a model for the layer under water.
//   world_grown examples/site/alien/systems.json PLANET...      the kinds of these planets
//   world_grown --bodies DIR                                    bodies of src/IntegumentTrial.h, for world_skin and world_tread
#include "../planet/Imagine.h"
#include "Census.h"
#include "FaunaTable.h"
#include "Descended.h"
#include "DescendedKept.h"
#include "DescendedSea.h"
#include "SeaKinds.h"
#include "../../src/IntegumentTrial.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <thread>
using namespace genesis; using namespace genesis::world;

namespace {
int bad=0; std::mutex one; void check(bool ok, const std::string& what) { if (ok) return; const std::lock_guard hold(one); ++bad; std::printf("FAIL %s\n",what.c_str()); }
std::string slurp(const char* p) { std::ifstream f(p); std::stringstream s; s<<f.rdbuf(); return s.str(); }
std::string object(const std::string& s, std::size_t at) { int deep=0; bool text=false; for (std::size_t i=at;i<s.size();++i) { if (text) { if (s[i]=='\\') ++i; else if (s[i]=='"') text=false; continue; } if (s[i]=='"') text=true; else if (s[i]=='{') ++deep; else if (s[i]=='}' && !--deep) return s.substr(at,i-at+1); } return {}; }

/// What the scene needs of a body: few enough faces and joints, every point on a joint, numbers that are numbers, a clip for the way it moves.
void body(const std::string& who, const made::G::Form& form, bool flies) {
    const auto m=made::G::make(form,1); const auto& b=m.body; check(b.copies.size()>=4,who+": copies"); check(b.bones.size()<=std::size_t(made::G::kJoints+1),who+": "+std::to_string(b.bones.size())+" joints");
    std::size_t before=~std::size_t(0); for (std::size_t l=0;l<b.copies.size();++l) { std::size_t faces=0; for (const auto& s:b.copies[l]) { faces+=s.faces.empty() ? std::size_t(std::max(0,s.rows-1)*std::max(0,s.cols-1)*2) : s.faces.size();
            for (const auto& p:s.points) { double sum=0; for (int k=0;k<4;++k) { sum+=p.weight[k]; if (p.weight[k]>0 && p.joint[k]>=b.bones.size()) { check(false,who+": a joint that is not there"); return; } } if (!std::isfinite(p.p.x+p.p.y+p.p.z+p.n.x+p.n.y+p.n.z) || std::fabs(sum-1)>1e-3) { check(false,who+": a point that is not a point"); return; } } }
        check(faces>0 && faces<=before,who+": copy "+std::to_string(l)+" has "+std::to_string(faces)+" faces"); if (l==0) check(faces<=30000,who+": "+std::to_string(faces)+" faces near by"); before=faces; }
    bool moves=false; for (const auto& c:b.clips) moves|=c.name==(flies ? "Fly" : "Walk") || c.name=="Walk"; check(moves,who+": does not move"); check(b.speed>0 && std::isfinite(b.speed),who+": speed");
}

/// A model of one that swims, read as Undersea.h reads it: every number in its place, every point on joints that are there, and a beat that moves it.
bool swims(const std::string& who, const aiverse::genesis::waters::Model& m) {
    const auto& b=m.bin; std::size_t at=0; bool whole=true; const auto get=[&](auto x) { if (at+sizeof x>b.size()) whole=false; else std::memcpy(&x,b.data()+at,sizeof x); at+=sizeof x; return x; }; const auto u=[&] { return get(std::uint32_t(0)); }; const auto f=[&] { return get(0.f); };
    const std::uint32_t levels=u()-256; if (!whole || levels!=4) { check(false,who+": "+std::to_string(int(levels))+" levels"); return false; } std::uint32_t points[4], faces[4], all=0; for (int l=0;l<4;++l) { points[l]=u(); faces[l]=u(); check(f()>0,who+": no size"); all+=points[l]; check(points[l]<=65535 && faces[l]>0 && (!l || faces[l]<=faces[l-1]),who+": level "+std::to_string(l)); }
    for (int l=0;l<4 && whole;++l) { at+=std::size_t(points[l])*16; for (std::uint32_t i=0;i<faces[l] && whole;++i) if (get(std::uint16_t(0))>=points[l]) { check(false,who+": a face without a point"); return false; } at+=faces[l]%2*2; }
    const int joints=int(u()), keys=int(u()); check(keys==aiverse::genesis::creature::kKeys && joints>0 && joints<=made::G::kJoints+1,who+": "+std::to_string(joints)+" joints"); if (joints<1 || joints>256 || keys<1 || keys>64) return false; const float seconds=f(); check(seconds>.02f && seconds<60,who+": a beat of "+std::to_string(seconds)+" s"); for (int i=0;i<7;++i) check(std::isfinite(f()),who+": its hide");
    std::vector<float> way; for (int i=0;i<joints*keys*8 && whole;++i) way.push_back(f()); double moved=0; for (std::size_t i=0;i<way.size();++i) { if (!std::isfinite(way[i])) { check(false,who+": a joint goes nowhere"); return false; } moved=std::max(moved,std::fabs(double(way[i])-way[i%(std::size_t(joints)*8)])); }
    for (std::uint32_t i=0;i<all && whole;++i) { double sum=0; for (int k=0;k<4;++k) { const float x=f(); if (!(x>=0 && x<float(joints))) { check(false,who+": a joint that is not there"); return false; } sum+=x-std::floor(x); } if (std::fabs(sum-1)>.02) { check(false,who+": weights of "+std::to_string(sum)); return false; } }
    check(std::isfinite(f()) && whole && at==b.size(),who+": "+std::to_string(b.size())+" bytes, read "+std::to_string(at)); check(m.width>0 && m.colour.size()==std::size_t(m.width)*std::size_t(m.height)*4 && m.relief.size()==m.colour.size(),who+": pictures"); return moved>1e-3;
}
std::string home="examples/";      // where the examples lie, from the path of systems.json
void planet_(const std::string& id, const std::string& numbers) {
    made::B::Input in; check(made::read(planet::Json(numbers),in),id+": numbers"); const auto l=made::lineage(in); made::Lineage again; const std::string file=made::keep(l); { made::Choosing c(in); while (!c.run(9001)) {} check(made::keep(c.end())==file,id+": other animals when it is chosen in pieces"); } { const std::string path=home+"world/descended/"+id+".bin"; check(slurp(path.c_str())==file,id+": examples/world/descended is older than the choosing, world_grown --keep makes it anew"); } check(made::recall(file,in,again),id+": what was kept does not open"); check(made::keep(again)==file,id+": kept another way the second time"); { auto other=in; other.seed/=2; made::Lineage none; check(!made::recall(file,other,none) && !made::recall(std::string_view(file).substr(0,file.size()/2),in,none),id+": taken for another planet"); }
    for (std::size_t i=0;i<again.kinds.size() && i<l.kinds.size();i+=9) check(made::whole(again,int(i),256).glb==made::whole(l,int(i),256).glb,id+": "+l.kinds[i].name+" comes back with another body");
    const std::string text=made::table(id,l); check(text==made::table(id,again),id+": another list the second time"); const int n=int(l.kinds.size()); check(n>=15,id+": "+std::to_string(n)+" kinds");
    const std::string all="{\"grounds\":"+object(text,text.find("{",1))+",\"planets\":{\""+id+"\":{\"kinds\":"+text.substr(text.find("\"kinds\":")+8)+"}}"; const planet::Json j(all); check(int(faunaKinds(j,id).size())==n,id+": the scene reads another number of kinds");
    std::set<std::string> names; for (const auto& k:l.kinds) names.insert(k.name); check(int(names.size())==n,id+": two kinds of one name");
    // The people of the same tree, for whoever asks: the kinds stay as they were, and it stands first among them.
    { const auto f=made::lineage(in,true); const bool land=f.kinds.size()>l.kinds.size() || (n==int(made::kShown) && f.kinds[0].name=="Народ этой земли"), sea=!land && !f.wet.empty() && f.wet[0].name=="Народ этой земли"; if (land || sea) { const auto& k=(land ? f.kinds : f.wet)[0]; check(k.name=="Народ этой земли" && k.least>=3 && k.most>=k.least,id+": its people is not the first"); body(id+": people",made::G::form(k.body,f.world),k.flies); } else check(f.kinds.size()==l.kinds.size(),id+": a people that is not there"); std::printf("%s: %s\n",id.c_str(),land ? "a people on land" : sea ? "a people in the water" : "no people"); }
    // Who of them has a place on the maps.
    auto maps=planet::imagine(numbers,256); const auto picture=[&](std::vector<std::uint8_t>& p) { planet::Picture q; q.width=128; q.height=64; q.rgb=std::move(p); return q; }; const auto s=planet::open({maps.globe,256,128,maps.relief.data(),picture(maps.life),picture(maps.ground),{},{}}); check(bool(s),id+": the ground does not open"); if (!s) return;
    auto count=census::count(text,""); for (int q=0;q<count.kSteps;++q) count.step(*s,q); const int here=int(count.living().land.size()); check(here*2>=n,id+": only "+std::to_string(here)+" of "+std::to_string(n)+" kinds have a place");
    std::atomic<int> next{0}; std::vector<std::thread> hands; for (int h=0;h<4;++h) hands.emplace_back([&] { for (int i;(i=next++)<n;) { const auto& k=l.kinds[std::size_t(i)]; try { body(id+": "+k.name,made::G::form(k.body,l.world),k.flies); } catch (const std::exception& x) { check(false,id+": "+k.name+": "+x.what()); } } }); for (auto& h:hands) h.join();
    // Those of the water: a line each that the layer under water can read, and a model.
    const std::string lines=made::waters(id,l); check(lines==made::waters(id,again),id+": other water the second time"); const life::Computed sea(lines); const int wet=int(l.wet.size()); check(wet>=5,id+": "+std::to_string(wet)+" kinds in the water"); check(int(sea.swim.size())==wet,id+": the layer reads "+std::to_string(sea.swim.size())+" of "+std::to_string(wet)+" kinds"); for (const auto& k:sea.swim) check(k.speed>=0 && k.count>0 && k.deep.to>k.deep.from && !k.m.name.empty(),id+": "+k.m.file);
    std::atomic<int> dives{0}, beats{0}; std::vector<std::thread> crew; for (int h=0;h<4;++h) crew.emplace_back([&] { for (int i;(i=dives++)<wet;) { const std::string who=id+": sea "+std::to_string(i); try { aiverse::genesis::waters::Model m; check(made::dweller(l,i,true,m),who+": no model"); beats+=swims(who,m); } catch (const std::exception& x) { check(false,who+": "+x.what()); } } }); for (auto& h:crew) h.join(); check(beats*4>=wet*3,id+": only "+std::to_string(beats)+" of "+std::to_string(wet)+" move in the water"); { aiverse::genesis::waters::Model m; check(!made::dweller(l,wet,true,m),id+": a kind that is not there"); }
    const auto o=made::whole(l,0,512); const planet::Json g(object(o.glb,20)); check(o.skin.size==512 && o.skin.colour.size()==512*512*4,id+": no pictures"); check(g.word("meshes.0.name")=="near" && g.word("materials.0.name")=="skin",id+": not the shape of a model");
    int legs=0, wings=0; for (const auto& k:l.kinds) { legs+=k.legs>1; wings+=k.flies; } std::printf("%s: %d kinds, %d have a place, %d on legs, %d on the wing, %d in the water\n",id.c_str(),n,here,legs,wings,wet);
}
}

int main(int argc, char** argv) {
    check(made::paged(12618040203273705617ull)==12618040203273705000ull && made::paged(12618040203273705000ull)==12618040203273705000ull && made::paged(9007199254740993ull)==9007199254740992ull && made::paged(700)==700 && made::paged(0)==0,"the number of a planet is not that of a page");
    if (argc>2 && std::string(argv[1])=="--bodies") { std::filesystem::create_directories(argv[2]); std::ofstream out(std::string(argv[2])+"/table.json");
        for (const auto& t:made::G::trial::kAll) { const auto m=made::G::make(t.make()); const std::string name=t.name; std::ofstream(std::string(argv[2])+"/"+name+".glb.gz",std::ios::binary)<<made::C::glb(m.body); out<<"{\"file\":\""+name+"\",\"speed\":"+std::to_string(m.body.speed)+"}\n"; } return 0; }
    // The files of DescendedKept.h: --keep DIR [systems.json] makes them, --kept DIR [systems.json] tells whether they are those of the planets.
    if (argc>2 && (std::string(argv[1])=="--keep" || std::string(argv[1])=="--kept")) { const bool make=std::string(argv[1])=="--keep"; const std::string dir=argv[2], text=slurp(argc>3 ? argv[3] : "examples/site/alien/systems.json"); if (make) std::filesystem::create_directories(dir);
        std::vector<std::pair<std::string,std::string>> todo; for (std::size_t at=0;(at=text.find("\"numbers\"",at))!=std::string::npos;) { const std::string own=object(text,text.find('{',at)); at+=9; const planet::Json j(own); if (j.word("stage")=="animals" && j.word("cast").empty()) todo.push_back({std::string(j.word("name")),own}); }
        std::atomic<std::size_t> next{0}; std::vector<std::thread> hands; for (int h=0;h<4;++h) hands.emplace_back([&] { for (std::size_t i;(i=next++)<todo.size();) { made::B::Input in; if (!made::read(planet::Json(todo[i].second),in)) { check(false,todo[i].first+": numbers"); continue; } const std::string path=dir+"/"+todo[i].first+".bin";
            if (make) { const auto l=made::lineage(in); std::ofstream(path,std::ios::binary)<<made::keep(l); std::printf("%s: %d on land, %d in the water\n",todo[i].first.c_str(),int(l.kinds.size()),int(l.wet.size())); }
            else { made::Lineage l; check(std::filesystem::exists(path) && made::recall(slurp(path.c_str()),in,l),todo[i].first+": its file is old, world_grown --keep makes it anew"); } } });
        for (auto& h:hands) h.join(); std::printf("%d planets, %d faults\n",int(todo.size()),bad); return bad!=0 || todo.empty(); }
    if (argc>1) { const std::string at=argv[1]; if (const auto k=at.rfind("site/");k!=std::string::npos) home=at.substr(0,k); }
    const std::string all=slurp(argc>1 ? argv[1] : "examples/site/alien/systems.json"); int seen=0;
    for (std::size_t at=0;(at=all.find("\"numbers\"",at))!=std::string::npos;) { const std::string own=object(all,all.find('{',at)); at+=9; const planet::Json j(own); if (j.word("stage")!="animals") continue; const std::string name(j.word("name")); bool want=argc<3; for (int i=2;i<argc;++i) want|=name==argv[i]; if (want) { ++seen; planet_(name,own); } }
    std::printf("%d planets, %d faults\n",seen,bad); return bad!=0 || !seen;
}
