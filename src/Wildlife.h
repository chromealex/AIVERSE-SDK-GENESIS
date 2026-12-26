#pragma once
// GENESIS wildlife: the generated animals of a planet, ready for a game.
//
// Bestiary.h and Waters.h say who lives on a planet, from its numbers: giants, herds, hunters, flyers, beasts like the
// dinosaurs, animals of the sea, up to twenty kinds and more instead of one a niche. Here each of them becomes
//
//   - a bodyplan::Plan, which behaviour, the living world, voices and coats already read;
//   - a .glb with pictures, a skin, four or three levels of detail and the clips src/Animate.h looks for.
//
// Same numbers, same animals, same bytes. No files, no renderer. src/Kit.h hands them to games.
#include "Bestiary.h"
#include "CreatureSkin.h"
#include "GameGlb.h"
#include "Pigment.h"
#include "Waters.h"
#include <map>
#include <optional>

namespace aiverse::genesis::wildlife {

using I=bodyplan::I;
using creature::V;
using creature::Q;

struct Options {
    std::uint64_t seed=0;      // 0: from the planet's numbers
    int most=14;               // kinds of the land; beasts like the dinosaurs come over and above
    bool sea=true;
    bool people=false;         // the people of the woods, where the land is green enough for them
    double waterM=1e9;         // depth of the game's water: who needs more is left out
};

struct Kind {
    int number=0;              // stable for a planet and a seed
    bodyplan::Plan plan;
    std::string description;   // "two-legged hunter with scales, like a tyrannosaur, 2.3 t"
    std::string way, like;     // "hunter", "tyrannosaur"; like: empty for most
    double massKg=1, speed=1;  // of the walk, of the flight, of swimming, m/s
    double heightM=0;          // how high it flies, how deep it swims
    int least=1, most=1;       // animals in a group
    double share=1;            // of its niche's groups
    double warmFrom=-1e3, warmTo=1e3, coverFrom=0, coverTo=1;   // yearly mean, degrees; share of ground under plants
    std::optional<bestiary::Species> land;
    std::optional<waters::Dweller> sea;
};

// Air at the ground, kg/m3.
inline double airDensity(const bodyplan::Environment& e) {
    return double(e.pressure_Pa)*double(e.molar_mg)*1e-6/(8.314462618*std::max(50.,double(e.temperature_C)+273.15));
}

inline std::uint64_t seedOf(const bodyplan::Environment& e) {
    std::uint64_t h=0x9e3779b97f4a7c15ull;
    for (I v:{e.gravity_mg,e.pressure_Pa,e.oxygen_permille,e.temperature_C,e.light_permille,e.red_permille,e.ocean_permille,e.rain_mm,e.locked}) {
        h^=std::uint64_t(v)+0x9e3779b97f4a7c15ull+(h<<6)+(h>>2);
        h*=0xbf58476d1ce4e5b9ull;
        h^=h>>29;
    }
    return h ? h : 1;
}

// soil, sand, cover: linear colours of bare ground, dry ground and leaves, which the coats are made of.
inline bestiary::Input input(const biome::Planet& planet,std::uint64_t seed=0,V soil={.18,.12,.08},V sand={.3,.24,.16},V cover={.06,.1,.03}) {
    bestiary::Input in;
    in.planet=planet;
    in.seed=seed ? seed : seedOf(planet.env);
    in.starK=pigment::starKelvin(planet.env.red_permille);
    in.airKg=airDensity(planet.env);
    in.soil=soil; in.sand=sand; in.cover=cover;
    return in;
}

namespace detail {

// Lengths and colours go to the plan in whole numbers with three digits, so that the last bit of a sine
// on another machine does not reach the rules of the living world.
inline I digits(double v) {
    if (!(v>0)) return 0;
    double unit=1;
    while (v/unit>=1000) unit*=10;
    return I(std::llround(v/unit))*I(unit);
}
inline I mm(double metres) { return digits(metres*1000); }
inline std::array<I,3> colour(V c) {
    const auto one=[](double x) { return std::clamp<I>(I(std::lround(x*1000)),0,1000); };
    return {one(c.x),one(c.y),one(c.z)};
}
inline std::string mass(double kg) {
    char t[32];
    if (kg>=1000) std::snprintf(t,sizeof t,"%.1f t",kg/1000);
    else if (kg>=1) std::snprintf(t,sizeof t,"%.0f kg",kg);
    else std::snprintf(t,sizeof t,"%.0f g",std::max(1.,kg*1000));
    return t;
}

inline const char* way(const bestiary::Species& s) {
    static constexpr const char* ways[]{"giant","herd","small","hunter","stalker","soarer","flock","drifter","people","home"};
    return ways[int(s.way)];
}
inline const char* like(const bestiary::Species& s) {
    static constexpr const char* kin[]{"","tyrannosaur","sauropod","horned dinosaur","ankylosaur","pterosaur"};
    return kin[int(s.kin)];
}
inline const char* way(const waters::Dweller& d) {
    static constexpr const char* forms[]{"fish","eel","whale","ray","jelly","bed walker","squid","paddler","bed flower","bed tubes","shelled paddler","bed urchin","spiny fish","four-winged","ribbon fin","living screw","pump chain","bed strider","glider","comb"};
    static_assert(std::size(forms)==std::size_t(waters::Form::comb)+1);
    return forms[int(d.shape.form)];
}

inline std::string describe(const bestiary::Species& s) {
    const auto& g=s.genome;
    static constexpr const char* covers[]{"fur","feathers","scales","bare skin","a chitin shell","bony plates"};
    static constexpr const char* ways[]{"giant grazer","herd grazer","small grazer","hunter","stalker","soaring flyer","flyer of flocks","gas-filled drifter","forest dweller","home"};
    static constexpr const char* counts[]{"legless","two-legged","four-legged","six-legged","eight-legged","ten-legged","twelve-legged"};
    std::string out;
    if (g.plan==creature::Plan::radial) out=std::to_string(g.legs)+"-legged round ";
    else if (g.plan==creature::Plan::serpent) out="legless ";
    else if (g.plan==creature::Plan::upright) out="upright ";
    else if (g.plan==creature::Plan::walker) out=std::string(counts[std::clamp(g.legs,0,6)])+" ";
    else if (g.plan==creature::Plan::flyer && g.wings>1) out=std::to_string(g.wings*2)+"-winged ";
    out+=std::string(ways[int(s.way)])+" with "+covers[int(g.cover)];
    if (s.kin!=bestiary::Kin::none) out+=std::string(s.kin==bestiary::Kin::armoured ? ", like an " : ", like a ")+like(s);
    return out+", "+mass(s.massKg);
}

inline bodyplan::Plan plan(const bestiary::Species& s) {
    using namespace bodyplan;
    const auto& g=s.genome;
    Plan p;
    const bool air=g.plan==creature::Plan::flyer || g.plan==creature::Plan::floater;
    p.niche=air ? Niche::flyer : s.hunts ? Niche::predator : Niche::grazer;
    static constexpr Cover covers[]{Cover::fur,Cover::feathers,Cover::scales,Cover::skin,Cover::chitin,Cover::plates};
    p.cover=covers[int(g.cover)];
    p.skeleton=g.cover==creature::Cover::chitin ? Skeleton::exo : Skeleton::endo;
    const bool warm=s.kin!=bestiary::Kin::none || g.cover==creature::Cover::fur || g.cover==creature::Cover::feathers || g.cover==creature::Cover::skin;
    p.thermo=warm ? Thermo::endotherm : Thermo::ectotherm;
    p.form=g.plan==creature::Plan::serpent ? Form::limbless : Form::legged;
    p.legPairs=g.plan==creature::Plan::serpent || air ? (g.plan==creature::Plan::flyer ? 1 : 0) : g.plan==creature::Plan::radial ? std::max(1,(g.legs+1)/2) : std::max(1,g.legs);
    p.wingPairs=air ? std::max(1,g.wings) : 0;
    p.eyes=g.eyes;
    p.massMg=digits(s.massKg*1e6);
    p.lengthMm=mm(g.plan==creature::Plan::radial ? g.wide : g.trunk+g.neck*std::cos(g.rise)+g.skull+g.tail);
    p.widthMm=mm(g.wide); p.depthMm=mm(g.deep);
    p.legMm=air && g.plan!=creature::Plan::flyer ? 0 : g.plan==creature::Plan::serpent ? 0 : mm(g.hip);
    p.legWidthMm=p.legMm ? mm(g.thick) : 0;
    p.neckMm=mm(g.neck); p.headMm=mm(g.skull); p.tailMm=mm(g.tail);
    p.wingMm=air ? mm(g.span) : 0;
    p.hornMm=g.horn==creature::Horn::none ? 0 : mm(g.horns);
    p.eyePermille=std::clamp<I>(digits(g.eye/std::max(g.skull,1e-6)/.08*1000),300,3000);
    p.earPermille=g.ears>0 ? std::clamp<I>(digits(g.ears/std::max(g.skull,1e-6)*1000),1,3000) : 0;
    p.flightPermille=g.plan==creature::Plan::floater ? 100 : s.way==bestiary::Way::soarer ? 500 : air ? 900 : 0;
    p.color=colour(g.base); p.accent=colour(g.accent);
    p.sprawl=g.sprawl>.4;
    p.antennae=p.skeleton==Skeleton::exo;
    p.beak=g.head==creature::Head::beak;
    p.forwardEyes=s.hunts;
    return p;
}

inline std::string describe(const waters::Dweller& k,double kg) {
    static constexpr const char* forms[]{"fish","eel","whale-like giant","ray","jelly with a bell","armoured walker of the bed","squid-like jet swimmer","long-necked swimmer with paddles","flower-like animal of the bed","colony of tubes","shelled swimmer with flippers","ball of spines on the bed","round fish in spines",
        "stiff swimmer on four long flippers","swimmer with waving side fins","corkscrew swimmer of the silt","chain of clear pumps","long-legged strider of the bed","glider on stiff wings","clear egg with eight rows of plates"};
    static_assert(std::size(forms)==std::size_t(waters::Form::comb)+1);
    std::string out=forms[int(k.shape.form)];
    if (k.shape.jaw>0) out+=" with long teeth";
    if (k.go==waters::Go::school) out+=", in schools";
    if (k.shape.organs) out+=", with lights of its own";
    return out+", "+mass(kg);
}

inline double seaMass(const waters::Shape& s) {
    const double box=s.length*s.length*s.deep*s.length*s.wide*1000;
    switch (s.form) {
        case waters::Form::ray: return box*.12;
        case waters::Form::jelly: return s.length*s.wide*s.length*s.wide*s.length*s.deep*1000*.35;
        case waters::Form::eel: return box*.6;
        case waters::Form::urchin: return std::pow(s.length/(1+s.dorsal),3)*1000*.4;
        default: return box*.42;
    }
}

inline bodyplan::Plan plan(const waters::Dweller& k,double kg) {
    using namespace bodyplan;
    const auto& s=k.shape;
    const bool clear=s.form==waters::Form::chain || s.form==waters::Form::comb, soft=s.form==waters::Form::jelly || s.form==waters::Form::squid, big=s.form==waters::Form::whale || s.form==waters::Form::swimmer;
    Plan p;
    p.niche=Niche::swimmer;
    p.skeleton=soft || clear ? Skeleton::hydro : Skeleton::endo;
    p.thermo=big ? Thermo::endotherm : Thermo::ectotherm;
    p.cover=soft || clear || big || s.form==waters::Form::ray ? Cover::skin : Cover::scales;
    p.form=s.form==waters::Form::jelly ? Form::radial : s.form==waters::Form::squid ? Form::tentacled : s.form==waters::Form::eel ? Form::limbless : Form::legged;
    p.legPairs=0;
    p.finPairs=soft ? 0 : std::max(1,s.fins);
    p.arms=soft ? s.arms : 0;
    p.armMm=soft ? mm(s.length*.5) : 0;
    p.massMg=digits(kg*1e6);
    p.lengthMm=mm(s.form==waters::Form::jelly ? s.length*s.wide : s.length);
    p.widthMm=mm(s.length*s.wide); p.depthMm=mm(s.length*s.deep);
    p.headMm=mm(s.length*.2);
    p.color=colour(s.back); p.accent=colour(s.accent);
    return p;
}
} // namespace detail

// Whether large active animals can live there at all: the same limits as in the model of real planets
// (limits::largeAnimalO2Pa, animalCo2Pa and animalK in Exoplanet.h).
inline bool breathable(const bodyplan::Environment& e) {
    const double air=double(e.pressure_Pa);
    return air*double(e.oxygen_permille)/1000>=2100 && air*double(e.carbon_ppm)/1e6<=5070 && e.temperature_C<=50;
}

// Everyone who lives on the planet, animals of herds first. Empty where the model lets no animal live.
inline std::vector<Kind> kinds(bestiary::Input in,const Options& o={}) {
    if (o.seed) in.seed=o.seed;
    in.folk=o.people; in.homes=in.small=false;
    std::vector<Kind> out;
    if (!breathable(in.planet.env)) return out;
    int number=0;
    auto all=bestiary::make(in,o.most); bestiary::dressed(all,in);
    for (auto& s:all) {
        ++number;
        if (s.way==bestiary::Way::home) continue;
        Kind k;
        k.number=number;
        k.plan=detail::plan(s);
        k.description=detail::describe(s);
        k.way=detail::way(s); k.like=detail::like(s);
        k.massKg=s.massKg; k.speed=s.genome.speed;
        k.heightM=(s.low+s.top)/2;
        k.least=s.least; k.most=s.most; k.share=std::max(1.,s.share);
        k.warmFrom=s.warm.lo; k.warmTo=s.warm.hi; k.coverFrom=s.cover.lo; k.coverTo=s.cover.hi;
        k.land=std::move(s);
        out.push_back(std::move(k));
    }
    // The first grazer of the list stands for the grazers in the balance of plants and hunters (Ecology.h).
    std::stable_sort(out.begin(),out.end(),[](const Kind& a,const Kind& b) { return (a.land->way==bestiary::Way::herd)>(b.land->way==bestiary::Way::herd); });
    number=100;
    if (o.sea) for (auto& d:waters::dwellers(in)) {
        ++number;
        const auto& s=d.shape;
        // Those of the bed neither swim nor walk where the living world can put them.
        if (d.go==waters::Go::walk || d.go==waters::Go::sit) continue;
        const double tall=s.form==waters::Form::jelly ? s.length : s.length*s.deep*1.4;
        if (d.deep[0]+tall/2>o.waterM*.8 || tall>o.waterM*.4 || s.length>o.waterM*4) continue;
        Kind k;
        k.number=number;
        k.massKg=detail::seaMass(s);
        k.plan=detail::plan(d,k.massKg);
        k.description=detail::describe(d,k.massKg);
        k.way=detail::way(d);
        k.speed=d.speed;
        k.heightM=std::min(d.deep[0]+tall,o.waterM*.5);
        k.most=std::clamp(d.count,1,24); k.least=std::max(1,k.most/2);
        k.share=d.go==waters::Go::school ? 4 : d.count>4 ? 2 : 1;
        k.sea=std::move(d);
        out.push_back(std::move(k));
    }
    return out;
}

// Can it live where the yearly mean is `warm` degrees and plants cover this share of the ground?
inline bool livesAt(const Kind& k,double warm,double cover) {
    return warm>=k.warmFrom && warm<=k.warmTo && cover>=k.coverFrom && cover<=k.coverTo;
}

// ------------------------------------------------------------------------------------- bodies

struct Body {
    std::string glb;
    std::vector<std::string> clips;
    std::vector<std::pair<std::string,double>> gaits;   // on land, slowest first
    double speed=0, hip=0;    // of the everyday clip, m/s; height of the hips, 0 without legs
    double length=0, tall=0, wide=0;
    int faces=0, bones=0;
};

namespace detail {

inline gameglb::Material material(const char* name,int base,int normal,int orm) {
    gameglb::Material m;
    m.name=name; m.base=base; m.normal=normal; m.orm=orm;
    return m;
}
inline std::string rgb(int width,int height,const std::vector<std::uint8_t>& rgba) {
    std::vector<std::uint8_t> p;
    p.reserve(rgba.size()/4*3);
    for (std::size_t i=0;i<rgba.size();i+=4) p.insert(p.end(),{rgba[i],rgba[i+1],rgba[i+2]});
    return png::encode(width,height,3,p);
}
inline std::uint8_t srgb8(double x) {
    x=std::clamp(x,0.,1.);
    return std::uint8_t(std::lround(255*(x<=.0031308 ? 12.92*x : 1.055*std::pow(x,1/2.4)-.055)));
}

// ---- movements over those of Creature.h

struct Mover {
    const creature::Genome& g;
    creature::Body& b;
    const std::vector<creature::detail::Leg>& legs;
    const std::vector<int> &necks, &tails;
    int head=0;

