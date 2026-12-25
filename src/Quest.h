#pragma once
// GENESIS quests: goals for the player in the living world (Realm.h), from what the world itself
// does. Three parts, all read from the realm's public state after each step, so they need no hook
// in the world and stay the same in both numeric modes and on every OS.
//
//   journal   a field journal of the planet's species. Every species starts unknown; watching it
//             fills its page fact by fact: sighted (an animal within sightM of a player),
//             measured (close up for closeMs), herd (several at once), flight (seen fleeing or on
//             alert), diet (grazing calmly, a predator stalking or attacking, or
//             watched for watchScans), young (a young animal),
//             social (a display, a mother defending, a charge), tamed (a companion of it), specimen
//             (one hunted). Each fact reveals the numbers the simulation runs on (size, mass,
//             group size, flight distance, breeding, leaders, what it carries). A species with
//             Config::studyFacts facts is studied.
//   tasks     villages (Settlement.h) post tasks from their own needs: a hostile village wants
//             amends (gifts until it trusts again), one threatened by predators wants them culled,
//             a hungry one wants game hunted (or plants planted when its totem is the grazer), one
//             whose land burnt wants it replanted; a content one asks to study a species, to see
//             its totem animal tamed, or to scout far land. A task is posted, heard when a player
//             comes to the village (talkM), done when the world shows it (the realm's ledger of
//             kills and planting in the village's territory, the journal, companions, a player at
//             the place), and rewarded when a player returns: the village receives gifts in the
//             player's name (Realm action gift: its trust rises) and the party gains renown. A task
//             not done by its deadline expires.
//   goals     milestones of a playthrough: the first species, every species studied, a first
//             companion, a first ride, a friendly village, three tasks, a storm lived through, the
//             village festival seen, a consequence of the player's own hand in the chronicle, a
//             forest planted back.
//
// The journal and tasks belong to the party: in a session (Sync.h QuestSim) every active player
// observes and every player's deeds count.
#include "Realm.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace aiverse::genesis::quest {
using I=std::int64_t;
using bodyplan::Niche;

struct Config {
    float sightM=40;            // a player sees an animal this close
    float closeM=12;            // close enough to measure it
    I closeMs=3000;             // ... for this long in all
    int herdSeen=3;             // this many of a species in sight at once: its herd is known
    int scanTicks=15;           // observe every this many world ticks (0.5 s)
    I watchScans=20;            // scans in sight that show what it eats, calm or not (10 s)
    int studyFacts=5;           // facts that make a species studied
    float talkM=35;             // a player this close to a village hears and hands in its tasks
    I postParts=24;             // a village posts at most this many tasks a game year
    I deadlinePermille=500;     // a task lasts this share of a game year
    I rewardGifts=2;            // gifts the village receives for a task (Settlement.h: +150 trust each)
    I huntNeed=3, cullNeed=2, plantNeed=3;
    I scoutPermille=1500;       // scout targets this far out, permille of the village territory
    float scoutM=20;            // reached within this
    float companionM=30;        // a tamed animal this close to a village is shown to it
};

// ---------------------------------------------------------------- journal
enum class Fact : std::uint8_t { sighted, measured, herd, flight, diet, young, social, tamed, specimen };
inline constexpr int kFacts=9;
inline const char* name(Fact f) {
    static const char* n[]={"sighted","measured","herd","flight","diet","young","social","tamed","specimen"};
    return n[int(f)];
}
struct Entry {
    int species=0;
    Niche niche=Niche::grazer;
    std::string name;           // a field name (Quest.h fieldName)
    std::uint16_t known=0;      // bits of Fact
    I firstMs=-1;               // first sighted
    I closeMs=0;                // time spent close to one
    int mostSeen=0;             // most in sight at once
    I sightings=0;              // scans with one in sight
    bool has(Fact f) const { return (known>>int(f))&1; }
    int facts() const { int n=0; for (int i=0;i<kFacts;++i) n+=(known>>i)&1; return n; }
};

