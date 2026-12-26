#pragma once
// GENESIS planet history: evolution inside every biome, over a long run with
// catastrophes, and the tree of life that comes out of it.
//
// Evolution.h grows one line per niche for the planet as a whole. Here every
// biome of the atlas (Biome.h) is its own arena with its own prices: a line
// lives in one biome and one niche, and its body costs what `bodyplan::cost`
// says at that biome's climate (its mean temperature, rain and light). So the
// tundra and the rainforest of one planet keep different grazers, and the
// sea keeps its own swimmers.
//
// Life starts as one soft founder in the most productive sea (on a dry
// planet, on the most productive land). A line throws mutants in proportion
// to its abundance, as in Evolution.h: one trait changes, or the mutant moves
// into a neighbouring niche, in its own biome when that niche lives there and
// otherwise in an adjacent one (out of the sea onto the shore, for example).
// Lines also disperse unchanged into adjacent biomes, where their body is
// repaired to the nearest one that works at the new climate. Inside each
// biome and niche the lines compete for one capacity; a line whose share
// drops under 1/1024 of a full niche dies out.
//
// Long run. Over thousands of epochs lines diverge between biomes, die out
// and take niches over: when a line holds most of a niche and it is not a
// descendant of the previous holder, the niche was captured from outside.
//
// Catastrophes change the climate of the biomes for a while:
//
//   drought     land rain falls (to 35 % at full strength) and it is 1 C warmer
//   eruption    volcanic winter: 6 C colder, 35 % less light, land and sea, short
//   glaciation  ice age: 8 C colder and 30 % less rain, long
//
// While it lasts every biome's prices and its capacity follow the changed
// climate: capacity scales with the biome's net primary production at that
// climate (the plant model of Biome.h), so a frozen or parched biome may hold
// nothing at all. At the onset each line also passes a survival lottery, so
// mass extinctions take lucky and unlucky clades alike. After it the old
// climate returns, the empty niches refill from the survivors and evolution
// restarts: for a recovery window the mutation rate doubles and the skeleton
// may switch again, as in the early radiation.
//
// Events come from the planet (weights: a dry planet has more droughts, a cold
// and tilted one more ice ages, a heavy one more eruptions) and a seeded
// stream, or from an explicit list.
//
// Integer arithmetic and SplitMix64 only, so a history is identical in both
// numeric modes.
#include "Biome.h"
#include "BodyPlan.h"
#include "Evolution.h"
#include "PlantPlan.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::history {
using I=std::int64_t;
using bodyplan::Niche;
using bodyplan::Option;
using bodyplan::Skeleton;
using bodyplan::Thermo;
using bodyplan::Cover;
using bodyplan::Environment;

enum class Kind { drought, eruption, glaciation };
inline const char* name(Kind k) {
    return k==Kind::drought ? "drought" : k==Kind::eruption ? "eruption" : "glaciation";
}
inline bool kind(const std::string& s,Kind& out) {
    for (auto k:{Kind::drought,Kind::eruption,Kind::glaciation}) if (s==name(k)) { out=k; return true; }
    return false;
}

struct Event {
    Kind kind=Kind::drought;
    int epoch=0;                 // first epoch of the event
    int length=16;               // epochs it lasts
    I strengthPermille=1000;     // of the full effect, 0..2000
};

struct Settings {
    std::uint64_t seed=0;
    int epochs=4096;             // 64..16384
    bool autoEvents=true;        // draw events from the planet; else only `events`
    std::vector<Event> events;   // explicit events (used when autoEvents is false)
};

inline constexpr I capacity=evolution::capacity;   // full niche of one biome
inline constexpr I extinction=evolution::extinction;
inline constexpr I strength=evolution::strength;
inline constexpr I heldShare=capacity*5/8;           // a line that holds a niche

enum class Cause { alive, outcompeted, habitat, lottery };
inline const char* name(Cause c) {
    switch (c) {
        case Cause::alive: return "alive";
        case Cause::outcompeted: return "outcompeted";
        case Cause::habitat: return "habitat lost";
        case Cause::lottery: return "catastrophe";
    }
    return "alive";
}

struct Line {
    int id=-1, parent=-1, biome=0;
    Niche niche=Niche::swimmer;
    Option form;                 // topology; form.cost is the price where it was born
    I cost=0;                    // price at the biome's present climate
    int born=0, died=-1;
    Cause cause=Cause::alive;
    int event=-1;                // the catastrophe it died in, -1 none
    I abundance=0, peak=0;
    int heldFrom=-1, heldEpochs=0;   // first epoch and total epochs it held its niche
    bool alive() const { return died<0; }
};

