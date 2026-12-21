#pragma once
// GENESIS minds: late in a planet's history one species may become a people.
//
// After the radiation (Evolution.h) every niche is held by a dominant line.
// Each of them gets a potential to think, the product of what its body and
// its planet give it (all permille, 1000 is full):
//
//   hands    something to grip and carry: freed forelimbs of a legged walker
//            with two or more pairs, the arms of a tentacled swimmer, the
//            climbing hands of a glider, beak and feet of a flyer, the fore
//            legs of a many-legged exoskeleton; fins, bells and limbless
//            bodies have none
//   brain    a body big enough to carry a large brain (about 0.3 kg to 300 kg;
//            tiny bodies have no room, giants spend it on bulk); warm blood
//            keeps a fast brain running, a cold-blooded one thinks slower
//   oxygen   the brain is the hungriest organ: thin oxygen starves it
//   food     the planet's productivity must pay for the brain
//   society  a herd, pack, flock or school teaches its young; loners learn less
//   niche    cooperative hunters gain most from planning, then foragers
//
// The line with the highest potential is the candidate. A planet's history
// must be long enough (at least 256 epochs) and the candidate's potential at
// least `threshold`; then it awakens with a chance that grows with the
// potential (`minds: "always"` skips the roll, `"never"` keeps the world
// wild). It awakens in the last part of the run, at a seeded epoch, and its
// culture then grows with the epochs left: tool users, toolmakers, fire
// keepers (land only, with oxygen and fuel) and settlers.
//
// What the people make follows the planet: the materials at hand (stone,
// wood, fibre, bone, ice, clay; shell, coral and kelp in the sea), the tools
// their stage and materials allow, and a shelter shaped by climate, gravity
// and body: nests in trees for flyers and gliders, dens in reefs for sea
// minds, snow domes, pit houses, burrows on heavy worlds, mud houses in dry
// heat, branch huts in forests, hide windbreaks on open plains. A walker with
// freed forelimbs stands on the remaining legs (a quadruped becomes a biped
// with arms), a bigger head carries the brain.
//
// Game-level plausibility, not science. Integer arithmetic with a seeded
// SplitMix64 stream, so a reply is identical in both numeric modes.
#include "Behavior.h"
#include "Biome.h"
#include "BodyPlan.h"
#include "Evolution.h"
#include "Fire.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::genesis::sapience {
using I=std::int64_t;
using bodyplan::Niche;
using bodyplan::Form;
using bodyplan::Skeleton;
using bodyplan::Thermo;

enum class Minds { automatic, always, never };
inline const char* name(Minds m) { return m==Minds::always ? "always" : m==Minds::never ? "never" : "auto"; }
inline Minds minds(const std::string& s) {
    if (s=="auto") return Minds::automatic;
    if (s=="always") return Minds::always;
    if (s=="never") return Minds::never;
    throw std::invalid_argument("Expected minds auto, always or never");
}

enum class Hands { none, forelimbs, arms, climbing, beak, forelegs };
inline const char* name(Hands h) {
    switch (h) {
        case Hands::none: return "none";
        case Hands::forelimbs: return "forelimbs";
        case Hands::arms: return "arms";
        case Hands::climbing: return "climbing";
        case Hands::beak: return "beak";
        case Hands::forelegs: return "forelegs";
    }
    return "none";
}

enum class Stage { wild, toolUser, toolMaker, fireKeeper, settler };
inline const char* name(Stage s) {
    switch (s) {
        case Stage::wild: return "wild";
        case Stage::toolUser: return "toolUser";
        case Stage::toolMaker: return "toolMaker";
        case Stage::fireKeeper: return "fireKeeper";
        case Stage::settler: return "settler";
    }
    return "wild";
}

enum class Material { stone, wood, fibre, bone, ice, clay, shell, coral, kelp };
inline constexpr std::array<Material,9> materialList{Material::stone,Material::wood,Material::fibre,
    Material::bone,Material::ice,Material::clay,Material::shell,Material::coral,Material::kelp};
inline const char* name(Material m) {
    switch (m) {
        case Material::stone: return "stone";
        case Material::wood: return "wood";
        case Material::fibre: return "fibre";
        case Material::bone: return "bone";
        case Material::ice: return "ice";
        case Material::clay: return "clay";
        case Material::shell: return "shell";
        case Material::coral: return "coral";
        case Material::kelp: return "kelp";
    }
    return "stone";
}