// A pronounceable field name for a species of a world (seeded, stable).
inline std::string fieldName(std::uint64_t seed,int species,Niche n) {
    static const char* syl[]={"ka","ru","mo","li","ta","ven","sor","el","dra","zu","pi","no","sha","vek","lo","mir"};
    std::uint64_t h=settlement::detail::mix(seed^0x4a4f55524eULL^std::uint64_t(species)*0x9e37ULL^std::uint64_t(n)*0x51edULL);
    std::string s;
    const int parts=2+int(h%2);
    for (int i=0;i<parts;++i) s+=syl[(h>>(4+4*i))&15];
    s[0]=char(s[0]-'a'+'A');
    return s;
}

// ---------------------------------------------------------------- tasks
enum class TaskKind : std::uint8_t { amends, cull, hunt, plant, study, tame, scout };
inline const char* name(TaskKind k) {
    static const char* n[]={"amends","cull","hunt","plant","study","tame","scout"};
    return n[int(k)];
}
enum class TaskState : std::uint8_t { posted, heard, done, rewarded, expired };
inline const char* name(TaskState s) {
    static const char* n[]={"posted","heard","done","rewarded","expired"};
    return n[int(s)];
}
struct Task {
    int id=0, village=0;
    TaskKind kind=TaskKind::study;
    TaskState state=TaskState::posted;
    int species=-1;             // hunt, cull, study, tame
    I need=0;                   // kills, plantings, facts, trust
    I base=0;                   // the count when posted (kills, plantings)
    I have=0;                   // progress so far (need: done)
    I xMm=0, zMm=0;             // where: the village, or the scout target
    I postedMs=0, deadlineMs=0, doneMs=-1;
    std::string text;
    bool open() const { return state==TaskState::posted || state==TaskState::heard || state==TaskState::done; }
};

// ---------------------------------------------------------------- goals
enum class Goal : std::uint8_t { firstSighting, allStudied, companion, ride, friend_, threeTasks, storm, festival, ownHand, regrown };
inline constexpr int kGoals=10;
inline const char* name(Goal g) {
    static const char* n[]={"firstSighting","allStudied","companion","ride","friend","threeTasks","storm","festival","ownHand","regrown"};
    return n[int(g)];
}
inline const char* describe(Goal g) {
    static const char* n[]={"Record a first species in the journal","Study every species of the land","Tame a companion","Ride an animal",
                            "Be a friend of a village","Finish three village tasks","Live through a storm","See the village festival",
                            "See your own hand in the chronicle","Plant a lost forest back"};
    return n[int(g)];
}

enum class EventKind : std::uint8_t { fact, studied, posted, heard, done, rewarded, expired, goal };
inline const char* name(EventKind k) {
    static const char* n[]={"fact","studied","posted","heard","done","rewarded","expired","goal"};
    return n[int(k)];
}
struct Event {
    EventKind kind=EventKind::fact;
    int species=-1, task=-1, village=-1;
    Fact fact=Fact::sighted;
    Goal goal=Goal::firstSighting;
    float x=0, z=0;
    std::string text;
};

class Quests {
public:
    Quests()=default;
    Quests(const realm::Realm& r,Config cfg,std::uint64_t seed) : cfg_(cfg), seed_(seed) {
        const auto& sp=r.world().species();
        for (int i=0;i<int(sp.size());++i) {
            if (!sp[std::size_t(i)].present) continue;
            Entry e; e.species=i; e.niche=sp[std::size_t(i)].niche; e.name=fieldName(seed,i,e.niche);
            journal_.push_back(e);
        }
        cfg_.scanTicks=std::max(cfg_.scanTicks,1);
        cfg_.postParts=std::max<I>(cfg_.postParts,1);
    }

    const Config& config() const { return cfg_; }
    const std::vector<Entry>& journal() const { return journal_; }
    const std::vector<Task>& tasks() const { return tasks_; }
    const Entry* entry(int species) const { for (const auto& e:journal_) if (e.species==species) return &e; return nullptr; }
    bool reached(Goal g) const { return goalMs_[std::size_t(g)]>=0; }
    I reachedMs(Goal g) const { return goalMs_[std::size_t(g)]; }
    I renown() const { return renown_; }
    int studied() const { int n=0; for (const auto& e:journal_) n+=e.facts()>=cfg_.studyFacts; return n; }
    std::vector<Event> takeEvents() { std::vector<Event> e; e.swap(events_); return e; }

