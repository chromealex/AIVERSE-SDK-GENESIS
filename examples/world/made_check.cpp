// The animals a planet's numbers give (Made.h), on the ground those numbers give: many kinds, each of them met somewhere on it, bodies that
// the scene can open, the same twice.
//   c++ -std=c++20 -O2 -I. examples/world/made_check.cpp examples/planet/Open.cpp -o made_check && ./made_check examples/site/alien/systems.json [NAME]
#include "Census.h"
#include "FaunaTable.h"
#include "Made.h"
#include "SeaMade.h"
#include "../planet/Imagine.h"
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <thread>

using namespace genesis;
using namespace genesis::world;

namespace {
std::string slurp(const char* p) { std::ifstream f(p); std::stringstream s; s<<f.rdbuf(); return s.str(); }
/// The object that begins at `at`, whole.
std::string object(const std::string& s, std::size_t at) { int deep=0; bool text=false; for (std::size_t i=at;i<s.size();++i) { if (text) { if (s[i]=='\\') ++i; else if (s[i]=='"') text=false; continue; } if (s[i]=='"') text=true; else if (s[i]=='{') ++deep; else if (s[i]=='}' && !--deep) return s.substr(at,i-at+1); } return {}; }

struct Report { std::string text; int bad=0; void check(bool ok, const std::string& what) { if (!ok) { ++bad; text+="FAIL "+what+"\n"; } } };

void planet_(const std::string& id, const std::string& numbers, Report& r) {
    made::List l; r.check(made::read(planet::Json(numbers),l.in),id+": not the numbers of a living planet"); const std::string text=made::table(id,l);
    made::List again; again.in=l.in; r.check(made::table(id,again)==text,id+": another list the second time");
    const std::string all="{\"grounds\":"+object(text,text.find("{",1))+",\"planets\":{\""+id+"\":{\"kinds\":"+text.substr(text.find("\"kinds\":")+8)+"}}"; const planet::Json j(all); auto kinds=faunaKinds(j,id); const int n=int(kinds.size());
    const bool film=!l.in.cast.empty(); r.check(n>=(film ? 3 : 8) && n==int(l.kinds.size()),id+": only "+std::to_string(n)+" kinds");
    std::set<std::string> names; int land=0, air=0, hunters=0; for (const auto& s:l.kinds) { names.insert(s.name); ++(s.top>0 ? air : land); hunters+=s.hunts; } r.check(int(names.size())==n,id+": two kinds of one name"); r.check(film ? land>=1 && air>=1 && hunters>=1 : land>=5 && air>=2 && hunters>=1,id+": a way of life is missing");
    auto maps=planet::imagine(numbers,256); r.check(!maps.globe.empty(),id+": no ground"); if (maps.globe.empty()) return;
    const auto picture=[&](std::vector<std::uint8_t>& p) { planet::Picture q; q.width=128; q.height=64; q.rgb=std::move(p); return q; };
    const auto s=planet::open({maps.globe,256,128,maps.relief.data(),picture(maps.life),picture(maps.ground),{},{}}); r.check(bool(s),id+": the ground does not open"); if (!s) return;
    // Who of them all has a place there (Census.h). There are hundreds, they are not one body in many colours, and a page has a few telling ones to name.
    std::vector<char> here(std::size_t(n),1); if (!film) {
        const std::string water=made::waters(id,l.in); auto count=census::count(text,water); for (int q=0;q<count.kSteps;++q) count.step(*s,q); const auto living=count.living(); std::fill(here.begin(),here.end(),0); for (int k:living.land) here[std::size_t(k)]=1;
        std::set<int> ways; for (int k:living.land) ways.insert(made::rank(l.kinds[std::size_t(k)])); const double dryness=double(l.in.planet.env.ocean_permille); char q[200]; std::snprintf(q,sizeof q,"%s: %zu of %d kinds of the land have a place, %zu of the water, %zu ways of life\n",id.c_str(),living.land.size(),n,living.sea.size(),ways.size()); r.text+=q;
        r.check(living.land.size()>=100 && ways.size()>=6,id+": too few kinds"); r.check(dryness<100 || living.sea.size()>=60,id+": too few kinds in the water");
        std::set<std::string> said; std::istringstream lines(water); int all_=0; for (std::string one;std::getline(lines,one);++all_) { const auto a=one.find('|')+1; said.insert(one.substr(a,one.find('|',a)-a)); } r.check(int(said.size())==all_,id+": two kinds of the water of one name");
        double near=1; const made::B::Species *a=nullptr, *b=nullptr; for (std::size_t i=0;i<l.kinds.size();++i) for (std::size_t j=0;j<i;++j) if (l.kinds[i].realm>=0) if (const double d=made::B::unlike(l.kinds[i].genome,l.kinds[j].genome,l.kinds[i].massKg,l.kinds[j].massKg);d<near) { near=d; a=&l.kinds[i]; b=&l.kinds[j]; } r.check(near>=.15,id+": one body twice: "+(a ? a->name+" and "+b->name : ""));
        // Not everybody everywhere: at one place live a few dozen at most, and those of two far places are others.
        std::size_t most=0; for (double lat=-60;lat<=60;lat+=30) for (double lon=-180;lon<180;lon+=45) { std::size_t m=0; for (int k:living.land) { const auto& K=kinds[std::size_t(k)]; m+=K.lands.empty() || std::any_of(K.lands.begin(),K.lands.end(),[&](const auto& L) { return Fauna::within(L,lat,lon); }); } most=std::max(most,m); } r.check(most*2<living.land.size(),id+": "+std::to_string(most)+" kinds at one place"); }
    // Sites all over the planet, as the workers answer for a search.
    std::vector<int> fits(std::size_t(n),0); int dry=0, empty=0; std::map<int,int> warm;
    for (int f=0;f<6;++f) for (int y=0;y<2;++y) for (int x=0;x<2;++x) { std::vector<std::uint8_t> bytes; growFauna(*s,{f,1,x,y},bytes);
        for (std::size_t i=0;i<bytes.size();i+=sizeof(Site)*2) { Site q; std::memcpy(&q,bytes.data()+i,sizeof q); if (!q.dry) continue; ++dry; ++warm[int(std::floor(q.warm/10))*10]; int ground=0; const Vec d=faunaSpot({f,faunaLevel(s->radius()),q.x,q.y}); const double lat=planet::latitude(d), lon=planet::longitude(d);
            for (int k=0;k<n;++k) { const auto& K=kinds[std::size_t(k)]; if ((K.lands.empty() || std::any_of(K.lands.begin(),K.lands.end(),[&](const auto& L) { return Fauna::within(L,lat,lon); })) && K.trees.in(q.trees/255.) && K.sand.in(q.sand/255.) && K.ice.in(q.ice/255.) && K.grass.in(q.grass/255.) && K.warm.in(q.warm) && K.high.in(q.height)) { ++fits[std::size_t(k)]; ground+=!K.flies(); } } empty+=!ground && q.ice<100; } }
    char t[300]; std::snprintf(t,sizeof t,"%s: %d kinds, %d dry sites, %.0f %% without a ground animal, degrees",id.c_str(),n,dry,100.*empty/std::max(1,dry)); r.text+=t; for (auto [w,c]:warm) r.text+=" "+std::to_string(w)+":"+std::to_string(c*100/std::max(1,dry)); r.text+="\n";
    for (int k=0;k<n;++k) { const auto& K=l.kinds[std::size_t(k)]; std::snprintf(t,sizeof t,"  %2d %-24s %8.1f kg, %5.2f m long, %5.2f m tall, on %4.1f %% of the land\n",k,K.name.c_str(),K.massKg,K.length,K.tall,100.*fits[std::size_t(k)]/std::max(1,dry)); if (k<24) r.text+=t; if (film) r.check(fits[std::size_t(k)]*50>=dry,id+": "+K.name+" has nowhere to live"); }
    // What was counted from afar is so from near as well: hardly anybody who was counted has no place there.
    if (!film) { int lost=0, all_=0; for (int k=0;k<n;++k) if (here[std::size_t(k)]) { ++all_; lost+=!fits[std::size_t(k)]; } r.text+="  "+std::to_string(lost)+" of "+std::to_string(all_)+" not met in a coarse search\n"; r.check(lost*12<=all_,id+": "+std::to_string(lost)+" kinds were counted that have nowhere to live"); }
    r.check(empty*5<dry || std::any_of(l.kinds.begin(),l.kinds.end(),[](const auto& s) { return s.sand.hi<1; }),id+": too much empty land");
    // One body of each plan, whole.
    std::set<int> plans; for (int k=0;k<n;++k) { if (!plans.insert(int(l.kinds[std::size_t(k)].genome.plan)).second) continue; const auto o=made::whole(l,k,512); const planet::Json g(object(o.glb,20)); const std::string who=id+": "+l.kinds[std::size_t(k)].name;
        r.check(o.skin.size==512 && o.skin.colour.size()==512*512*4 && o.skin.orm.size()==o.skin.colour.size(),who+": no pictures"); r.check(g.word("meshes.0.name")=="near" && g.word("meshes.3.name")=="mark" && g.word("materials.0.name")=="skin",who+": not the shape of a model"); r.check(g.has("skins.0.joints.3") && !g.has("skins.0.joints.64"),who+": bones");
        const bool flies=l.kinds[std::size_t(k)].top>0; bool walk=false, fly=false; for (int c=0;g.has("animations."+std::to_string(c)+".name");++c) { const auto w=g.word("animations."+std::to_string(c)+".name"); walk|=w=="Walk"; fly|=w=="Fly"; } r.check(kinds[std::size_t(k)].rooted() || (flies ? fly : walk),who+": does not move"); }
}
}

