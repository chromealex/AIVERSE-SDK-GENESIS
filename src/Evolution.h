#pragma once
// GENESIS macroevolution: body plans arise by mutation and selection.
//
// Life starts as one soft-bodied, cold-blooded founder in the sea (on a
// planet without an ocean, on the ground). Every epoch each line (a species)
// throws mutants in proportion to its abundance; a mutant changes one heritable
// trait of the topology (cover, a leg pair, wings, warm blood, rarely the
// skeleton) or moves into a neighbouring niche (sea to ground, ground to air
// or to the large grazer and hunter bodies). Developmental constraints are the
// niche rules of BodyPlan.h (`allowed`): a mutant that breaks them is repaired
// to the nearest body that works there, or dies. Inside each niche the lines
// compete for one shared carrying capacity, and a line's growth falls with
// how much more its body costs on this planet than the best rival's
// (`bodyplan::cost`, the same prices that `design` minimises). Lines whose
// share drops below 1/1024 go extinct.
//
// So a niche is held by the descendants of whoever reached it first, until a
// cheaper body evolves from them or invades from another niche. The skeleton
// can only switch during the early radiation (the first quarter of the run):
// after it, the body plans are entrenched, and a planet whose skeleton clade
// died out early keeps the other one. On Earth's numbers the lines settle on
// the same bodies as the cheapest-plan reference (deer, wolf, bird, insect,
// fish), each with its own ancestry.
//
// Everything is integer arithmetic with a seeded SplitMix64 stream, so a run
// is identical in both numeric modes. A run of 1024 epochs takes well under a
// millisecond: costs are tabulated once per niche.
#include "BodyPlan.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::evolution {
using bodyplan::I;
using bodyplan::Niche;
using bodyplan::Option;
using bodyplan::Skeleton;
using bodyplan::Thermo;
using bodyplan::Cover;

// A designer's hand in the history (Studio): applied at the start of `epoch`,
// before that epoch's mutations.
//   pin    the niche's dominant line can no longer be outcompeted or die out
//   mutate the niche's dominant line throws a mutant with one designer-chosen
//          change, repaired like any mutant to the nearest body the niche allows
//   move   the niche's dominant line sends half its population to niche `to`
enum class Act { pin, mutate, move };
enum class Change { legsUp, legsDown, wings, thermo, skeleton, cover };
struct Intervention {
    int epoch=1;
    Act act=Act::pin;
    Niche niche=Niche::grazer, to=Niche::grazer;
    Change change=Change::legsUp;   // mutate
    Cover cover=Cover::fur;         // mutate with change cover
};

struct Settings {
    std::uint64_t seed=0;
    int epochs=1024;          // 16..16384
    int frames=0;             // timeline samples, 0..256
    int stopAt=-1;            // rewind: the state after this epoch (0..epochs); -1 the end
    std::vector<Intervention> interventions;
};

inline constexpr I capacity=1<<16;        // shared abundance of one niche
inline constexpr I extinction=capacity/1024;
inline constexpr I founding=capacity/64;  // abundance a new line starts with
inline constexpr I strength=12;           // growth lost per cost unit, of 1024

struct Line {
    int id=-1, parent=-1;
    Niche niche=Niche::swimmer;
    Option form;              // topology and its price on this planet
    int born=0, died=-1;      // epochs; died -1 while alive
    I abundance=0, peak=0;    // of `capacity`
    bool alive() const { return died<0; }
};

// One sample of the timeline: who held each niche at that epoch.
struct Frame {
    int epoch=0, alive=0, lines=0;
    std::array<int,5> species{{-1,-1,-1,-1,-1}};
    std::array<I,5> abundance{};
};
// What an intervention did: applied, or why not (no species, lethal body, past the end).
struct Event {
    Intervention what;
    int line=-1, made=-1;     // the line acted on, the line it made
    int rival=-1;             // dominant line of the target niche when the new line arrived
    I rivalCost=0;
    const char* result="applied";
};

struct History {
    Settings settings;
    std::vector<Line> lines;           // every line that ever lived, by id
    std::array<int,5> species{{-1,-1,-1,-1,-1}};   // dominant line of each niche, -1 empty
    int mutants=0, lethal=0, colonisations=0, extinctions=0;
    int epoch=0;                       // the last epoch simulated (stopAt or epochs)
    std::vector<Frame> timeline;
    std::vector<Event> events;
    std::vector<int> pinned;           // line ids
    bool isPinned(int id) const { return std::find(pinned.begin(),pinned.end(),id)!=pinned.end(); }
};