    // After every realm.step(). Rewards are handed to the realm as gift actions (next step).
    void update(realm::Realm& r) {
        const auto& w=r.world();
        ms_=r.ms();
        if (w.tick()%cfg_.scanTicks==0) observe(r);
        if (r.people().present()) {
            if (w.tick()%cfg_.scanTicks==0) { post(r); progress(r); }
        }
        if (w.tick()%cfg_.scanTicks==0) goals(r);
    }

    // One page of the journal as text: what is known, with the numbers behind it.
    std::string page(const realm::Realm& r,int species) const {
        const Entry* e=entry(species);
        if (!e) return "";
        const auto& s=r.world().species()[std::size_t(species)];
        std::string out;
        char line[240];
        std::snprintf(line,sizeof line,"%s (%s): %d of %d facts%s\n",e->name.c_str(),e->has(Fact::sighted) ? bodyplan::name(e->niche) : "?",e->facts(),kFacts,
                      e->facts()>=cfg_.studyFacts ? ", studied" : "");
        out+=line;
        auto add=[&](Fact f,const char* fmt,auto... v) {
            if (!e->has(f)) { std::snprintf(line,sizeof line,"  %-8s ?\n",name(f)); out+=line; return; }
            char body[200]; std::snprintf(body,sizeof body,fmt,v...);
            std::snprintf(line,sizeof line,"  %-8s %s\n",name(f),body); out+=line;
        };
        add(Fact::sighted,"first seen at %lld s, in sight %lld times",(long long)(e->firstMs/1000),(long long)e->sightings);
        add(Fact::measured,"body %.2f m long, %.2f m high, %.1f kg",double(s.lengthMm)*.001,double(s.heightMm)*.001,double(s.massMg)*1e-6);
        add(Fact::herd,"groups of %lld to %lld, about %lld per km2",(long long)s.groupMin,(long long)s.groupMax,(long long)s.perKm2);
        add(Fact::flight,"watches a walker from %.0f m, flees at %.0f m",double(s.reaction.alertMm)*.001,double(s.reaction.flightMm)*.001);
        add(Fact::diet,"%s",dietText(s.niche));
        add(Fact::young,"litter %lld, %lld days to birth, %lld days at the mother's side",(long long)s.social.litter,(long long)s.social.gestationDays,
            (long long)s.social.careDays);
        add(Fact::social,"%s, leader %s, display %s",social::name(s.social.mating),social::name(s.social.leader),social::name(s.social.display));
        add(Fact::tamed,"tamed with trust %lld, %lld per feeding",(long long)s.reaction.tameTrust,(long long)s.reaction.trustPerFeed);
        add(Fact::specimen,"%lld taken by hunting",(long long)r.world().harvest(species).total);
        return out;
    }
    std::string board(const realm::Realm& r) const {
        std::string out;
        char line[320];
        for (const auto& t:tasks_) {
            if (t.state==TaskState::rewarded || t.state==TaskState::expired) continue;
            std::snprintf(line,sizeof line,"task %d [%s] village %d: %s (%lld/%lld, %lld s left)\n",t.id,name(t.state),t.village,t.text.c_str(),
                          (long long)std::min(t.have,t.need),(long long)t.need,(long long)std::max<I>((t.deadlineMs-ms_)/1000,0));
            out+=line;
        }
        (void)r;
        return out;
    }

    std::uint64_t digest() const {
        std::uint64_t h=0x51e57ULL^seed_;
        auto u=[&](std::uint64_t v) { h=settlement::detail::mix(h^v)+0x9e3779b97f4a7c15ULL; };
        for (const auto& e:journal_) for (I v:{I(e.species),I(e.known),e.firstMs,e.closeMs,I(e.mostSeen),e.sightings}) u(std::uint64_t(v));
        for (const auto& t:tasks_) for (I v:{I(t.id),I(t.village),I(t.kind),I(t.state),I(t.species),t.need,t.base,t.have,t.xMm,t.zMm,t.postedMs,t.deadlineMs,t.doneMs}) u(std::uint64_t(v));
        for (I g:goalMs_) u(std::uint64_t(g));
        u(std::uint64_t(renown_)); u(seen_);
        return h;
    }