/// How rough a hide looks, over every square metre alike: the mean slope of its picture of normals, and the share of skin that is blank. A hide of animals has
/// folds, scales or hair on it everywhere; smooth as plastic it once became by a change of the mesh, with every other test green.
struct Rough { double slope=0, blank=0; };
Rough rough(const made::C::Body& b, const made::C::Skin& k) {
    Rough o; double all=0; for (const auto& s:b.copies[0]) { if (s.what!=0 || s.w==0) continue; auto faces=s.faces; if (faces.empty()) for (int i=0;i+1<s.rows;++i) for (int j=0;j+1<s.cols;++j) { const int q=i*s.cols+j, w=q+s.cols; faces.push_back({q,w,q+1}); faces.push_back({q+1,w,w+1}); }
        for (const auto& f:faces) { const auto &p=s.points[std::size_t(f[0])], &q=s.points[std::size_t(f[1])], &r=s.points[std::size_t(f[2])]; const double area=len(cross(q.p-p.p,r.p-p.p)); constexpr int n=6; double sum=0; int met=0;
            for (int x=0;x<n;++x) for (int y=0;x+y<n;++y) { const double e=(x+.33)/n, h=(y+.33)/n; const int X=std::clamp(int(s.x+(p.v+(q.v-p.v)*e+(r.v-p.v)*h)*s.w),0,k.size-1), Y=std::clamp(int(s.y+(p.u+(q.u-p.u)*e+(r.u-p.u)*h)*s.h),0,k.size-1); const auto* t=&k.normal[(std::size_t(Y)*std::size_t(k.size)+std::size_t(X))*4]; sum+=std::hypot(t[0]/127.5-1,t[1]/127.5-1)/std::max(t[2]/127.5-1,.05); ++met; }
            sum/=met; o.slope+=area*sum; if (sum<.06) o.blank+=area; all+=area; } }
    o.slope/=std::max(all,1e-12); o.blank/=std::max(all,1e-12); return o; }