enum class Shelter { groundNest, treeNest, cliffNest, reefDen, rockDen, snowDome, pitHouse,
                     burrow, mudHouse, branchHut, windbreak };
inline const char* name(Shelter s) {
    switch (s) {
        case Shelter::groundNest: return "groundNest";
        case Shelter::treeNest: return "treeNest";
        case Shelter::cliffNest: return "cliffNest";
        case Shelter::reefDen: return "reefDen";
        case Shelter::rockDen: return "rockDen";
        case Shelter::snowDome: return "snowDome";
        case Shelter::pitHouse: return "pitHouse";
        case Shelter::burrow: return "burrow";
        case Shelter::mudHouse: return "mudHouse";
        case Shelter::branchHut: return "branchHut";
        case Shelter::windbreak: return "windbreak";
    }
    return "groundNest";
}

struct Settings {
    Minds minds=Minds::automatic;
    I threshold=350;            // least potential that can awaken, permille
};

inline constexpr int youngest=256;   // epochs a history needs before minds appear

// Why a niche's line could think, permille factors and their product.
struct Potential {
    Niche niche=Niche::grazer;
    int line=-1;
    Hands hands=Hands::none;
    I grip=0, brain=0, oxygen=0, food=0, society=0, role=0;
    I total=0;
};

struct Tool {
    std::string name;
    Material material=Material::stone;
    const char* use="";          // forage, hunt, dig, carry, cut, fish, light, store
    Stage from=Stage::toolUser;  // first stage that makes it
};

struct Hut {                     // one shelter of a camp, relative to its centre
    I xMm=0, zMm=0, yawMilliRad=0;
};

struct Culture {
    Stage stage=Stage::wild;
    bool fire=false, settled=false;
    std::vector<Material> materials;
    std::vector<Tool> tools;
    Shelter shelter=Shelter::groundNest;
    Material shelterMaterial=Material::fibre;
    I shelterHeightMm=0, shelterWidthMm=0;
    int band=0;                  // individuals in one band
    int bands=1;                 // bands sharing a camp (a village for settlers)
    I campRadiusMm=0;            // shelters stand on a ring of this radius
    I territoryM=0;              // radius a band forages over
    bool diurnal=true;
    // Share of the waking day, permille (sums to 1000).
    I forage=0, craft=0, build=0, social=0;
    // Towards a stranger such as the player.
    I curiosity=0, fear=0, aggression=0;
    std::vector<Hut> camp;
};

struct Mind {
    bool present=false;
    std::string reason;          // why there is none, empty when present
    Potential potential;
    int awakened=-1, age=0;      // epoch of awakening, epochs of culture since
    bodyplan::Plan ancestor;     // the wild plan of its niche
    bodyplan::Plan body;         // the people's own body
    Hands hands=Hands::none;
    bool upright=false;          // forelimbs freed: walks on the other legs
    I heightMm=0;                // standing height
    Culture culture;
};

struct Report {
    Settings settings;
    std::vector<Potential> candidates;   // every occupied niche, best first
    Mind mind;
};

namespace detail {
inline I clampP(I v) { return std::clamp<I>(v,0,1000); }
inline I ramp(I x,I lo,I hi) { return clampP((x-lo)*1000/std::max<I>(hi-lo,1)); }

inline Hands hands(const bodyplan::Plan& p) {
    switch (p.form) {
        case Form::tentacled: return Hands::arms;
        case Form::gliding: return Hands::climbing;
        case Form::limbless: case Form::radial: case Form::flippered: return Hands::none;
        case Form::legged: case Form::burrowing: break;   // digging claws still hold
    }
    if (p.niche==Niche::swimmer) return Hands::none;
    if (p.niche==Niche::flyer) return p.skeleton==Skeleton::endo ? Hands::beak : Hands::none;
    if (p.skeleton==Skeleton::endo) return p.legPairs>=2 ? Hands::forelimbs : Hands::none;
    return p.legPairs>=3 ? Hands::forelegs : Hands::none;
}
inline I grip(Hands h) {
    switch (h) {
        case Hands::forelimbs: return 1000;
        case Hands::arms: return 900;
        case Hands::climbing: return 750;
        case Hands::forelegs: return 550;
        case Hands::beak: return 500;
        case Hands::none: return 0;
    }
    return 0;
}
inline I role(Niche n) {
    switch (n) {
        case Niche::predator: return 1000;
        case Niche::grazer: return 750;
        case Niche::flyer: return 700;
        case Niche::swimmer: return 750;
        case Niche::crawler: return 500;
    }
    return 500;
}
// Room for a brain: a cube root of the mass (mm-like), rising from 10 g to
// 300 g, full to 300 kg, then falling to a third by 3 t.
inline I brain(const bodyplan::Plan& p) {
    const I c=bodyplan::icbrt(p.massMg);
    I room=ramp(c,22,67);
    if (c>669) room=std::max<I>(1000-(c-669)*700/(1442-669),300);
    return room*(p.thermo==Thermo::endotherm ? 1000 : 550)/1000;
}
} // namespace detail