    // Snapshot fields (Snapshot.h); config, seed and the species come from the constructor.
    template<class A> void io(A& a) {
        a("ms",ms_); a("renown",renown_); a("nextTask",nextTask_); a("seen",seen_); a("goalMs",goalMs_); a("chronicleRead",chronicleRead_);
        a.list("journal",journal_,[](A& a,Entry& e) { a("species",e.species); a("niche",e.niche); a("name",e.name); a("known",e.known); a("firstMs",e.firstMs); a("closeMs",e.closeMs); a("mostSeen",e.mostSeen); a("sightings",e.sightings); });
        a.list("tasks",tasks_,[](A& a,Task& t) {
            a("id",t.id); a("village",t.village); a("kind",t.kind); a("state",t.state); a("species",t.species); a("need",t.need); a("base",t.base); a("have",t.have); a("xMm",t.xMm); a("zMm",t.zMm);
            a("postedMs",t.postedMs); a("deadlineMs",t.deadlineMs); a("doneMs",t.doneMs); a("text",t.text);
        });
    }

    // Whether read state can be used with this realm (Valid.h).
    bool valid(const realm::Realm& r) const {
        namespace v=aiverse::genesis::valid;
        const auto species=r.world().species().size(), villages=r.people().villages().size();
        if (!v::whole(ms_,v::kMs) || !v::whole(renown_) || nextTask_<0 || nextTask_>(1<<30) || chronicleRead_>r.consequences().size()) return false;
        for (I g:goalMs_) if (!v::whole(g,v::kMs)) return false;
        for (const auto& e:journal_)
            if (!v::index(e.species,species) || !v::known(e.niche,int(Niche::swimmer)+1) || !v::whole(e.firstMs,v::kMs) || !v::whole(e.closeMs,v::kMs) ||
                e.mostSeen<0 || !v::whole(e.sightings)) return false;
        for (const auto& t:tasks_) {
            if (!v::known(t.kind,int(TaskKind::scout)+1) || !v::known(t.state,int(TaskState::expired)+1) || !v::indexOrNone(t.species,species) || !v::index(t.village,villages)) return false;
            if (!v::whole(t.need) || !v::whole(t.base) || !v::whole(t.have) || !v::place(t.xMm,t.zMm)) return false;
            if (!v::whole(t.postedMs,v::kMs) || !v::whole(t.deadlineMs,v::kMs) || !v::whole(t.doneMs,v::kMs)) return false;
        }
        return true;
    }

private:
    static const char* dietText(Niche n) {
        switch (n) {
            case Niche::grazer: return "grazes the plants of the land";
            case Niche::predator: return "hunts the grazers";
            case Niche::flyer: return "forages on the wing, seeds and small prey";
            case Niche::crawler: return "eats leaf litter and the dead";
            case Niche::swimmer: return "grazes and hunts in the water";
        }
        return "";
    }
    Entry* entryOf(int species) { for (auto& e:journal_) if (e.species==species) return &e; return nullptr; }
    void learn(Entry& e,Fact f,float x,float z) {
        if (e.has(f)) return;
        const bool wasStudied=e.facts()>=cfg_.studyFacts;
        e.known=std::uint16_t(e.known|(1u<<int(f)));
        if (f==Fact::sighted) e.firstMs=ms_;
        Event ev; ev.kind=EventKind::fact; ev.species=e.species; ev.fact=f; ev.x=x; ev.z=z;
        ev.text="journal: "+e.name+" "+name(f);
        events_.push_back(ev);
        if (!wasStudied && e.facts()>=cfg_.studyFacts) {
            Event s=ev; s.kind=EventKind::studied; s.text="journal: "+e.name+" studied";
            events_.push_back(s);
        }
    }
    bool nearPlayer(const living::World& w,float x,float z,float r) const {
        for (int i=0;i<w.players();++i) {
            const auto& p=w.player(i);
            if (!p.active) continue;
            const float dx=p.x-x, dz=p.z-z;
            if (dx*dx+dz*dz<=r*r) return true;
        }
        return false;
    }

