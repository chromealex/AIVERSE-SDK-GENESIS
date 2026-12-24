// Hostile bytes: whatever a damaged save, a broken connection or a modified client can hand to
// the SDK is refused or taken without a crash, a hang or a runaway allocation. Headless, both
// numeric modes, seeded, so a failure repeats; meant to be run under the sanitizers as well
// (cmake -DGENESIS_SANITIZE=ON, docs/hostile-bytes.md).
//
//   snapshots   a living world with its realm and quest journal is written, then cut short, flipped and
//               overwritten with awkward numbers. restore() either refuses the bytes, or gives a
//               world that can be stepped, drawn, described and written again.
//   saves       a saved game (src/Save.h) damaged with its checksum made right again: load() either
//               takes it or leaves the running game as it was.
//   messages    tickets, inputs and digests of random and damaged bytes; lockstep and rollback
//               fed with them keep their tick; join() with a damaged snapshot leaves the world
//               as it was.
//   links       frames over a real socket with absurd lengths.
//   world codes damaged codes with a valid checksum.
//
//   hostile0 [rounds [seed]]     rounds: snapshots tried per kind (default 400)
#include "Planet.h"
#include "RealmSetup.h"
#include "Quest.h"
#include "Save.h"
#include "Sync.h"
#include "../studio/Catalog.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>
#include "WildNet.h"   // last: winsock pulls in windows.h macros

using namespace aiverse;
using namespace aiverse::genesis;
using Bytes=std::vector<std::uint8_t>;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#test); } while(false)