/// The bodies of all planets with a table of their speeds, for world_tread (do their feet stand on the ground?) and world_skin (is their skin whole when they move?).
/// Of the kinds of the parts of a planet one in `few`, from `first` on: there are thousands.
int bodies(const std::vector<std::pair<std::string,std::string>>& living, const std::string& to, int few, int first) {
    std::filesystem::create_directories(to); std::vector<std::string> rows(living.size()); std::atomic<int> smooth{0}; std::vector<std::thread> hands;
    for (std::size_t p=0;p<living.size();++p) hands.emplace_back([&,p] { made::List l; const planet::Json j(living[p].second); if (!made::read(j,l.in)) return; l.kinds=made::kinds(l.in);
        for (std::size_t i=0;i<l.kinds.size();++i) { const auto& k=l.kinds[i]; if (k.realm>=0 && int(i)%few!=first) continue; const std::string name=living[p].first+"-"+std::to_string(i); auto body=made::C::make(k.genome); const auto& g=k.genome; using P=made::C::Plan;
            if (!g.guise && g.plan!=P::upright && g.plan!=P::home && g.plan!=P::seed && g.plan!=P::whirl) { static constexpr double least[]{.17,.27,.30,.17,.21,.38}; const auto look=rough(body,made::C::paint(body)); if (look.slope<least[int(g.cover)] || look.blank>.12) { ++smooth; std::printf("FAIL %s: the hide is too smooth, slope %.3f of %.3f, blank on %.1f %%\n",name.c_str(),look.slope,least[int(g.cover)],100*look.blank); } }
            std::ofstream(to+"/"+name+".glb.gz",std::ios::binary)<<made::C::glb(body); rows[p]+="{\"file\":\""+name+"\",\"speed\":"+std::to_string(k.genome.speed)+"}\n"; } });
    for (auto& h:hands) h.join(); std::ofstream out(to+"/table.json"); int n=0; for (const auto& r:rows) { out<<r; n+=int(std::count(r.begin(),r.end(),'\n')); } std::printf("%d bodies, %d too smooth\n",n,smooth.load()); return n==0 || smooth>0;
}

int main(int argc, char** argv) {
    const std::string all=slurp(argc>1 ? argv[1] : "examples/site/alien/systems.json"), want=argc==3 ? argv[2] : ""; std::vector<std::pair<std::string,std::string>> living;
    for (std::size_t at=0;(at=all.find("\"numbers\"",at))!=std::string::npos;) { const std::string own=object(all,all.find('{',at)); at+=9; const planet::Json j(own); if ((j.word("stage")!="animals" && !j.has("cast")) || (!want.empty() && j.word("name")!=want)) continue; std::string id=(j.has("cast") ? "film-" : "life-")+j.word("name"); for (auto& c:id) c=char(std::tolower(c)); living.push_back({id,own}); }
    if (argc>3 && std::string(argv[2])=="--bodies") return bodies(living,argv[3],argc>4 ? std::max(1,std::atoi(argv[4])) : 40,argc>5 ? std::atoi(argv[5]) : 0);
    std::vector<Report> r(living.size()); std::vector<std::thread> hands; for (std::size_t i=0;i<living.size();++i) hands.emplace_back([&,i] { planet_(living[i].first,living[i].second,r[i]); }); for (auto& h:hands) h.join();
    int bad=living.empty(); for (const auto& q:r) { std::fputs(q.text.c_str(),stdout); bad+=q.bad; } std::printf("%zu planets, %d faults\n",living.size(),bad); return bad!=0;
}