    // ---------------------------------------------------------------- journal
    void observe(const realm::Realm& r) {
        const auto& w=r.world();
        std::vector<int> inSight(w.species().size(),0);
        const float s2=cfg_.sightM*cfg_.sightM, c2=cfg_.closeM*cfg_.closeM;
        const I scanMs=I(cfg_.scanTicks)*1000/30;
        std::vector<bool> close(w.species().size(),false);
        for (const auto& a:w.agents()) {
            Entry* e=entryOf(int(a.species));
            if (!e) continue;
            float best=1e30f;
            for (int i=0;i<w.players();++i) {
                const auto& p=w.player(i);
                if (!p.active) continue;
                const float dx=p.x-a.x, dz=p.z-a.z;
                best=std::min(best,dx*dx+dz*dz);
            }
            if (best>s2) continue;
            ++inSight[a.species];
            learn(*e,Fact::sighted,a.x,a.z);
            if (best<=c2) close[a.species]=true;
            using living::Act;
            if (a.act==Act::flee || a.act==Act::alert) learn(*e,Fact::flight,a.x,a.z);
            if (a.act==Act::stalk || a.act==Act::attack || (e->niche!=Niche::predator && (a.act==Act::calm || a.act==Act::curious))) learn(*e,Fact::diet,a.x,a.z);
            if (a.young) learn(*e,Fact::young,a.x,a.z);
            if (a.act==Act::display || a.act==Act::defend || a.act==Act::charge) learn(*e,Fact::social,a.x,a.z);
        }
        for (auto& e:journal_) {
            const int n=inSight[std::size_t(e.species)];
            if (n>0) { ++e.sightings; ++seen_; }
            e.mostSeen=std::max(e.mostSeen,n);
            const auto& p0=w.player(0);
            if (n>=cfg_.herdSeen) learn(e,Fact::herd,p0.x,p0.z);
            if (e.sightings>=cfg_.watchScans) learn(e,Fact::diet,p0.x,p0.z);
            if (close[std::size_t(e.species)]) {
                e.closeMs+=scanMs;
                if (e.closeMs>=cfg_.closeMs) learn(e,Fact::measured,p0.x,p0.z);
            }
            if (w.harvest(e.species).total>0) learn(e,Fact::specimen,p0.x,p0.z);
        }
        for (const auto& c:w.companions()) if (Entry* e=entryOf(c.species)) learn(*e,Fact::tamed,c.x,c.z);
    }

    // ---------------------------------------------------------------- tasks
    // Kills or plantings booked in the realm's ledger within a radius of a point.
    static I ledgerSum(const realm::Realm& r,I x,I z,I radius,int what) {
        const I cell=r.world().ecology().cellMm();
        const auto& eco=r.world().ecology();
        I sum=0;
        for (I cz=eco.cellOf(z-radius);cz<=eco.cellOf(z+radius);++cz) for (I cx=eco.cellOf(x-radius);cx<=eco.cellOf(x+radius);++cx) {
            const I mx=cx*cell+cell/2, mz=cz*cell+cell/2;
            const I dx=mx-x, dz=mz-z;
            if (dx*dx+dz*dz>(radius+cell/2)*(radius+cell/2)) continue;
            const auto* l=r.ledgerAt(float(mx)*.001f,float(mz)*.001f);
            if (!l) continue;
            sum+=what==0 ? l->killedGrazers : what==1 ? l->killedPredators : l->planted;
        }
        return sum;
    }
    int speciesOf(const realm::Realm& r,Niche n) const {
        const auto& sp=r.world().species();
        for (int i=0;i<int(sp.size());++i) if (sp[std::size_t(i)].present && sp[std::size_t(i)].niche==n) return i;
        return -1;
    }
    const Entry* leastKnown() const {
        const Entry* best=nullptr;
        for (const auto& e:journal_) if (e.facts()<cfg_.studyFacts && (!best || e.facts()<best->facts())) best=&e;
        return best;
    }
    static const char* direction(I dx,I dz) {
        // x east, z south (the scene's convention: north is -z).
        static const char* n[]={"east","south-east","south","south-west","west","north-west","north","north-east"};
        const float a=dmath::atan2(float(dz),float(dx))+6.2831853f+.3926991f;
        return n[int(a/.7853982f)%8];
    }