// What happened, in time order.
struct Record {
    int epoch=0;
    const char* type="origin";   // origin, colonise, takeover, extinct
    int line=-1, biome=0;
    Niche niche=Niche::swimmer;
    int other=-1;                // takeover: the previous holder
};

struct Episode {
    Event event;
    I temperatureMilliC=0, rainPermille=1000, lightPermille=1000;   // the climate change
    int extinctions=0;           // lines that died during the event
    int lostHolders=0;           // of them, lines that held a niche
    int occupiedBefore=0, occupiedLow=0;   // biome niches with a holder or any line
    int recoveredAt=-1;          // epoch the occupied niches came back, -1 never
};

struct Sample { int epoch=0, alive=0, occupied=0, held=0; };

struct History {
    Settings settings;
    std::vector<Line> lines;
    std::vector<Record> records;
    std::vector<Episode> episodes;
    std::vector<Sample> timeline;
    std::vector<std::array<int,5>> species;   // per biome: dominant line of each niche, -1 none
    std::vector<char> arena;                  // per biome: evolution runs there
    int mutants=0, lethal=0, dispersals=0, colonisations=0, extinctions=0, takeovers=0;
};

namespace detail {
using evolution::detail::same;
using evolution::detail::repair;
using evolution::detail::Kept;
inline int code(const Option& o) {
    return ((((int(o.form)*3+int(o.skeleton))*2+int(o.thermo))*7+int(o.cover))*5+o.legPairs)*3+o.wingPairs;
}
inline constexpr int codes=bodyplan::formCount*3*2*7*5*3;

// One biome niche's prices at a climate.
struct Table {
    std::vector<Option> options;     // cheapest first
    std::vector<I> price;            // by code, -1 not allowed
    bool viable=false;
};
inline Table table(Niche n,const Environment& e,bool lives) {
    Table t;
    t.price.assign(codes,-1);
    if (!lives) return t;
    const auto c=bodyplan::setting(n,e);
    t.viable=c.viable;
    if (!c.viable) return t;
    t.options=bodyplan::options(c);
    for (const auto& o:t.options) t.price[std::size_t(code(o))]=o.cost;
    return t;
}

// The climate deltas of the active events.
struct Shift { I milliC=0, rain=1000, light=1000; };
inline Shift effect(const Event& ev) {
    const I s=std::clamp<I>(ev.strengthPermille,0,2000);
    Shift d;
    switch (ev.kind) {
        case Kind::drought: d.milliC=1000*s/1000; d.rain=std::max<I>(1000-650*s/1000,50); break;
        case Kind::eruption: d.milliC=-6000*s/1000; d.light=std::max<I>(1000-350*s/1000,50); break;
        case Kind::glaciation: d.milliC=-8000*s/1000; d.rain=std::max<I>(1000-300*s/1000,50); break;
    }
    return d;
}

// A biome's environment and production at a shifted climate. Drought dries
// the land only; the sea feels temperature and light.
struct Climate { Environment env; I npp=0; };
inline Climate climate(const biome::Planet& p,const biome::Biome& b,const Shift& d) {
    const bool sea=biome::marine(b.kind);
    const I rain=sea ? b.rainYearMm : b.rainYearMm*d.rain/1000;
    Climate c;
    c.env=biome::detail::local(p,b.meanMilliC+d.milliC,rain,std::max<I>(b.fluxMean*d.light/1000,1),(b.warmMilliC-b.coldMilliC)/2);
    c.npp=sea ? biome::detail::seaNpp(b.kind,b.meanMilliC+d.milliC,b.fluxMean*d.light/1000)
              : biome::detail::landNpp(c.env,plantplan::flora(c.env));
    return c;
}

inline bool descends(const std::vector<Line>& lines,int line,int ancestor) {
    for (int k=line;k>=0;k=lines[std::size_t(k)].parent) if (k==ancestor) return true;
    return false;
}
} // namespace detail

