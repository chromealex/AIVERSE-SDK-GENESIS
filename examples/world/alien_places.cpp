// Where the creatures of the invented planets stand, examples/site/alien/places.json, without a page: the same rules (Fauna.h) on the same ground.
// tools/world/alien_places.js asks the finished site the same question. After a change of the ground, the plants, the seeds or fauna.json:
//   c++ -std=c++20 -O2 -I. -Isrc examples/world/alien_places.cpp examples/planet/Open.cpp -lpthread -o alien_places
//   node -e "console.log(JSON.stringify(JSON.parse(require('fs').readFileSync('examples/site/alien/systems.json'))))" > rounded.json      # a page rounds long seeds
//   ./alien_places rounded.json examples/world/fauna.json examples/site/alien/places.json life-lethe life-nox ... > rows.json
// Rows [lat, lon, distance, tilt] by the file of the kind; three places for a kind made from the numbers, six for one with a file of its own.
// The places of before are asked first: a rare kind is found beside them, and a search of the whole planet for it takes many minutes.
#include "Census.h"
#include "FaunaTable.h"
#include "Made.h"
#include "SeaMade.h"
#include "../planet/Imagine.h"
#include <array>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <thread>

using namespace genesis;
using namespace genesis::world;

namespace {
constexpr int kTurns=60;       // steps of one search, some four large tiles each
std::string slurp(const char* p) { std::ifstream f(p); std::stringstream s; s<<f.rdbuf(); return s.str(); }
/// The object or list that begins at `at`, whole.
std::string whole(const std::string& s, std::size_t at) {
    int deep=0; bool text=false; for (std::size_t i=at;i<s.size();++i) { const char c=s[i]; if (text) { if (c=='\\') ++i; else if (c=='"') text=false; } else if (c=='"') text=true; else if (c=='{' || c=='[') ++deep; else if ((c=='}' || c==']') && !--deep) return s.substr(at,i+1-at); }
    return {};
}
std::string after(const std::string& s, const std::string& key, std::size_t from=0) { const auto i=s.find(key,from); return i==std::string::npos ? "" : whole(s,s.find_first_of("{[",i+key.size())); }
std::string inside(const std::string& s) { return s.size()<3 ? "" : s.substr(1,s.size()-2); }

std::string places(const std::string& id, const std::string& numbers, const std::string& table, const std::string& before) {
    made::List l; if (!made::read(planet::Json(numbers),l.in)) return {};
    const int W=1024; auto o=planet::imagine(numbers,W); const auto picture=[&](std::vector<std::uint8_t>& p) { planet::Picture q; q.width=W/2; q.height=W/4; q.rgb=std::move(p); return q; };
    const auto ground=planet::open({o.globe,W,W/2,o.relief.data(),picture(o.life),picture(o.ground),{},{}}); if (!ground) return {};
    // Of hundreds of kinds the page keeps those that find a place, and names those known all over and one of every way of life: only these are looked for here.
    std::string own=made::table(id,l); std::set<std::string> named; if (l.in.cast.empty()) {
        auto count=census::count(own,made::waters(id,l.in)); for (int q=0;q<count.kSteps;++q) count.step(*ground,q); const auto living=count.living(); own=made::table(id,l,14,&living.land); std::set<int> ways;
        for (int k:living.land) { const auto& s=l.kinds[std::size_t(k)]; if (ways.insert(made::rank(s)).second || s.realm<0) named.insert("gen:"+id+":"+std::to_string(k)); } }
    const std::string mine=after(table,"\""+id+"\":"), drawn=mine.empty() ? "" : inside(after(mine,"\"kinds\":")), more=inside(after(own,"\"kinds\":"));
    const std::string all="{\"grounds\":{"+inside(after(table,"\"grounds\":"))+","+inside(after(own,"\"grounds\":"))+"},\"planets\":{\""+id+"\":{\"kinds\":["+drawn+(drawn.empty() ? "" : ",")+more+"]}}}";
    const planet::Json j(all); const auto kinds=faunaKinds(j,id);
    std::uint32_t seed=0; for (char c:id) seed=seed*131+std::uint8_t(c);      // as World::animals() has it
    const Fauna::Height height=[&](Vec d, double& h) { h=ground->height(d,1); return true; }; const bool locked=planet::Json(numbers).yes("locked");
    const std::vector<std::pair<double,double>> from=locked ? std::vector<std::pair<double,double>>{{8,-38},{30,14},{-32,30},{-12,40},{34,-28},{-34,-20}} : std::vector<std::pair<double,double>>{{12,0},{-14,120},{20,-120},{-30,60},{34,180},{-24,-60}};
    std::map<std::array<int,4>,std::vector<std::uint8_t>> known;      // the same tiles are asked for by every kind
    std::string out;
    for (std::size_t k=0;k<kinds.size();++k) {
        const std::string file=j.word("planets."+id+".kinds."+std::to_string(k)+".file"); std::vector<std::string> rows; if (kinds[k].made && !named.empty() && !named.contains(file)) continue;
        const std::size_t want=kinds[k].made ? 3 : from.size(); std::vector<std::pair<double,double>> starts;
        const std::string old=after(before,"\""+file+"\":"); for (std::size_t i=old.find('[',1);i!=std::string::npos;i=old.find('[',i+1)) { char* end=nullptr; const double a=std::strtod(&old[i+1],&end); starts.push_back({a,std::strtod(end+1,nullptr)}); }
        starts.insert(starts.end(),from.begin(),from.begin()+std::ptrdiff_t(want));
        for (std::size_t i=0;i<=starts.size() && rows.size()<want;++i) {
            if (i==starts.size() && !rows.empty()) break;       // the last word: the whole planet, only for a kind that nobody has met
            const auto start=starts[i%starts.size()]; const int most=i<starts.size() ? kTurns : 4000; double lat=start.first, lon=start.second; Fauna::Found at; bool any=false;
            for (int again=0;again<6;++again) {      // asked again from what it found, as the page does on the way
                Fauna f; f.set(ground->radius(),seed,kinds); f.shore=std::max(ground->sea(),-1e5)+1.5; const Vec here=planet::direction(lat,lon); f.seek(int(k),here); Fauna::Found now; int turns=0;
                while (!f.found(now) && ++turns<most) { f.step(here,here,1e6,0,height); const auto asks=f.asks(); for (const auto& a:asks) { auto [i,fresh]=known.try_emplace({a.tile.face,a.tile.level,a.tile.x,a.tile.y}); auto& bytes=i->second; if (fresh) growFauna(*ground,a.tile,bytes); f.give(a.tile,bytes.data(),bytes.size()); } }
                if (now.kind!=int(k)) break; const double a=planet::latitude(now.dir), b=planet::longitude(now.dir); const bool same=any && std::hypot(a-lat,b-lon)<1e-5; at=now; any=true; lat=a; lon=b; if (same) break;
            }
            if (!any) continue;
            char t[120]; std::snprintf(t,sizeof t,"[%.6f,%.6f,%.1f,%g]",lat,lon,std::max(at.distance,2.1),at.tilt); if (std::find(rows.begin(),rows.end(),t)==rows.end()) rows.push_back(t);
        }
        if (rows.empty()) std::fprintf(stderr,"nobody anywhere: %s\n",file.c_str());
        std::string row="\""+file+"\": ["; for (std::size_t i=0;i<rows.size();++i) row+=(i ? "," : "")+rows[i]; row+="]"; std::fprintf(stderr,"%s\n",row.c_str()); out+=row+",\n";      // a rare kind takes minutes
    }
    return out;
}
}

int main(int argc, char** argv) {
    if (argc<5) { std::fprintf(stderr,"alien_places SYSTEMS.json FAUNA.json PLACES.json PLANET ...\n"); return 2; }
    const std::string systems=slurp(argv[1]), fauna=slurp(argv[2]), before=slurp(argv[3]); std::vector<std::string> rows{std::size_t(argc),std::string{}}; std::vector<std::thread> hands;
    for (int i=4;i<argc;++i) hands.emplace_back([&,i] { const auto at=systems.find("\"id\":\""+std::string(argv[i])+"\""); if (at!=std::string::npos) rows[std::size_t(i)]=places(argv[i],after(systems,"\"numbers\":",at),fauna,before); });
    for (auto& h:hands) h.join();
    std::string all; for (int i=4;i<argc;++i) { if (rows[std::size_t(i)].empty()) { std::fprintf(stderr,"no numbers of %s\n",argv[i]); return 1; } all+=rows[std::size_t(i)]; }
    std::printf("{\n%s\n}\n",all.substr(0,all.size()-2).c_str());
}