    void post(realm::Realm& r) {
        const auto& folk=r.people();
        const I terr=folk.territoryMm();
        for (const auto& v:folk.villages()) {
            if (v.abandoned) continue;
            // A village asks at once when it has never asked, then at most every 1/postParts of a year.
            const I every=std::max<I>(r.config().sky.yearMs/cfg_.postParts,1);
            bool busy=false;
            for (const auto& t:tasks_) busy|=t.village==v.id && (t.open() || ms_-t.postedMs<every);
            if (busy) continue;
            Task t; t.village=v.id; t.xMm=v.xMm; t.zMm=v.zMm; t.postedMs=ms_;
            t.deadlineMs=ms_+r.config().sky.yearMs*cfg_.deadlinePermille/1000;
            const auto h=settlement::detail::mix(seed_^std::uint64_t(v.id)*0x9e37ULL^std::uint64_t(ms_)*0x51edULL);
            const int predators=speciesOf(r,Niche::predator), grazers=speciesOf(r,Niche::grazer);
            const Niche totem=folk.totem();
            const auto here=r.world().ecology().params().present ? r.world().ecology().at(v.xMm,v.zMm) : ecology::Cell{};
            char text[220];
            auto nm=[&](int s){ const Entry* e=entry(s); return e ? e->name.c_str() : "?"; };
            if (v.trust<=-400) {
                t.kind=TaskKind::amends; t.need=1;
                std::snprintf(text,sizeof text,"The villagers are angry: bring gifts until they trust you again");
            } else if (predators>=0 && totem!=Niche::predator && here.p>=1200000) {
                t.kind=TaskKind::cull; t.species=predators; t.need=cfg_.cullNeed; t.base=ledgerSum(r,v.xMm,v.zMm,terr,1);
                std::snprintf(text,sizeof text,"Predators prowl the village: kill %lld %s within %lld m",(long long)t.need,nm(predators),(long long)(terr/1000));
            } else if (v.foodPermille<800 && grazers>=0 && totem!=Niche::grazer) {
                t.kind=TaskKind::hunt; t.species=grazers; t.need=cfg_.huntNeed; t.base=ledgerSum(r,v.xMm,v.zMm,terr,0);
                std::snprintf(text,sizeof text,"The village is hungry: hunt %lld %s within %lld m",(long long)t.need,nm(grazers),(long long)(terr/1000));
            } else if (v.foodPermille<800 || burnt(r,v.xMm,v.zMm,terr)) {
                t.kind=TaskKind::plant; t.need=cfg_.plantNeed; t.base=ledgerSum(r,v.xMm,v.zMm,terr,2);
                std::snprintf(text,sizeof text,"%s: plant %lld groves within %lld m",v.foodPermille<800 ? "The land is bare and the village hungry" : "The land around the village burnt",
                              (long long)t.need,(long long)(terr/1000));
            } else {
                // A content village: what it is curious about.
                const Entry* lk=leastKnown();
                const int tot=speciesOf(r,totem);
                const bool tameable=tot>=0 && r.world().species()[std::size_t(tot)].reaction.tameTrust>0;
                int pick=int(settlement::detail::below(h,3));
                if (pick==0 && !lk) pick=1;
                if (pick==1 && !tameable) pick=2;
                if (pick==0) {
                    t.kind=TaskKind::study; t.species=lk->species; t.need=cfg_.studyFacts;
                    std::snprintf(text,sizeof text,"Tell us of the %s: learn %lld facts of it",lk->name.c_str(),(long long)t.need);
                } else if (pick==1) {
                    t.kind=TaskKind::tame; t.species=tot; t.need=1;
                    std::snprintf(text,sizeof text,"Bring a tamed %s, our totem, to the village",nm(tot));
                } else {
                    t.kind=TaskKind::scout; t.need=1;
                    if (!scoutTarget(r,v,terr,h,t.xMm,t.zMm)) continue;
                    std::snprintf(text,sizeof text,"Scout the land %lld m to the %s",(long long)(terr*cfg_.scoutPermille/1000/1000),direction(t.xMm-v.xMm,t.zMm-v.zMm));
                }
            }
            t.text=text;
            t.id=nextTask_++;
            tasks_.push_back(t);
            push(EventKind::posted,t,"task posted: "+t.text);
        }
    }
    bool burnt(const realm::Realm& r,I x,I z,I radius) const {
        if (!r.world().ecology().params().present) return false;
        return ledgerBurnt(r,x,z,radius)>0 && r.world().ecology().at(x,z).v*1000/ecology::kV0<700;
    }
    static I ledgerBurnt(const realm::Realm& r,I x,I z,I radius) {
        I sum=0;
        const I cell=r.world().ecology().cellMm();
        for (I dz=-radius;dz<=radius;dz+=cell) for (I dx=-radius;dx<=radius;dx+=cell) {
            const auto* l=r.ledgerAt(float(x+dx)*.001f,float(z+dz)*.001f);
            if (l) sum+=l->burntM2;
        }
        return sum;
    }
    bool scoutTarget(const realm::Realm& r,const settlement::Village& v,I terr,std::uint64_t h,I& x,I& z) const {
        const auto& w=r.world();
        const I dist=terr*cfg_.scoutPermille/1000;
        const I a0=I(settlement::detail::below(h>>16,6283));
        for (int k=0;k<8;++k) {
            I dx,dz; settlement::detail::polar(dist,(a0+I(k)*785)%6283,dx,dz);
            const float fx=float(v.xMm+dx)*.001f, fz=float(v.zMm+dz)*.001f;
            if (w.height(fx,fz)<w.water()+1.f) continue;
            x=v.xMm+dx; z=v.zMm+dz;
            return true;
        }
        return false;
    }
    void push(EventKind k,const Task& t,const std::string& text) {
        Event e; e.kind=k; e.task=t.id; e.village=t.village; e.species=t.species; e.x=float(t.xMm)*.001f; e.z=float(t.zMm)*.001f; e.text=text;
        events_.push_back(e);
    }