// SplitMix64: a counter-based integer stream.
struct Random {
    std::uint64_t state;
    explicit Random(std::uint64_t seed) : state(seed^0x45564f4c56452121ull) {}
    std::uint64_t next() {
        std::uint64_t z=(state+=0x9e3779b97f4a7c15ull);
        z=(z^(z>>30))*0xbf58476d1ce4e5b9ull;
        z=(z^(z>>27))*0x94d049bb133111ebull;
        return z^(z>>31);
    }
    I below(I n) { return I(next()%std::uint64_t(n)); }
};

// Where a line can move: out of the sea only onto the ground, and from the
// ground into the air or into the large grazer and hunter bodies.
inline const std::array<std::vector<Niche>,5> neighbours{{
    {Niche::crawler,Niche::predator},                              // grazer
    {Niche::crawler,Niche::grazer,Niche::flyer},                   // predator
    {Niche::crawler,Niche::predator},                              // flyer
    {Niche::swimmer,Niche::grazer,Niche::predator,Niche::flyer},   // crawler
    {Niche::crawler}}};                                            // swimmer

namespace detail {
inline bool same(const Option& a,const Option& b) {
    return a.skeleton==b.skeleton && a.thermo==b.thermo && a.cover==b.cover &&
           a.legPairs==b.legPairs && a.wingPairs==b.wingPairs && a.form==b.form;
}
inline int distance(const Option& a,const Option& b) {
    return 2*(a.thermo!=b.thermo)+(a.cover!=b.cover)+std::abs(a.legPairs-b.legPairs)+
           std::abs(a.wingPairs-b.wingPairs)+8*(a.skeleton!=b.skeleton)+4*(a.form!=b.form);
}
enum class Kept { none, cover, legs, wings, thermo, skeleton, form };
// The nearest allowed body of the niche that keeps the skeleton and the
// trait that just mutated; ties go to the cheaper body (table order).
inline const Option* repair(const std::vector<Option>& table,const Option& m,Kept kept) {
    const Option* best=nullptr;
    int bestD=1<<30;
    for (const auto& o:table) {
        if (o.skeleton!=m.skeleton) continue;
        if (kept==Kept::cover && o.cover!=m.cover) continue;
        if (kept==Kept::legs && o.legPairs!=m.legPairs) continue;
        if (kept==Kept::wings && o.wingPairs!=m.wingPairs) continue;
        if (kept==Kept::thermo && o.thermo!=m.thermo) continue;
        if (kept==Kept::form && o.form!=m.form) continue;
        const int d=distance(o,m);
        if (d<bestD) { bestD=d; best=&o; }
    }
    return best;
}
} // namespace detail

// What every body costs: the planet's own prices, or prices a study has changed (Ensemble.h).
struct Prices {
    std::array<std::vector<Option>,5> table;   // by niche, cheapest first
    std::array<bool,5> viable{};
};
inline Prices prices(const bodyplan::Environment& e) {
    Prices p;
    for (auto n:bodyplan::niches) {
        const auto c=bodyplan::setting(n,e);
        p.viable[std::size_t(n)]=c.viable;
        p.table[std::size_t(n)]=bodyplan::options(c);
    }
    return p;
}