    creature::Clip clip(const char* name,double seconds) const {
        creature::Clip c;
        c.name=name; c.seconds=seconds;
        c.turns.assign(b.bones.size(),std::vector<Q>(creature::kKeys));
        c.root.assign(creature::kKeys,{});
        return c;
    }
    static void turn(creature::Clip& c,int bone,V axis,double still,double amp=0,double lag=0,double times=1) {
        for (int k=0;k<creature::kKeys;++k) {
            auto& q=c.turns[std::size_t(bone)][std::size_t(k)];
            q=q*creature::about(axis,still+amp*std::sin(2*creature::kPi*times*k/creature::kKeys-lag));
        }
    }

    // A run with both feet of a diagonal in step and all of them in the air between: feet stand still while they
    // are down, as in the walk. Speed by the length of the legs under this gravity; the heavy ones only hurry.
    double run() {
        for (const auto& c:b.clips) if (c.name=="Run") return c.speed;      // reckoned from its weight and its legs (Paces.h)
        if (legs.empty() || g.plan==creature::Plan::upright) return 0;
        const creature::Clip* walk=nullptr;
        for (const auto& c:b.clips) if (c.name=="Walk") walk=&c;
        if (!walk) return 0;
        const bool round=g.plan==creature::Plan::radial, heavy=g.pillar>.7;
        const double stands=walk->duty>0 ? walk->duty : g.legs<=1 ? .58 : round ? .66 : g.legs==2 ? .62 : g.legs==3 ? .58 : .70;
        const double duty=heavy ? .52 : g.legs>2 || round ? .48 : .36;
        const double reach=walk->seconds*stands*g.speed*(heavy ? 1.15 : round ? 1.2 : 1.35);
        const double v=g.speed*(heavy ? 1.9 : round || g.legs>2 ? 2.4 : 3.4), seconds=reach/duty/v;
        // Pairs from the back to the front, so that neighbours step in turn.
        std::vector<double> rows;
        const auto at=[&](int bone) { return b.bones[std::size_t(bone)].at; };
        for (const auto& l:legs) {
            bool had=false;
            for (double z:rows) had|=std::fabs(z-at(l.a).z)<g.trunk*.05;
            if (!had) rows.push_back(at(l.a).z);
        }
        std::sort(rows.begin(),rows.end());
        auto c=clip("Run",seconds);
        const double sink=g.hip*.05, bounce=g.hip*(heavy ? .015 : .045);
        const V axis{1,0,0};
        const auto turned=[](V v0,Q q) { const V u{q.x,q.y,q.z}; return v0+cross(u,cross(u,v0)+v0*q.w)*2.; };
        for (int k=0;k<creature::kKeys;++k) {
            const double t=double(k)/creature::kKeys, up=-sink+bounce*std::cos(4*creature::kPi*(t-duty/2)+creature::kPi);
            c.root[std::size_t(k)]={0,up,0};
            for (std::size_t i=0;i<legs.size();++i) {
                const auto& l=legs[i];
                const V H=at(l.a), K=at(l.b), C=at(l.c), F=at(l.foot);
                std::size_t row=0;
                while (row+1<rows.size() && std::fabs(rows[row]-H.z)>=g.trunk*.05) ++row;
                const double phase=(round ? i%2 : (row+(H.x>0 ? 1 : 0))%2)*.5;
                const double p=std::fmod(t+phase,1.), s=p<duty ? p/duty : (p-duty)/(1-duty);
                const bool down=p<duty;
                const double z=(down ? .5-s : -.5+s*s*(3-2*s))*reach, lift=down ? 0 : std::sin(creature::kPi*s)*g.hip*(heavy ? .09 : .20);
                const double roll=down ? .34*creature::smooth(.6,1,s) : .34*(1-creature::smooth(.1,.6,s))-.12*std::sin(creature::kPi*s);
                const V foot=F+V{0,lift-up,z};
                const Q bend=creature::about(axis,roll);
                const V ankle=foot-turned(F-C,bend);
                const double thigh=len(K-H), shin=len(C-K);
                V d=ankle-H;
                const double L=std::clamp(len(d),std::fabs(thigh-shin)*1.02,(thigh+shin)*.998);
                d=creature::unit(d);
                V pole=(K-H)-d*dot(K-H,d);
                pole=creature::unit(pole);
                const double x=(thigh*thigh+L*L-shin*shin)/(2*thigh*L);
                const V knee=H+d*(thigh*x)+pole*(thigh*std::sqrt(std::max(0.,1-x*x))), end=H+d*L;
                const Q q1=creature::between(K-H,knee-H), q2=creature::between(C-K,end-knee);
                c.turns[std::size_t(l.a)][std::size_t(k)]=q1;
                c.turns[std::size_t(l.b)][std::size_t(k)]=creature::back(q1)*q2;
                c.turns[std::size_t(l.c)][std::size_t(k)]=creature::back(q2)*bend;
                c.turns[std::size_t(l.foot)][std::size_t(k)]=creature::back(bend);
            }
        }
        for (std::size_t i=0;i<tails.size();++i) turn(c,tails[i],{1,0,0},-.05,.06,double(i)*.5,2);
        for (std::size_t i=0;i<necks.size();++i) turn(c,necks[i],{1,0,0},(round ? 0 : .22)/double(necks.size()),.03,double(i)*.4,2);
        if (!round) turn(c,head,{1,0,0},-.18,.04,.8,2);
        b.clips.push_back(std::move(c));
        return v;
    }