    void progress(realm::Realm& r) {
        const auto& w=r.world();
        const auto& folk=r.people();
        const I terr=folk.territoryMm();
        for (auto& t:tasks_) {
            if (!t.open()) continue;
            const auto& v=folk.villages().at(std::size_t(t.village));
            const float vx=float(v.xMm)*.001f, vz=float(v.zMm)*.001f;
            if (v.abandoned) { t.state=TaskState::expired; push(EventKind::expired,t,"task gone with its village: "+t.text); continue; }
            const bool atVillage=nearPlayer(w,vx,vz,cfg_.talkM);
            if (t.state==TaskState::posted && atVillage) { t.state=TaskState::heard; push(EventKind::heard,t,"task heard: "+t.text); }
            if (t.state==TaskState::heard) {
                switch (t.kind) {
                    case TaskKind::amends: t.have=v.trust>=0 ? 1 : 0; break;
                    case TaskKind::cull: t.have=ledgerSum(r,v.xMm,v.zMm,terr,1)-t.base; break;
                    case TaskKind::hunt: t.have=ledgerSum(r,v.xMm,v.zMm,terr,0)-t.base; break;
                    case TaskKind::plant: t.have=ledgerSum(r,v.xMm,v.zMm,terr,2)-t.base; break;
                    case TaskKind::study: { const Entry* e=entry(t.species); t.have=e ? e->facts() : 0; break; }
                    case TaskKind::tame: {
                        t.have=0;
                        for (const auto& c:w.companions()) {
                            const float dx=c.x-vx, dz=c.z-vz;
                            if (c.species==t.species && dx*dx+dz*dz<=cfg_.companionM*cfg_.companionM) t.have=1;
                        }
                        break;
                    }
                    case TaskKind::scout: t.have=nearPlayer(w,float(t.xMm)*.001f,float(t.zMm)*.001f,cfg_.scoutM) ? 1 : 0; break;
                }
                if (t.have>=t.need) { t.state=TaskState::done; t.doneMs=ms_; push(EventKind::done,t,"task done, return to the village: "+t.text); }
            }
            if (t.state==TaskState::done && atVillage) {
                t.state=TaskState::rewarded;
                for (I k=0;k<cfg_.rewardGifts;++k) r.act({realm::ActionKind::gift,0,vx,vz,0});
                ++renown_;
                push(EventKind::rewarded,t,"task rewarded: "+t.text);
                continue;
            }
            if ((t.state==TaskState::posted || t.state==TaskState::heard) && ms_>=t.deadlineMs) {
                t.state=TaskState::expired;
                push(EventKind::expired,t,"task expired: "+t.text);
            }
        }
    }

