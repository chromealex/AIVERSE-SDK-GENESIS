// Those who live in the water of the invented planets: the lines the worker writes are read by the layer, the models hold what it asks of them,
// no planet has the animals of another, and every depth from the light to the dark has somebody.
//   world_sea_made SYSTEMS.json ...
#include "SeaMade.h"
#include "SeaLife.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <thread>

namespace { int failed=0; void check(bool ok, const std::string& what) { if (!ok || what.size()<90) std::printf("%s %s\n",ok ? "ok  " : "FAIL",what.c_str()); failed+=!ok; } }

int main(int argc, char** argv) {
    using namespace genesis::world; std::map<std::string,std::string> all; std::set<std::vector<std::uint8_t>> bodies; int planets=0;
    for (int a=1;a<argc;++a) {
        std::ifstream f(argv[a]); const std::string text{std::istreambuf_iterator<char>(f),{}}; std::size_t at=0;
        // Every planet with numbers of its own: from its id to the end of its numbers.
        while ((at=text.find("\"numbers\":{",at))!=std::string::npos) {
            const std::size_t from=at+10; int deep=0; std::size_t to=from; do { deep+=text[to]=='{'; deep-=text[to]=='}'; ++to; } while (deep && to<text.size()); at=to;
            const std::string numbers=text.substr(from,to-from); std::size_t head=from; for (int up=0;head-->0;) { if (text[head]=='}') ++up; if (text[head]=='{' && up--==0) break; } const std::size_t i=text.find("\"id\":\"",head)+6; const std::string id=text.substr(i,text.find('"',i)-i);
            made::B::Input in; if (!made::read(genesis::planet::Json(numbers),in)) continue;
            const auto kinds=made::S::dwellers(in); if (kinds.empty()) { std::printf("     %s: nobody, water on %lld of 1000\n",id.c_str(),static_cast<long long>(in.planet.env.ocean_permille)); continue; }
            ++planets; const std::string lines=made::waters(id,in); check(all.emplace(lines.substr(lines.find('\n')),id).second,id+": its own kinds"); const life::Computed read(lines);
            check(read.swim.size()+read.sit.size()==kinds.size() && kinds.size()>=12,id+": "+std::to_string(kinds.size())+" kinds, all read");
            for (double z:{3.,30.,120.,400.,1000.,3000.}) { int n=0; for (const auto& s:read.swim) n+=z>s.deep.from && z<s.deep.to; check(n>=2,id+": "+std::to_string(n)+" kinds swim at "+std::to_string(int(z))+" m"); }
            std::vector<made::S::Model> models(kinds.size()); std::vector<std::thread> hands; for (std::size_t k=0;k<kinds.size();++k) hands.emplace_back([&,k] { made::dweller(in,int(k),true,models[k]); }); for (auto& h:hands) h.join();
            for (std::size_t k=0;k<kinds.size();++k) {
                const auto& m=models[k]; const std::string who=id+", "+kinds[k].name; std::uint32_t n=0; std::memcpy(&n,m.bin.data(),4); std::size_t want=4+n*12, most=0; for (std::uint32_t l=0;l<n;++l) { std::uint32_t v[2]; std::memcpy(v,m.bin.data()+4+l*12,8); want+=v[0]*16+(v[1]*2+3)/4*4; most=std::max<std::size_t>(most,v[1]/3); }
                if (!(n==3 && (m.bin.size()==want || m.bin.size()==want+4) && most<9000 && m.colour.size()==std::size_t(m.width*m.height*4) && m.relief.size()==m.colour.size())) check(false,who+": the shape of the file, a long line of what is wrong with it: "+std::to_string(m.bin.size())+" of "+std::to_string(want)+" bytes");
                if (!(m.half>kinds[k].shape.length*.3 && m.half<kinds[k].shape.length*1.3)) check(false,who+": half of it is "+std::to_string(m.half)+" m where its length is "+std::to_string(kinds[k].shape.length)+" m, which is not the same body");
                // Whoever has a head has eyes the shader can draw (part 8), a mouth cut open in fish and whales (part 9), and teeth in it if it hunts.
                { std::size_t eyes=0, mouth=0, teeth=0; std::uint32_t points=0; std::memcpy(&points,m.bin.data()+4,4); for (std::uint32_t p=0;p<points;++p) { const auto* q=m.bin.data()+4+n*12+std::size_t(p)*16; std::uint16_t u=0; std::memcpy(&u,q+12,2); eyes+=q[11]==8; mouth+=q[11]==9; teeth+=q[11]==9 && u>64000; }
                    const auto form=kinds[k].shape.form; const bool head=form==made::S::Form::fish || form==made::S::Form::eel || form==made::S::Form::whale || form==made::S::Form::swimmer; if (head && (!eyes || !mouth || ((kinds[k].shape.jaw>0 || form==made::S::Form::swimmer) && !teeth))) check(false,who+": a head with "+std::to_string(eyes)+" points of eyes, "+std::to_string(mouth)+" of a mouth and "+std::to_string(teeth)+" of teeth in the finest copy of its model"); }
                if (!bodies.insert(m.bin).second) check(false,who+": the same body as somebody else, though every planet should have those of its own");
            }
        }
    }
    check(planets>=8,std::to_string(planets)+" planets with somebody in the water"); return failed!=0;
}