    // Startled: the head up and drawn back, quick small turns. Threat: the head low and forward, shaken. Curious: held out and tilted.
    void moods() {
        if (head<=0 || g.plan==creature::Plan::flyer || g.plan==creature::Plan::floater) return;
        const double n=std::max<double>(1,double(necks.size()));
        struct Mood { const char* name; double seconds, neck, nod, turns, times, tilt, tail; };
        for (const Mood& m:{Mood{"Fear",1.4,-.30,.16,.10,2,0,.10},Mood{"Threat",1.8,.34,-.22,.20,2,.05,.22},Mood{"Curious",3.2,.12,-.10,.26,1,.22,.08}}) {
            auto c=clip(m.name,m.seconds);
            for (int k:necks) turn(c,k,{1,0,0},m.neck/n,.02,.4);
            turn(c,head,{1,0,0},m.nod,.03,1.1,m.times);
            turn(c,head,{0,1,0},0,m.turns,0,m.times);
            if (m.tilt>0) turn(c,head,{0,0,1},m.tilt*.5,m.tilt*.5,1.3);
            for (std::size_t i=0;i<tails.size();++i) turn(c,tails[i],{0,1,0},0,m.tail,double(i)*.6,m.times);
            b.clips.push_back(std::move(c));
        }
    }
};

inline void addClips(gameglb::Asset& a,const creature::Body& b,Body& out) {
    for (const auto& q:b.clips) {
        gameglb::Clip c;
        // The names the choice of clips knows (src/Animate.h).
        c.name=q.name=="Fly" ? "Flap" : q.name=="Glide" ? "Soar" : q.name;
        for (int k=0;k<=creature::kKeys;++k) c.times.push_back(float(q.seconds*k/creature::kKeys));
        gameglb::Track root;
        root.path=gameglb::Track::translation;
        for (int k=0;k<=creature::kKeys;++k) {
            const V v=b.bones[0].at+q.root[std::size_t(k%creature::kKeys)];
            for (double x:{v.x,v.y,v.z}) root.keys.push_back(float(x));
        }
        c.tracks.push_back(std::move(root));
        for (std::size_t i=0;i<b.bones.size();++i) {
            gameglb::Track t;
            t.bone=int(i);
            double most=0;
            Q was;
            for (int k=0;k<=creature::kKeys;++k) {
                Q v=q.turns[i][std::size_t(k%creature::kKeys)];
                if (v.x*was.x+v.y*was.y+v.z*was.z+v.w*was.w<0) v={-v.x,-v.y,-v.z,-v.w};   // the short way between keys
                was=v;
                most=std::max(most,std::fabs(v.x)+std::fabs(v.y)+std::fabs(v.z));
                for (double x:{v.x,v.y,v.z,v.w}) t.keys.push_back(float(x));
            }
            if (most>1e-5) c.tracks.push_back(std::move(t));
        }
        out.clips.push_back(c.name);
        a.clips.push_back(std::move(c));
    }
}

// A body before it is written: what a draft is taken from as well.
struct Made { gameglb::Asset asset; Body body; std::vector<std::uint8_t> colour; int width=0, height=0; };

inline Made landBody(const Kind& kind,int texture) {
    const auto& g=kind.land->genome;
    // Triangles of the nearest copy in a game. Thirty toes with their claws alone take half of them: the trunk and the limbs of such a body are drawn coarser.
    static constexpr std::size_t most=29000;
    const auto faces=[](const creature::Body& q) { std::size_t n=0; for (const auto& s:q.copies[0]) n+=s.faces.empty() ? std::size_t(2*(s.rows-1)*(s.cols-1)) : s.faces.size(); return n; };
    std::optional<creature::detail::Maker> made; creature::Body b;
    for (double fine=1;fine>.65;fine-=.1) { made.emplace(g); made->detail_=fine; b=made->make(true); if (faces(b)<=most) break; }
    auto& maker=*made;
    if (g.guise) creature::folk::dress(maker,b);
    const auto skin=creature::paint(b,texture);
    Made done;
    Body& out=done.body;
    Mover move{g,b,maker.legs,maker.necks,maker.tails,maker.head};
    const bool air=g.plan==creature::Plan::flyer || g.plan==creature::Plan::floater;
    if (!air) {
        out.gaits.push_back({"Walk",g.speed});
        if (const double v=move.run();v>0) out.gaits.push_back({"Run",v});
        out.hip=maker.legs.empty() ? 0 : g.hip;
    }
    move.moods();
    out.speed=g.speed; out.length=b.length; out.tall=b.tall; out.wide=b.wide; out.bones=int(b.bones.size());

    gameglb::Asset& a=done.asset;
    a.name="animal";
    std::vector<std::uint8_t> orm=skin.orm, glow(orm.size(),0);
    bool lit=false;
    for (std::size_t i=0;i<orm.size();i+=4) {
        const double k=orm[i+2]/255.;
        orm[i+2]=0;
        if (k<=0) continue;
        lit=true;
        glow[i]=srgb8(g.lit.x*k); glow[i+1]=srgb8(g.lit.y*k); glow[i+2]=srgb8(g.lit.z*k);
    }
    a.pictures={rgb(texture,texture,skin.colour),rgb(texture,texture,skin.normal),rgb(texture,texture,orm)};
    a.materials.push_back(material("skin",0,1,2));
    if (lit) { a.pictures.push_back(rgb(texture,texture,glow)); a.materials[0].emissive=3; a.materials[0].emissiveFactor={1,1,1}; }
    const int eyeSide=std::clamp(texture/8,32,128);
    const V iris=creature::irisOf(g);
    a.pictures.push_back(rgb(eyeSide,eyeSide,creature::eye::picture(eyeSide,{iris.x,iris.y,iris.z},creature::pupilOf(g))));
    auto eye=material("eye",int(a.pictures.size())-1,-1,-1);
    eye.roughness=.08f;
    a.materials.push_back(eye);
    static constexpr float below[]{0,300,120,40};
    for (std::size_t l=0;l<b.copies.size();++l) {
        gameglb::Level level;
        level.maxPixels=below[l];
        for (int mat=0;mat<2;++mat) {
            gameglb::Part p;
            p.material=mat;
            const bool tinted=mat==0 && g.guise>0;
            for (const auto& s:b.copies[l]) {
                if ((s.what==4)!=(mat==1)) continue;
                const auto base=std::uint32_t(p.positions.size()/3);
                // A sheet that limbs were sewn to brings its own triangles (CreatureWeld.h): the grid under them has holes there, and points of a hole stay out.
                std::vector<std::uint32_t> to(s.points.size(),s.faces.empty() ? 0u : ~0u);
                for (const auto& f:s.faces) for (int k:f) to[std::size_t(k)]=0;
                auto next=base;
                for (auto& k:to) if (!k) k=next++;
                for (std::size_t at=0;at<s.points.size();++at) {
                    if (to[at]==~0u) continue;
                    const auto& q=s.points[at];
                    for (double v:{q.p.x,q.p.y,q.p.z}) p.positions.push_back(float(v));
                    for (double v:{q.n.x,q.n.y,q.n.z}) p.normals.push_back(float(v));
                    if (mat==1) {      // a place on the eye, beside its numbers for the shader of the viewer (Creature.h, ball())
                        p.uvs.push_back(float(.5+.5*(q.v-4*std::floor((q.v+2)/4))));
                        p.uvs.push_back(float(.5-.5*(q.u-4*std::floor((q.u+2)/4))));
                    } else {
                        p.uvs.push_back(float((s.x+q.v*s.w)/b.canvas));
                        p.uvs.push_back(float((s.y+q.u*s.h)/b.canvas));
                    }
                    for (int k=0;k<4;++k) { p.joints.push_back(q.joint[k]); p.weights.push_back(q.weight[k]); }
                    if (tinted) { for (double v:{q.tint.x,q.tint.y,q.tint.z}) p.tints.push_back(std::uint8_t(std::clamp(v,0.,1.)*255+.5)); p.tints.push_back(255); }
                }
                // A sheet has one outside: where its normals bend round an edge a single triangle must not turn over.
                std::vector<std::array<std::uint32_t,3>> faces;
                double outward=0;
                const auto face=[&](std::uint32_t x,std::uint32_t y,std::uint32_t z) {
                    const auto &A=s.points[x], &B=s.points[y], &C=s.points[z];
                    const V n=cross(B.p-A.p,C.p-A.p);
                    if (len(n)<1e-10*b.size) return;
                    outward+=dot(n,A.n+B.n+C.n);
                    faces.push_back({x,y,z});
                };
                for (const auto& f:s.faces) face(std::uint32_t(f[0]),std::uint32_t(f[1]),std::uint32_t(f[2]));
                if (s.faces.empty()) for (int i=0;i+1<s.rows;++i) for (int j=0;j+1<s.cols;++j) {
                    const auto q=std::uint32_t(i*s.cols+j), w=q+std::uint32_t(s.cols);
                    face(q,w,q+1);
                    face(q+1,w,w+1);
                }
                for (const auto& [x,y,z]:faces) for (auto k:{x,outward<0 ? z : y,outward<0 ? y : z}) p.index.push_back(to[k]);
            }
            if (!l) out.faces+=int(p.index.size()/3);
            if (!p.index.empty()) level.parts.push_back(std::move(p));
        }
        a.levels.push_back(std::move(level));
    }
    for (const auto& q:b.bones) a.bones.push_back({q.name,q.parent,{float(q.at.x),float(q.at.y),float(q.at.z)}});
    addClips(a,b,out);
    done.colour=skin.colour; done.width=done.height=texture;
    return done;
}

// ---- the sea: SeaCreature.h moves its bodies in a shader; games get bones instead

// Nose at +x there, +z here.
inline V ahead(V p) { return {-p.z,p.y,p.x}; }

struct SeaRig {
    std::vector<gameglb::Bone> bones;
    std::vector<V> at;
    std::vector<int> spine, arms, bell;          // spine: nose to tail; arms: root to tip
    struct Fin { V root; int side; int bones[2]; }; std::vector<Fin> fins;
    int bone(const std::string& name,V p,int parent) {
        at.push_back(p);
        bones.push_back({name,parent,{float(p.x),float(p.y),float(p.z)}});
        return int(at.size())-1;
    }
};
using Weights=std::vector<std::pair<int,double>>;

// Shares of the two bones round a place on a chain; `along`: places of the bones, ascending.
inline Weights chain(const std::vector<int>& bones,const std::vector<double>& along,double x) {
    if (x<=along.front()) return {{bones.front(),1}};
    for (std::size_t i=0;i+1<bones.size();++i) if (x<along[i+1]) {
        const double t=(x-along[i])/(along[i+1]-along[i]), k=t*t*(3-2*t);
        return {{bones[i],1-k},{bones[i+1],k}};
    }
    return {{bones.back(),1}};
}

inline Made seaBody(const Kind& kind,int texture) {
    using waters::Form;
    const auto& s=kind.sea->shape;
    const double L=s.length, kPi=creature::kPi;
    const waters::detail::Body shape(s);
    waters::detail::Mesh mesh[3];
    // Which sheet a point belongs to: fins hang on their own bones.
    std::vector<int> piece[3];
    std::vector<std::vector<std::uint32_t>> faces(3);
    for (int l=0;l<3;++l) {
        auto& m=mesh[l];
        m.fine=l==0 ? 1 : l==1 ? .5 : .28;
        waters::detail::build(m,shape);
        const int n=int(m.points.size());
        std::vector<int> up(static_cast<std::size_t>(n));
        for (int i=0;i<n;++i) up[std::size_t(i)]=i;
        const auto find=[&](int i) { while (up[std::size_t(i)]!=i) i=up[std::size_t(i)]=up[std::size_t(up[std::size_t(i)])]; return i; };
        for (std::size_t k=0;k<m.faces.size();k+=3) for (int j=1;j<3;++j) up[std::size_t(find(m.faces[k+std::size_t(j)]))]=find(m.faces[k]);
        for (int i=0;i<n;++i) piece[l].push_back(find(i));
        // Every closed sheet looks outwards: the sign of its volume tells which way it was wound.
        std::map<int,double> volume;
        std::map<int,V> middle;
        std::map<int,int> count;
        for (int i=0;i<n;++i) { auto& c=middle[piece[l][std::size_t(i)]]; c=c+m.points[std::size_t(i)].p; ++count[piece[l][std::size_t(i)]]; }
        for (auto& [k,c]:middle) c=c*(1./count[k]);
        for (std::size_t k=0;k<m.faces.size();k+=3) {
            const int w=piece[l][m.faces[k]];
            const V o=middle[w];
            volume[w]+=dot(m.points[m.faces[k]].p-o,cross(m.points[m.faces[k+1]].p-o,m.points[m.faces[k+2]].p-o));
        }
        for (std::size_t i=0;i<std::size_t(n);++i) if (m.points[i].part==9) volume[piece[l][i]]=1;      // the inside of a mouth looks inwards, as it was made
        for (int i=0;i<n;++i) if (volume[piece[l][std::size_t(i)]]<0) m.points[std::size_t(i)].n=m.points[std::size_t(i)].n*-1;
        for (std::size_t k=0;k<m.faces.size();k+=3) {
            std::uint32_t a=m.faces[k], b=m.faces[k+1], c=m.faces[k+2];
            const V flat=cross(m.points[b].p-m.points[a].p,m.points[c].p-m.points[a].p);
            if (len(flat)<1e-12*L*L) continue;
            if (volume[piece[l][a]]<0) std::swap(b,c);
            faces[std::size_t(l)].insert(faces[std::size_t(l)].end(),{a,b,c});
        }
    }

    SeaRig rig;
    double front=-1e9, back=1e9, low=1e9, high=-1e9, wide=0;
    for (const auto& p:mesh[0].points) {
        front=std::max(front,p.p.x); back=std::min(back,p.p.x);
        low=std::min(low,p.p.y); high=std::max(high,p.p.y); wide=std::max(wide,std::fabs(p.p.z));
    }
    std::vector<double> spineAt, armAt;      // metres behind the nose; below or behind the root of the arms
    const int root=rig.bone("root",{0,0,0},-1);
    const bool jelly=s.form==Form::jelly, squid=s.form==Form::squid;
    if (jelly) {
        rig.bell.push_back(rig.bone("bell",{0,0,0},root));
        const double drop=std::max(-low,L*.1);
        int up=root;
        for (int i=0;i<5;++i) { armAt.push_back(drop*i/5); up=rig.bone("arm"+std::to_string(i),{0,-armAt.back(),0},up); rig.arms.push_back(up); }
    } else {
        // The root sits a third of the way back; the head and the tail bend away from it.
        const int n=s.form==Form::eel ? 12 : squid || s.form==Form::ray ? 5 : 8, still=std::max(1,n/3);
        std::vector<int> ids(static_cast<std::size_t>(n));
        for (int i=0;i<n;++i) spineAt.push_back((front-back)*(i+.4)/n*(squid ? .52 : 1));
        const auto place=[&](int i) { const double x=front-spineAt[std::size_t(i)]; return ahead({x,shape.lift(std::clamp((front-x)/(front-back),0.,1.)),0}); };
        ids[std::size_t(still)]=rig.bone("spine"+std::to_string(still),place(still),root);
        for (int i=still-1;i>=0;--i) ids[std::size_t(i)]=rig.bone(i ? "neck"+std::to_string(still-1-i) : "head",place(i),ids[std::size_t(i+1)]);
        for (int i=still+1;i<n;++i) ids[std::size_t(i)]=rig.bone("tail"+std::to_string(i-still-1),place(i),ids[std::size_t(i-1)]);
        rig.spine=ids;
        if (squid) {
            const double from=L*.52;
            int up=ids.back();
            for (int i=0;i<5;++i) { armAt.push_back(from+(L-from)*i/5); up=rig.bone("arm"+std::to_string(i),ahead({front-armAt.back(),0,0}),up); rig.arms.push_back(up); }
        }
        // Paddles and wings: two bones each. Two sheets of one paddle share them.
        std::map<int,std::pair<V,double>> roots;
        std::map<int,V> tips;
        std::map<int,double> bent;
        for (std::size_t i=0;i<mesh[0].points.size();++i) {
            const auto& p=mesh[0].points[i];
            if (p.part!=1) continue;
            const int w=piece[0][i];
            if (p.flex<.08) { auto& r=roots[w]; r.first=r.first+p.p; r.second+=1; }
            if (p.flex>=bent[w]) { bent[w]=p.flex; tips[w]=p.p; }
        }
        for (auto& [w,r]:roots) {
            const V from=r.first*(1/r.second), tip=tips[w];
            const int side=tip.z>=0 ? 1 : -1;
            bool had=false;
            for (const auto& f:rig.fins) had|=f.side==side && std::fabs(f.root.x-from.x)<L*.06;
            if (had) continue;
            SeaRig::Fin f;
            f.root=from; f.side=side;
            const std::string name="fin"+std::to_string(rig.fins.size()/2)+(side>0 ? "r" : "l");
            int up=rig.spine[0];
            for (std::size_t i=0;i<spineAt.size();++i) if (spineAt[i]<=front-from.x) up=rig.spine[i];
            f.bones[0]=rig.bone(name+"0",ahead(from),up);
            f.bones[1]=rig.bone(name+"1",ahead(mix(from,tip,.5)),f.bones[0]);
            rig.fins.push_back(f);
        }
    }

    const auto weigh=[&](const waters::detail::Point& p)->Weights {
        if (jelly) {
            if (p.part==2) return chain(rig.arms,armAt,-p.p.y);
            const double k=p.part==5 ? creature::smooth(.15,1,p.flex) : p.part==4 ? 1 : 0;
            return {{root,1-k},{rig.bell[0],k}};
        }
        const double behind=front-p.p.x;
        if (squid && p.part==2) return chain(rig.arms,armAt,behind);
        Weights w=chain(rig.spine,spineAt,behind);
        if (p.part!=1 || rig.fins.empty()) return w;
        const SeaRig::Fin* own=nullptr;
        double least=1e9;
        for (const auto& f:rig.fins) if (f.side==(p.p.z>=0 ? 1 : -1) && std::fabs(f.root.x-p.p.x)<least) { least=std::fabs(f.root.x-p.p.x); own=&f; }
        if (!own) return w;
        const double k=creature::smooth(0,.25,p.flex), tip=creature::smooth(.35,.75,p.flex);
        for (auto& q:w) q.second*=1-k;
        w.push_back({own->bones[0],k*(1-tip)});
        w.push_back({own->bones[1],k*tip});
        return w;
    };

    Made done;
    Body& out=done.body;
    gameglb::Asset& a=done.asset;
    a.name="animal";
    const auto pictures=waters::model(s,texture);
    const int W=pictures.width, H=pictures.height;
    std::vector<std::uint8_t> base(pictures.colour.size()), normal(base.size(),255), orm(base.size(),255);
    // Heights in metres, over the size of a pixel on the body.
    const double tall=L*s.deep*.012, alongPixel=L/W, roundPixel=kPi*L*(s.deep+s.wide)*.25/(waters::detail::kBody*H);
    const auto height=[&](int x,int y) { return pictures.relief[(std::size_t(std::clamp(y,0,H-1))*std::size_t(W)+std::size_t(std::clamp(x,0,W-1)))*4]/255.*tall; };
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
        const std::size_t i=(std::size_t(y)*std::size_t(W)+std::size_t(x))*4;
        for (std::size_t c=0;c<3;++c) { const double v=pictures.colour[i+c]/255.; base[i+c]=srgb8(v*v); }
        const double dx=std::clamp((height(x+1,y)-height(x-1,y))/(2*alongPixel),-1.5,1.5), dy=std::clamp((height(x,y+1)-height(x,y-1))/(2*roundPixel),-1.5,1.5);
        const V n=creature::unit({-dx,dy,1});
        normal[i]=std::uint8_t(std::lround((n.x*.5+.5)*255)); normal[i+1]=std::uint8_t(std::lround((n.y*.5+.5)*255)); normal[i+2]=std::uint8_t(std::lround((n.z*.5+.5)*255));
        orm[i+1]=std::uint8_t(std::lround(255*std::clamp(1-.85*pictures.colour[i+3]/255.,.12,1.))); orm[i+2]=0;
    }
    a.pictures={rgb(W,H,base),rgb(W,H,normal),rgb(W,H,orm)};
    a.materials.push_back(material("skin",0,1,2));
    a.materials[0].doubleSided=true;             // fins are one sheet
    a.materials.push_back(material("light",0,-1,-1));
    a.materials[1].emissive=0; a.materials[1].emissiveFactor={1,1,1};
    static constexpr float below[]{0,220,70};
    for (int l=0;l<3;++l) {
        gameglb::Level level;
        level.maxPixels=below[l];
        for (int mat=0;mat<2;++mat) {
            gameglb::Part p;
            p.material=mat;
            std::vector<std::uint32_t> to(mesh[l].points.size(),~0u);
            for (auto f:faces[std::size_t(l)]) {
                const auto& q=mesh[l].points[f];
                if ((q.part==4)!=(mat==1)) continue;
                if (to[f]==~0u) {
                    to[f]=std::uint32_t(p.positions.size()/3);
                    const V at=ahead(q.p), n=creature::unit(ahead(q.n));
                    for (double v:{at.x,at.y,at.z}) p.positions.push_back(float(v));
                    for (double v:{n.x,n.y,n.z}) p.normals.push_back(float(v));
                    p.uvs.push_back(float(q.u)); p.uvs.push_back(float(q.v));
                    auto w=weigh(q);
                    std::stable_sort(w.begin(),w.end(),[](const auto& x,const auto& y) { return x.second>y.second; });
                    double sum=0;
                    for (std::size_t k=0;k<w.size() && k<4;++k) sum+=w[k].second;
                    for (std::size_t k=0;k<4;++k) {
                        const bool has=k<w.size() && w[k].second>0;
                        p.joints.push_back(has ? std::uint8_t(w[k].first) : 0);
                        p.weights.push_back(has ? float(w[k].second/sum) : 0.f);
                    }
                }
                p.index.push_back(to[f]);
            }
            if (!l) out.faces+=int(p.index.size()/3);
            if (!p.index.empty()) level.parts.push_back(std::move(p));
        }
        a.levels.push_back(std::move(level));
    }
    a.bones=rig.bones;