// The planet's own catastrophes: about one per 800 epochs after the early
// radiation, of the kinds the planet makes likely, from their own stream.
inline std::vector<Event> schedule(const biome::Planet& p,const Settings& s) {
    std::vector<Event> out;
    if (!s.autoEvents) {
        out=s.events;
        std::stable_sort(out.begin(),out.end(),[](const Event& a,const Event& b){ return a.epoch<b.epoch; });
        return out;
    }
    const auto& e=p.env;
    const int epochs=s.epochs, n=std::max(1,epochs/800);
    const I wDrought=200+std::clamp<I>(1000-e.ocean_permille,0,1000)+std::clamp<I>(900-e.rain_mm,0,900)/2;
    const I wGlacial=200+std::clamp<I>(p.tiltTenths>900 ? 1800-p.tiltTenths : p.tiltTenths,0,900)*2+p.eccentricityPermille*4+std::clamp<I>(25-e.temperature_C,0,60)*15;
    const I wEruption=200+std::clamp<I>(e.gravity_mg,0,5000)*3/10;
    evolution::Random rng(s.seed^0x43415441535452ull);
    const int from=epochs/4, span=epochs*7/8-from;
    for (int i=0;i<n;++i) {
        Event ev;
        const I pick=rng.below(wDrought+wGlacial+wEruption);
        ev.kind=pick<wDrought ? Kind::drought : pick<wDrought+wGlacial ? Kind::glaciation : Kind::eruption;
        ev.length=ev.kind==Kind::drought ? epochs/64 : ev.kind==Kind::eruption ? epochs/256 : epochs/24;
        ev.length=std::max(ev.length,4);
        const int lo=from+span*i/n, hi=from+span*(i+1)/n-ev.length;
        ev.epoch=lo+int(rng.below(std::max(hi-lo,1)));
        ev.strengthPermille=600+rng.below(401);
        out.push_back(ev);
    }
    return out;
}