inline Potential potential(const bodyplan::Plan& p,const bodyplan::Environment& e,int line) {
    using namespace detail;
    const auto f=bodyplan::factors(e);
    Potential k;
    k.niche=p.niche;
    k.line=line;
    k.hands=hands(p);
    k.grip=grip(k.hands);
    k.brain=brain(p);
    k.oxygen=ramp(f.oxygen,300,700);
    k.food=ramp(f.productivity,0,p.thermo==Thermo::endotherm ? 500 : 300);
    k.society=behavior::derive(p,e).groupMm>0 ? 1000 : 450;
    k.role=role(p.niche);
    I t=k.grip;
    for (I x:{k.brain,k.oxygen,k.food,k.society,k.role}) t=t*x/1000;
    k.total=p.viable ? t : 0;
    return k;
}

// ---- the people's body -------------------------------------------------------
// Freed forelimbs: the plan grows on one leg pair fewer, a bigger head and
// forward eyes. Other hands keep the wild body with a bigger head.
inline bodyplan::Plan body(const bodyplan::Plan& wild,const bodyplan::Environment& e,Hands h,bool& upright) {
    bodyplan::Plan p=wild;
    upright=false;
    if (h==Hands::forelimbs || h==Hands::forelegs) {
        bodyplan::Option o{wild.skeleton,wild.thermo,wild.cover,wild.legPairs-1,wild.wingPairs,0,wild.form};
        if (bodyplan::allowed(wild.niche,o)) {
            o.cost=bodyplan::cost(bodyplan::setting(wild.niche,e),o);
            p=bodyplan::develop(wild.niche,e,o);
            p.options=wild.options;
            upright=true;
        }
    }
    p.headMm=p.headMm*13/10;
    p.hornMm=p.hornMm/3;         // display antlers give way to a skull
    p.forwardEyes=p.eyes>0;
    return p;
}
inline I height(const bodyplan::Plan& p,bool upright) {
    if (upright) return p.legMm+p.lengthMm*8/10+p.headMm;
    if (p.niche==Niche::swimmer) return p.depthMm;
    return p.legMm+p.depthMm+p.neckMm/2;
}

// The morphospace/1 vector of the people: the plan's own vector plus a pair
// of arms near the shoulders when the forelimbs are free.
inline std::string vector(const Mind& m) {
    std::string v=bodyplan::vector(m.body);
    if (!m.upright) return v;
    const auto& p=m.body;
    const I L=std::max<I>(p.lengthMm,1);
    const I arm=p.legMm*85/100, w=std::max<I>(p.legWidthMm*70/100,1);
    std::array<I,3> c{p.color[0]*8/10,p.color[1]*8/10,p.color[2]*8/10};
    using bodyplan::milli;
    const std::string limb="{\"kind\":\"limb\",\"layout\":\"paired\",\"count\":1,\"position\":0.800,\"spacing\":0.000,"
        "\"length\":"+milli(std::max<I>(arm,1))+",\"width\":"+milli(w)+",\"depth\":"+milli(w*115/100)+
        ",\"segments\":4,\"yaw\":1.571,\"pitch\":-1.100,\"bend\":-0.700,\"taper\":0.420,\"digits\":"+
        std::string(p.skeleton==Skeleton::exo ? "2" : "4")+",\"color\":"+bodyplan::rgbText(c)+"}";
    (void)L;
    const std::string key="\"appendages\":[";
    const auto at=v.find(key);
    if (at==std::string::npos) return v;
    const auto pos=at+key.size();
    return v.substr(0,pos)+limb+(v[pos]==']' ? "" : ",")+v.substr(pos);
}

