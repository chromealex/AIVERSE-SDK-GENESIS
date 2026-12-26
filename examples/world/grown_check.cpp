// Bodies that grew (Descended.h): every living kind of a planet gets a whole skin, a place to live and movements the scene can play, the same on every run.
//   world_grown examples/site/alien/systems.json PLANET...      the kinds of these planets
//   world_grown --bodies DIR                                    bodies of src/IntegumentTrial.h, for world_skin and world_tread
#include "../planet/Imagine.h"
#include "Census.h"
#include "FaunaTable.h"
#include "Descended.h"
#include "../../src/IntegumentTrial.h"
#include <atomic>
#include <cstdio>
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

void planet_(const std::string& id, const std::string& numbers) {
    made::B::Input in; check(made::read(planet::Json(numbers),in),id+": numbers"); const auto l=made::lineage(in), again=made::lineage(in); const std::string text=made::table(id,l); check(text==made::table(id,again),id+": another list the second time"); const int n=int(l.kinds.size()); check(n>=15,id+": "+std::to_string(n)+" kinds");
    const std::string all="{\"grounds\":"+object(text,text.find("{",1))+",\"planets\":{\""+id+"\":{\"kinds\":"+text.substr(text.find("\"kinds\":")+8)+"}}"; const planet::Json j(all); check(int(faunaKinds(j,id).size())==n,id+": the scene reads another number of kinds");
    std::set<std::string> names; for (const auto& k:l.kinds) names.insert(k.name); check(int(names.size())==n,id+": two kinds of one name");
    // Who of them has a place on the maps.
    auto maps=planet::imagine(numbers,256); const auto picture=[&](std::vector<std::uint8_t>& p) { planet::Picture q; q.width=128; q.height=64; q.rgb=std::move(p); return q; }; const auto s=planet::open({maps.globe,256,128,maps.relief.data(),picture(maps.life),picture(maps.ground),{},{}}); check(bool(s),id+": the ground does not open"); if (!s) return;
    auto count=census::count(text,""); for (int q=0;q<count.kSteps;++q) count.step(*s,q); const int here=int(count.living().land.size()); check(here*2>=n,id+": only "+std::to_string(here)+" of "+std::to_string(n)+" kinds have a place");
    std::atomic<int> next{0}; std::vector<std::thread> hands; for (int h=0;h<4;++h) hands.emplace_back([&] { for (int i;(i=next++)<n;) { const auto& k=l.kinds[std::size_t(i)]; try { body(id+": "+k.name,made::G::form(k.body,l.world),k.flies); } catch (const std::exception& x) { check(false,id+": "+k.name+": "+x.what()); } } }); for (auto& h:hands) h.join();
    const auto o=made::whole(l,0,512); const planet::Json g(object(o.glb,20)); check(o.skin.size==512 && o.skin.colour.size()==512*512*4,id+": no pictures"); check(g.word("meshes.0.name")=="near" && g.word("materials.0.name")=="skin",id+": not the shape of a model");
    int legs=0, wings=0; for (const auto& k:l.kinds) { legs+=k.legs>1; wings+=k.flies; } std::printf("%s: %d kinds, %d have a place, %d on legs, %d on the wing\n",id.c_str(),n,here,legs,wings);
}
}

int main(int argc, char** argv) {
    if (argc>2 && std::string(argv[1])=="--bodies") { std::filesystem::create_directories(argv[2]); std::ofstream out(std::string(argv[2])+"/table.json");
        for (const auto& t:made::G::trial::kAll) { const auto m=made::G::make(t.make()); const std::string name=t.name; std::ofstream(std::string(argv[2])+"/"+name+".glb.gz",std::ios::binary)<<made::C::glb(m.body); out<<"{\"file\":\""+name+"\",\"speed\":"+std::to_string(m.body.speed)+"}\n"; } return 0; }
    const std::string all=slurp(argc>1 ? argv[1] : "examples/site/alien/systems.json"); int seen=0;
    for (std::size_t at=0;(at=all.find("\"numbers\"",at))!=std::string::npos;) { const std::string own=object(all,all.find('{',at)); at+=9; const planet::Json j(own); if (j.word("stage")!="animals") continue; const std::string name(j.word("name")); bool want=argc<3; for (int i=2;i<argc;++i) want|=name==argv[i]; if (want) { ++seen; planet_(name,own); } }
    std::printf("%d planets, %d faults\n",seen,bad); return bad!=0 || !seen;
}
