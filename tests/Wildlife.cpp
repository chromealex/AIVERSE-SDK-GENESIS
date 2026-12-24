// Generated animals for games (src/Wildlife.h, kit::populate, method `wildlife`), headless, in both numeric modes:
// many kinds of every way of life; bodies whose bones, clips, pictures and levels of detail are whole, whose feet
// stand still in walk and run; the same bytes twice and on a worker thread; a living world of all of them; the
// plugin's reply gives the same body; a saved game comes back with the same animals.
#include "KitGame.h"
#include "Save.h"
#include "engine/platform/Plugins.h"
#include <cstdio>
#include <fstream>
#include <future>
#include <set>

using namespace aiverse;
namespace json=plugins::json;
namespace kit=genesis::kit;
namespace living=genesis::living;
namespace wildlife=genesis::wildlife;
namespace creature=genesis::creature;
using genesis::bodyplan::Niche;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string(#test)+" at line "+std::to_string(__LINE__)); } while(false)

namespace {
plugins::Result call(const std::string& method,const std::string& request) {
    plugins::Result out;
    bool done=false;
    plugins::call("genesis",method,request,[&](const plugins::Result& r) { out=r; done=true; });
    for (int i=0;i<100 && !done;++i) plugins::pump();
    CHECK(done);
    return out;
}

// A .glb taken apart: its JSON and the numbers of an accessor.
struct Glb {
    json::Value doc;
    std::string bin;
    explicit Glb(const std::string& b) {
        const auto u32=[&](std::size_t i) { std::uint32_t v=0; for (std::size_t k=0;k<4;++k) v|=std::uint32_t(static_cast<unsigned char>(b[i+k]))<<(8*k); return std::size_t(v); };
        CHECK(b.size()>28 && b.compare(0,4,"glTF")==0 && u32(8)==b.size() && b.size()%4==0);
        const auto n=u32(12);
        CHECK(json::parse(b.substr(20,n),doc));
        CHECK(u32(20+n)==b.size()-28-n);
        bin=b.substr(28+n);
        CHECK(std::size_t(doc["buffers"].arr[0]["byteLength"].i64())==bin.size());
    }
    std::vector<double> numbers(std::int64_t accessor) const {
        const auto& a=doc["accessors"].arr.at(std::size_t(accessor));
        const auto& v=doc["bufferViews"].arr.at(std::size_t(a["bufferView"].i64()));
        const auto kind=a["type"].str();
        const std::size_t wide=kind=="SCALAR" ? 1 : kind=="VEC2" ? 2 : kind=="VEC3" ? 3 : kind=="VEC4" ? 4 : 16;
        const auto type=a["componentType"].i64();
        const std::size_t size=type==5121 ? 1 : 4, n=std::size_t(a["count"].i64())*wide, from=std::size_t(v["byteOffset"].i64());
        CHECK(n*size<=std::size_t(v["byteLength"].i64()) && from+n*size<=bin.size() && from%4==0);
        std::vector<double> out;
        for (std::size_t i=0;i<n;++i) {
            const char* p=&bin[from+i*size];
            if (type==5126) { float f; std::memcpy(&f,p,4); CHECK(std::isfinite(f)); out.push_back(f); }
            else if (type==5125) { std::uint32_t u; std::memcpy(&u,p,4); out.push_back(u); }
            else out.push_back(static_cast<unsigned char>(*p));
        }
        return out;
    }
};

using creature::V;
using creature::Q;
V turned(V v,Q q) { const V u{q.x,q.y,q.z}; return v+cross(u,cross(u,v)+v*q.w)*2.; }

// Where every bone is in a clip, key by key.
std::vector<std::vector<V>> play(const Glb& g,const std::string& name,double& seconds) {
    const auto& nodes=g.doc["nodes"].arr;
    std::vector<int> up(nodes.size(),-1);
    for (std::size_t i=0;i<nodes.size();++i) if (const auto* kids=nodes[i].find("children")) for (const auto& k:kids->arr) up[std::size_t(k.i64())]=int(i);
    for (const auto& a:g.doc["animations"].arr) if (a["name"].str()==name) {
        std::vector<std::vector<double>> turns(nodes.size()), moves(nodes.size());
        std::size_t keys=0;
        for (const auto& c:a["channels"].arr) {
            const auto& s=a["samplers"].arr.at(std::size_t(c["sampler"].i64()));
            const auto time=g.numbers(s["input"].i64());
            keys=time.size(); seconds=time.back();
            for (std::size_t i=1;i<time.size();++i) CHECK(time[i]>time[i-1]);
            const auto node=std::size_t(c["target"]["node"].i64());
            const auto path=c["target"]["path"].str();
            if (path=="rotation") turns[node]=g.numbers(s["output"].i64());
            if (path=="translation") moves[node]=g.numbers(s["output"].i64());
        }
        std::vector<std::vector<V>> out;
        for (std::size_t k=0;k<keys;++k) {
            std::vector<V> at(nodes.size());
            std::vector<Q> way(nodes.size());
            for (std::size_t i=1;i<nodes.size();++i) {      // parents come first
                const auto& t=nodes[i]["translation"].arr;
                V own{t[0].num(),t[1].num(),t[2].num()};
                if (!moves[i].empty()) own={moves[i][k*3],moves[i][k*3+1],moves[i][k*3+2]};
                Q q;
                if (!turns[i].empty()) q={turns[i][k*4],turns[i][k*4+1],turns[i][k*4+2],turns[i][k*4+3]};
                CHECK(std::fabs(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w-1)<1e-4);
                if (up[i]>=0) {
                    CHECK(up[i]<int(i));
                    at[i]=at[std::size_t(up[i])]+turned(own,way[std::size_t(up[i])]);
                    way[i]=way[std::size_t(up[i])]*q;
                } else { at[i]=own; way[i]=q; }
            }
            out.push_back(std::move(at));
        }
        return out;
    }
    return {};
}

// While a toe is at its lowest it goes back as fast as the body goes forward.
void feet(const Glb& g,const kit::Body& b) {
    const auto& nodes=g.doc["nodes"].arr;
    for (const auto& [name,speed]:b.gaits) {
        double seconds=0;
        const auto poses=play(g,name,seconds);
        CHECK(!poses.empty());
        const double step=seconds/double(poses.size()-1);
        for (std::size_t i=0;i<nodes.size();++i) {
            if (nodes[i]["name"].str().rfind("toe",0)!=0) continue;
            double low=1e9, high=-1e9;
            for (const auto& p:poses) { low=std::min(low,p[i].y); high=std::max(high,p[i].y); }
            CHECK(high-low>b.hip*.02 && low>-b.hip*.12);
            double slip=0;
            int down=0;
            for (std::size_t k=0;k+1<poses.size();++k) {
                const auto &p=poses[k][i], &q=poses[k+1][i];
                if (p.y>low+b.hip*.02 || q.y>low+b.hip*.02) continue;
                slip+=std::fabs((p.z-q.z)/step-speed)/speed;
                ++down;
            }
            CHECK(down>=2);
            if (slip/down>.30) throw std::runtime_error(name+": a foot slips by "+std::to_string(slip/down)+" of the speed");
        }
    }
}

void whole(const kit::Animal& a,const kit::Body& b) {
    const Glb g(b.glb);
    const auto& meshes=g.doc["meshes"].arr;
    const auto& levels=meshes[0]["extras"]["aiverseLods"].arr;
    CHECK(levels.size()+1==meshes.size() && meshes.size()>=3);
    double below=1e9;
    for (const auto& l:levels) { CHECK(l["maxPixels"].num()<below && l["maxPixels"].num()>0); below=l["maxPixels"].num(); }
    const auto bones=g.doc["skins"].arr[0]["joints"].arr.size();
    CHECK(bones>=5 && bones<=128);
    CHECK(g.numbers(g.doc["skins"].arr[0]["inverseBindMatrices"].i64()).size()==bones*16);
    std::size_t before=1u<<30;
    for (const auto& m:meshes) {
        std::size_t faces=0;
        for (const auto& p:m["primitives"].arr) {
            const auto& at=p["attributes"];
            const auto points=g.numbers(at["POSITION"].i64()), normals=g.numbers(at["NORMAL"].i64()), uv=g.numbers(at["TEXCOORD_0"].i64()),
                       joints=g.numbers(at["JOINTS_0"].i64()), weights=g.numbers(at["WEIGHTS_0"].i64()), index=g.numbers(p["indices"].i64());
            const auto n=points.size()/3;
            CHECK(normals.size()==n*3 && uv.size()==n*2 && joints.size()==n*4 && weights.size()==n*4 && index.size()%3==0);
            for (double i:index) CHECK(i<double(n));
            for (double j:joints) CHECK(j<double(bones));
            for (std::size_t i=0;i<n;++i) {
                CHECK(std::fabs(weights[i*4]+weights[i*4+1]+weights[i*4+2]+weights[i*4+3]-1)<1e-3);
                CHECK(std::fabs(std::hypot(normals[i*3],normals[i*3+1],normals[i*3+2])-1)<.02);
            }
            CHECK(std::size_t(p["material"].i64())<g.doc["materials"].arr.size());
            faces+=index.size()/3;
        }
        CHECK(faces>60 && faces<before);
        before=faces;
    }
    CHECK(b.faces>1500 && b.faces<30000);
    for (const auto& i:g.doc["images"].arr) {
        const auto& v=g.doc["bufferViews"].arr.at(std::size_t(i["bufferView"].i64()));
        CHECK(g.bin.compare(std::size_t(v["byteOffset"].i64()),8,std::string("\x89PNG\r\n\x1a\n",8))==0);
    }
    const auto has=[&](const char* n) { return std::find(b.clips.begin(),b.clips.end(),n)!=b.clips.end(); };
    CHECK(has("Idle"));
    if (a.plan.niche==Niche::flyer) CHECK(has("Flap") && has("Soar"));
    else if (a.plan.niche==Niche::swimmer) CHECK(has("Swim") && has("SwimFast"));
    else CHECK(has("Walk") && has("Fear") && has("Threat") && has("Curious"));
    if (b.hip>0 && a.made->land->way!=genesis::bestiary::Way::folk) CHECK(has("Run"));
    feet(g,b);
    // The clips the choice of src/Animate.h finds.
    const auto lib=kit::library(b,b.clips,std::vector<float>(b.clips.size(),1.f));
    CHECK(lib.idle>=0 && (lib.flap>=0 || lib.swim>=0 || !lib.gaits.empty()));
}

std::uint32_t crc(const std::string& s) { return genesis::png::detail::crc(s); }

// A PNG gives back its pixels: a decoder of the three things the encoder writes would only repeat it, so what is
// checked here are the parts, and the sizes; the engine and browsers read the pictures in the scene tests.
void pictures() {
    std::vector<std::uint8_t> flat(64*64*3,90), noise(64*64*3);
    std::uint32_t h=1;
    for (auto& x:noise) { h=h*1664525u+1013904223u; x=std::uint8_t(h>>24); }
    const auto a=genesis::png::encode(64,64,3,flat), b=genesis::png::encode(64,64,3,noise);
    CHECK(a.size()<300 && b.size()>noise.size() && b.size()<noise.size()+400);
    for (const auto& p:{a,b}) for (std::size_t i=8;i<p.size();) {
        const auto u32=[&](std::size_t k) { return std::uint32_t(std::uint8_t(p[k]))<<24|std::uint32_t(std::uint8_t(p[k+1]))<<16|std::uint32_t(std::uint8_t(p[k+2]))<<8|std::uint8_t(p[k+3]); };
        const auto n=u32(i);
        CHECK(crc(p.substr(i+4,n+4))==u32(i+8+n));
        i+=12+n;
    }
    bool refused=false;
    try { genesis::png::encode(8,8,3,flat); } catch (const std::invalid_argument&) { refused=true; }
    CHECK(refused);
}
} // namespace

int main(int argc,char** argv) {
    try {
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        pictures();
        std::string log;
        // Light and warm, heavy, cold with a red star, and the Earth asked for by name.
        for (const std::string request:{std::string(R"({"preset":"earth","gravityMilliG":700,"temperatureC":24,"pressurePa":120000)"),
                                        std::string(R"({"preset":"earth","gravityMilliG":1900,"temperatureC":21)"),
                                        std::string(R"({"preset":"redStar")"),std::string(R"({"planet":"kepler-452b")")}) {
            const auto reply=call("world",request+",\"schema\":"+std::to_string(kit::kSchema)+"}");
            if (!reply.ok) throw std::runtime_error("world: "+reply.error);
            kit::Planet p;
            std::string why;
            if (!kit::read(reply.data,p,&why)) throw std::runtime_error(why);
            const auto plants=p.plants.size();
            CHECK(!kit::isEarth(p.env));
            CHECK(kit::populate(p,{.waterM=6}));
            CHECK(p.animals.size()>=10 && p.animals.size()<=14 && p.plants.size()==plants);
            std::set<std::string> about;
            int niches[5]{};
            for (const auto& a:p.animals) { about.insert(a.description); ++niches[int(a.plan.niche)]; CHECK(a.made && a.behavior.present); }
            CHECK(about.size()==p.animals.size());
            CHECK(niches[int(Niche::grazer)]>=3 && niches[int(Niche::predator)]>=1 && niches[int(Niche::flyer)]>=1 && niches[int(Niche::swimmer)]>=1);
            CHECK(p.animals[0].plan.niche==Niche::grazer);

            // Bodies on worker threads, as games bake them; the first one twice.
            std::vector<std::future<kit::Body>> work;
            kit::Look look;
            look.texture=256;
            for (const auto& a:p.animals) work.push_back(std::async(std::launch::async,[&p,a,look] { return kit::bakeAnimal(a,p,7,look); }));
            std::size_t bytes=0;
            std::vector<std::string> glb;
            for (std::size_t i=0;i<work.size();++i) {
                const auto b=work[i].get();
                try { whole(p.animals[i],b); }
                catch (const std::exception& e) { throw std::runtime_error(p.animals[i].description+": "+e.what()); }
                bytes+=b.glb.size();
                glb.push_back(b.glb);
            }
            CHECK(kit::bakeAnimal(p.animals[0],p,7,look).glb==glb[0]);

            kit::Planet again;
            CHECK(kit::read(reply.data,again) && kit::populate(again,{.waterM=6}) && again.animals.size()==p.animals.size());
            for (std::size_t i=0;i<p.animals.size();++i) CHECK(again.animals[i].description==p.animals[i].description);
            CHECK(kit::read(reply.data,again) && kit::populate(again,{.seed=99,.waterM=0}));
            bool other=false;
            for (const auto& a:again.animals) { other|=!about.count(a.description); CHECK(a.plan.niche!=Niche::swimmer); }
            CHECK(other);

            // Plants: more kinds, each a whole .glb that stands on the ground; the water keeps its own.
            CHECK(kit::flourish(p));
            int trees=0, made=0;
            long long cover=0;
            for (const auto& x:p.plants) {
                if (!x.made) continue;
                ++made; trees+=x.layer=="canopy"; cover+=x.layer=="canopy" ? x.coverPermille : 0;
                const auto b=kit::bakePlant(x,7);
                const Glb taken(b.glb);
                const auto& doc=taken.doc;
                CHECK(b.faces>50 && b.faces<=genesis::flora::kMost[0] && doc["meshes"].arr.size()>=2 && !doc.find("skins"));
                CHECK(kit::bakePlant(x,7).glb==b.glb);
                log+=request+" "+std::to_string(x.made->number)+" "+x.layer+" "+x.description+"\n";
            }
            CHECK(made>=6 && trees>=2 && cover<=1010);

            // They live together: every kind has its herds, hunters among them.
            const auto species=kit::species(p);
            long long sum=0;
            for (const auto& s:species) { CHECK(s.present && s.perKm2>=2 && s.groupMin<=s.groupMax); sum+=s.perKm2; }
            CHECK(sum<5000);
            living::Ground g;
            g.height=[](float x,float z) { return 2.f*std::sin(x*.02f)+2.f*std::cos(z*.017f); };
            g.sea=-1.f;
            living::World w(kit::config(p),species,g,7);
            living::Player you;
            w.setPlayer(you);
            for (int t=0;t<150;++t) w.step();
            std::vector<living::Instance> seen;
            living::View v;
            v.y=2;
            w.collect(v,seen);
            CHECK(w.stats().animals>40 && !seen.empty());
            // The kit's game on this planet: a save is loaded into the same planet read from its reply again, and
            // refused by the same planet with the animals of its plans.
            {
                kit::GameOptions o;
                o.seed=7; o.world.worldM=170;
                kit::Game game(p,g,o);
                for (int t=0;t<150;++t) game.step(you);
                genesis::save::Writer out{genesis::save::Info{}};
                out.add("game",game);
                auto file=genesis::save::File::read(out.finish());
                CHECK(file);
                kit::Planet same, plain;
                CHECK(kit::read(reply.data,same) && kit::populate(same,{.waterM=6}) && kit::flourish(same) && kit::read(reply.data,plain));
                kit::Game back(same,g,o), other(plain,g,o);
                std::string why;
                CHECK(file->load("game",back,&why) && back.digest()==game.digest());
                CHECK(!file->load("game",other,&why) && !why.empty());
                for (int t=0;t<60;++t) { game.step(you); back.step(you); }
                CHECK(back.digest()==game.digest());
            }
            log+=p.name+"\n"+living::describe(species);
            for (const auto& a:p.animals) log+="  "+a.description+" "+genesis::bodyplan::json(a.plan)+"\n";
            std::printf("wildlife: %s, %zu kinds, %zu KB of .glb, %lld animals near the player\n",p.name.c_str(),p.animals.size(),bytes/1024,
                        (long long)w.stats().animals);
        }
        // The method: the list, one body, and reasons for refusals.
        const auto list=call("wildlife",R"({"preset":"earth","gravityMilliG":700,"temperatureC":24,"people":1})");
        CHECK(list.ok);
        const auto doc=json::parseOr(list.data);
        CHECK(doc["kinds"].arr.size()>=20 && !doc.find("body"));
        bool folk=false;
        for (const auto& k:doc["kinds"].arr) folk|=k["description"].str().find("forest dweller")!=std::string::npos;
        CHECK(folk);
        const auto number=doc["kinds"].arr[0]["number"].i64();
        const auto one=call("wildlife",R"({"preset":"earth","gravityMilliG":700,"temperatureC":24,"people":1,"texture":256,"body":)"+std::to_string(number)+"}");
        CHECK(one.ok);
        const auto body=json::parseOr(one.data);
        CHECK(body["body"]["glb"].str().rfind("Z2xURg",0)==0 && body["body"]["clips"].arr.size()>=5);
        CHECK(!call("wildlife",R"({"body":99})").ok && !call("wildlife",R"({"texture":7})").ok && !call("wildlife",R"({"sees":1})").ok);
        const auto plants=call("wildflora",R"({"preset":"earth","gravityMilliG":700,"temperatureC":24})");
        CHECK(plants.ok && json::parseOr(plants.data)["kinds"].arr.size()>=8);
        const auto tree=call("wildflora",R"({"preset":"earth","gravityMilliG":700,"temperatureC":24,"texture":256,"body":)"+
                             std::to_string(json::parseOr(plants.data)["kinds"].arr[0]["number"].i64())+"}");
        CHECK(tree.ok && json::parseOr(tree.data)["body"]["glb"].str().rfind("Z2xURg",0)==0);
        CHECK(!call("wildflora",R"({"body":99})").ok && !call("wildflora",R"({"variant":9})").ok && !call("wildflora",R"({"sea":1})").ok);
        // Where nothing can live nobody does, and the planet keeps what it had.
        kit::Planet dead;
        dead.env.temperature_C=300;
        dead.animals.resize(2);
        CHECK(!kit::populate(dead) && dead.animals.size()==2);
        for (const char* request:{R"({"oxygenPermille":0})",R"({"temperatureC":80})",R"({"temperatureC":-80})"}) {
            const auto none=call("wildlife",request);
            CHECK(none.ok && json::parseOr(none.data)["kinds"].arr.empty());
        }
        genesis::bodyplan::Environment earth;
        CHECK(kit::isEarth(earth));
        if (argc>1) std::ofstream(argv[1],std::ios::binary)<<log;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"wildlife: %s\n",e.what());
        return 1;
    }
    std::puts("wildlife: ok");
}