namespace {
struct Rng {
    std::uint64_t s;
    std::uint64_t next() { std::uint64_t z=(s+=0x9e3779b97f4a7c15ULL); z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL; z=(z^(z>>27))*0x94d049bb133111ebULL; return z^(z>>31); }
    std::size_t below(std::size_t n) { return n ? std::size_t(next()%n) : 0; }
};

// Damage a copy of `good`: a cut, flipped bits, or awkward numbers written over a field.
Bytes damage(const Bytes& good,Rng& r) {
    Bytes b=good;
    if (b.empty()) return b;
    const auto kind=r.below(16);
    if (kind==0) { b.resize(r.below(b.size())); return b; }
    if (kind==1) { for (std::size_t n=1+r.below(16);n--;) b.push_back(std::uint8_t(r.next())); return b; }
    if (kind==2) { const auto at=r.below(b.size()), n=1+r.below(64); b.erase(b.begin()+std::ptrdiff_t(at),b.begin()+std::ptrdiff_t(std::min(b.size(),at+n))); return b; }
    const std::size_t hits=1+r.below(3);
    for (std::size_t h=0;h<hits;++h) {
        const std::size_t at=r.below(b.size());
        auto put=[&](std::uint64_t v,std::size_t n) { for (std::size_t i=0;i<n && at+i<b.size();++i) b[at+i]=std::uint8_t(v>>(8*i)); };
        switch (r.below(8)) {
        case 0: b[at]^=std::uint8_t(1u<<r.below(8)); break;
        case 1: put(r.next(),1); break;
        case 2: put(r.next(),4); break;
        case 3: put(r.next(),8); break;
        case 4: { static constexpr std::uint32_t v[]={0xffffffffu,0x7fffffffu,0x80000000u,0x7fc00000u,0x7f800000u,0xff800000u,0x7f7fffffu,64,65,1000000}; put(v[r.below(std::size(v))],4); break; }
        case 5: { static constexpr std::uint64_t v[]={~0ULL,0x7fffffffffffffffULL,0x8000000000000000ULL,0x7ff8000000000000ULL,0x7ff0000000000000ULL,1ULL<<32,1ULL<<40,0}; put(v[r.below(std::size(v))],8); break; }
        case 6: put(0,4); break;
        default: b[at]=std::uint8_t(b[at]+1); break;
        }
    }
    return b;
}

// ---------------------------------------------------------------- snapshots
// A world with its weather, fires, villages (with a past), herds, companions and a journal.
struct Land {
    std::unique_ptr<living::World> w;
    scene::RealmSetup setup;
    std::unique_ptr<quest::Quests> q;
    quest::Play play() { return {*setup.realm,*q}; }
    void step(int n) { for (int i=0;i<n;++i) { play().step(); setup.realm->takeEvents(); setup.realm->takeWorldEvents(); q->takeEvents(); } }
};
Land build(const netplay::Planet& planet,const sync::Ticket& t) {
    Land l;
    l.w=planet.build(t);
    l.setup=scene::buildRealm(planet.spec,*l.w,450,"always",7,2);
    l.q=std::make_unique<quest::Quests>(*l.setup.realm,quest::Config{},7);
    return l;
}
// Walk and play until every part of the state has something in it.
void live(Land& l,const sync::Ticket& t) {
    std::vector<netplay::Script> scripts(t.peers);
    for (std::uint32_t p=0;p<t.peers;++p) scripts[p].start(*l.w,p);
    sync::QuestSim sim{*l.setup.realm,*l.q};
    for (int k=0;k<900;++k) {
        for (std::uint32_t p=0;p<t.peers;++p) {
            auto in=scripts[p].next(*l.w);
            if (p==0 && k%15==0) in.commands.push_back({living::CommandKind::feed,living::Order::follow,60000,0});
            if (p==0 && k==600) in.commands.push_back({living::CommandKind::strike,living::Order::follow,60000,0});
            if (p==0 && k==880) in.acts.push_back({realm::ActionKind::burn,in.xMm+30000,in.zMm,0});
            if (p==0 && k==300) in.acts.push_back({realm::ActionKind::plant,in.xMm,in.zMm,30000});
            sim.apply(p,in);
        }
        l.step(1);
    }
}
// Everything a game asks for between two steps.
void use(living::World& w) {
    static std::vector<living::Instance> out;
    living::View v; v.y=20;
    out.clear();
    w.collect(v,out);
    for (const auto& a:w.agents()) CHECK(a.species>=0 && std::size_t(a.species)<w.species().size());
    for (const auto& c:w.companions()) CHECK(c.owner>=0 && c.owner<w.players());
    for (int i=0;i<w.players();++i) (void)w.riding(i);
    (void)w.stats();
}
void use(Land& l) {
    use(*l.w);
    const auto& r=*l.setup.realm;
    std::vector<culture::Traveller> road;
    std::vector<settlement::Villager> folk;
    r.culture().travellers(r.people(),r.peopleMs(),100,road);
    for (const auto& v:r.people().villages()) r.people().folk(v.id,r.peopleMs(),500,40,folk);
    (void)r.culture().describe(r.people());
    (void)r.people().describe();
    for (const auto& c:r.consequences()) (void)realm::Realm::describe(c);
    (void)weather::describe(r.now());
    (void)r.overview(l.w->player().x,l.w->player().z);
    for (const auto& e:l.q->journal()) (void)bodyplan::name(e.niche);
    for (const auto& t:l.q->tasks()) { (void)quest::name(t.kind); (void)quest::name(t.state); }
}

struct Tally { int refused=0, taken=0; };
// restore() of damaged bytes, then the world is used and stepped as a game would.
template<class Restore,class Snap,class Run> Tally batter(const char* what,const Bytes& good,Rng& r,int rounds,Restore&& restore,Snap&& snap,Run&& run) {
    Tally n;
    CHECK(restore(good) && snap()==good);
    for (int k=0;k<rounds;++k) {
        const auto seed=r.s;
        const auto bad=damage(good,r);
        if (std::getenv("GENESIS_HOSTILE_TRACE")) { std::printf("%s round %d seed %llu\n",what,k,(unsigned long long)seed); std::fflush(stdout); }
        if (!restore(bad)) { ++n.refused; continue; }
        ++n.taken;
        run();
        // What it became can be saved and read again: valid() holds for a running world.
        const auto again=snap();
        if (!restore(again)) throw std::runtime_error(std::string(what)+": a world that ran cannot be read back, seed "+std::to_string(seed));
        CHECK(snap()==again);
    }
    CHECK(restore(good) && snap()==good);   // whatever happened, good bytes still bring the world back
    std::printf("  %-6s %zu bytes: %d damaged copies, %d refused, %d taken and played on\n",what,good.size(),rounds,n.refused,n.taken);
    std::fflush(stdout);
    return n;
}

// Saved games: the structure and every number of the file, past the checksum.
void saves(Land& l,Rng& r,int rounds) {
    save::Info info;
    info.reply="reply"; info.game["name"]="slot";
    save::Writer w(info);
    w.add("play",l.play());
    const auto good=w.finish();
    constexpr std::size_t head=28;   // name, format, length, sum (Save.h)
    CHECK(save::File::read(good) && good.size()>head);
    const Bytes body(good.begin()+std::ptrdiff_t(head),good.end());
    int unread=0, refused=0, taken=0;
    for (int k=0;k<rounds;++k) {
        const auto seed=r.s;
        if (std::getenv("GENESIS_HOSTILE_TRACE")) { std::printf("save round %d seed %llu\n",k,(unsigned long long)seed); std::fflush(stdout); }
        const auto bad=damage(body,r);
        Bytes b(good.begin(),good.begin()+std::ptrdiff_t(head));
        b.insert(b.end(),bad.begin(),bad.end());
        const std::uint64_t size=bad.size(), sum=save::detail::sum(bad.data(),bad.size());
        for (std::size_t i=0;i<8;++i) { b[12+i]=std::uint8_t(size>>(8*i)); b[20+i]=std::uint8_t(sum>>(8*i)); }
        auto f=save::File::read(b);
        if (!f) { ++unread; continue; }
        const auto before=l.play().snapshot();
        std::string why;
        if (!f->load("play",l.play(),&why)) {
            ++refused;
            if (why.empty() || l.play().snapshot()!=before) throw std::runtime_error("a refused save changed the game, seed "+std::to_string(seed));
            continue;
        }
        ++taken;
        use(l); l.step(40); use(l);
        CHECK(l.w->valid() && l.setup.realm->valid() && l.q->valid(*l.setup.realm));
    }
    auto f=save::File::read(good);
    CHECK(f && f->load("play",l.play()) && refused>0);
    std::printf("  saves  %zu bytes: %d damaged files, %d unreadable, %d refused, %d taken and played on\n",good.size(),rounds,unread,refused,taken);
}

void snapshots(const netplay::Planet& planet,const sync::Ticket& t,Rng& r,int rounds) {
    auto l=build(planet,t);
    live(l,t);
    CHECK(l.w->valid() && l.setup.realm->valid() && l.q->valid(*l.setup.realm));
    CHECK(!l.setup.realm->people().villages().empty() && l.setup.realm->fire().cells()>0 && !l.w->companions().empty());
    // valid() has to hold in every state the world gets into, or a rollback and a good save are refused.
    for (int k=0;k<600;++k) { l.step(1); if (k%20==0) CHECK(l.w->valid() && l.setup.realm->valid() && l.q->valid(*l.setup.realm)); }
    const auto world=l.w->snapshot(), whole=l.play().snapshot();
    const auto a=batter("world",world,r,rounds,[&](const Bytes& b){ return l.w->restore(b); },[&]{ return l.w->snapshot(); },
        [&]{ use(*l.w); for (int i=0;i<40;++i) l.w->step(); l.w->takeEvents(); use(*l.w); });
    CHECK(l.play().restore(whole));
    const auto b=batter("realm",whole,r,rounds,[&](const Bytes& x){ return l.play().restore(x); },[&]{ return l.play().snapshot(); },
        [&]{ use(l); l.step(40); use(l); });
    CHECK(a.refused>0 && b.refused>0 && a.taken>0 && b.taken>0);
    // The realm's own part is small next to the herds: aim at it.
    const auto tail=whole.size()-world.size();
    int taken=0;
    for (int k=0;k<rounds;++k) {
        Bytes part(whole.end()-std::ptrdiff_t(tail),whole.end());
        part=damage(part,r);
        Bytes bad(whole.begin(),whole.end()-std::ptrdiff_t(tail));
        bad.insert(bad.end(),part.begin(),part.end());
        if (!l.play().restore(bad)) continue;
        ++taken;
        use(l); l.step(40); use(l);
    }
    std::printf("  people, weather, fire and journal: %d damaged copies, %d taken and played on\n",rounds,taken);
    CHECK(l.play().restore(whole));
    saves(l,r,rounds);
}

// ---------------------------------------------------------------- messages
// Counts what reaches the simulation; stands in for a world.
struct Counter {
    std::uint64_t h=1; std::int64_t steps=0;
    void apply(std::uint32_t p,const sync::Input& in) { sync::detail::Writer w; w.u32(p); in.write(w); h=h*31+sync::detail::fnv(w.out); (void)in.player(); }
    void step() { ++steps; }
    std::uint64_t digest() const { return h; }
    Bytes snapshot() const { sync::detail::Writer w; w.u64(h); w.u64(std::uint64_t(steps)); return w.out; }
    bool restore(const Bytes& b) { sync::detail::Reader r{b}; h=r.u64(); steps=std::int64_t(r.u64()); return r.ok && r.at==b.size(); }
};
sync::Input someInput(Rng& r) {
    living::Player p;
    static constexpr float odd[]={0,1,-250.5f,1e30f,-1e30f,INFINITY,-INFINITY,NAN,2147483.f};
    p.x=odd[r.below(std::size(odd))]; p.z=odd[r.below(std::size(odd))]; p.vx=odd[r.below(std::size(odd))]; p.health=odd[r.below(std::size(odd))];
    auto in=sync::Input::of(p);
    for (auto n=r.below(4);n--;) in.commands.push_back({living::CommandKind(r.below(8)),living::Order(r.below(3)),std::int32_t(r.next()),std::int32_t(r.next())});
    for (auto n=r.below(3);n--;) in.acts.push_back({realm::ActionKind(r.below(3)),std::int32_t(r.next()),std::int32_t(r.next()),std::int32_t(r.next())});
    return in;
}
Bytes noise(Rng& r,std::size_t most) { Bytes b(r.below(most)); for (auto& c:b) c=std::uint8_t(r.next()); return b; }

template<class Lock> void feed(Lock& lock,Rng& r,int rounds) {
    Counter sim;
    int taken=0;
    for (int k=0;k<rounds;++k) {
        sync::Message m;
        m.kind=r.below(4) ? sync::Kind::input : sync::Kind::digest;
        m.peer=std::uint32_t(r.below(4)); m.input=someInput(r); m.digest=r.next();
        static constexpr std::int64_t far[]={0,1,2,3,15,30,4095,4097,std::int64_t(1)<<40,INT64_MAX};
        m.tick=r.below(3) ? lock.tick()+std::int64_t(r.below(6)) : far[r.below(std::size(far))];
        auto b=sync::encode(m);
        if (r.below(2)) b=damage(b,r);
        taken+=lock.receive(r.below(8) ? b : noise(r,200));
        const auto before=lock.tick();
        if constexpr (std::is_same_v<Lock,sync::Lockstep>) { if (lock.advance(sim)) lock.submit(someInput(r)); }
        else { while (lock.owes()) lock.submit(someInput(r)); if (lock.advance(sim)) lock.submit(someInput(r)); }
        CHECK(lock.tick()-before<=1);
    }
    CHECK(taken>0 && taken<rounds);
}

void messages(const sync::Ticket& t,Rng& r,int rounds) {
    int kept=0;
    for (int k=0;k<rounds*20;++k) {
        sync::Message m; m.peer=std::uint32_t(r.next()); m.tick=std::int64_t(r.next()>>1); m.input=someInput(r);
        const auto good=sync::encode(m);
        const auto same=sync::decode(good);
        CHECK(same && sync::encode(*same)==good);
        const auto bad=damage(good,r);
        if (const auto d=sync::decode(bad)) { ++kept; const auto again=sync::decode(sync::encode(*d)); CHECK(again && again->input==d->input && again->tick==d->tick); }
        (void)sync::decode(noise(r,300));
        if (const auto d=sync::Ticket::decode(damage(t.encode(),r))) (void)sync::accept(*d,t.version,t.numeric);
        (void)sync::Ticket::decode(noise(r,300));
        scene::WildNet::Settings s;
        if (const auto d=scene::WildNet::Settings::decode(damage(s.encode(),r))) CHECK(d->players>=2 && d->players<=scene::WildNet::kMaxPlayers && d->densityPermille>0);
    }
    { sync::Lockstep lock(3,0); feed(lock,r,rounds*20); }
    { sync::Rollback lock(3,0); feed(lock,r,rounds*20); }
    // An input ages from now: one for years ahead is not kept.
    sync::Lockstep lock(2,0);
    sync::Message late; late.peer=1; late.tick=sync::kMaxAhead+1;
    CHECK(!lock.receive(sync::encode(late)));
    // More commands than the wire carries: we step the same input the others get.
    sync::Input many; many.commands.resize(300); many.acts.resize(300);
    const auto sent=sync::decode(lock.submit(many));
    CHECK(sent && lock.pending().at(sent->tick).at(0)==sent->input && sent->input.commands.size()==sync::kMaxCommands);
    std::printf("  messages: %d rounds, %d damaged ones still readable\n",rounds*20,kept);
}

// A joiner given a damaged snapshot refuses it and keeps the world it had, whoever made the bytes:
// the digest inside is made to match half of the time, as a hostile host would.
void joins(const netplay::Planet& planet,const sync::Ticket& t,Rng& r,int rounds) {
    auto host=planet.build(t), guest=planet.build(t);
    for (int k=0;k<200;++k) host->step();
    sync::LivingSim hs{*host}, gs{*guest};
    sync::Lockstep a(3,0);
    sync::Rollback c(3,0);
    const auto first=a.snapshot(hs), second=c.snapshot(hs);
    const auto before=guest->digest();
    const auto blank=guest->snapshot();
    int joined=0;
    for (int k=0;k<rounds;++k) {
        const bool roll=k&1;
        const auto bad=damage(roll ? second : first,r);
        bool ok=false;
        if (roll) { sync::Rollback l(3,1); ok=l.join(gs,bad); }
        else { sync::Lockstep l(3,1); ok=l.join(gs,bad); }
        if (ok) { ++joined; CHECK(guest->digest()==host->digest()); CHECK(guest->restore(blank)); }
        CHECK(guest->digest()==before);
    }
    sync::Lockstep l(3,1);
    CHECK(l.join(gs,first) && guest->digest()==host->digest());
    std::printf("  joins: %d damaged snapshots, %d harmless, the world kept after every refusal\n",rounds,joined);
}

// A world whose player was sent far away or to nowhere goes on.
void players(const netplay::Planet& planet,const sync::Ticket& t) {
    auto w=planet.build(t);
    for (float v:{1e30f,-1e30f,INFINITY,-INFINITY,NAN,2.0e6f}) {
        living::Player p; p.x=v; p.z=v; p.y=v; p.vx=v; p.vz=v; p.health=v; p.massKg=v; p.legM=v;
        w->setPlayer(p);
        for (int k=0;k<20;++k) w->step();
        CHECK(w->valid() && std::isfinite(w->player().x) && w->restore(w->snapshot()));
    }
}

// ---------------------------------------------------------------- links
void links(Rng& r) {
    netplay::NetInit net; (void)net;
    for (int k=0;k<12;++k) {
        netplay::Listener listen(0);
        auto out=netplay::Link::connect("127.0.0.1",listen.port());
        auto in=listen.accept();
        const Bytes hello={1,2,3};
        out.send(hello);
        CHECK(in.receive(2000)==std::vector<Bytes>{hello});
        // A length of gigabytes: the link hangs up instead of waiting with the bytes piling up.
        const std::uint32_t n=k<6 ? 0xffffffffu-std::uint32_t(k) : netplay::kMaxFrame+1+std::uint32_t(r.below(1000));
        Bytes raw(4);
        for (int i=0;i<4;++i) raw[std::size_t(i)]=std::uint8_t(n>>(8*i));
        out.sendRaw(raw);
        for (int i=0;i<100 && in.open();++i) in.receive(20);
        CHECK(!in.open());
    }
    std::printf("  links: absurd frame lengths end the connection\n");
}

// ---------------------------------------------------------------- world codes
std::string pack(const std::string& bytes) {   // as studio::code::encode does, with a valid checksum
    std::string all=bytes;
    const auto sum=studio::code::checksum(bytes);
    all.push_back(char(sum>>8)); all.push_back(char(sum&0xff));
    std::string text=studio::code::prefix;
    std::uint32_t buffer=0; int bits=0;
    for (unsigned char c:all) { buffer=(buffer<<8)|c; bits+=8; while (bits>=5) { text.push_back(studio::code::alphabet[(buffer>>(bits-5))&31]); bits-=5; } }
    if (bits) text.push_back(studio::code::alphabet[(buffer<<(5-bits))&31]);
    return text;
}
void codes(Rng& r,int rounds) {
    using plugins::json::Value;
    int read=0, refused=0;
    auto tryIt=[&](const std::string& text) {
        try {
            const auto request=studio::code::decode(text);
            ++read;
            // A request that was read is a request that can be written and read again.
            const auto code=studio::code::encode(request);
            CHECK(studio::code::encode(studio::code::decode(code))==code);
        } catch (const std::invalid_argument&) { ++refused; }
    };
    Bytes good={1,1,0,2,1,3,64,4,0x91,0x4e,0x10,0xd0,0x0f,0x40,1,3,5,1,0,0,0x41,10,9,0x0b,0x41,20,17,2};
    { const auto v=studio::code::decode(pack(std::string(good.begin(),good.end()))); CHECK(v.isObject() && v.find("preset") && v.find("interventions")); }
    for (int k=0;k<rounds*50;++k) {
        const auto b=k%4 ? damage(good,r) : noise(r,60);
        std::string s(b.begin(),b.end());
        if (k%4==0 && !s.empty()) s[0]=1;
        tryIt(pack(s));
        std::string text=pack(std::string(good.begin(),good.end()));
        for (auto n=1+r.below(3);n--;) text[r.below(text.size())]=char(r.next());
        tryIt(text);
    }
    tryIt(""); tryIt("G1-"); tryIt(std::string(100000,'Z')); tryIt("G1-"+std::string(100000,'0'));
    CHECK(read>0 && refused>0);
    std::printf("  world codes: %d read, %d refused\n",read,refused);
}
} // namespace

int main(int argc,char** argv) {
    try {
        const int rounds=argc>1 ? std::max(std::atoi(argv[1]),1) : 400;
        Rng r{argc>2 ? std::strtoull(argv[2],nullptr,10) : 20261224ULL};
        sync::Ticket t;
        t.version="hostile"; t.numeric=AIVERSE_NUMERIC_FLOAT; t.world=netplay::kWorld; t.seed=17; t.peers=3;
        codes(r,rounds);
        links(r);
        messages(t,r,rounds);
        const netplay::Planet planet(t);
        players(planet,t);
        joins(planet,t,r,rounds);
        snapshots(planet,t,r,rounds);
        std::printf("hostile bytes: ok\n");
        return 0;
    } catch (const std::exception& e) { std::cerr<<"FAIL "<<e.what()<<"\n"; return 1; }
}