    // Swimming: a wave from head to tail, sideways for fish and up and down for those that came back from the land.
    const double body=std::max(L,.05), beat=std::clamp(.55*kind.speed/body+.35/std::sqrt(body),.12,4.);
    static constexpr int kKeys=24;
    for (const char* name:{"Swim","SwimFast","Idle"}) {
        const bool fast=name[4]=='F', idle=name[0]=='I';
        const double k=fast ? 1.35 : idle ? .35 : 1, seconds=1/(beat*(fast ? 2.2 : idle ? .5 : 1));
        gameglb::Clip c;
        c.name=name;
        for (int i=0;i<=kKeys;++i) c.times.push_back(float(seconds*i/kKeys));
        const auto rotate=[&](int bone,V axis,double still,double amp,double lag) {
            gameglb::Track t;
            t.bone=bone;
            for (int i=0;i<=kKeys;++i) { const Q q=creature::about(axis,still+amp*std::sin(2*kPi*i/kKeys-lag)); for (double x:{q.x,q.y,q.z,q.w}) t.keys.push_back(float(x)); }
            c.tracks.push_back(std::move(t));
        };
        if (jelly) {
            gameglb::Track t, r;
            t.bone=rig.bell[0]; t.path=gameglb::Track::scale;
            r.path=gameglb::Track::translation;
            for (int i=0;i<=kKeys;++i) {
                const double f=double(i)/kKeys, shut=(f<.35 ? creature::smooth(0,.35,f) : 1-creature::smooth(.35,1,f))*k;
                for (double x:{1-.24*shut,1+.10*shut,1-.24*shut}) t.keys.push_back(float(x));
                for (double x:{0.,L*.05*(shut-.5*k),0.}) r.keys.push_back(float(x));
            }
            c.tracks.push_back(std::move(t)); c.tracks.push_back(std::move(r));
            for (std::size_t i=0;i<rig.arms.size();++i) { rotate(rig.arms[i],{1,0,0},0,.08*k,double(i)*.9); }
        } else {
            const bool upright=s.form==Form::whale || s.form==Form::swimmer || s.form==Form::turtle, flat=s.form==Form::ray, winged=s.form==Form::wings, stiff=winged || s.form==Form::glider || s.form==Form::ribbon || s.form==Form::chain || s.form==Form::comb;
            const double most=flat || stiff ? .02 : squid || s.form==Form::turtle ? .015 : s.form==Form::swimmer ? .05 : s.form==Form::eel || s.form==Form::screw ? .30 : s.form==Form::whale ? .15 : .20;
            const std::size_t n=rig.spine.size(), still=n/3;
            for (std::size_t i=0;i<n;++i) {
                const double f=double(i)/double(n-1), amp=most*k*(i<still ? .25 : creature::mix(.25,1.,f));
                rotate(rig.spine[i],upright ? V{1,0,0} : V{0,1,0},0,i<still ? -amp : amp,f*2*kPi*(s.form==Form::eel || s.form==Form::screw ? 1.3 : .75));
            }
            for (std::size_t i=0;i<rig.arms.size();++i) rotate(rig.arms[i],{1,0,0},0,.07*k,double(i)*.8);
            for (std::size_t i=0;i<rig.fins.size();++i) {
                const auto& f=rig.fins[i];
                const double amp=(flat ? .42 : s.form==Form::glider ? .06 : s.form==Form::swimmer || s.form==Form::turtle || winged ? .50 : .20)*k*f.side, lag=double(i/2)*.9;
                rotate(f.bones[0],{0,0,1},0,amp,lag);
                rotate(f.bones[1],{0,0,1},0,amp*.9,lag+.9);
            }
        }
        out.clips.push_back(c.name);
        a.clips.push_back(std::move(c));
    }
    out.speed=kind.speed; out.length=front-back; out.tall=high-low; out.wide=2*wide; out.bones=int(rig.bones.size());
    done.colour=std::move(base); done.width=W; done.height=H;
    return done;
}

inline Made make(const Kind& kind,int texture) {
    if (texture<128 || texture>4096) throw std::invalid_argument("wildlife: side of the pictures 128..4096");
    if (kind.land) return landBody(kind,texture);
    if (kind.sea) return seaBody(kind,texture);
    throw std::invalid_argument("wildlife: a kind without a body");
}
} // namespace detail