// Run the radiation at these prices.
inline History run(const Prices& prices,const Settings& settings={}) {
    using namespace detail;
    History h;
    h.settings=settings;
    h.settings.epochs=std::clamp(settings.epochs,16,16384);
    h.settings.frames=std::clamp(settings.frames,0,256);
    const int epochs=h.settings.epochs, radiation=epochs/4;
    const int stop=settings.stopAt<0 ? epochs : std::min(settings.stopAt,epochs);
    h.settings.stopAt=settings.stopAt<0 ? -1 : stop;
    // Interventions in epoch order (stable: same epoch keeps request order).
    std::vector<Intervention> acts=settings.interventions;
    std::stable_sort(acts.begin(),acts.end(),[](const Intervention& a,const Intervention& b){ return a.epoch<b.epoch; });
    std::size_t nextAct=0;
    const auto& table=prices.table;
    const auto& viable=prices.viable;
    Random rng(settings.seed);

    // The founder: small, soft, cold-blooded, limbless; in the sea if there is one.
    const Niche cradle=viable[std::size_t(Niche::swimmer)] ? Niche::swimmer : Niche::crawler;
    Option soft{Skeleton::endo,Thermo::ectotherm,Cover::skin,0,0,0};
    const Option* first=repair(table[std::size_t(cradle)],soft,Kept::none);
    if (!first) return h;
    h.lines.push_back({0,-1,cradle,*first,0,-1,capacity,capacity});

    std::vector<Line> born;
    std::vector<int> living{0}, still;   // ids of the living lines, ascending
    // The dominant living line of a niche (pinned first), -1 empty.
    auto dominant=[&](Niche n) {
        int top=-1;
        for (int i:living) {
            const auto& l=h.lines[std::size_t(i)];
            if (l.niche!=n || !l.alive()) continue;
            if (top<0) { top=i; continue; }
            const auto& t=h.lines[std::size_t(top)];
            const bool pl=h.isPinned(i), pt=h.isPinned(top);
            if (pl!=pt ? pl : l.abundance>t.abundance) top=i;
        }
        return top;
    };
    auto sample=[&](int epoch) {
        Frame f;
        f.epoch=epoch;
        f.lines=int(h.lines.size());
        f.alive=int(living.size());
        for (auto n:bodyplan::niches) {
            const int id=dominant(n);
            f.species[std::size_t(n)]=id;
            if (id>=0) f.abundance[std::size_t(n)]=h.lines[std::size_t(id)].abundance;
        }
        h.timeline.push_back(f);
    };
    const int frames=h.settings.frames;
    int nextFrame=1;   // frame k samples epoch k*epochs/frames
    if (frames) sample(0);
    // A new line in a niche, or a twin of a living one; the id it ends up in.
    auto settle=[&](Line c) {
        for (int i:living) {
            auto& l=h.lines[std::size_t(i)];
            if (l.niche==c.niche && same(l.form,c.form)) { l.abundance+=c.abundance; return i; }
        }
        bool empty=true;
        for (int i:living) if (h.lines[std::size_t(i)].niche==c.niche) empty=false;
        h.colonisations+=empty;
        c.id=int(h.lines.size());
        c.peak=c.abundance;
        h.lines.push_back(c);
        living.push_back(c.id);
        return c.id;
    };
    for (int epoch=1;epoch<=stop;++epoch) {
        // The designer's interventions due now.
        for (;nextAct<acts.size() && acts[nextAct].epoch<=epoch;++nextAct) {
            const auto& a=acts[nextAct];
            Event ev{a};
            if (a.epoch<epoch) { ev.result="past"; h.events.push_back(ev); continue; }
            const Niche at=a.act==Act::move ? a.to : a.niche;
            ev.line=dominant(a.niche);
            if (ev.line<0) { ev.result="no-species"; h.events.push_back(ev); continue; }
            if (a.act==Act::pin) {
                if (!h.isPinned(ev.line)) h.pinned.push_back(ev.line);
                h.events.push_back(ev);
                continue;
            }
            if (!viable[std::size_t(at)]) { ev.result="lethal"; h.events.push_back(ev); continue; }
            Option wanted=h.lines[std::size_t(ev.line)].form;
            Kept kept=Kept::none;
            if (a.act==Act::mutate) switch (a.change) {
                case Change::legsUp: ++wanted.legPairs; kept=Kept::legs; break;
                case Change::legsDown: wanted.legPairs=std::max(wanted.legPairs-1,0); kept=Kept::legs; break;
                case Change::wings: wanted.wingPairs=wanted.wingPairs ? 0 : (wanted.skeleton==Skeleton::exo ? 2 : 1); kept=Kept::wings; break;
                case Change::thermo:
                    wanted.thermo=wanted.thermo==Thermo::endotherm ? Thermo::ectotherm : Thermo::endotherm;
                    kept=Kept::thermo;
                    break;
                case Change::skeleton:
                    wanted.skeleton=wanted.skeleton==Skeleton::endo ? Skeleton::exo : Skeleton::endo;
                    if (wanted.skeleton==Skeleton::exo) { wanted.thermo=Thermo::ectotherm; wanted.cover=Cover::chitin; }
                    else wanted.cover=Cover::skin;
                    kept=Kept::skeleton;
                    break;
                case Change::cover: wanted.cover=a.cover; kept=Kept::cover; break;
            }
            const Option* body=repair(table[std::size_t(at)],wanted,kept);
            if (!body || (a.act==Act::mutate && same(*body,h.lines[std::size_t(ev.line)].form))) {
                ev.result="lethal"; h.events.push_back(ev); continue;
            }
            Line child;
            child.parent=ev.line;
            child.niche=at;
            child.form=*body;
            child.born=epoch;
            ev.rival=dominant(at);
            if (ev.rival>=0) ev.rivalCost=h.lines[std::size_t(ev.rival)].form.cost;
            if (a.act==Act::move) {
                auto& source=h.lines[std::size_t(ev.line)];
                child.abundance=std::max<I>(source.abundance/2,founding);
                source.abundance-=source.abundance/2;
            } else child.abundance=4*founding;
            ev.made=settle(child);
            h.events.push_back(ev);
        }
        // Mutation: a line at full capacity throws one mutant every two epochs.
        born.clear();
        for (int i:living) {
            const Line& parent=h.lines[std::size_t(i)];
            if (rng.below(2*capacity)>=parent.abundance) continue;
            ++h.mutants;
            Niche target=parent.niche;
            Option m=parent.form;
            Kept kept=Kept::none;
            if (rng.below(8)==0) {
                // Into a neighbouring niche, with the body repaired to work there.
                const auto& next=neighbours[std::size_t(parent.niche)];
                target=next[std::size_t(rng.below(I(next.size())))];
            } else {
                // One heritable trait. The skeleton is open only in the early radiation.
                const I skeletonWeight=epoch<radiation ? 2*I(radiation-epoch)*64/radiation : 0;
                I pick=rng.below(9*64+16+skeletonWeight);
                if (pick<3*64) {
                    m.cover=Cover(rng.below(7));
                    kept=Kept::cover;
                } else if (pick<6*64) {
                    m.legPairs+=rng.below(2) ? 1 : -1;
                    kept=Kept::legs;
                } else if (pick<8*64) {
                    m.wingPairs=m.wingPairs ? 0 : (m.skeleton==Skeleton::endo ? 1 : 2);
                    kept=Kept::wings;
                } else if (pick<9*64) {
                    m.thermo=m.thermo==Thermo::endotherm ? Thermo::ectotherm : Thermo::endotherm;
                    kept=Kept::thermo;
                } else if (pick<9*64+16) {
                    // A walker takes to digging or to paddling, or a digger or paddler walks again.
                    m.form=m.form!=bodyplan::Form::legged ? bodyplan::Form::legged
                          : rng.below(2) ? bodyplan::Form::burrowing : bodyplan::Form::flippered;
                    kept=Kept::form;
                } else {
                    // A soft-skinned sea line may lose its bones for a water-held body instead.
                    const bool soft=parent.niche==Niche::swimmer && m.skeleton==Skeleton::endo && m.cover==Cover::skin;
                    m.skeleton=soft ? Skeleton::hydro : m.skeleton==Skeleton::endo ? Skeleton::exo : Skeleton::endo;
                    if (m.skeleton==Skeleton::exo) { m.thermo=Thermo::ectotherm; m.cover=Cover::chitin; }
                    else if (m.skeleton==Skeleton::hydro) m.thermo=Thermo::ectotherm;
                    else m.cover=Cover::skin;
                    kept=Kept::skeleton;
                }
            }
            if (!viable[std::size_t(target)]) { ++h.lethal; continue; }
            const Option* body=repair(table[std::size_t(target)],m,kept);
            if (!body || (target==parent.niche && same(*body,parent.form))) { ++h.lethal; continue; }
            Line child;
            child.parent=parent.id;
            child.niche=target;
            child.form=*body;
            child.born=epoch;
            child.abundance=founding;
            born.push_back(child);
        }
        // A mutant that recreates a living species joins it.
        for (auto& c:born) settle(c);
        // Selection inside each niche, then the niche fills its capacity again.
        for (auto n:bodyplan::niches) {
            I best=0, sum=0;
            bool any=false;
            int pin=-1;
            for (int i:living) {
                const auto& l=h.lines[std::size_t(i)];
                if (l.niche==n && (!any || l.form.cost<best)) { best=l.form.cost; any=true; }
                if (l.niche==n && pin<0 && h.isPinned(i)) pin=i;
            }
            if (!any) continue;
            // A pinned species sets the bar: nothing in its niche grows faster than it.
            if (pin>=0) best=h.lines[std::size_t(pin)].form.cost;
            for (int i:living) {
                auto& l=h.lines[std::size_t(i)];
                if (l.niche!=n) continue;
                const I w=std::clamp<I>(1024-(l.form.cost-best)*strength,0,1024);
                l.abundance=l.abundance*w/1024;
                sum+=l.abundance;
            }
            for (int i:living) {
                auto& l=h.lines[std::size_t(i)];
                if (l.niche!=n) continue;
                l.abundance=sum>0 ? l.abundance*capacity/sum : 0;
                l.peak=std::max(l.peak,l.abundance);
                if (h.isPinned(i) && l.abundance<extinction) l.abundance=extinction;
                if (l.abundance<extinction) { l.abundance=0; l.died=epoch; ++h.extinctions; }
            }
        }
        still.clear();
        for (int i:living) if (h.lines[std::size_t(i)].alive()) still.push_back(i);
        living.swap(still);
        h.epoch=epoch;
        for (;frames && nextFrame<=frames && (long long)nextFrame*epochs/frames<=epoch;++nextFrame)
            if ((long long)nextFrame*epochs/frames==epoch && h.timeline.back().epoch!=epoch) sample(epoch);
    }
    // Interventions after the rewind point did not happen (yet).
    for (;nextAct<acts.size();++nextAct) {
        Event ev{acts[nextAct]};
        ev.result=acts[nextAct].epoch>epochs ? "past-end" : "later";
        h.events.push_back(ev);
    }
    for (auto n:bodyplan::niches) h.species[std::size_t(n)]=dominant(n);
    return h;
}