// Run the planet's history over its atlas.
inline History run(const biome::Planet& p,const biome::Atlas& at,const Settings& settings={}) {
    using namespace detail;
    History h;
    h.settings=settings;
    h.settings.epochs=std::clamp(settings.epochs,64,16384);
    const int epochs=h.settings.epochs;
    const auto events=schedule(p,h.settings);
    h.settings.events=events;
    const int B=int(at.biomes.size());
    h.species.assign(std::size_t(B),{{-1,-1,-1,-1,-1}});
    h.arena.assign(std::size_t(B),0);
    if (!B) return h;

    // Arenas: biomes with producers. Their neighbours, by touching cells.
    std::vector<std::vector<int>> near(static_cast<std::size_t>(B));
    std::vector<I> baseNpp(static_cast<std::size_t>(B),0);
    for (const auto& b:at.biomes)
        h.arena[std::size_t(b.id)]=b.nppGm2>0 && b.kind!=biome::Kind::ice && b.kind!=biome::Kind::barren;
    {
        std::vector<int> owner(at.cells.size(),-1);
        for (const auto& b:at.biomes) for (int c:b.cells) owner[std::size_t(c)]=b.id;
        std::vector<std::vector<char>> touch(static_cast<std::size_t>(B),std::vector<char>(std::size_t(B),0));
        for (std::size_t i=0;i<at.cells.size();++i) for (std::size_t j=i+1;j<at.cells.size();++j) {
            const int a=owner[i], b=owner[j];
            if (a<0 || b<0 || a==b || touch[std::size_t(a)][std::size_t(b)]) continue;
            if (biome::detail::adjacent(at.cells[i],at.cells[j])) touch[std::size_t(a)][std::size_t(b)]=touch[std::size_t(b)][std::size_t(a)]=1;
        }
        for (int a=0;a<B;++a) for (int b=0;b<B;++b)
            if (touch[std::size_t(a)][std::size_t(b)] && h.arena[std::size_t(a)] && h.arena[std::size_t(b)]) near[std::size_t(a)].push_back(b);
    }
    const auto lives=[&](int b,Niche n){ return h.arena[std::size_t(b)] && biome::detail::lives(at.biomes[std::size_t(b)].kind,n); };

    // Prices and capacities of every biome niche at the present climate.
    const int G=B*5;
    std::vector<Table> tables(static_cast<std::size_t>(G));
    std::vector<I> room(static_cast<std::size_t>(G),0);
    std::vector<Environment> envs(static_cast<std::size_t>(B));
    auto price=[&](const Shift& d) {
        for (int b=0;b<B;++b) {
            if (!h.arena[std::size_t(b)]) continue;
            const auto& bm=at.biomes[std::size_t(b)];
            const auto c=climate(p,bm,d);
            envs[std::size_t(b)]=c.env;
            if (d.milliC==0 && d.rain==1000 && d.light==1000) baseNpp[std::size_t(b)]=std::max<I>(c.npp,1);
            const I share=std::clamp<I>(c.npp*1000/baseNpp[std::size_t(b)],0,1000);
            for (auto n:bodyplan::niches) {
                const int g=b*5+int(n);
                tables[std::size_t(g)]=table(n,c.env,lives(b,n));
                room[std::size_t(g)]=tables[std::size_t(g)].viable ? capacity*share/1000 : 0;
            }
        }
    };
    price({});

    evolution::Random rng(settings.seed);
    // The founder: soft, cold-blooded, limbless, in the most productive sea.
    int cradle=-1;
    Niche cradleNiche=Niche::swimmer;
    for (auto n:{Niche::swimmer,Niche::crawler}) {
        I best=0;
        for (const auto& b:at.biomes) {
            const I w=b.nppGm2*b.areaPpm;
            if (room[std::size_t(b.id*5+int(n))]>0 && w>best) { best=w; cradle=b.id; }
        }
        if (cradle>=0) { cradleNiche=n; break; }
    }
    if (cradle<0) return h;
    {
        const Option soft{Skeleton::endo,Thermo::ectotherm,Cover::skin,0,0,0};
        const Option* first=repair(tables[std::size_t(cradle*5+int(cradleNiche))].options,soft,Kept::none);
        if (!first) return h;
        Line l;
        l.id=0; l.biome=cradle; l.niche=cradleNiche; l.form=*first; l.cost=first->cost;
        l.abundance=l.peak=room[std::size_t(cradle*5+int(cradleNiche))];
        h.lines.push_back(l);
        h.records.push_back({0,"origin",0,cradle,cradleNiche,-1});
    }

    std::vector<int> living{0}, still;
    std::vector<std::vector<int>> members(static_cast<std::size_t>(G));
    std::vector<int> holder(static_cast<std::size_t>(G),-1);
    std::vector<char> settled(static_cast<std::size_t>(G),0);
    settled[std::size_t(cradle*5+int(cradleNiche))]=1;
    std::vector<Line> born;
    const int radiation=epochs/4;
    int recoveryFrom=0, recoveryLen=0;     // window after the last catastrophe
    std::vector<int> active, onset;        // episodes running now, starting now
    std::size_t nextEvent=0;
    int occupied=1;
    const int sampleEvery=std::max(epochs/64,1);
    auto die=[&](Line& l,int epoch,Cause cause) {
        l.died=epoch; l.cause=cause; l.abundance=0; ++h.extinctions;
        if (!active.empty()) {
            l.event=active.back();
            auto& ep=h.episodes[std::size_t(l.event)];
            ++ep.extinctions;
            if (l.heldEpochs>0) ++ep.lostHolders;
        }
        if (l.heldEpochs>0) h.records.push_back({epoch,"extinct",l.id,l.biome,l.niche,-1});
    };
    auto reprice=[&](int epoch) {
        for (int i:living) {
            auto& l=h.lines[std::size_t(i)];
            const int g=l.biome*5+int(l.niche);
            const I c=tables[std::size_t(g)].price[std::size_t(code(l.form))];
            if (c<0 || room[std::size_t(g)]==0) die(l,epoch,Cause::habitat);
            else l.cost=c;
        }
    };
    auto shift=[&]() {
        Shift d;
        for (int k:active) {
            const auto& ep=h.episodes[std::size_t(k)];
            d.milliC+=ep.temperatureMilliC;
            d.rain=d.rain*ep.rainPermille/1000;
            d.light=d.light*ep.lightPermille/1000;
        }
        return d;
    };

    for (int epoch=1;epoch<=epochs;++epoch) {
        // Catastrophes begin and end.
        bool changed=false;
        for (std::size_t k=0;k<active.size();) {
            const auto& ev=h.episodes[std::size_t(active[k])].event;
            if (epoch>=ev.epoch+ev.length) {
                active.erase(active.begin()+std::ptrdiff_t(k));
                changed=true;
                recoveryFrom=epoch;
                recoveryLen=std::max(ev.length,epochs/32);
            } else ++k;
        }
        while (nextEvent<events.size() && events[nextEvent].epoch<=epoch) {
            const auto& ev=events[nextEvent++];
            if (ev.epoch<epoch-1 || ev.length<=0) continue;
            Episode ep;
            ep.event=ev;
            const auto d=effect(ev);
            ep.temperatureMilliC=d.milliC; ep.rainPermille=d.rain; ep.lightPermille=d.light;
            ep.occupiedBefore=ep.occupiedLow=occupied;
            h.episodes.push_back(ep);
            active.push_back(int(h.episodes.size())-1);
            changed=true;
            onset.push_back(int(h.episodes.size())-1);
        }
        if (changed) {
            price(shift());
            reprice(epoch);
        }
        // The onset: every line draws its survival. The odds fall with the
        // event's strength and with how much worse the line's body suits the
        // new climate than the best body of its niche.
        for (int k:onset) {
            const auto& ev=h.episodes[std::size_t(k)].event;
            const I severity=std::clamp<I>(ev.strengthPermille*(ev.kind==Kind::eruption ? 700 : ev.kind==Kind::glaciation ? 500 : 400)/1000,0,1000);
            std::vector<I> best(static_cast<std::size_t>(G),-1);
            for (int i:living) {
                const auto& l=h.lines[std::size_t(i)];
                if (!l.alive()) continue;
                auto& b=best[std::size_t(l.biome*5+int(l.niche))];
                if (b<0 || l.cost<b) b=l.cost;
            }
            for (int i:living) {
                auto& l=h.lines[std::size_t(i)];
                if (!l.alive()) continue;
                if (ev.kind==Kind::drought && biome::marine(at.biomes[std::size_t(l.biome)].kind)) continue;
                const I excess=l.cost-best[std::size_t(l.biome*5+int(l.niche))];
                const I risk=std::min<I>(severity/2+excess*strength*severity/1024,950);
                if (rng.below(1000)<risk) die(l,epoch,Cause::lottery);
            }
        }
        onset.clear();
        if (changed) {
            still.clear();
            for (int i:living) if (h.lines[std::size_t(i)].alive()) still.push_back(i);
            living.swap(still);
        }
        const bool recovering=recoveryLen>0 && epoch<recoveryFrom+recoveryLen;

        // Mutation and dispersal.
        born.clear();
        for (int i:living) {
            const Line& parent=h.lines[std::size_t(i)];
            if (rng.below((recovering ? 1 : 2)*capacity)>=parent.abundance) continue;
            ++h.mutants;
            int target=parent.biome;
            Niche niche=parent.niche;
            Option m=parent.form;
            Kept kept=Kept::none;
            const I route=rng.below(8);
            if (route==0) {
                // A neighbouring niche, here or in an adjacent biome.
                const auto& next=evolution::neighbours[std::size_t(parent.niche)];
                niche=next[std::size_t(rng.below(I(next.size())))];
                if (!lives(target,niche)) {
                    std::vector<int> ok;
                    for (int b:near[std::size_t(target)]) if (lives(b,niche)) ok.push_back(b);
                    if (ok.empty()) { ++h.lethal; continue; }
                    target=ok[std::size_t(rng.below(I(ok.size())))];
                }
            } else if (route==1) {
                // The same body moves into an adjacent biome.
                std::vector<int> ok;
                for (int b:near[std::size_t(target)]) if (lives(b,niche)) ok.push_back(b);
                if (ok.empty()) { ++h.lethal; continue; }
                target=ok[std::size_t(rng.below(I(ok.size())))];
                ++h.dispersals;
            } else {
                I skeletonWeight=epoch<radiation ? 2*I(radiation-epoch)*64/radiation : 0;
                if (recovering) skeletonWeight=std::max<I>(skeletonWeight,I(recoveryFrom+recoveryLen-epoch)*64/recoveryLen);
                const I pick=rng.below(9*64+16+skeletonWeight);
                if (pick<3*64) { m.cover=Cover(rng.below(7)); kept=Kept::cover; }
                else if (pick<6*64) { m.legPairs+=rng.below(2) ? 1 : -1; kept=Kept::legs; }
                else if (pick<8*64) { m.wingPairs=m.wingPairs ? 0 : (m.skeleton==Skeleton::endo ? 1 : 2); kept=Kept::wings; }
                else if (pick<9*64) { m.thermo=m.thermo==Thermo::endotherm ? Thermo::ectotherm : Thermo::endotherm; kept=Kept::thermo; }
                else if (pick<9*64+16) {
                    // A walker takes to digging or to paddling, or a digger or paddler walks again.
                    m.form=m.form!=bodyplan::Form::legged ? bodyplan::Form::legged
                          : rng.below(2) ? bodyplan::Form::burrowing : bodyplan::Form::flippered;
                    kept=Kept::form;
                }
                else {
                    const bool soft=parent.niche==Niche::swimmer && m.skeleton==Skeleton::endo && m.cover==Cover::skin;
                    m.skeleton=soft ? Skeleton::hydro : m.skeleton==Skeleton::endo ? Skeleton::exo : Skeleton::endo;
                    if (m.skeleton==Skeleton::exo) { m.thermo=Thermo::ectotherm; m.cover=Cover::chitin; }
                    else if (m.skeleton==Skeleton::hydro) m.thermo=Thermo::ectotherm;
                    else m.cover=Cover::skin;
                    kept=Kept::skeleton;
                }
            }
            const int g=target*5+int(niche);
            const I founding=room[std::size_t(g)]/64;
            if (founding<=extinction) { ++h.lethal; continue; }
            const Option* body=repair(tables[std::size_t(g)].options,m,kept);
            if (!body || (target==parent.biome && niche==parent.niche && same(*body,parent.form))) { ++h.lethal; continue; }
            Line child;
            child.parent=parent.id; child.biome=target; child.niche=niche;
            child.form=*body; child.cost=body->cost; child.born=epoch; child.abundance=founding;
            born.push_back(child);
        }
        for (auto& g:members) g.clear();
        for (int i:living) {
            const auto& l=h.lines[std::size_t(i)];
            members[std::size_t(l.biome*5+int(l.niche))].push_back(i);
        }
        for (auto& c:born) {
            const int g=c.biome*5+int(c.niche);
            Line* twin=nullptr;
            for (int i:members[std::size_t(g)]) {
                auto& l=h.lines[std::size_t(i)];
                if (same(l.form,c.form)) { twin=&l; break; }
            }
            if (twin) { twin->abundance+=c.abundance; continue; }
            c.id=int(h.lines.size());
            c.peak=c.abundance;
            if (!settled[std::size_t(g)]) {
                settled[std::size_t(g)]=1;
                ++h.colonisations;
                h.records.push_back({epoch,"colonise",c.id,c.biome,c.niche,-1});
            }
            h.lines.push_back(c);
            living.push_back(c.id);
            members[std::size_t(g)].push_back(c.id);
        }
        // Selection inside each biome niche, then it fills its present capacity.
        occupied=0;
        int held=0;
        for (int g=0;g<G;++g) {
            auto& list=members[std::size_t(g)];
            if (list.empty()) { holder[std::size_t(g)]=-1; continue; }
            I best=h.lines[std::size_t(list[0])].cost, sum=0;
            for (int i:list) best=std::min(best,h.lines[std::size_t(i)].cost);
            for (int i:list) {
                auto& l=h.lines[std::size_t(i)];
                const I w=std::max<I>(1024-(l.cost-best)*strength,0);
                l.abundance=l.abundance*w/1024;
                sum+=l.abundance;
            }
            int top=-1;
            for (int i:list) {
                auto& l=h.lines[std::size_t(i)];
                l.abundance=sum>0 ? l.abundance*room[std::size_t(g)]/sum : 0;
                l.peak=std::max(l.peak,l.abundance);
                if (l.abundance<extinction) { die(l,epoch,Cause::outcompeted); continue; }
                if (top<0 || l.abundance>h.lines[std::size_t(top)].abundance) top=i;
            }
            if (top<0) { holder[std::size_t(g)]=-1; continue; }
            ++occupied;
            auto& t=h.lines[std::size_t(top)];
            if (t.abundance*capacity>=heldShare*std::max<I>(room[std::size_t(g)],1) && holder[std::size_t(g)]!=top) {
                const int was=holder[std::size_t(g)];
                if (was>=0 && !descends(h.lines,top,was) && !descends(h.lines,was,top)) {
                    ++h.takeovers;
                    h.records.push_back({epoch,"takeover",top,t.biome,t.niche,was});
                }
                holder[std::size_t(g)]=top;
                if (t.heldFrom<0) t.heldFrom=epoch;
            }
            if (holder[std::size_t(g)]>=0 && h.lines[std::size_t(holder[std::size_t(g)])].alive()) {
                ++h.lines[std::size_t(holder[std::size_t(g)])].heldEpochs;
                ++held;
            } else holder[std::size_t(g)]=-1;
        }
        still.clear();
        for (int i:living) if (h.lines[std::size_t(i)].alive()) still.push_back(i);
        living.swap(still);
        for (int k:active) {
            auto& ep=h.episodes[std::size_t(k)];
            ep.occupiedLow=std::min(ep.occupiedLow,occupied);
        }
        for (auto& ep:h.episodes)
            if (ep.recoveredAt<0 && epoch>=ep.event.epoch+ep.event.length && occupied>=ep.occupiedBefore) ep.recoveredAt=epoch;
        if (epoch%sampleEvery==0 || epoch==epochs)
            h.timeline.push_back({epoch,int(living.size()),occupied,held});
    }
    for (int b=0;b<B;++b) for (auto n:bodyplan::niches) {
        int top=-1;
        for (int i:members[std::size_t(b*5+int(n))]) {
            const auto& l=h.lines[std::size_t(i)];
            if (l.alive() && (top<0 || l.abundance>h.lines[std::size_t(top)].abundance)) top=i;
        }
        h.species[std::size_t(b)][std::size_t(n)]=top;
    }
    return h;
}