// The body of a kind with pictures of this side in pixels: about .4 s and 1.4 MB with 512, .9 s and 5 MB with 1024.
inline Body body(const Kind& kind,int texture=512) {
    auto made=detail::make(kind,texture);
    made.body.glb=gameglb::write(made.asset);
    return std::move(made.body);
}

// A rough look for tools that draw triangles of one colour (the Studio panel): a coarse copy in the pose of rest.
struct Draft { std::vector<float> positions; std::vector<std::uint32_t> index; std::vector<std::array<std::uint8_t,3>> colours; };   // colours: sRGB, by triangle
inline Draft draft(const Kind& kind) {
    const auto made=detail::make(kind,256);
    Draft out;
    for (const auto& p:made.asset.levels[1].parts) {
        const auto base=std::uint32_t(out.positions.size()/3);
        out.positions.insert(out.positions.end(),p.positions.begin(),p.positions.end());
        for (std::size_t i=0;i<p.index.size();i+=3) {
            float u=0, v=0;
            for (std::size_t k=0;k<3;++k) { out.index.push_back(base+p.index[i+k]); u+=p.uvs[p.index[i+k]*2]/3; v+=p.uvs[p.index[i+k]*2+1]/3; }
            if (made.asset.materials[std::size_t(p.material)].base<0) {
                const auto* t=&p.tints[p.index[i]*4];
                out.colours.push_back({detail::srgb8(t[0]/255.),detail::srgb8(t[1]/255.),detail::srgb8(t[2]/255.)});
                continue;
            }
            const int x=std::clamp(int(u*float(made.width)),0,made.width-1), y=std::clamp(int(v*float(made.height)),0,made.height-1);
            const auto* c=&made.colour[(std::size_t(y)*std::size_t(made.width)+std::size_t(x))*4];
            out.colours.push_back({c[0],c[1],c[2]});
        }
    }
    return out;
}
} // namespace aiverse::genesis::wildlife