// Run the radiation on a planet.
inline History run(const bodyplan::Environment& e,const Settings& settings={}) { return run(prices(e),settings); }

// Ancestors of a line, oldest first, ending with the line itself.
inline std::vector<int> ancestry(const History& h,int id) {
    std::vector<int> chain;
    for (int k=id;k>=0;k=h.lines[std::size_t(k)].parent) chain.push_back(k);
    std::reverse(chain.begin(),chain.end());
    return chain;
}

// The plan each niche's dominant line grows on this planet. An empty niche
// (never reached, or no line survived) is reported as not viable, with the
// cheapest-plan reference body.
inline std::vector<bodyplan::Plan> fauna(const bodyplan::Environment& e,const History& h) {
    std::vector<bodyplan::Plan> out;
    for (auto n:bodyplan::niches) {
        auto reference=bodyplan::design(n,e);
        const int id=h.species[std::size_t(n)];
        if (id<0) {
            reference.viable=false;
            out.push_back(std::move(reference));
            continue;
        }
        auto p=bodyplan::develop(n,e,h.lines[std::size_t(id)].form);
        p.options=std::move(reference.options);
        out.push_back(std::move(p));
    }
    return out;
}
inline std::vector<bodyplan::Plan> fauna(const bodyplan::Environment& e,const Settings& s={}) {
    return fauna(e,run(e,s));
}