// ---- culture -----------------------------------------------------------------
namespace detail {
inline bool has(const std::vector<Material>& ms,Material m) {
    return std::find(ms.begin(),ms.end(),m)!=ms.end();
}
inline std::vector<Material> materials(const bodyplan::Plan& p,const bodyplan::Factors& f) {
    std::vector<Material> out;
    const bool sea=p.niche==Niche::swimmer;
    const I P=f.productivity, T=f.temperature;
    if (sea) {
        out.push_back(Material::stone);
        out.push_back(Material::shell);
        if (T>=18 && f.sight>=500) out.push_back(Material::coral);
        if (P>=200) out.push_back(Material::kelp);
        out.push_back(Material::bone);
        return out;
    }
    out.push_back(Material::stone);
    if (P>=150) out.push_back(Material::wood);
    if (P>=60) out.push_back(Material::fibre);
    out.push_back(Material::bone);
    if (T<=-5) out.push_back(Material::ice);
    if (T>0 && P>=60) out.push_back(Material::clay);
    if (f.ocean>=100) out.push_back(Material::shell);
    return out;
}
inline void tool(std::vector<Tool>& out,Stage stage,Stage from,const char* n,Material m,const char* use) {
    if (stage>=from) out.push_back({n,m,use,from});
}
inline std::vector<Tool> tools(const Mind& mind,const std::vector<Material>& ms,const bodyplan::Factors& f) {
    std::vector<Tool> out;
    const Stage s=mind.culture.stage;
    const Niche n=mind.body.niche;
    const bool sea=n==Niche::swimmer, hunter=n==Niche::predator;
    const Material handle=has(ms,Material::wood) ? Material::wood : has(ms,Material::bone) ? Material::bone : Material::stone;
    const Material edge=sea ? (has(ms,Material::coral) ? Material::coral : Material::shell)
                            : has(ms,Material::stone) ? Material::stone : Material::bone;
    if (sea) {
        tool(out,s,Stage::toolUser,"anvil stone",Material::stone,"forage");
        tool(out,s,Stage::toolMaker,"shell knife",Material::shell,"cut");
        tool(out,s,Stage::toolMaker,hunter ? "coral spear" : "prying spike",edge,hunter ? "hunt" : "forage");
        if (has(ms,Material::kelp)) tool(out,s,Stage::fireKeeper,"kelp net",Material::kelp,"fish");
        if (has(ms,Material::kelp)) tool(out,s,Stage::settler,"kelp pen",Material::kelp,"store");
        return out;
    }
    tool(out,s,Stage::toolUser,"hammerstone",Material::stone,"forage");
    tool(out,s,Stage::toolUser,mind.hands==Hands::beak ? "probe twig" : "digging stick",handle,"dig");
    tool(out,s,Stage::toolMaker,"flaked blade",edge,"cut");
    if (hunter || n==Niche::grazer) tool(out,s,Stage::toolMaker,"spear",handle,"hunt");
    if (has(ms,Material::fibre)) tool(out,s,Stage::toolMaker,"carrying sling",Material::fibre,"carry");
    // Light worlds throw far: a sling or a throwing stick pays off.
    if (f.gravity<=900 && mind.hands==Hands::forelimbs && has(ms,Material::fibre))
        tool(out,s,Stage::toolMaker,"sling",Material::fibre,"hunt");
    if (mind.culture.fire) {
        tool(out,s,Stage::fireKeeper,"torch",handle,"light");
        tool(out,s,Stage::fireKeeper,"fire-hardened point",handle,"hunt");
    }
    if (has(ms,Material::fibre)) tool(out,s,Stage::settler,f.ocean>=100 ? "fish trap" : "snare",Material::fibre,"hunt");
    if (has(ms,Material::clay)) tool(out,s,Stage::settler,mind.culture.fire ? "fired pot" : "clay jar",Material::clay,"store");
    else if (has(ms,Material::fibre)) tool(out,s,Stage::settler,"basket",Material::fibre,"store");
    return out;
}
inline void shelter(Mind& m,const std::vector<Material>& ms,const bodyplan::Factors& f) {
    auto& c=m.culture;
    const Niche n=m.body.niche;
    const I T=f.temperature;
    const bool early=c.stage<Stage::toolMaker;
    const bool trees=has(ms,Material::wood);
    if (n==Niche::swimmer) {
        const bool reef=has(ms,Material::coral);
        c.shelter=reef ? Shelter::reefDen : Shelter::rockDen;
        c.shelterMaterial=reef ? Material::coral : early ? Material::stone : Material::shell;
    } else if (n==Niche::flyer || m.hands==Hands::climbing) {
        c.shelter=trees ? Shelter::treeNest : Shelter::cliffNest;
        c.shelterMaterial=trees ? Material::wood : Material::stone;
    } else if (early) {
        c.shelter=trees ? Shelter::treeNest : Shelter::groundNest;
        c.shelterMaterial=trees ? Material::wood : has(ms,Material::fibre) ? Material::fibre : Material::stone;
    } else if (T<=-5 && has(ms,Material::ice)) {
        c.shelter=Shelter::snowDome; c.shelterMaterial=Material::ice;
    } else if (f.gravity>=1800) {
        c.shelter=Shelter::burrow; c.shelterMaterial=Material::stone;
    } else if (T<=5) {
        c.shelter=Shelter::pitHouse; c.shelterMaterial=trees ? Material::wood : Material::bone;
    } else if (T>=24 && f.productivity<250 && has(ms,Material::clay)) {
        c.shelter=Shelter::mudHouse; c.shelterMaterial=Material::clay;
    } else if (trees) {
        c.shelter=Shelter::branchHut; c.shelterMaterial=Material::wood;
    } else {
        c.shelter=Shelter::windbreak; c.shelterMaterial=has(ms,Material::bone) ? Material::bone : Material::stone;
    }
    // Room for a family lying down; walls stand lower where gravity pulls harder.
    const I lying=std::max<I>(m.body.lengthMm+m.body.headMm+m.body.legMm/2,1);
    const I lowG=bodyplan::divp(1000,bodyplan::sqrtP(std::clamp<I>(f.gravity,100,5000)));
    I w=lying*(early ? 14 : 22)/10, h=std::max<I>(m.heightMm*(early ? 8 : 12)/10,1);
    switch (c.shelter) {
        case Shelter::burrow: h=m.heightMm*7/10; break;
        case Shelter::snowDome: w=w*12/10; h=std::min<I>(h,w/2); break;
        case Shelter::pitHouse: h=h*8/10; break;
        case Shelter::treeNest: case Shelter::cliffNest: h=w/3; break;
        case Shelter::windbreak: h=h*7/10; break;
        default: break;
    }
    c.shelterWidthMm=w;
    c.shelterHeightMm=std::max<I>(bodyplan::mul(h,std::clamp<I>(lowG,600,1500)),1);
}
} // namespace detail

