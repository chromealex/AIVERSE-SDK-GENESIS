// The worker of the page that computes the ground: maps in, sheets out. No renderer, no shared memory.
#include "AbodeMass.h"
#include "Bc7.h"
#include "CaveForm.h"
#include "Census.h"
#include "CisternForm.h"
#include "GrottoForm.h"
#include "Archon.h"
#include "FaunaPlace.h"
#include "../planet/Marsh.h"
#include "../planet/Shoal.h"
#include "../planet/Stoneworks.h"
#include "../planet/Fires.h"
#include "../planet/Graded.h"
#include "../planet/Heights.h"
#include "../planet/SeaTint.h"
#include "../planet/Turbid.h"
#include "../planet/Iceberg.h"
#include "../planet/IsleLand.h"
#include "../planet/Imagine.h"
#include "../planet/Melt.h"
#include "../planet/MoonHeights.h"
#include "../planet/Delve.h"
#include "../planet/Tracks.h"
#include "../planet/VentPlaces.h"
#include "Keel.h"
#include "Grown.h"
#include "Descended.h"
#include "DescendedKept.h"
#include "DescendedSea.h"
#include "Made.h"
#include "SeaMade.h"
#include "Meadow.h"
#include "CarriedTold.h"
#include "NationLand.h"
#include "MossBed.h"
#include "../planet/Felled.h"
#include "GasGrow.h"
#include "SeaKinds.h"
#include "Sheet.h"
#include "TownshipOf.h"
#include "VillageLand.h"
#include "../planet/Scars.h"
#include "VentGrow.h"
#include "../planet/Scars.h"
#include "../planet/Seabed.h"
#include "../planet/Scree.h"
#include "Lying.h"
#include "../planet/Tiles.h"
#include "../planet/Verdure.h"
#include "../planet/Vistas.h"
#include "../planet/Wood.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <emscripten/emscripten.h>

using namespace genesis;
namespace made=genesis::world::made;
using planet::Vec;

namespace {
std::vector<std::unique_ptr<planet::Surface>> bodies;
std::vector<std::unique_ptr<planet::SeaTint>> tints;            // by body, the seas of planets nobody has seen
std::vector<std::unique_ptr<planet::Heights>> heightsOf;        // by body, empty where nothing is measured finer than the map
std::vector<std::unique_ptr<planet::MoonHeights>> lolaOf;         // the same for the Moon
std::string words;
std::vector<std::uint8_t> township, works, form; std::vector<std::vector<std::uint8_t>> seeds; std::unique_ptr<world::Townships>* townships=nullptr;      // a history asks the ground it was made on: it goes with it
constexpr int N=world::kGrid, W=N+3;
double heights[W*W];
Vec points[W*W], ups[W*W];
planet::Cover cover[W*W];
world::Sheet sheet;

/// What the layers grow on a tile: the name of the layer and its rule. Bytes as Layer::give() takes them.
struct Grow { const char* layer; void (*grow)(const planet::Surface&, const planet::Tile&, std::vector<std::uint8_t>&); };
constexpr Grow kGrow[]{
    {"forest",planet::growWood},
    {"fauna",world::growFauna},
    {"grass",world::Meadow::grow},
    {"moss",world::MossBed::grow},
    {"fallen",planet::felled::grow},
    {"stoneworks",planet::stones::grow},
    {"vents",world::growVentTile},
    {"inside",world::growTape},
    {"smokes",world::growTape},
    {"eruptions",[](const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) { if (t==world::kGasTape) world::growGas(out); else planet::growFires(s,t,out); }},
    {"melts",planet::growMelt},
    {"plumes",world::growTape},
    {"floes",world::Keels::grow},
    {"bergs",[](const planet::Surface&, const planet::Tile& t, std::vector<std::uint8_t>& out) { planet::growBerg(t,out); }},
    {"pack",world::Rafts::grow},
    {"stones",[](const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) { if (t.level==world::Lying::level(s.radius())) world::Lying::survey(s,t,out); else planet::Scree::grow(s,t,out); }},
    {"undersea",world::growBed},
    {"cistern",[](const planet::Surface&, const planet::Tile& t, std::vector<std::uint8_t>& out) { world::cistern::pack(world::cistern::grow(world::cistern::Field{},t.level ? .7f : .5f,t.level ? 9 : 26),out); }},
    {"grotto",[](const planet::Surface&, const planet::Tile& t, std::vector<std::uint8_t>& out) { world::grotto::pack(world::grotto::grow(world::grotto::Field{world::grotto::Spec::of(std::uint32_t(t.x),int(t.y))},t.level ? .72f : .5f,t.level ? .45f : 1.f),out); }},
    {"caves",[](const planet::Surface&, const planet::Tile& t, std::vector<std::uint8_t>& out) { world::cave::pack(world::cave::carve(world::cave::Field(std::uint32_t(t.x)),t.level ? .75f : .5f,std::uint32_t(t.x)),out); }},
    {"isles",[](const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) { if (t.level>3) planet::growIsleGround(s,t,out); else planet::growIsle(t,out); }},
};
std::vector<std::uint8_t> grown;
/// A square of 6 degrees of tools/cities/world.py, 1440 x 1440, the root of the built share. Most of it is empty land: only the blocks of
/// 32 x 32 with something in them are kept, a tenth of its two megabytes or less.
class Built {
    static constexpr int kSide=1440, kBlock=32, kAcross=kSide/kBlock;
    std::vector<std::uint16_t> where_; std::vector<std::uint8_t> blocks_;       // number of a block, 0: empty
public:
    std::uint64_t used=0;
    Built()=default;
    explicit Built(const std::uint8_t* p) : where_(kAcross*kAcross,0) {
        for (int k=0;k<kAcross*kAcross;++k) {
            const auto* from=p+std::size_t(k/kAcross*kBlock)*kSide+k%kAcross*kBlock; bool any=false;
            for (int j=0;j<kBlock && !any;++j) any=std::any_of(from+j*kSide,from+j*kSide+kBlock,[](std::uint8_t v) { return v!=0; });
            if (!any) continue;
            for (int j=0;j<kBlock;++j) blocks_.insert(blocks_.end(),from+j*kSide,from+j*kSide+kBlock);
            where_[std::size_t(k)]=std::uint16_t(blocks_.size()/(kBlock*kBlock));
        }
        blocks_.shrink_to_fit(); if (blocks_.empty()) { where_.clear(); where_.shrink_to_fit(); }
    }
    int at(int x, int y) const {
        if (where_.empty()) return 0;
        const auto n=where_[std::size_t(y/kBlock*kAcross+x/kBlock)]; return n ? blocks_[std::size_t(n-1)*kBlock*kBlock+std::size_t(y%kBlock*kBlock+x%kBlock)] : 0;
    }
    std::size_t bytes() const { return blocks_.size(); }
};
std::map<int,Built> built; int builtOf=-1; std::uint64_t builtClock=0;
constexpr std::size_t kBuiltBytes=24u<<20;       // of all squares; the longest unused go first
/// Whether a square is at hand; one that is asked for stays longer.
bool builtHas(int k) { const auto i=built.find(k); if (i==built.end()) return false; i->second.used=++builtClock; return true; }
double builtAt(Vec d) {
    const double u=(planet::longitude(d)/360+.5)*86400-.5, v=(.5-planet::latitude(d)/180)*43200-.5; const int i=int(std::floor(u)), j=int(std::floor(v)); double o=0;
    for (int k=0;k<4;++k) { const int x=((i+(k&1))%86400+86400)%86400, y=std::clamp(j+(k>>1),0,43199); const auto s=built.find(y/1440*60+x/1440); if (s==built.end()) continue; const double w=s->second.at(x%1440,y%1440)/255.; o+=w*w*((k&1) ? u-i : 1-u+i)*((k>>1) ? v-j : 1-v+j); }
    return o;
}
constexpr double kStreets=10;
/// Roads lie on graded ground (planet/Graded.h): what a direction still waits for, "road/x/y" of a cell of zoom 14 and the heights under it.
struct Road14 { int x, y; town::Cell c; }; std::list<Road14> roads;      // read, but not laid yet: their heights are on the way
void gradeWants(int body, Vec d, std::vector<std::string>& list) {
    auto* g=std::size_t(body)<heightsOf.size() && heightsOf[std::size_t(body)] ? planet::gradedOf(bodies[std::size_t(body)].get()) : nullptr; if (!g) return; const auto& h=*heightsOf[std::size_t(body)]; if (h.draft()) return;
    planet::Graded::cells(d,[&](int x, int y, double, double) {
        if (y<0 || y>=16384 || g->has(x,y)) return; const auto i=std::find_if(roads.begin(),roads.end(),[&](const Road14& r) { return r.x==x && r.y==y; });
        const auto from=list.size(); if (i==roads.end()) list.push_back("road/"+std::to_string(x)+"/"+std::to_string(y)); const bool here=i!=roads.end();
        town::Cell at; at.z=14; at.x=std::uint32_t(x); at.y=std::uint32_t(y); at.place(); if (!here || !i->c.roads.empty()) for (int k=0;k<9;++k) h.wideWants(at.direction(town::kUnit*(k%3)*.5,town::kUnit*(k/3)*.5),list);
        if (list.size()>from) return;
        g->lay(i->c,[&](Vec v, double& o) { if (!h.wide(v,o)) return false; if (o<1.2) { if (o<-.5 && !h.sunken(v)) return false; if (!h.sunken(v)) o=1.2; } return true; }); roads.erase(i);
    });
}
std::map<int,std::vector<town::Great>> spanned;     // large bridges by squares of zoom 6, y*64+x
std::list<town::Cell> towns;        // cells of zoom 14 read last: their streets and their houses are asked for one after another
}