    // ---------------------------------------------------------------- goals
    void reach(Goal g,float x,float z) {
        auto& at=goalMs_[std::size_t(g)];
        if (at>=0) return;
        at=ms_;
        Event e; e.kind=EventKind::goal; e.goal=g; e.x=x; e.z=z; e.text=std::string("goal: ")+describe(g);
        events_.push_back(e);
    }
    void goals(const realm::Realm& r) {
        const auto& w=r.world();
        const auto& p=w.player(0);
        bool any=false, all=!journal_.empty();
        for (const auto& e:journal_) { any|=e.has(Fact::sighted); all&=e.facts()>=cfg_.studyFacts; }
        if (any) reach(Goal::firstSighting,p.x,p.z);
        if (all) reach(Goal::allStudied,p.x,p.z);
        if (!w.companions().empty()) reach(Goal::companion,p.x,p.z);
        for (int i=0;i<w.players();++i) if (w.riding(i)) reach(Goal::ride,w.player(i).x,w.player(i).z);
        for (const auto& v:r.people().villages()) if (!v.abandoned && v.trust>=400) reach(Goal::friend_,float(v.xMm)*.001f,float(v.zMm)*.001f);
        int rewarded=0;
        for (const auto& t:tasks_) rewarded+=t.state==TaskState::rewarded;
        if (rewarded>=3) reach(Goal::threeTasks,p.x,p.z);
        bool active=false;
        for (int i=0;i<w.players();++i) active|=w.player(i).active;
        if (active && r.now().sky==weather::Sky::storm) reach(Goal::storm,p.x,p.z);
        if (r.people().present() && r.now().month==r.people().festivalMonth())
            for (const auto& v:r.people().villages()) if (!v.abandoned && nearPlayer(w,float(v.xMm)*.001f,float(v.zMm)*.001f,150.f)) reach(Goal::festival,p.x,p.z);
        const auto& ch=r.consequences();
        for (;chronicleRead_<ch.size();++chronicleRead_) {
            const auto& q=ch[chronicleRead_];
            using realm::Cause;
            if (q.cause==Cause::playerHunting || q.cause==Cause::playerFire || q.cause==Cause::playerPlanting) reach(Goal::ownHand,q.x,q.z);
            if (q.change==realm::Change::forestBack && q.cause==Cause::playerPlanting) reach(Goal::regrown,q.x,q.z);
        }
    }

    Config cfg_{};
    std::uint64_t seed_=0;
    I ms_=0, renown_=0;
    int nextTask_=0;
    std::uint64_t seen_=0;
    std::size_t chronicleRead_=0;
    std::array<I,kGoals> goalMs_=[]{ std::array<I,kGoals> a{}; a.fill(-1); return a; }();
    std::vector<Entry> journal_;
    std::vector<Task> tasks_;
    std::vector<Event> events_;
};

// A realm with its quests, stepped together; digest and snapshots cover both (Sync.h QuestSim).
struct Play {
    realm::Realm& realm;
    Quests& quests;
    void step() { realm.step(); quests.update(realm); }
    std::uint64_t digest() const { return settlement::detail::mix(realm.digest()^(quests.digest()*0x9e3779b97f4a7c15ULL)); }
    snap::Bytes snapshot() const {
        snap::Out a;
        a(realm.snapshot());
        const_cast<Quests&>(quests).io(a);
        return std::move(a.b);
    }
    bool restore(const snap::Bytes& b) {
        snap::In a{b};
        snap::Bytes rb;
        a(rb);
        if (!a.ok || !realm.restore(rb)) return false;
        quests.io(a);
        quests.takeEvents();
        return a.ok && a.at==b.size() && quests.valid(realm);
    }
    // The realm and the quests by names, for saved games (Save.h); loading ends with settle().
    template<class A> void io(A& a) { a("realm",realm); a("quests",quests); }
    bool settle() { quests.takeEvents(); return realm.settle() && quests.valid(realm); }
};

} // namespace aiverse::genesis::quest