inline std::vector<int> ancestry(const History& h,int id) {
    std::vector<int> chain;
    for (int k=id;k>=0;k=h.lines[std::size_t(k)].parent) chain.push_back(k);
    std::reverse(chain.begin(),chain.end());
    return chain;
}

// The climate a biome's species grew at (the planet's, without the events).
inline Environment environment(const biome::Planet& p,const biome::Biome& b) {
    return biome::detail::local(p,b.meanMilliC,b.rainYearMm,b.fluxMean,(b.warmMilliC-b.coldMilliC)/2);
}

// The plan the dominant line of a biome niche grows there, or nullptr-like
// (viable false) when the niche is empty.
inline bool plan(const History& h,const biome::Biome& b,Niche n,const Environment& e,bodyplan::Plan& out,int& line) {
    if (std::size_t(b.id)>=h.species.size()) return false;
    line=h.species[std::size_t(b.id)][std::size_t(n)];
    if (line<0) return false;
    out=bodyplan::develop(n,e,h.lines[std::size_t(line)].form);
    return true;
}

// The atlas again, with every biome's animals grown on its evolved lines.
// A biome niche no line reached stays empty; ice and barren biomes, where
// nothing evolves, take the niche's line from the nearest arena biome.
inline biome::Atlas atlas(const biome::Planet& p,const History& h) {
    return biome::atlas(p,[&](const biome::Biome& b,Niche n,const Environment& e,biome::Animal& a) {
        int line=-1;
        if (std::size_t(b.id)<h.arena.size() && h.arena[std::size_t(b.id)]) {
            if (!plan(h,b,n,e,a.plan,line)) { a.plan=bodyplan::design(n,e); a.plan.viable=false; a.plan.options.clear(); }
            a.line=line;
            return true;
        }
        // Visitors: the line of this niche in the biome nearest in latitude.
        int best=-1;
        I bestD=0;
        for (std::size_t k=0;k<h.species.size();++k) {
            const int id=h.species[k][std::size_t(n)];
            if (id<0) continue;
            const I d=std::abs(I(k)-I(b.id));
            if (best<0 || d<bestD) { best=id; bestD=d; }
        }
        if (best<0) { a.plan=bodyplan::design(n,e); a.plan.viable=false; a.plan.options.clear(); return true; }
        a.plan=bodyplan::develop(n,e,h.lines[std::size_t(best)].form);
        a.line=best;
        return true;
    });
}