inline Culture culture(Mind& m,const bodyplan::Environment& e,std::uint64_t seed,int epochs) {
    using namespace detail;
    const auto f=bodyplan::factors(e);
    auto& c=m.culture;
    const int step=std::max(epochs/32,1);
    const bool land=m.body.niche!=Niche::swimmer;
    c.fire=false;
    c.stage=Stage::toolUser;
    if (m.age>=2*step) c.stage=Stage::toolMaker;
    // Fire needs air to burn (an O2 share of at least 16 %, Fire.h) and fuel to keep it.
    const bool burns=land && fire::lights(e.oxygen_permille,e.pressure_Pa) && f.productivity>=150 && m.hands!=Hands::beak;
    if (m.age>=4*step) {
        if (burns) { c.stage=Stage::fireKeeper; c.fire=true; }
        else c.stage=Stage::toolMaker;
    }
    if (m.age>=7*step && f.productivity>=350) c.stage=Stage::settler;
    c.settled=c.stage==Stage::settler;
    c.materials=materials(m.body,f);
    c.tools=tools(m,c.materials,f);
    shelter(m,c.materials,f);

    evolution::Random rng(seed*0x9e3779b97f4a7c15ull+0x4d494e4453ull);
    const bool social=m.potential.society>=1000;
    c.band=int((social ? 12 : 5)+m.potential.total*(social ? 24 : 6)/1000+rng.below(social ? 9 : 4));
    c.bands=c.settled ? int(2+std::min<I>(f.productivity,2000)/500+rng.below(3)) : 1;
    const int huts=(c.band/8+1)*c.bands;   // a family of about eight to a shelter
    c.campRadiusMm=std::max<I>(c.shelterWidthMm*(huts+2)*10/(2*31),c.shelterWidthMm*2);
    // Home range of a band: bigger bodies and leaner land need more.
    const I kg=std::max<I>(m.body.massMg/1000000,1);
    c.territoryM=std::clamp<I>(1500*bodyplan::isqrt(kg*1000)/bodyplan::isqrt(30000)*1000/
                               std::max<I>(bodyplan::sqrtP(std::max<I>(f.productivity,50)),1)*c.band/20,300,30000);
    c.diurnal=m.body.eyes>0 && f.sight>=300;   // dim or eyeless: active by night
    // The waking day: hunters forage less once they make tools, settlers build and talk.
    c.forage=c.stage>=Stage::settler ? 400 : c.stage>=Stage::toolMaker ? 550 : 700;
    c.craft=c.stage>=Stage::toolMaker ? 200 : 100;
    c.build=c.stage>=Stage::settler ? 200 : 80;
    c.social=1000-c.forage-c.craft-c.build;
    const bool hunter=m.body.niche==Niche::predator;
    c.curiosity=clampP(300+I(c.stage)*120+(social ? 100 : 0));
    c.fear=std::max<I>((hunter ? 300 : 700)-I(c.stage)*60,50);
    c.aggression=clampP((hunter ? 450 : 150)+(c.settled ? 150 : 0));
    // Shelters on a ring around the camp centre (and the fire), each turned to face it.
    c.camp.clear();
    for (int k=0;k<huts;++k) {
        const I turn=k*6283/huts+I(rng.below(400))-200;
        const I r=c.campRadiusMm*(850+I(rng.below(300)))/1000;
        // Integer rotation (Biome.h trigonometry, tenths of a degree, x 1e6).
        const I tenths=turn*1800/3142;
        Hut h;
        h.xMm=r*biome::cosT(tenths)/1000000;
        h.zMm=r*biome::sinT(tenths)/1000000;
        h.yawMilliRad=(turn+3142)%6283;
        c.camp.push_back(h);
    }
    return c;
}