extern "C" {
/// Room for the maps of a body, which the page fills in place: a copy more would stay in the heap of every worker for good. Bytes of the
/// relief, then width and height of life, ground and color; 0: no such picture. Three bytes a pixel; color, if its sides are even, as Tones.
struct Incoming { std::vector<std::uint8_t> relief; planet::Picture pictures[3]; };
EMSCRIPTEN_KEEPALIVE Incoming* world_maps(int relief, int w0, int h0, int w1, int h1, int w2, int h2) {
    auto* o=new Incoming; o->relief.resize(std::size_t(relief)); const int size[3][2]{{w0,h0},{w1,h1},{w2,h2}};
    for (int i=0;i<3;++i) { auto& p=o->pictures[i]; p.width=size[i][0]; p.height=size[i][1]; const auto n=std::size_t(p.width)*std::size_t(p.height);
        if (i==2 && n && !(p.width&1) && !(p.height&1)) { p.tones.width=p.width; p.tones.height=p.height; p.tones.tone.resize(n); p.tones.hue.resize(n/2); } else p.rgb.resize(n*3); }
    return o;
}
/// Where it goes: 0 the relief, 1 to 3 the pictures, 4 the hue of the color, null when it has none apart.
EMSCRIPTEN_KEEPALIVE std::uint8_t* world_maps_at(Incoming* m, int which) {
    if (!which) return m->relief.data(); auto& p=m->pictures[std::min(which-1,2)]; return which==4 ? p.tones.hue.data() : p.tones.tone.empty() ? p.rgb.data() : p.tones.tone.data();
}
EMSCRIPTEN_KEEPALIVE void world_maps_drop(Incoming* m) { delete m; }
/// Takes the maps. Returns the body's number.
EMSCRIPTEN_KEEPALIVE int world_open(const char* json, int length, int w, int h, Incoming* maps) {
    const std::unique_ptr<Incoming> m(maps); if (m->relief.size()!=std::size_t(w)*std::size_t(h)*2) return -1;
    bodies.push_back(planet::open({std::string_view(json,std::size_t(length)),w,h,m->relief.data(),std::move(m->pictures[0]),std::move(m->pictures[1]),{},std::move(m->pictures[2])}));
    tints.resize(bodies.size()); tints.back()=planet::SeaTint::of(planet::Json(std::string_view(json,std::size_t(length))));
    if (auto* g=planet::groundOf(bodies.back().get())) g->afloat();      // the layers Pack and Floes draw the ice of the sea
    return bodies.back() ? int(bodies.size())-1 : -1;
}
/// The ice of the sea for a time of the year (planet/Season.h), w x w/2 bytes.
EMSCRIPTEN_KEEPALIVE void world_frozen(int body, const std::uint8_t* ice, int size, int w) { if (auto* g=planet::groundOf(bodies[std::size_t(body)].get())) g->frozen({ice,ice+size},w); }
/// A rocky planet from its numbers alone (planet/Imagine.h, worlds.json): a globe.json and the files that would lie beside it. Seconds of work.
/// `which`: 0 globe.json, 1 the relief as height.bin unpacked, 2 life and 3 ground, half as wide, 4 the clouds; three bytes a pixel. 0: not such numbers.
EMSCRIPTEN_KEEPALIVE planet::Imagined* world_imagine(const char* json, int length, int width) {
    auto o=std::make_unique<planet::Imagined>(planet::imagine({json,std::size_t(length)},width)); return o->globe.empty() ? nullptr : o.release();
}
EMSCRIPTEN_KEEPALIVE const std::uint8_t* world_imagined(const planet::Imagined* o, int which) {
    return which==0 ? reinterpret_cast<const std::uint8_t*>(o->globe.data()) : which==1 ? o->relief.data() : which==2 ? o->life.data() : which==3 ? o->ground.data() : o->clouds.data();
}
EMSCRIPTEN_KEEPALIVE int world_imagined_size(const planet::Imagined* o, int which) { return int(which==0 ? o->globe.size() : which==1 ? o->relief.size() : which==2 ? o->life.size() : which==3 ? o->ground.size() : o->clouds.size()); }
/// The history of the people of a planet of these numbers with `moons` moons: nationTold() of NationLand.h, some ten seconds of work; {"no": word} where there is none, known at once
/// (kindred::No, "beasts": no beasts at all, "place": no ground for a camp, "deep": they live under water, and no history came of it). The text is good until the next call.
EMSCRIPTEN_KEEPALIVE const char* world_nation(const char* json, int length, int moons) {
    static std::string text; static constexpr const char* why[]{"place","young","never","limbs","taken"}; const std::string_view numbers(json,std::size_t(length)); const planet::Json n(numbers); made::B::Input in;
    if (!made::read(n,in)) return "{\"no\":\"beasts\"}";
    const auto all=genesis::world::peopled(numbers,moons); text=genesis::world::allTold(all,genesis::world::carriedTold(all));
    if (text.empty()) text=std::string("{\"no\":\"")+(all.under ? "deep" : why[std::size_t(all.no)])+"\"}"; return text.c_str();
}
EMSCRIPTEN_KEEPALIVE void world_imagined_drop(planet::Imagined* o) { delete o; }
/// The kinds of the planet that was asked about last: a second for the whole list, and its bodies are asked for one after another.
const made::List* listed(const char* json, int length) {
    static std::string of; static made::List l; const std::string_view text(json,std::size_t(length)); if (of==text) return &l;
    of.clear(); l={}; if (!made::read(planet::Json(text),l.in)) return nullptr; l.kinds=made::kinds(l.in); of=text; return &l;
}
/// Of what sources grown animals are made (build.sh), as GENESIS_FORMS below; empty: a browser keeps none.
#ifndef GENESIS_LIVES
#define GENESIS_LIVES ""
#endif
std::string livesOf, livesFile; made::Lineage lives;
/// folk: also the people of the visitor. They come out of the whole tree and not out of a file. "ownbeasts": the choosing itself throws its dice for this visitor (src/Own.h), on the same planet.
bool grows(std::string_view text, made::B::Input& in, bool& folk) {
    const planet::Json j(text); folk=j.yes("treefolk"); if (!j.yes("grown") || !made::read(j,in) || !in.cast.empty()) return false;
    if (j.yes("ownbeasts") && !in.who.empty()) in.seed=made::paged(aiverse::genesis::own::seed(made::paged(in.seed),in.who,aiverse::genesis::own::Of::beasts)); return true;
}
/// The same for a planet whose numbers ask for bodies that grew and were chosen ("grown":true, Descended.h); nothing for the others.
const made::Lineage* descended(const char* json, int length) {
    const std::string_view text(json,std::size_t(length)); if (livesOf==text) return &lives;
    made::B::Input in; bool folk=false; if (!grows(text,in,folk)) return nullptr; lives=made::lineage(in,folk); livesOf=text; return &lives;
}
/// The page brings them itself before it asks (ground-worker.js), or the first question waits for the whole choosing: out of a file (DescendedKept.h), one of the site or one this browser
/// has kept, else by the choosing in pieces. The key tells planets and rules apart, empty: no file for it. The others answer 1 when it is done.
EMSCRIPTEN_KEEPALIVE const char* world_descended_key(const char* json, int length) { static std::string key; key.clear(); made::B::Input in; bool folk=false; if (grows({json,std::size_t(length)},in,folk) && !folk) { char t[24]; std::snprintf(t,sizeof t,"-%016llx",static_cast<unsigned long long>(made::kept::sign(in))); key=std::string(GENESIS_LIVES)+t; } return key.c_str(); }
EMSCRIPTEN_KEEPALIVE int world_descended(const char* json, int length, const char* file, int size) {
    const std::string_view text(json,std::size_t(length)); if (livesOf==text) return 1; made::B::Input in; made::Lineage l; bool folk=false; if (!grows(text,in,folk) || folk || !made::recall({file,std::size_t(size)},in,l)) return 0; lives=std::move(l); livesOf=text; return 1;
}
/// Whether a file is of these numbers.
EMSCRIPTEN_KEEPALIVE int world_descended_fits(const char* json, int length, const char* file, int size) { made::B::Input in; made::Lineage l; bool folk=false; return grows({json,std::size_t(length)},in,folk) && !folk && made::recall({file,std::size_t(size)},in,l); }
EMSCRIPTEN_KEEPALIVE int world_descended_try(const char* json, int length, int children) {
    static std::string of; static std::unique_ptr<made::Choosing> now; const std::string_view text(json,std::size_t(length)); if (livesOf==text) return 1;
    if (!now || of!=text) { made::B::Input in; bool folk=false; if (!grows(text,in,folk)) return 1; now=std::make_unique<made::Choosing>(in,folk); of=text; } if (!now->run(children)) return 0; lives=now->end(); livesOf=of; now.reset(); return 1;
}
/// The same for another visit: what the scene shows now stays, and at the end the file is there to be kept.
EMSCRIPTEN_KEEPALIVE int world_descended_ahead(const char* json, int length, int children) {
    static std::string of; static std::unique_ptr<made::Choosing> now; const std::string_view text(json,std::size_t(length));
    if (!now || of!=text) { made::B::Input in; bool folk=false; if (!grows(text,in,folk)) return 1; now=std::make_unique<made::Choosing>(in); of=text; } if (!now->run(children)) return 0; livesFile=made::keep(now->end()); now.reset(); return 1;
}
/// What to keep: world_descended_keep() makes it of the planet that was brought last.
EMSCRIPTEN_KEEPALIVE void world_descended_keep() { livesFile=made::keep(lives); }
EMSCRIPTEN_KEEPALIVE const char* world_descended_file() { return livesFile.data(); }
EMSCRIPTEN_KEEPALIVE int world_descended_size() { return int(livesFile.size()); }
/// Who lives on a planet by its numbers (Made.h): the kinds as a piece of fauna.json, a text for UTF8ToString() good until the next call; empty: nobody.
EMSCRIPTEN_KEEPALIVE const char* world_kinds(const char* json, int length, const char* id) {
    static std::string text; text.clear(); if (const auto* g=descended(json,length)) { text=made::table(id,*g); return text.c_str(); } made::List l; if (made::read(planet::Json({json,std::size_t(length)}),l.in)) text=made::table(id,l); return text.c_str();
}
/// One of them whole. `which` of the parts: 0 the .glb without pictures, 1 to 3 its pictures, size x size x 4 bytes: colour, normals, roughness. 0: there is none.
EMSCRIPTEN_KEEPALIVE made::Whole* world_creature(const char* json, int length, int kind, int size) {
    if (const auto* g=descended(json,length)) return kind>=0 && kind<int(g->kinds.size()) ? new made::Whole(made::whole(*g,kind,size)) : nullptr;
    const auto* l=listed(json,length); return l && kind>=0 && kind<int(l->kinds.size()) ? new made::Whole(made::whole(*l,kind,size)) : nullptr;
}
EMSCRIPTEN_KEEPALIVE const std::uint8_t* world_creature_part(const made::Whole* o, int which) { return which==0 ? reinterpret_cast<const std::uint8_t*>(o->glb.data()) : which==1 ? o->skin.colour.data() : which==2 ? o->skin.normal.data() : o->skin.orm.data(); }
EMSCRIPTEN_KEEPALIVE int world_creature_size(const made::Whole* o, int which) { return int(which==0 ? o->glb.size() : o->skin.colour.size()); }
EMSCRIPTEN_KEEPALIVE void world_creature_drop(made::Whole* o) { delete o; }
/// Plant `number` of the list of a planet (planet/Herbs.h) whole, for the forest: `size` pixels to a side of its leaves, so many individuals. 0: there is none.
EMSCRIPTEN_KEEPALIVE world::Grown* world_plant(const char* json, int length, int number, int size, int variants) {
    const auto all=planet::herbs(planet::Json({json,std::size_t(length)})); return number>=0 && number<int(all.size()) ? world::grown(all[std::size_t(number)].genome,world::sideOf(all[std::size_t(number)].tallM,size),variants).release() : nullptr;
}
/// Its parts, world::Grown::kParts of them: the model, then the pictures of leaves and rind, side x side x 4 bytes.
EMSCRIPTEN_KEEPALIVE const std::uint8_t* world_plant_part(const world::Grown* o, int which) { return o->part(which); }
EMSCRIPTEN_KEEPALIVE int world_plant_size(const world::Grown* o, int which) { return o->size(which); }
EMSCRIPTEN_KEEPALIVE int world_plant_side(const world::Grown* o, int which) { return o->side(which); }
EMSCRIPTEN_KEEPALIVE void world_plant_drop(world::Grown* o) { delete o; }
/// Who lives in its water (SeaMade.h): lines of life::Computed, good until the next call; empty: nobody.
EMSCRIPTEN_KEEPALIVE const char* world_waters(const char* json, int length, const char* id) {
    static std::string text; text.clear(); if (const auto* g=descended(json,length)) { text=made::waters(id,*g); return text.c_str(); } made::B::Input in; if (made::read(planet::Json({json,std::size_t(length)}),in)) text=made::waters(id,in); return text.c_str();
}
/// One of them whole. `which` of the parts: 0 the shape, 1 the colours, 2 the small relief, both width x height x 4 bytes. 0: there is none.
EMSCRIPTEN_KEEPALIVE made::S::Model* world_dweller(const char* json, int length, int kind, int lean) {
    auto o=std::make_unique<made::S::Model>(); if (const auto* g=descended(json,length)) return made::dweller(*g,kind,lean,*o) ? o.release() : nullptr;
    made::B::Input in; return made::read(planet::Json({json,std::size_t(length)}),in) && made::dweller(in,kind,lean,*o) ? o.release() : nullptr;
}
EMSCRIPTEN_KEEPALIVE const std::uint8_t* world_dweller_part(const made::S::Model* o, int which) { return (which==0 ? o->bin : which==1 ? o->colour : o->relief).data(); }
EMSCRIPTEN_KEEPALIVE int world_dweller_size(const made::S::Model* o, int which) { return which==3 ? o->width : which==4 ? o->height : int((which==0 ? o->bin : which==1 ? o->colour : o->relief).size()); }
EMSCRIPTEN_KEEPALIVE void world_dweller_drop(made::S::Model* o) { delete o; }
/// Its maps are not needed any more; the number stays taken.
EMSCRIPTEN_KEEPALIVE void world_close(int body) { if (townships) townships->reset(); bodies[std::size_t(body)].reset(); if (std::size_t(body)<heightsOf.size()) heightsOf[std::size_t(body)].reset(); if (std::size_t(body)<lolaOf.size()) lolaOf[std::size_t(body)].reset(); }
/// A small body: its entry of bodies.json, shape.bin in the place of the relief and one picture, the color.
EMSCRIPTEN_KEEPALIVE int world_open_rock(const char* json, int length, Incoming* maps) {
    const std::unique_ptr<Incoming> m(maps); bodies.push_back(planet::openRock({std::string_view(json,std::size_t(length)),m->relief.empty() ? nullptr : m->relief.data(),m->relief.size(),std::move(m->pictures[2])}));
    return bodies.back() ? int(bodies.size())-1 : -1;
}
/// The Earth's built-up land, a square at a time, so that streets lie level. No bytes: nothing is built there.
EMSCRIPTEN_KEEPALIVE void world_built(int body, int row, int column, const std::uint8_t* bytes, int size) {
    if (builtOf!=body) { builtOf=body; if (auto* g=planet::groundOf(bodies[std::size_t(body)].get())) g->level(builtAt); }
    std::vector<std::uint8_t> wide_; constexpr int N=1440, W=2; if (size==N*N) { wide_.assign(bytes,bytes+size);
    // A park in the middle of a town was levelled with it: half a kilometre to a pixel, so two pixels around count too, at less.
    std::vector<float> line(std::size_t(N)*N); const auto part=[&](int x, int y) { const float w=float(bytes[y*N+x])/255; return w*w; };
    for (int y=0;y<N;++y) { float sum=0; for (int x=-W;x<=W;++x) sum+=part(std::max(x,0),y); for (int x=0;x<N;++x) { line[std::size_t(y*N+x)]=sum; sum+=part(std::min(x+W+1,N-1),y)-part(std::max(x-W,0),y); } }
    std::vector<float> sum(N); for (int y=-W;y<=W;++y) for (int x=0;x<N;++x) sum[std::size_t(x)]+=line[std::size_t(std::max(y,0)*N+x)];
    for (int y=0;y<N;++y) for (int x=0;x<N;++x) { auto& s=sum[std::size_t(x)]; const float wide=std::clamp(s/((2*W+1)*(2*W+1))*.7f,0.f,1.f); if (wide>part(x,y)) wide_[std::size_t(y*N+x)]=std::uint8_t(std::lround(std::sqrt(wide)*255)); s+=line[std::size_t(std::min(y+W+1,N-1)*N+x)]-line[std::size_t(std::max(y-W,0)*N+x)]; } }
    auto& own=built[row*60+column]; own=size==N*N ? Built(wide_.data()) : Built(); own.used=++builtClock;
    for (;;) {
        std::size_t all=0; auto old=built.end(); for (auto i=built.begin();i!=built.end();++i) { all+=i->second.bytes(); if (i->second.bytes() && (old==built.end() || i->second.used<old->second.used)) old=i; }
        if (all<=kBuiltBytes || old==built.end() || &old->second==&own) break;
        built.erase(old);
    }
}
/// Measured heights of a body that world_open() made, files as planet/Heights.h takes them. 0: they do not open.
EMSCRIPTEN_KEEPALIVE int world_heights(int body, const char* json, int length, const std::uint8_t* names, int n, const std::uint8_t* blocks, int m, const std::uint8_t* geoid, int g) {
    auto* ground=planet::groundOf(bodies[std::size_t(body)].get()); if (!ground) return 0;
    auto h=std::make_unique<planet::Heights>(120);
    if (!h->open({json,std::size_t(length)},{names,std::size_t(n)},{blocks,std::size_t(m)},{geoid,std::size_t(g)})) return 0;
    if (heightsOf.size()<=std::size_t(body)) heightsOf.resize(std::size_t(body)+1);
    if (auto* bed=planet::bedOf(bodies[std::size_t(body)].get())) { bed->measure(h.get()); bed->drained([of=h.get()](Vec d) { return of->sunken(d); }); }
    if (const auto* marsh=planet::marshOf(bodies[std::size_t(body)].get())) marsh->measure(h.get());
    h->level(builtAt); ground->measure(h.get()); heightsOf[std::size_t(body)]=std::move(h); return 1;
}
/// Lakes of a body, once, after its heights: lakes.bin as planet/Heights.h takes it. 0: it does not open.
EMSCRIPTEN_KEEPALIVE int world_lakes(int body, const std::uint8_t* names, int n, const std::uint8_t* blocks, int m) {
    return std::size_t(body)<heightsOf.size() && heightsOf[std::size_t(body)] && heightsOf[std::size_t(body)]->lakes({names,std::size_t(n)},{blocks,std::size_t(m)});
}
/// Silt in the sea of a body, once, after its heights: silt/earth.bin as planet/Murk.h takes it. 0: it does not open.
EMSCRIPTEN_KEEPALIVE int world_murk(int body, const std::uint8_t* file, int n) {
    return std::size_t(body)<heightsOf.size() && heightsOf[std::size_t(body)] && heightsOf[std::size_t(body)]->murk({file,std::size_t(n)});
}
/// The next place of a walk; `begins`: after a jump or a new one.
EMSCRIPTEN_KEEPALIVE void world_tread(int body, double lat, double lon, int begins) {
    auto& s=bodies[std::size_t(body)]; if (s->folded()) return; s=planet::Tracks::bare(std::move(s)); static_cast<planet::Tracks*>(s.get())->tread(planet::direction(lat,lon),begins);
}
/// The print of one heavy foot (planet/Tracks.h paw()). Without a size: all of them are gone.
EMSCRIPTEN_KEEPALIVE void world_paw(int body, double lat, double lon, double heading, int hind, int side, double size) {
    auto& s=bodies[std::size_t(body)]; if (s->folded()) return; s=planet::Tracks::bare(std::move(s)); auto* t=static_cast<planet::Tracks*>(s.get()); if (size>0) t->paw(planet::direction(lat,lon),heading,hind,side,size); else t->unpaw();
}
/// Ruts and footprints of a body, once, after its heights (planet/Tracks.h).
EMSCRIPTEN_KEEPALIVE void world_tracks(int body, const std::uint8_t* bytes, int size) { auto& s=bodies[std::size_t(body)]; if (!s->folded()) s=planet::Tracks::press(std::move(s),{bytes,std::size_t(size)}); }
/// Measured depths, four numbers each: the direction and metres (Wrecks::deeps). Before the tiles are asked for.
EMSCRIPTEN_KEEPALIVE void world_deeps(int body, const double* q, int n) {
    auto* bed=dynamic_cast<planet::Seabed*>(bodies[std::size_t(body)].get()); if (!bed) return;
    std::vector<planet::Seabed::Deep> d; for (int i=0;i<n;++i,q+=4) d.push_back({{q[0],q[1],q[2]},q[3]}); bed->deeps(std::move(d));
}
/// Measured heights of the Moon or Mars, planet/MoonHeights.h. 0: the list does not open.
EMSCRIPTEN_KEEPALIVE int world_moon(int body, const char* json, int length) {
    auto* ground=planet::groundOf(bodies[std::size_t(body)].get()); if (!ground) return 0;       // it lies under Drifts and Tracks
    auto h=std::make_unique<planet::MoonHeights>(); if (!h->open({json,std::size_t(length)})) return 0;
    if (lolaOf.size()<=std::size_t(body)) lolaOf.resize(std::size_t(body)+1);
    ground->measure(h.get()); lolaOf[std::size_t(body)]=std::move(h); return 1;
}
EMSCRIPTEN_KEEPALIVE int world_moon_piece(int body, int piece, const std::uint8_t* raw, int size) { return lolaOf[std::size_t(body)]->piece(piece,{raw,std::size_t(size)}); }
/// Until it is switched off, the measured heights of a body are taken as for a draft (planet/Heights.h): by world_lacks() and world_sheet() alike.
/// Zooms of the heights that come packed (Relief.cpp); and whether a draft of a tile is anything less than the tile.
EMSCRIPTEN_KEEPALIVE void world_packed(int body, int zoom) { if (std::size_t(body)<heightsOf.size() && heightsOf[std::size_t(body)]) heightsOf[std::size_t(body)]->packed(zoom); }
EMSCRIPTEN_KEEPALIVE int world_drafty(int body, int level) { return (builtOf==body && level>=7) || (std::size_t(body)<heightsOf.size() && heightsOf[std::size_t(body)] && heightsOf[std::size_t(body)]->drafty(planet::Tile{0,level,0,0}.side(bodies[std::size_t(body)]->radius())/N)); }
EMSCRIPTEN_KEEPALIVE void world_draft(int body, int on) { if (std::size_t(body)<heightsOf.size() && heightsOf[std::size_t(body)]) heightsOf[std::size_t(body)]->draft(on); }
/// things: for stones and trees, not for the ground: they are laid once, as deep as a fine mesh, and a tile twice as wide waits for the roads as well.
/// Names of files a tile still waits for, one a line; empty: it may be filled. Of the Moon lola/PIECE/FIRST BYTE/LENGTH, and the file if it is not heights.bin.
EMSCRIPTEN_KEEPALIVE const char* world_lacks(int body, int face, int level, int x, int y, int things) {
    words.clear();
    if (std::size_t(body)<heightsOf.size() && heightsOf[std::size_t(body)]) for (const auto& w:heightsOf[std::size_t(body)]->wants({face,level,x,y},N)) { words+=w; words+='\n'; }
    if (const planet::Tile t{face,level,x,y}; t.side(bodies[std::size_t(body)]->radius())/N<=planet::Graded::kFinest*(things ? 1.5 : 1)) {
        std::vector<std::string> list; for (int j=0;j<=4;++j) for (int i=0;i<=4;++i) gradeWants(body,planet::normalize(t.at(i/4.,j/4.)),list);
        for (const auto& w:list) if (words.find(w+'\n')==std::string::npos) words+=w+'\n';
    }
    if (const auto* bed=planet::bedOf(bodies[std::size_t(body)].get()); bed && std::size_t(body)<heightsOf.size() && heightsOf[std::size_t(body)]) {
        const auto& h=*heightsOf[std::size_t(body)]; const bool drafts=h.sketch(false);
        for (const auto& [step,places]:bed->leans({face,level,x,y},N)) for (const auto& w:h.wants(places,step)) if (words.find(w+'\n')==std::string::npos) words+=w+'\n';
        h.sketch(drafts);
    }
    if (const auto* marsh=planet::marshOf(bodies[std::size_t(body)].get()); marsh && std::size_t(body)<heightsOf.size() && heightsOf[std::size_t(body)]) {
        const auto& h=*heightsOf[std::size_t(body)]; const bool drafts=h.sketch(false);
        for (const auto& [step,places]:marsh->leans({face,level,x,y},N)) for (const auto& w:h.wants(places,step)) if (words.find(w+'\n')==std::string::npos) words+=w+'\n';
        h.sketch(drafts);
    }
    if (builtOf==body && level>=7 && !(std::size_t(body)<heightsOf.size() && heightsOf[std::size_t(body)] && heightsOf[std::size_t(body)]->draft())) {         // squares of the built-up land under the tile, 300 KB each: a draft does without
        const planet::Tile t{face,level,x,y}; for (const double v:{-.05,.5,1.05}) for (const double u:{-.05,.5,1.05}) { const Vec d=planet::normalize(t.at(u,v)); const int i=std::clamp(int((planet::longitude(d)/360+.5)*60),0,59), j=std::clamp(int((.5-planet::latitude(d)/180)*30),0,29);
            if (const auto w="built/"+std::to_string(j)+"-"+std::to_string(i); !builtHas(j*60+i) && words.find(w+'\n')==std::string::npos) words+=w+'\n'; }
    }
    if (std::size_t(body)<lolaOf.size() && lolaOf[std::size_t(body)]) for (const int k:lolaOf[std::size_t(body)]->wants({face,level,x,y},N)) { const auto [from,size]=lolaOf[std::size_t(body)]->range(k); words+="lola/"+std::to_string(k)+"/"+std::to_string(from)+"/"+std::to_string(size); if (const auto& f=lolaOf[std::size_t(body)]->file(k); !f.empty()) words+="/"+f; words+='\n'; }
    if (const auto* s=planet::scarsOf(bodies[std::size_t(body)].get())) {
        for (const auto id:s->wants({face,level,x,y},N)) { words+="plot/"; words+=id; words+='\n'; }
        if (std::size_t(body)<heightsOf.size() && heightsOf[std::size_t(body)]) for (const auto& t:s->leans({face,level,x,y},N)) for (const auto& w:heightsOf[std::size_t(body)]->wants(t,int(std::lround(t.side(bodies[std::size_t(body)]->radius())/planet::Scars::kFine))))
            if (words.find(w+'\n')==std::string::npos) words+=w+'\n';
    }
    return words.c_str();
}
EMSCRIPTEN_KEEPALIVE int world_terrain(int body, int z, int x, int y, const std::uint8_t* pixels, int size, const char* sources) { return heightsOf[std::size_t(body)]->terrain(z,x,y,{pixels,std::size_t(size)},sources); }
/// The roads of a cell of zoom 14 for the ground under them, a tile of Overture Maps; no bytes: there are none.
EMSCRIPTEN_KEEPALIVE void world_road(int, int x, int y, const std::uint8_t* tile, int size) {
    Road14 r{x,y,{}}; if (!size || !town::readTiles(std::uint32_t(x),std::uint32_t(y),{},{tile,std::size_t(size)},{},r.c)) { r.c=town::Cell{}; r.c.z=14; r.c.x=std::uint32_t(x); r.c.y=std::uint32_t(y); r.c.place(); }
    while (roads.size()>=60) roads.pop_back(); roads.push_front(std::move(r));
}
/// The picture of a piece of land (planet/Scars.h), RGBA; no size: it did not come and is not asked for again.
EMSCRIPTEN_KEEPALIVE int world_plot(int body, const char* id, const std::uint8_t* rgba, int w, int h) { auto* s=planet::scarsOf(bodies[std::size_t(body)].get()); return s && s->plot(id,w,h,rgba); }
/// A map tile with the line of the sea, shore/z/x/y.
EMSCRIPTEN_KEEPALIVE int world_shore(int body, int z, int x, int y, const std::uint8_t* tile, int size) { return heightsOf[std::size_t(body)]->shore(z,x,y,{tile,std::size_t(size)}); }
EMSCRIPTEN_KEEPALIVE int world_ice(int body, const char* name, const std::uint8_t* raw, int size) { return heightsOf[std::size_t(body)]->sheet(name,{raw,std::size_t(size)}); }
/// Returns the number of bytes at world_grown().
EMSCRIPTEN_KEEPALIVE int world_grow(const char* layer, int body, int face, int level, int x, int y) {
    grown.clear();
    for (const auto& g:kGrow) if (g.grow && std::string_view(g.layer)==layer) g.grow(*bodies[std::size_t(body)],{face,level,x,y},grown);
    return int(grown.size());
}
EMSCRIPTEN_KEEPALIVE const std::uint8_t* world_grown() { return grown.data(); }
/// The finest places of an invented planet (planet/Vistas.h) as JSON: what kind, its height, and where the camera stands. [] elsewhere.
EMSCRIPTEN_KEEPALIVE const char* world_vistas(int body, int count) {
    words="["; if (const auto* v=planet::vistasOf(bodies[std::size_t(body)].get())) for (const auto* p:v->finest(count)) {
        const auto q=v->pose(*p); char row[320]; std::snprintf(row,sizeof row,"%s{\"kind\":\"%s\",\"tall\":%.0f,\"water\":%d,\"lat\":%.6f,\"lon\":%.6f,\"distance\":%.1f,\"tilt\":%.2f,\"heading\":%.2f}",
            words.size()>1 ? "," : "",planet::Vista::kNames[p->kind],p->tall,p->pool.a>0 && !p->frozen,q.lat,q.lon,q.distance,q.tilt,q.heading); words+=row;
        if (p->kind==planet::Vista::Cone) { std::snprintf(row,sizeof row,",\"fire\":%d,\"heat\":%.1f",p->fire.awake,v->heat()); words.insert(words.size()-1,row);
            if (p->fire.awake) { std::snprintf(row,sizeof row,",\"lake\":[%.6f,%.6f,%.0f]",planet::latitude(p->at),planet::longitude(p->at),p->fire.mouth); words.insert(words.size()-1,row); } }
        if (double lat, lon;v->dusk(*p,lat,lon)) { std::snprintf(row,sizeof row,",\"sun\":[%.4f,%.4f]",lat,lon); words.insert(words.size()-1,row); }
    }
    words+="]"; return words.c_str();
}
/// The towns of a planet, kept with the history they came out of.
const world::Townships* townsOf(int body, const std::string& text, int moons, bool city) {
    static std::unique_ptr<world::Townships> kept; static int of=-1; if (!kept || of!=body || kept->text!=text || (city ? !kept->any() : kept->limbs)) { kept.reset(); of=body; kept=std::make_unique<world::Townships>(*bodies[std::size_t(body)],text,moons,city); townships=&kept; } return kept.get();      // a whole city tells by itself that somebody lives there
}
/// The ground a village of that year stands on, to be reckoned house by house (VillageLand.h): bytes at world_village_bytes(); 0: nobody lives there then, or too many for that.
std::vector<std::uint8_t> villageLand;
EMSCRIPTEN_KEEPALIVE int world_village(int body, const char* json, int length, int moons, int index, double year) {
    villageLand.clear(); const auto* t=townsOf(body,{json,std::size_t(length)},moons,false); planet::Vec up; world::village::Place p; if (!t->lies(index,year,up,p.people,p.before) || p.people>world::village::kMost) return 0;
    p.lat=planet::latitude(up); p.lon=planet::longitude(up); p.land=world::Ground(t->ground(),p.lat,p.lon).land(world::village::kCells,world::village::kCell); villageLand=world::village::pack(std::move(p)); return int(villageLand.size());
}
EMSCRIPTEN_KEEPALIVE const std::uint8_t* world_village_bytes() { return villageLand.data(); }
/// A settlement of the people of an invented planet (Township.h) by its numbers, the index-th by people in that year. The history of its people takes seconds and is kept.
/// Returns the bytes at world_township_bytes(); 0: nobody lives there then.
EMSCRIPTEN_KEEPALIVE int world_township(int body, const char* json, int length, int moons, int index, double year, int way, const std::uint8_t* found, int size, int lean) {      // found: a file of Found.h, or nothing
    township.clear(); world::Township t; works.clear(); world::abode::Found f; if (found && size>0 && !f.read(found,std::size_t(size))) std::fputs("township: the file of found houses is damaged\n",stderr); seeds.clear(); const bool city=f.place.people>0;
    if (const auto* kept=townsOf(body,{json,std::size_t(length)},moons,city);kept->of(index,year,t,way,&f)) { seeds=world::Townships::sow(t,lean); township=t.packed(); const auto* w=reinterpret_cast<const std::uint8_t*>(t.works.data()); works.assign(w,w+t.works.size()*sizeof(planet::Work)); } return int(township.size());
}
EMSCRIPTEN_KEEPALIVE const std::uint8_t* world_township_bytes() { return township.data(); }
/// What grows the forms of its houses (AbodeGrown.h): how many, the bytes of one, 0 of one the scene finds by itself. Any worker makes the form of them, bytes at world_form().
EMSCRIPTEN_KEEPALIVE int world_seeds() { return int(seeds.size()); }
EMSCRIPTEN_KEEPALIVE int world_seed_size(int i) { return int(seeds[std::size_t(i)].size()); }
EMSCRIPTEN_KEEPALIVE const std::uint8_t* world_seed(int i) { return seeds[std::size_t(i)].data(); }
EMSCRIPTEN_KEEPALIVE void world_seeds_clear() { seeds={}; }
EMSCRIPTEN_KEEPALIVE int world_form_grow(const std::uint8_t* bytes, int size) { world::abode::Seedling s; form.clear(); if (s.unpack(bytes,std::size_t(size))) form=s.grow().packed(); return int(form.size()); }
EMSCRIPTEN_KEEPALIVE const std::uint8_t* world_form() { return form.data(); }
EMSCRIPTEN_KEEPALIVE void world_form_clear() { form=std::vector<std::uint8_t>(); }
/// Of what sources forms are made (build.sh): those a browser has kept are good as long as this is the same.
#ifndef GENESIS_FORMS
#define GENESIS_FORMS ""
#endif
EMSCRIPTEN_KEEPALIVE const char* world_form_rules() { return GENESIS_FORMS; }
/// What that settlement has dug and heaped (planet/Delve.h), for world_dig() of every worker.
EMSCRIPTEN_KEEPALIVE int world_township_works() { return int(works.size()); }
EMSCRIPTEN_KEEPALIVE const std::uint8_t* world_township_works_bytes() { return works.data(); }
/// Pits and heaps of a body in place of those before; no bytes: the ground is whole again. The tiles over them have to be asked for anew.
EMSCRIPTEN_KEEPALIVE void world_dig(int body, const std::uint8_t* bytes, int size) {
    auto& s=bodies[std::size_t(body)]; if (!s || s->folded() || (size<=0 && !planet::Delve::of(s.get()))) return; std::vector<planet::Work> w(std::size_t(size)/sizeof(planet::Work)); if (!w.empty()) std::memcpy(w.data(),bytes,w.size()*sizeof(planet::Work));
    s=planet::Delve::bare(std::move(s)); planet::Delve::of(s.get())->dig(w);
}
/// Who of the kinds of world_kinds() and world_waters() finds a place on the maps of a body (Census.h): begun, fed with its parts one by one, read and let go.
EMSCRIPTEN_KEEPALIVE world::census::Count* world_census(const char* table, const char* water) { return new world::census::Count(world::census::count(table,water)); }
EMSCRIPTEN_KEEPALIVE int world_census_parts() { return world::census::Count::kSteps; }
EMSCRIPTEN_KEEPALIVE void world_census_part(world::census::Count* c, int body, int part) { c->step(*bodies[std::size_t(body)],part); }
EMSCRIPTEN_KEEPALIVE const char* world_census_end(world::census::Count* c, int body) { words=body<0 ? std::string() : c->text(*bodies[std::size_t(body)]); delete c; return words.c_str(); }
/// The nearest shallow water with light down to the bed, for a look at who lives in it: "latitude longitude depth"; empty where there is none.
EMSCRIPTEN_KEEPALIVE const char* world_shoal(int body, double lat, double lon) {
    words.clear(); planet::Shoal p; if (!planet::shoal(*bodies[std::size_t(body)],planet::direction(lat,lon),p)) return words.c_str();
    char t[96]; std::snprintf(t,sizeof t,"%.6f %.6f %.1f",planet::latitude(p.at),planet::longitude(p.at),p.bed); words=t; return words.c_str();
}
/// The nearest open deep of its sea, for a meeting with a giant (planet/Leviathan.h): as world_shoal().
EMSCRIPTEN_KEEPALIVE const char* world_deep(int body, double lat, double lon) {
    words.clear(); planet::Shoal p; if (!planet::deep(*bodies[std::size_t(body)],planet::direction(lat,lon),p)) return words.c_str();
    char t[96]; std::snprintf(t,sizeof t,"%.6f %.6f %.1f",planet::latitude(p.at),planet::longitude(p.at),p.bed); words=t; return words.c_str();
}
/// The nearest bog or swamp, a dry place beside its water: "latitude longitude warm heading", warm 0..1, heading: to the water, degrees; empty where there is none.
EMSCRIPTEN_KEEPALIVE const char* world_marsh(int body, double lat, double lon) {
    words.clear(); const auto& s=*bodies[std::size_t(body)]; Vec at; double way=0; if (!planet::nearestMarsh(s,planet::direction(lat,lon),at,&way)) return words.c_str();
    char t[96]; std::snprintf(t,sizeof t,"%.7f %.7f %.2f %.0f",planet::latitude(at),planet::longitude(at),s.mire(at).warm,way); words=t; return words.c_str();
}
/// The years since people landed on a body with a camp (planet/Verdure.h): what is filled from now on is as green as that.
EMSCRIPTEN_KEEPALIVE void world_verdure(int body, double years) { if (const auto* v=planet::verdureOf(bodies[std::size_t(body)].get())) v->years(years); }
EMSCRIPTEN_KEEPALIVE int world_sheet_size() { return int(sizeof(world::Sheet)); }
EMSCRIPTEN_KEEPALIVE const world::Sheet* world_sheet(int body, int face, int level, int x, int y) {
    const auto& s=*bodies[std::size_t(body)];
    const planet::Tile t{face,level,x,y};
    const double R=s.radius(), sea=s.sea(); const bool folded=s.folded();
    std::fill(cover,cover+W*W,planet::Cover{});      // a surface sets only what it knows of: what the planet before had left stood on this one, as the colour of its stones
    if (folded) { s.lay(t,N,points,ups,cover); for (int k=0;k<W*W;++k) heights[k]=planet::length(points[k])-R; } else s.fill(t,N,heights,cover);
    // A lake is drawn by the ground itself: its mesh lies at the water, its texels say so by ice and grass both full, which no other ground has, and by rock where it seldom freezes (Ground.h): 160, for what is over that is foam.
    static bool lake[W*W], open[W*W]; static float fathoms[W*W]; const planet::Heights* lakes=std::isfinite(sea) && std::size_t(body)<heightsOf.size() ? heightsOf[std::size_t(body)].get() : nullptr;
    const double far=lakes && lakes->spacing(t.side(R)/N)<=0 ? 400 : 0;      // tiles too wide for the measured heights stand on the map of the globe: there the outline alone counts
    for (int j=0;j<W;++j) for (int i=0;i<W;++i) { const int k=j*W+i; double level=0; if ((lake[k]=lakes && lakes->lake(t.at(double(i-1)/N,double(j-1)/N),heights[k]-far,level,&open[k]))) { fathoms[k]=float(level-heights[k]); heights[k]=level; } else fathoms[k]=-1e9f; }
    // How thick with silt a lake of the Earth is from place to place: chosen, nobody has measured it so finely. Where its depth is not known it is taken for that of the most, four metres.
    if (lakes) for (int k=0;k<W*W;++k) if (lake[k]) { const Vec d=t.at(double(k%W-1)/N,double(k/W-1)/N); cover[k].murk=std::uint8_t(std::lround(255*planet::Turbid::at({d*R,far>0 ? 4. : double(fathoms[k]),0,.45,0,0,t.side(R)/N}))); }
    // The bed of a lake of the Earth is what the heights have under its level (planet/Heights.h: measured in few, assumed in most). Its banks count from the water beside them.
    if (lakes) for (int j=0;j<W;++j) for (int i=0;i<W;++i) {
        const int k=j*W+i; if (far>0) { fathoms[k]=-1e9f; continue; } if (lake[k]) continue;
        for (int by=1;by<=3 && fathoms[k]<-1e8f;++by) for (int b=-1;b<=1;++b) for (int a=-1;a<=1;++a) if (const int x=i+a*by, y=j+b*by; x>=0 && y>=0 && x<W && y<W && lake[y*W+x]) fathoms[k]=float(std::min(heights[y*W+x]-heights[k],0.));
    }
    if (lakes) for (int k=0;k<W*W;++k) if (!lake[k] && cover[k].deep>-1e8f) { fathoms[k]=cover[k].deep; if (cover[k].lake>127) lake[k]=open[k]=true; }      // pools of a marsh (planet/Marsh.h), on no map
    if (!lakes) for (int k=0;k<W*W;++k) if ((lake[k]=cover[k].lake>127)) open[k]=true;      // the waters of an invented planet's places (planet/Vistas.h) lie at their level already
    if (!folded) for (int j=0;j<W;++j) for (int i=0;i<W;++i) { const int k=j*W+i; points[k]=t.at(double(i-1)/N,double(j-1)/N)*(R+heights[k]); ups[k]=planet::normalize(points[k]); }
    auto& o=sheet;
    const auto at=[](int i, int j) { return (j+1)*W+i+1; };
    double low=1e30, high=-1e30;
    for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) { const double h=heights[at(i,j)]; low=std::min(low,h); high=std::max(high,h); }
    Vec mid=t.at(.5,.5), centre=mid*(R+(low+high)/2), across=planet::normalize(t.at(1,.5)-t.at(0,.5));
    if (folded) {       // the mean upright stands for the way out, the middle of the box round it all for the centre
        Vec a{1e30,1e30,1e30}, b=a*-1; mid={};
        for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) { const Vec& p=points[at(i,j)]; a={std::min(a.x,p.x),std::min(a.y,p.y),std::min(a.z,p.z)}; b={std::max(b.x,p.x),std::max(b.y,p.y),std::max(b.z,p.z)}; mid=mid+ups[at(i,j)]; }
        mid=planet::length(mid)>N ? planet::normalize(mid) : ups[at(N/2,N/2)]; centre=(a+b)*.5;
        const Vec w=points[at(N,N/2)]-points[at(0,N/2)]; across=planet::normalize(w-mid*planet::dot(w,mid));
    }
    const Vec along=planet::normalize(planet::cross(mid,across));
    // Normals against the local vertical, in axes that hang on the tile's own.
    static float nx[world::kTexels*world::kTexels], ny[world::kTexels*world::kTexels];
    float most=.02f;
    for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) {
        const Vec n=planet::normalize(planet::cross(points[at(i+1,j)]-points[at(i-1,j)],points[at(i,j+1)]-points[at(i,j-1)]));
        // Uprights of a folded body turn far from the middle one: the axes are turned with them the short way, which no upright but its opposite breaks.
        const Vec up=ups[at(i,j)], a=folded ? planet::normalize(across-(mid+up)*(planet::dot(across,up)/std::max(1+planet::dot(mid,up),.05))) : planet::normalize(across-up*planet::dot(across,up)), b=planet::cross(up,a);
        const int k=j*world::kTexels+i;
        nx[k]=float(planet::dot(n,a)); ny[k]=float(planet::dot(n,b));
        most=std::max({most,std::fabs(nx[k]),std::fabs(ny[k])});
    }
    // The mean slope of a wide step is slight; from orbit the ranges read as they do on photographs with a lower sun.
    const double wide=std::clamp((std::log2(t.side(R)/N)-9)/3,0.0,1.0); const float relief=float(1+1.2*wide);
    for (int k=0;k<world::kTexels*world::kTexels;++k) { nx[k]*=relief; ny[k]*=relief; const float n=std::hypot(nx[k],ny[k]); if (n>.95f) { nx[k]*=.95f/n; ny[k]*=.95f/n; } }
    most=std::min(most*relief,.95f);
    const double shore=2*t.side(R)/N; const bool dry=!std::isfinite(sea);
    // Land below the sea that no sea reaches: there the level lies under the ground instead.
    static bool sunken[W*W]; const planet::Heights* measured=!dry && low<0 && high>-450 && std::size_t(body)<heightsOf.size() ? heightsOf[std::size_t(body)].get() : nullptr;
    for (int k=0;k<W*W;++k) sunken[k]=measured && heights[k]<0 && heights[k]>-450 && measured->sunken(planet::normalize(points[k]));
    // A few texels beside the outline of a basin are no sea: where there is one, it takes more than a two hundredth of some tile.
    bool coast=false; if (low<0 && !dry) { int wet=0; for (int k=0;k<W*W && !coast;++k) if (heights[k]<-.2 && !sunken[k] && !lake[k] && !(measured && heights[k]>-450 && measured->rim(planet::normalize(points[k])))) coast=++wet>W*W/200; }
    // What the water looks like was measured by cells of some kilometres: 25 places tell it for a small tile.
    const auto* waters=!dry && std::size_t(body)<heightsOf.size() && heightsOf[std::size_t(body)] && heightsOf[std::size_t(body)]->waters() ? heightsOf[std::size_t(body)].get() : nullptr;
    const auto* tint=!dry && !waters && !folded && low<0 && std::size_t(body)<tints.size() ? tints[std::size_t(body)].get() : nullptr;
    static planet::WaterLook looks[25]; const bool small=t.side(R)<4e4; const auto look=[&](double u, double v) { const Vec d=t.at(u,v); return tint ? tint->at(d) : waters->water(planet::latitude(d),planet::longitude(d)); };
    if ((waters || tint) && small) for (int k=0;k<25;++k) looks[k]=look(k%5*.25,k/5*.25);
    const auto waterAt=[&](int i, int j) {
        if (!small) return look(double(i)/N,double(j)/N);
        const double x=std::min(4.*i/N,3.999), y=std::min(4.*j/N,3.999); const int a=int(x), b=int(y); planet::WaterLook w; float sum=0;
        for (int k=0;k<4;++k) { const auto& q=looks[(b+(k>>1))*5+a+(k&1)]; if (!q.known) continue; const float s=float((k&1 ? x-a : 1-(x-a))*(k&2 ? y-b : 1-(y-b)))+1e-6f; sum+=s; for (int m=0;m<3;++m) w.color[std::size_t(m)]+=q.color[std::size_t(m)]*s; w.thick+=q.thick*s; w.silt+=q.silt*s; w.algae+=q.algae*s; }
        if (sum>0) { w.known=true; for (auto& c:w.color) c/=sum; w.thick/=sum; w.silt/=sum; w.algae/=sum; }
        return w;
    };
    { const auto w=waters || tint ? waterAt(N/2,N/2) : planet::WaterLook{}; const float all[7]{w.known ? 1.f : 0.f,w.color[0],w.color[1],w.color[2],w.thick,w.silt,w.algae}; std::copy(all,all+7,o.water); }
    const auto stirred=[&](int i, int j) { const int k=at(i,j); return planet::Turbid::stir(ups[k]*R,-heights[k],t.side(R)/N); };      // the measured mean of some kilometres, made uneven
    const auto brim=[&](int k) { return sunken[k] ? heights[k]-std::max(shore,5.) : sea; };
    bool seen=false; for (int j=0;j<=N && !seen;++j) for (int i=0;i<=N;++i) seen|=cover[at(i,j)].seen>0;
    const auto byte=[&](float v) { return std::uint8_t(std::lround((v/most*.5f+.5f)*254)); };
    // Skin of lava: sand and rock both high, which no other ground has. What their sum has over 255 is its share (Macro.h).
    const auto flow=[](int c, int lava) { return std::uint8_t(c+(255-c)*lava/255); };
    for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) {
        const int k=j*world::kTexels+i; const auto& c=cover[at(i,j)];
        const double deep=std::clamp((brim(at(i,j))-heights[at(i,j)])/shore,-1.0,1.0);
        std::uint8_t f[4]{byte(nx[k]),byte(ny[k]),c.trees,std::uint8_t(dry ? c.open/2 : 128+(deep>0 ? std::max(std::lround(deep*127),1l) : std::lround(deep*127)))}, q[4]{flow(c.sand,c.lava),c.ice,flow(c.rock,c.lava),c.grass};
        std::uint8_t l[4]{c.color[0],c.color[1],c.color[2],c.snow};
        // Where the picture of a satellite ends, the ground under trees takes the tone the shader holds for an ordinary crown.
        if (seen) { const double w=(255-c.seen)/255.*c.trees/255.; for (int m=0;m<3;++m) l[m]=std::uint8_t(std::lround(l[m]+(world::kCrown[m]-l[m])*w)); }
        if (lake[at(i,j)] && c.shoal) {       // running water (planet/Rivers.h): how clearly its bed is seen stands for sand, its colour for the ground's, where it breaks for rock, the way it runs for the slope
            const Vec up=ups[at(i,j)], e=planet::normalize(std::fabs(up.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},up)), way=e*((c.flow[0]-128)/127.)+planet::cross(up,e)*((c.flow[1]-128)/127.), a=planet::normalize(across-up*planet::dot(across,up));
            const auto turned=[](double v) { return std::uint8_t(std::lround(127+127*std::clamp(v,-1.,1.))); };
            f[0]=turned(planet::dot(way,a)); f[1]=turned(planet::dot(way,planet::cross(up,a))); f[2]=c.murk; if (heights[at(i,j)]>0) f[3]=255; q[0]=c.shoal; q[2]=std::uint8_t(160+c.froth*95/255); q[1]=q[3]=c.lake; l[3]=0;
        } else if (lake[at(i,j)]) { f[2]=c.murk; if (heights[at(i,j)]>0) f[3]=255; q[0]=0; q[2]=open[at(i,j)] ? 160 : 0; q[1]=q[3]=255; l[0]=20; l[1]=40; l[2]=47; l[3]=0; if (waters) if (const auto w=waterAt(i,j); w.known) for (int m=0;m<3;++m) l[m]=std::uint8_t(std::lround(std::sqrt(w.color[std::size_t(m)])*255)); }
        else if (tint && heights[at(i,j)]<0) {
            auto w=waterAt(i,j); w.thick=std::min(1.f,w.thick*float(stirred(i,j))); const double e=std::clamp(-heights[at(i,j)]/1.5,0.,1.)*std::clamp(w.thick*3.,0.,1.); for (int m=0;m<3;++m) l[m]=std::uint8_t(std::lround(l[m]+(std::sqrt(w.color[std::size_t(m)])*255-l[m])*e));
            for (const int m:{0,2,3}) q[m]=std::uint8_t(q[m]*(1-w.thick)); const int left=255-q[0]-q[1]-q[2]-q[3], own=int(w.thick*255); if (left>own) q[0]=std::uint8_t(q[0]+left-own);      // what is left over says how thick the water stands (Ground.h, marks)
        }
        else if (waters && c.silt && heights[at(i,j)]<0) {      // thick water hides its bed: the engine takes its colour from here (SeaHost::murk). At the very edge the bed stays what it is
            if (const auto w=waterAt(i,j); w.known) { const double thick=std::min(255.,c.silt*stirred(i,j)), e=std::clamp(-heights[at(i,j)]/1.5,0.,1.)*std::clamp(thick/90.,0.,1.); const int left=255-q[0]-q[1]-q[2]-q[3], more=std::min(int(q[0]),int(left*(thick/c.silt-1))); if (left>0) q[0]=std::uint8_t(q[0]-more); for (int m=0;m<3;++m) l[m]=std::uint8_t(std::lround(l[m]+(std::sqrt(w.color[std::size_t(m)])*255-l[m])*e)); }
        }
        else if (c.lake && (!lakes || c.deep>-1e8f)) { q[1]=std::max(q[1],c.lake); q[3]=std::uint8_t(c.lake+q[3]*(255-c.lake)/255); }      // the water's edge between two texels
        // The texel on the bank knows the silt of the water beside it, or between the two it would fade and leave a clear seam along every bank. Where it does no tree stands: `lake` over nothing says so.
        if (const int here=at(i,j); !lake[here] && c.trees<40 && (dry || heights[here]>=0)) {
            std::uint8_t beside=0; for (const int q2:{here-1,here+1,here-W,here+W,here-W-1,here-W+1,here+W-1,here+W+1}) if (lake[q2]) beside=std::max(beside,cover[q2].murk);
            if (beside) { f[2]=beside; for (const int m:{1,3}) q[m]=std::max<std::uint8_t>(q[m],2); }
        }
        std::copy(f,f+4,o.form+4*k); std::copy(l,l+4,o.look+4*k); std::copy(q,q+4,o.kind+4*k);
    }
    constexpr int step=N/world::kMesh, M=world::kMesh;
    float reach=0;
    const auto knot=[&](int i, int j, double down) {
        const Vec& p=points[at(i*step,j*step)], up=ups[at(i*step,j*step)], d=p-centre-up*down;
        Vec q=p;
        const int u=i&1, v=j&1;
        if (u || v) q=(points[at((i-u)*step,(j-v)*step)]+points[at((i+u)*step,(j+v)*step)])*.5;
        world::Knot k{{float(d.x),float(d.y),float(d.z)},float(planet::dot(q-p,up)),folded ? world::packUp(up) : float(std::clamp(brim(at(i*step,j*step))-heights[at(i*step,j*step)],-1e6,1e6)+down)};
        reach=std::max(reach,float(planet::length(d)));
        return k;
    };
    int n=0;
    for (int j=0;j<=M;++j) for (int i=0;i<=M;++i) { o.deep[n]=lakes ? fathoms[at(i*step,j*step)] : cover[at(i*step,j*step)].deep; o.murk[n]=cover[at(i*step,j*step)].murk; o.knots[n++]=knot(i,j,0); }
    // While finer tiles are on their way a tile stands beside one several levels wider, whose facets pass metres over or under its rough ground.
    const double skirt=std::max((high-low)*(folded ? .06 : .25),t.side(R)*(folded ? .012 : .06));
    for (int i=0;i<=M;++i) o.knots[n++]=knot(i,0,skirt);
    for (int i=0;i<=M;++i) o.knots[n++]=knot(M,i,skirt);
    for (int i=0;i<=M;++i) o.knots[n++]=knot(M-i,M,skirt);
    for (int i=0;i<=M;++i) o.knots[n++]=knot(0,M-i,skirt);
    const auto put=[](double* d, Vec v) { d[0]=v.x; d[1]=v.y; d[2]=v.z; };
    put(o.centre,centre); put(o.across,across); put(o.along,along);
    o.reach=reach; o.low=float(low); o.high=float(high); o.slope=most; o.seen=seen; o.mire=0; if (t.side(R)/N<=planet::Marsh::kCoarsest) for (int k=0;k<9;++k) o.mire=std::max(o.mire,float(s.mire(t.at(k%3*.5,k/3*.5)).share)); o.beds=float(s.ledged(t.at(.5,.5))); o.coast=coast; o.folded=folded;
    return &o;
}
// ---- cities: examples/world/Cities.h, docs/cities.md
/// Names of files of the heights a cell of zoom 14 still waits for, as world_lacks() gives them.
/// close: 1 heights as fine as streets need them, 2 plain houses that come first, they do not wait for graded roads.
EMSCRIPTEN_KEEPALIVE const char* world_town_lacks(int body, int x, int y, int close) {
    words.clear(); if (std::size_t(body)>=heightsOf.size() || !heightsOf[std::size_t(body)]) return words.c_str();
    std::vector<planet::Tile> tiles; constexpr int level=13;        // a side of 1.2 km, half a cell or less
    for (int j=0;j<=4;++j) for (int i=0;i<=4;++i) {
        const double lon=(x+i*.25)/16384*360-180, lat=std::atan(std::sinh(planet::kPi*(1-2*(y+j*.25)/16384)))*180/planet::kPi; double a, b; planet::Tile t; t.level=level; t.face=planet::faceOf(planet::direction(lat,lon),a,b);
        const int n=1<<level; t.x=std::clamp(int((a+1)*.5*n),0,n-1); t.y=std::clamp(int((b+1)*.5*n),0,n-1); if (std::find(tiles.begin(),tiles.end(),t)==tiles.end()) tiles.push_back(t);
    }
    std::vector<std::string> all; for (const auto& t:tiles) for (auto& w:heightsOf[std::size_t(body)]->wants(t,int(std::lround(t.side(bodies[std::size_t(body)]->radius())/(close&1 ? kStreets : 30.))))) if (std::find(all.begin(),all.end(),w)==all.end()) all.push_back(w);
    if (builtOf==body) for (int k=0;k<4;++k) { const int i=std::clamp(int((x+(k&1)*1.)/16384*60),0,59), j=std::clamp(int((.5-std::atan(std::sinh(planet::kPi*(1-2*(y+(k>>1)*1.)/16384)))/planet::kPi)*30),0,29); if (const auto w="built/"+std::to_string(j)+"-"+std::to_string(i); !builtHas(j*60+i) && std::find(all.begin(),all.end(),w)==all.end()) all.push_back(w); }
    if (!(close&2)) { std::vector<std::string> list; const double lat=std::atan(std::sinh(planet::kPi*(1-2*(y+.5)/16384)))*180/planet::kPi; gradeWants(body,planet::direction(lat,(x+.5)/16384*360-180),list);        // its own roads; those of the cells around come with the ground
      for (auto& w:list) if (std::find(all.begin(),all.end(),w)==all.end()) all.push_back(w); }
    for (const auto& w:all) { words+=w; words+='\n'; }
    return words.c_str();
}
EMSCRIPTEN_KEEPALIVE int world_town_known(int x, int y) {
    for (auto i=towns.begin();i!=towns.end();++i) if (int(i->x)==x && int(i->y)==y) { towns.splice(towns.begin(),towns,i); return 1; }
    return 0;
}
/// Large bridges of a square of zoom 6 (town/bridges.bin); a town takes those that touch it, so the square comes first.
EMSCRIPTEN_KEEPALIVE void world_bridges(int square, const std::uint8_t* bytes, int size) { genesis::world::bridgesFromEngine(); spanned[square]=town::readGreat({bytes,std::size_t(size)}); }
/// A cell of the site (tools/cities), or with no `ready` three tiles of Overture Maps; each may be empty.
EMSCRIPTEN_KEEPALIVE int world_town(int x, int y, const std::uint8_t* ready, int size, const std::uint8_t* houses, int h, const std::uint8_t* roads, int r, const std::uint8_t* land, int l) {
    if (world_town_known(x,y)) return 1;
    town::Cell c; const auto span=[](const std::uint8_t* p, int n) { return std::span<const std::uint8_t>(p,std::size_t(n)); };
    if (size ? !town::read(ready,std::size_t(size),c) : !town::readTiles(std::uint32_t(x),std::uint32_t(y),span(houses,h),span(roads,r),span(land,l),c)) return 0;
    if (int(c.x)!=x || int(c.y)!=y || c.z!=14) return 0;
    // A cell of Paris is seven megabytes once worked out, and a heap never shrinks: few cells, no spare room in their lists, and the last ones
    // go before the new one is worked out.
    while (towns.size()>5) towns.pop_back();
    for (const auto& [square,all]:spanned) if (std::abs((square&63)*256+128-x)<=132 && std::abs((square>>6)*256+128-y)<=132) for (const auto& g:all) if (town::detail::Laid(c,g).near()) c.greats.push_back(g);
    town::finish(c,false); towns.push_front(std::move(c)); return 1;
}
/// Streets and bridges follow the ground as it is drawn close up: from heights thirty metres apart a road went under every bank the finer ones know.
/// kind as Cities::Wish: 3 main roads of a cell of zoom 8 (its file), 4 streets, 5 houses. Returns the number of bytes at world_grown().
EMSCRIPTEN_KEEPALIVE int world_town_grow(int body, int kind, int detail, int x, int y, const std::uint8_t* net, int size) {
    std::vector<std::uint8_t>().swap(grown); const auto& s=*bodies[std::size_t(body)]; const double R=s.radius();
    if (kind==3) { town::Cell c; if (!town::read(net,std::size_t(size),c)) return 0; town::finish(c); grown=town::parcel(c,town::net(c),town::tracks(c,R,{})); return int(grown.size()); }
    const int sub=kind==5 && detail==0 ? (y&3)*4+(x&3) : 0; if (kind==5 && detail==0) x>>=2, y>>=2;       // the nearest houses go by sixteenths
    // Plain houses come first and need no people().
    if (!world_town_known(x,y)) return 0; auto& c=towns.front(); if (!c.peopled && (kind==4 || detail!=2)) { town::people(c); c.lanes.shrink_to_fit(); c.cars.shrink_to_fit(); c.tracks.shrink_to_fit(); } const std::function<double(Vec)> high=[&,step=kind==4 || detail==1 ? kStreets : 30.](Vec v) { return s.height(v,step); };
    if (kind==4) if (const auto* h=std::size_t(body)<heightsOf.size() ? heightsOf[std::size_t(body)].get() : nullptr) { for (int k=0;k<4;++k) { const auto d=c.direction(k&1 ? town::kUnit : 0,k&2 ? town::kUnit : 0); if (const auto w=h->water(planet::latitude(d),planet::longitude(d)); w.known) c.water[std::size_t(k)]=w.color; } }
    grown=kind==4 ? town::streets(c,R,high,[&](Vec v) { return s.water(v,kStreets); }) : town::parcel(c,town::mesh(c,detail,R,high,sub),detail,sub); return int(grown.size());
}
/// Famous buildings, Landmarks.h: the name of the i-th, the cell of zoom 14 it stands in (y<<16|x), the height of the ground there.
EMSCRIPTEN_KEEPALIVE const char* world_landmark(int i) { return i>=0 && i<int(town::kLandmarks.size()) ? town::kLandmarks[std::size_t(i)].name : ""; }
EMSCRIPTEN_KEEPALIVE int world_landmark_cell(int i) { const auto& w=town::kLandmarks[std::size_t(i)]; return int((.5-std::asinh(std::tan(w.lat*planet::kPi/180))/(2*planet::kPi))*16384)<<16|int((w.lon/360+.5)*16384); }
// A small thing stands on the ground as it is drawn close up, a building on the ground of the measured heights.
EMSCRIPTEN_KEEPALIVE double world_landmark_high(int body, int i) { const auto& w=town::kLandmarks[std::size_t(i)]; return w.level>-1e8 ? w.level : bodies[std::size_t(body)]->height(planet::direction(w.lat,w.lon),w.clear<5 ? .5 : 30); }
EMSCRIPTEN_KEEPALIVE double world_height(int body, double x, double y, double z, double step) { return bodies[std::size_t(body)]->height({x,y,z},step); }

/// A picture packed for the card (Bc7.h) away from the page: begun, given in squares, then all levels one after another. etc: for a phone.
EMSCRIPTEN_KEEPALIVE world::Bc7* world_press(int w, int h, int etc) { world::Bc7::phone=etc!=0; return new world::Bc7(w,h); }
EMSCRIPTEN_KEEPALIVE void world_press_add(world::Bc7* p, int x, int y, int w, int h, const std::uint8_t* rgba) { p->add(x,y,w,h,rgba); }
EMSCRIPTEN_KEEPALIVE const std::uint8_t* world_press_all(world::Bc7* p) { p->finish(); return p->bytes(); }
EMSCRIPTEN_KEEPALIVE int world_press_size(world::Bc7* p) { return int(p->size()); }
EMSCRIPTEN_KEEPALIVE void world_press_end(world::Bc7* p) { delete p; }
}