// ---- JSON -------------------------------------------------------------------
inline std::string num(I v) { return std::to_string(v); }

// The tree of life: every line that is alive or ever held a niche, with all
// its ancestors.
inline std::vector<char> tree(const History& h) {
    std::vector<char> keep(h.lines.size(),0);
    for (const auto& l:h.lines)
        if (l.alive() || l.heldEpochs>0)
            for (int k=l.id;k>=0 && !keep[std::size_t(k)];k=h.lines[std::size_t(k)].parent) keep[std::size_t(k)]=1;
    return keep;
}

inline std::string json(const History& h,const biome::Atlas& at,const biome::Planet& p,bool full=false) {
    int alive=0;
    for (const auto& l:h.lines) alive+=l.alive();
    std::string o="{\"seed\":"+std::to_string(h.settings.seed)+",\"epochs\":"+num(h.settings.epochs)+
        ",\"lines\":"+num(I(h.lines.size()))+",\"alive\":"+num(alive)+",\"mutants\":"+num(h.mutants)+
        ",\"lethal\":"+num(h.lethal)+",\"dispersals\":"+num(h.dispersals)+",\"colonisations\":"+num(h.colonisations)+
        ",\"extinctions\":"+num(h.extinctions)+",\"takeovers\":"+num(h.takeovers);
    o+=",\"events\":[";
    for (std::size_t k=0;k<h.episodes.size();++k) {
        const auto& ep=h.episodes[k];
        o+=std::string(k ? "," : "")+"{\"type\":\""+name(ep.event.kind)+"\",\"epoch\":"+num(ep.event.epoch)+
           ",\"length\":"+num(ep.event.length)+",\"strengthPermille\":"+num(ep.event.strengthPermille)+
           ",\"temperatureTenthsC\":"+num(ep.temperatureMilliC/100)+",\"rainPermille\":"+num(ep.rainPermille)+
           ",\"lightPermille\":"+num(ep.lightPermille)+",\"extinctions\":"+num(ep.extinctions)+
           ",\"lostHolders\":"+num(ep.lostHolders)+",\"occupiedBefore\":"+num(ep.occupiedBefore)+
           ",\"occupiedLow\":"+num(ep.occupiedLow)+",\"recoveredAt\":"+num(ep.recoveredAt)+"}";
    }
    o+="],\"biomes\":[";
    bool first=true;
    for (const auto& b:at.biomes) {
        if (!h.arena[std::size_t(b.id)]) continue;
        const auto e=environment(p,b);
        o+=std::string(first ? "" : ",")+"{\"id\":"+num(b.id)+",\"kind\":\""+biome::name(b.kind)+"\",\"zone\":\""+b.zone+
           "\",\"marine\":"+(biome::marine(b.kind) ? "true" : "false")+",\"species\":[";
        first=false;
        bool any=false;
        for (auto n:bodyplan::niches) {
            const int id=h.species[std::size_t(b.id)][std::size_t(n)];
            if (id<0) continue;
            const auto& l=h.lines[std::size_t(id)];
            const auto plan=bodyplan::develop(n,e,l.form);
            o+=std::string(any ? "," : "")+"{\"niche\":\""+bodyplan::name(n)+"\",\"line\":"+num(id)+
               ",\"topology\":\""+evolution::topology(l.form)+"\",\"description\":\""+bodyplan::describe(plan)+
               "\",\"massMg\":"+num(plan.massMg)+",\"since\":"+num(l.heldFrom)+",\"abundance\":"+num(l.abundance);
            if (full) o+=",\"plan\":"+bodyplan::json(plan)+",\"vector\":"+bodyplan::vector(plan);
            o+="}";
            any=true;
        }
        o+="]}";
    }
    o+="],\"records\":[";
    for (std::size_t k=0;k<h.records.size();++k) {
        const auto& r=h.records[k];
        o+=std::string(k ? "," : "")+"{\"epoch\":"+num(r.epoch)+",\"type\":\""+r.type+"\",\"line\":"+num(r.line)+
           ",\"biome\":"+num(r.biome)+",\"niche\":\""+bodyplan::name(r.niche)+"\"";
        if (r.other>=0) o+=",\"from\":"+num(r.other);
        o+="}";
    }
    o+="],\"timeline\":[";
    for (std::size_t k=0;k<h.timeline.size();++k) {
        const auto& s=h.timeline[k];
        o+=std::string(k ? "," : "")+"{\"epoch\":"+num(s.epoch)+",\"alive\":"+num(s.alive)+
           ",\"occupied\":"+num(s.occupied)+",\"held\":"+num(s.held)+"}";
    }
    o+="],\"tree\":[";
    const auto keep=tree(h);
    first=true;
    for (const auto& l:h.lines) {
        if (!keep[std::size_t(l.id)]) continue;
        o+=std::string(first ? "" : ",")+"{\"id\":"+num(l.id)+",\"parent\":"+num(l.parent)+",\"biome\":"+num(l.biome)+
           ",\"niche\":\""+bodyplan::name(l.niche)+"\",\"topology\":\""+evolution::topology(l.form)+
           "\",\"born\":"+num(l.born)+",\"died\":"+num(l.died)+",\"cause\":\""+name(l.cause)+"\"";
        if (l.event>=0) o+=",\"event\":"+num(l.event);
        o+=",\"peak\":"+num(l.peak)+",\"heldEpochs\":"+num(l.heldEpochs)+"}";
        first=false;
    }
    return o+"]}";
}
} // namespace aiverse::genesis::history