// ---- the planet's minds ------------------------------------------------------
// `plans` are the niche plans of the history (evolution::fauna).
inline Report think(const bodyplan::Environment& e,const evolution::History& h,
                    const std::vector<bodyplan::Plan>& plans,const Settings& settings={}) {
    Report r;
    r.settings=settings;
    r.settings.threshold=std::clamp<I>(settings.threshold,1,1000);
    for (auto n:bodyplan::niches) {
        const int id=h.species[std::size_t(n)];
        if (id<0) continue;
        r.candidates.push_back(potential(plans[std::size_t(n)],e,id));
    }
    std::stable_sort(r.candidates.begin(),r.candidates.end(),
                     [](const Potential& a,const Potential& b){ return a.total>b.total; });
    Mind& m=r.mind;
    const int epochs=h.settings.epochs;
    if (settings.minds==Minds::never) { m.reason="minds are off"; return r; }
    if (r.candidates.empty() || r.candidates.front().total<=0) { m.reason="no species has hands and a brain"; return r; }
    const auto& best=r.candidates.front();
    m.potential=best;
    if (epochs<youngest) { m.reason="history too short"; return r; }
    if (settings.minds!=Minds::always && best.total<r.settings.threshold) { m.reason="potential below threshold"; return r; }
    evolution::Random rng(h.settings.seed*0xbf58476d1ce4e5b9ull+0x53415049454e43ull);
    // The chance to awaken grows from a third at the threshold to three quarters at full potential.
    const I chance=333+(best.total-r.settings.threshold)*417/std::max<I>(1000-r.settings.threshold,1);
    if (settings.minds!=Minds::always && rng.below(1000)>=chance) { m.reason="never awakened"; return r; }
    // Awakening: in the last three eighths of the run, and not before the line is settled in.
    const auto& line=h.lines[std::size_t(best.line)];
    const int earliest=std::max(epochs*5/8,line.born+epochs/16);
    const int window=std::max(epochs-earliest,1);
    m.awakened=earliest+int(rng.below(window));
    // A rewound history (Evolution.h stopAt) may stop before the awakening.
    const int now=h.epoch>0 ? h.epoch : epochs;
    if (now<m.awakened) { m.reason="not yet awakened"; m.awakened=-1; return r; }
    m.age=now-m.awakened;
    m.present=true;
    m.hands=best.hands;
    m.ancestor=plans[std::size_t(best.niche)];
    m.body=body(m.ancestor,e,m.hands,m.upright);
    m.heightMm=height(m.body,m.upright);
    culture(m,e,h.settings.seed,epochs);
    return r;
}