// ---- JSON -------------------------------------------------------------------
inline std::string topology(const Option& o) {
    return std::string(bodyplan::name(o.skeleton))+"/"+bodyplan::name(o.thermo)+"/"+bodyplan::name(o.cover)+"/"+
        std::to_string(o.legPairs)+"/"+std::to_string(o.wingPairs)+
        (o.form==bodyplan::Form::legged ? "" : "/"+std::string(bodyplan::name(o.form)));
}
inline std::string json(const Line& l) {
    using bodyplan::num;
    return "{\"id\":"+num(l.id)+",\"parent\":"+num(l.parent)+",\"niche\":\""+bodyplan::name(l.niche)+
        "\",\"topology\":\""+topology(l.form)+"\",\"cost\":"+num(l.form.cost)+",\"born\":"+num(l.born)+
        ",\"died\":"+num(l.died)+",\"abundance\":"+num(l.abundance)+",\"peak\":"+num(l.peak)+"}";
}
inline const char* name(Act a) { return a==Act::pin ? "pin" : a==Act::mutate ? "mutate" : "move"; }
inline constexpr const char* changes[]={"legs+","legs-","wings","thermo","skeleton","cover"};
inline const char* name(Change c) { return changes[int(c)]; }
// Fate of a line made by `mutate` or `move`, at the last simulated epoch:
// leads (the niche's species), alive, or extinct. costDelta compares its
// price with the line that held the target niche when it arrived; positive
// means dearer, so selection works against it.
inline std::string outcome(const History& h,const Event& e) {
    using bodyplan::num;
    const auto& l=h.lines[std::size_t(e.made)];
    const char* fate=!l.alive() ? "extinct" : h.species[std::size_t(l.niche)]==l.id ? "leads" : "alive";
    std::string out="{\"fate\":\""+std::string(fate)+"\",\"rival\":"+num(e.rival);
    if (e.rival>=0) out+=",\"costDelta\":"+num(l.form.cost-e.rivalCost);
    return out+",\"died\":"+num(l.died)+",\"abundance\":"+num(l.abundance)+",\"peak\":"+num(l.peak)+
        ",\"atEpoch\":"+num(h.epoch)+"}";
}
// Timeline, rewind point and interventions; empty when none was asked for, so
// plain replies stay as they were.
inline std::string history(const History& h) {
    using bodyplan::num;
    std::string out;
    if (h.settings.stopAt>=0) out+=",\"atEpoch\":"+num(h.epoch);
    if (!h.timeline.empty()) {
        out+=",\"timeline\":[";
        for (std::size_t k=0;k<h.timeline.size();++k) {
            const auto& f=h.timeline[k];
            std::string species, abundance;
            for (auto n:bodyplan::niches) {
                const auto i=std::size_t(n);
                if (!species.empty()) { species+=","; abundance+=","; }
                species+="\""+std::string(bodyplan::name(n))+"\":"+num(f.species[i]);
                abundance+="\""+std::string(bodyplan::name(n))+"\":"+num(f.abundance[i]);
            }
            out+=std::string(k ? "," : "")+"{\"epoch\":"+num(f.epoch)+",\"alive\":"+num(f.alive)+",\"lines\":"+num(f.lines)+
                ",\"species\":{"+species+"},\"abundance\":{"+abundance+"}}";
        }
        out+="]";
        // Every line a frame names, so the strip can draw bodies the tree of survivors lost.
        std::vector<char> named(h.lines.size(),0);
        for (const auto& f:h.timeline) for (int id:f.species) if (id>=0) named[std::size_t(id)]=1;
        out+=",\"timelineLines\":[";
        bool first=true;
        for (const auto& l:h.lines) if (named[std::size_t(l.id)]) { out+=(first ? "" : ",")+json(l); first=false; }
        out+="]";
    }
    if (!h.settings.interventions.empty()) {
        out+=",\"events\":[";
        for (std::size_t k=0;k<h.events.size();++k) {
            const auto& e=h.events[k];
            out+=std::string(k ? "," : "")+"{\"epoch\":"+num(e.what.epoch)+",\"act\":\""+name(e.what.act)+
                "\",\"niche\":\""+bodyplan::name(e.what.niche)+"\"";
            if (e.what.act==Act::move) out+=",\"to\":\""+std::string(bodyplan::name(e.what.to))+"\"";
            if (e.what.act==Act::mutate) {
                out+=",\"change\":\""+std::string(name(e.what.change))+"\"";
                if (e.what.change==Change::cover) out+=",\"cover\":\""+std::string(bodyplan::name(e.what.cover))+"\"";
            }
            if (e.made>=0) out+=",\"topology\":\""+topology(h.lines[std::size_t(e.made)].form)+"\"";
            out+=",\"line\":"+num(e.line)+",\"made\":"+num(e.made)+",\"result\":\""+e.result+"\"";
            if (e.made>=0) out+=",\"outcome\":"+outcome(h,e);
            out+="}";
        }
        out+="],\"pinned\":[";
        for (std::size_t k=0;k<h.pinned.size();++k) out+=(k ? "," : "")+num(h.pinned[k]);
        out+="]";
    }
    return out;
}
// The tree of the survivors: every living line and all its ancestors, by id.
inline std::string json(const History& h) {
    using bodyplan::num;
    std::vector<char> keep(h.lines.size(),0);
    int alive=0;
    for (const auto& l:h.lines) if (l.alive()) { ++alive; for (int k:ancestry(h,l.id)) keep[std::size_t(k)]=1; }
    std::string tree;
    for (const auto& l:h.lines) {
        if (!keep[std::size_t(l.id)]) continue;
        if (!tree.empty()) tree+=",";
        tree+=json(l);
    }
    std::string species;
    for (auto n:bodyplan::niches) {
        if (!species.empty()) species+=",";
        species+="\""+std::string(bodyplan::name(n))+"\":"+num(h.species[std::size_t(n)]);
    }
    return "{\"seed\":"+std::to_string(h.settings.seed)+",\"epochs\":"+num(h.settings.epochs)+
        ",\"lines\":"+num(I(h.lines.size()))+",\"alive\":"+num(alive)+",\"mutants\":"+num(h.mutants)+
        ",\"lethal\":"+num(h.lethal)+",\"colonisations\":"+num(h.colonisations)+
        ",\"extinctions\":"+num(h.extinctions)+",\"species\":{"+species+"},\"tree\":["+tree+"]"+history(h)+"}";
}
} // namespace aiverse::genesis::evolution