// ---- JSON -------------------------------------------------------------------
inline std::string json(const Potential& k) {
    using bodyplan::num;
    return "{\"niche\":\""+std::string(bodyplan::name(k.niche))+"\",\"line\":"+num(k.line)+
        ",\"hands\":\""+name(k.hands)+"\",\"grip\":"+num(k.grip)+",\"brain\":"+num(k.brain)+
        ",\"oxygen\":"+num(k.oxygen)+",\"food\":"+num(k.food)+",\"society\":"+num(k.society)+
        ",\"role\":"+num(k.role)+",\"potential\":"+num(k.total)+"}";
}
inline std::string json(const Culture& c) {
    using bodyplan::num;
    std::string ms, ts, camp;
    for (auto m:c.materials) ms+=(ms.empty() ? "\"" : ",\"")+std::string(name(m))+"\"";
    for (const auto& t:c.tools) {
        if (!ts.empty()) ts+=",";
        ts+="{\"name\":\""+t.name+"\",\"material\":\""+name(t.material)+"\",\"use\":\""+t.use+
            "\",\"from\":\""+name(t.from)+"\"}";
    }
    for (const auto& h:c.camp) {
        if (!camp.empty()) camp+=",";
        camp+="["+num(h.xMm)+","+num(h.zMm)+","+num(h.yawMilliRad)+"]";
    }
    return "{\"stage\":\""+std::string(name(c.stage))+"\",\"fire\":"+(c.fire ? "true" : "false")+
        ",\"settled\":"+(c.settled ? "true" : "false")+",\"materials\":["+ms+"],\"tools\":["+ts+"]"+
        ",\"shelter\":{\"kind\":\""+name(c.shelter)+"\",\"material\":\""+name(c.shelterMaterial)+
        "\",\"widthMm\":"+num(c.shelterWidthMm)+",\"heightMm\":"+num(c.shelterHeightMm)+"}"+
        ",\"band\":"+num(c.band)+",\"bands\":"+num(c.bands)+",\"campRadiusMm\":"+num(c.campRadiusMm)+
        ",\"camp\":["+camp+"],\"territoryM\":"+num(c.territoryM)+",\"diurnal\":"+(c.diurnal ? "true" : "false")+
        ",\"day\":{\"forage\":"+num(c.forage)+",\"craft\":"+num(c.craft)+",\"build\":"+num(c.build)+
        ",\"social\":"+num(c.social)+"},\"stranger\":{\"curiosity\":"+num(c.curiosity)+
        ",\"fear\":"+num(c.fear)+",\"aggression\":"+num(c.aggression)+"}}";
}
// The mind without its body plan; the plugin adds `body` with its vector.
inline std::string json(const Mind& m) {
    using bodyplan::num;
    if (!m.present) return "{\"present\":false,\"reason\":\""+m.reason+"\"}";
    return "{\"present\":true,\"niche\":\""+std::string(bodyplan::name(m.potential.niche))+
        "\",\"line\":"+num(m.potential.line)+",\"potential\":"+num(m.potential.total)+
        ",\"awakened\":"+num(m.awakened)+",\"age\":"+num(m.age)+",\"hands\":\""+name(m.hands)+
        "\",\"upright\":"+(m.upright ? "true" : "false")+",\"heightMm\":"+num(m.heightMm)+
        ",\"description\":\""+(m.upright ? "upright " : "")+bodyplan::describe(m.body)+", hands: "+name(m.hands)+
        "\",\"culture\":"+json(m.culture)+"}";
}
inline std::string json(const Report& r) {
    std::string cs;
    for (const auto& k:r.candidates) cs+=(cs.empty() ? "" : ",")+json(k);
    return "{\"minds\":\""+std::string(name(r.settings.minds))+"\",\"threshold\":"+bodyplan::num(r.settings.threshold)+
        ",\"candidates\":["+cs+"],\"mind\":"+json(r.mind)+"}";
}
} // namespace aiverse::genesis::sapience
