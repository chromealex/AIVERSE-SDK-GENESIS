// The genesis_wild session layer (examples/scene/WildNet.h) without a window: a host and two
// clients in one process over real loopback sockets. Lockstep: three players, the third drops out
// at tick 300 and a new process takes its slot from the host's snapshot; all worlds agree at the
// end. Rollback: three players, a fourth is turned away while all are in, the third drops out at
// tick 300 and a new process takes its slot from the host's confirmed world; the settled worlds
// agree. In both, the host stops reading at tick 450 and then leaves: player 2 takes over, player 3 follows, a new
// process takes the old host's slot and all worlds agree at tick 600. Both sessions
// run the realm (weather, fire, villages): players set fires and plant through their inputs.
#include "Planet.h"
#include "RealmSetup.h"
#include "WildNet.h"
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

using namespace aiverse;
using namespace aiverse::genesis;
using netplay::Planet;
using netplay::Script;
using scene::WildNet;
using I=std::int64_t;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#test); } while(false)

namespace {

struct Player {
    WildNet net;
    std::unique_ptr<living::World> world;
    std::unique_ptr<realm::Realm> realm;
    Script script;
    sync::RealmSim sim() { return sync::RealmSim{*realm}; }
};

sync::Ticket ticket() {
    sync::Ticket t; t.world=netplay::kWorld; t.seed=WildNet::kSeed; return t;
}

void warm(const Planet& planet,Player& p,int steps,bool visual=true) {
    // Only the joining client asks for natal biomes. Joining mid-game and
    // rolling back must be compatible with a headless host.
    std::shared_ptr<const biome::Atlas> atlas;
    const auto ground=scene::forageGround(planet.spec,visual ? &atlas : nullptr);
    CHECK(bool(ground.biome)==visual);
    p.world=std::make_unique<living::World>(scene::wildConfig(planet.spec),
        scene::wildSpecies(planet.spec,planet.lines),scene::cachedGround(ground),WildNet::kSeed);
    p.realm=scene::buildRealm(planet.spec,*p.world,450,"auto").realm;
    for (int i=0;i<steps;++i) p.realm->step();
}
void pump(Player& p) { auto s=p.sim(); p.net.pump(s); }

// Connect a client to the host and run its handshake while the host keeps pumping.
std::unique_ptr<Player> join(const Planet& planet,Player& host,int port,int warmSteps) {
    auto p=std::make_unique<Player>();
    const std::string spec="join:"+std::to_string(port);
    p->net.configure(spec.c_str());
    CHECK(p->net.connect());
    std::optional<std::string> world;
    for (int k=0;k<20000 && p->net.on() && !world;++k) { pump(host); world=p->net.handshake(1); }
    if (!world) return p;
    CHECK(*world==netplay::kWorld);
    CHECK(p->net.settings().realm && p->net.settings().latitude==450);
    warm(planet,*p,warmSteps);   // a different warm-up on purpose: the snapshot replaces it
    { auto s=p->sim(); CHECK(p->net.begin(s)); }
    p->script.start(*p->world,std::uint32_t(p->net.self()));
    return p;
}

// lag: the host reads its sockets and steps only every 4th frame (a slow machine), so
// under rollback the others step ahead on predictions and roll back when its inputs come.
void stepAll(std::vector<Player*>& all,std::int64_t until,int& frames,bool lag=false) {
    for (bool done=false;!done;++frames) {
        CHECK(frames<200000);
        done=true;
        for (auto* p:all) {
            if (p->net.tick()>=until) continue;
            done=false;
            if (lag && p==all.front() && frames%4!=0) continue;
            pump(*p);
            const auto in=p->script.next(*p->world);
            for (const auto& c:in.commands) { living::Command lc; lc.kind=c.kind; lc.order=c.order; lc.reachM=float(c.reachMm)*.001f; p->net.command(lc); }
            // Realm actions through the inputs: player 2 sets a fire at tick 120, player 1 plants at 200.
            const auto t=p->net.tick();
            const auto me=in.player();
            if (p->net.self()==1 && t==120) p->net.act({realm::ActionKind::burn,0,me.x+8,me.z,0});
            if (p->net.self()==0 && t==200) p->net.act({realm::ActionKind::plant,0,me.x,me.z,30});
            auto s=p->sim();
            p->net.step(s,me);
        }
    }
}

std::uint64_t session(const Planet& planet,bool rollback) {
    auto first=std::make_unique<Player>();
    Player& host=*first;
    host.net.configure("host:0:3");
    WildNet::Settings s; s.densityPermille=1000; s.simTier=1; s.rollback=rollback; s.realm=true; s.latitude=450;
    CHECK(host.net.openHost(netplay::kWorld,s));
    CHECK(host.net.players()==3 && host.net.rollback()==rollback);
    warm(planet,host,30,false);
    { auto sm=host.sim(); CHECK(host.net.begin(sm)); }
    host.script.start(*host.world,0);
    const int port=host.net.port();
    // Rollback waits for everyone before anybody steps: the first client's handshake ends only
    // when the second is in, so both connect before either finishes.
    std::unique_ptr<Player> a, b;
    if (rollback) {
        auto pa=std::make_unique<Player>(), pb=std::make_unique<Player>();
        const std::string spec="join:"+std::to_string(port);
        pa->net.configure(spec.c_str()); pb->net.configure(spec.c_str());
        CHECK(pa->net.connect() && pb->net.connect());
        std::optional<std::string> wa, wb;
        for (int k=0;k<20000 && !(wa && wb);++k) { pump(host); if (!wa) wa=pa->net.handshake(1); if (!wb) wb=pb->net.handshake(1); }
        CHECK(wa && wb);
        // The session starts at tick 0: everyone warms up exactly like the host.
        for (auto* p:{pa.get(),pb.get()}) { warm(planet,*p,30); auto sm=p->sim(); CHECK(p->net.begin(sm)); p->script.start(*p->world,std::uint32_t(p->net.self())); }
        a=std::move(pa); b=std::move(pb);
        // A fourth player is turned away.
        auto extra=std::make_unique<Player>();
        extra->net.configure(spec.c_str());
        CHECK(extra->net.connect());
        for (int k=0;k<200 && extra->net.on();++k) { pump(host); extra->net.handshake(1); }
        CHECK(!extra->net.on());
    } else {
        a=join(planet,host,port,10);
        b=join(planet,host,port,50);
        CHECK(a->world && b->world);
    }
    CHECK(a->net.self()==1 && b->net.self()==2);
    std::vector<Player*> all{&host,a.get(),b.get()};
    int frames=0;
    stepAll(all,300,frames,rollback);
    // Player 3 drops out; a new process takes the slot from the host's snapshot (rollback: the
    // confirmed world, so the newcomer starts at or before tick 300 and catches up).
    b.reset();
    for (int k=0;k<50;++k) pump(host);
    if (rollback) {
        // The others step on, predicting player 3, until the prediction window is used up.
        std::vector<Player*> two{&host,a.get()};
        stepAll(two,305,frames);
        CHECK(host.net.tick()==305 && host.net.confirmed()<=301);
    }
    b=join(planet,host,port,70);
    CHECK(b->world && b->net.self()==2);
    const auto rejoined=b->net.tick();
    CHECK(rejoined>0 && rejoined<=301 && (!rollback || rejoined==host.net.confirmed()));
    all={&host,a.get(),b.get()};
    stepAll(all,450,frames,rollback);
    // The host stops reading its sockets: inputs players 2 and 3 send from now on reach only the
    // host that is about to leave, so the session goes on only if they swap what they hold.
    for (int k=0;k<300;++k) for (auto* p:{a.get(),b.get()}) {
        pump(*p);
        auto sm=p->sim();
        p->net.step(sm,p->script.next(*p->world).player());
    }
    const auto stalled=std::min(a->net.tick(),b->net.tick());
    CHECK(stalled>450);
    // The host leaves. Player 2, the lowest slot in the roster, hosts on its spare port; player 3
    // follows; both swap the inputs they hold. A new process then takes the old host's slot.
    const auto hostBytes=host.net.sentBytes();
    first.reset();
    for (int k=0;k<20000 && !(a->net.migrations()==1 && a->net.connected()==1 && b->net.migrations()==1);++k) { pump(*a); pump(*b); }
    CHECK(a->net.role()==WildNet::Role::host && a->net.migrations()==1 && b->net.migrations()==1);
    CHECK(a->net.connected()==1 && b->net.connected()==1);
    auto c=join(planet,*a,a->net.port(),20);
    CHECK(c->world && c->net.self()==0 && c->net.tick()<=a->net.tick());
    const auto took=c->net.tick();
    all={a.get(),b.get(),c.get()};
    stepAll(all,600,frames,rollback);
    if (rollback) {
        for (int k=0;k<20000;++k) {
            bool done=true;
            for (auto* p:all) { pump(*p); auto sm=p->sim(); p->net.settle(sm); done=done && p->net.confirmed()>=600; }
            if (done) break;
        }
        for (auto* p:all) CHECK(p->net.confirmed()>=600);
    }
    for (int k=0;k<200;++k) for (auto* p:all) pump(*p);   // last digests
    for (auto* p:all) CHECK(!p->net.desync());
    const auto d=a->realm->digest();
    CHECK(b->realm->digest()==d && c->realm->digest()==d);
    CHECK(a->world->players()==3);
    // The fire and the planting went through: the realm booked them where they were set.
    I fires=0, planted=0;
    for (const auto& [k,l]:a->realm->ledger()) { fires+=l.playerFires; planted+=l.planted; }
    CHECK(fires>0 && planted>0);
    if (rollback) CHECK(b->net.rollbacks()+c->net.rollbacks()>0);
    std::printf("  %s: 3 players over loopback, %d frames, first host sent %zu bytes, the host stopped reading at tick 450, players 2 and 3 stalled at %lld, the host left, player 2 took over, "
        "a new player 1 joined at tick %lld, rollbacks %lld/%lld/%lld, player fires %lld, planted %lld, realm digest %016llx\n",
        rollback ? "rollback (player 3 rejoined)" : "lockstep (player 3 rejoined at tick 300)",frames,hostBytes,(long long)stalled,(long long)took,
        (long long)a->net.rollbacks(),(long long)b->net.rollbacks(),(long long)c->net.rollbacks(),(long long)fires,(long long)planted,(unsigned long long)d);
    return d;
}
} // namespace

// A tidally locked planet's realm stands on the warm day side unless a latitude is asked for.
void lockedPlace(const Planet& planet) {
    auto spec=planet.spec;
    spec.environment.locked=1;
    biome::Planet p;
    p.env=spec.environment;
    const auto at=biome::atlas(p);
    const auto here=[&](I asked) { return scene::placeBiome(at,int(atlaspick::placeLatitude(asked,true))); };
    const int day=here(atlaspick::kAnyLatitude), night=here(450);
    CHECK(day>=0 && at.biomes[std::size_t(day)].latMeanTenths<0);
    CHECK(night<0 || at.biomes[std::size_t(day)].meanMilliC>at.biomes[std::size_t(night)].meanMilliC);
}

int main() {
    try {
        netplay::NetInit init;
        auto host=ticket();
        host.numeric=AIVERSE_NUMERIC_FLOAT;
        host.version="genesis-wild-3";   // before regional herd selection
        CHECK(!sync::accept(host,WildNet::version(),AIVERSE_NUMERIC_FLOAT).empty());
        host.version="genesis-wild-4";   // before the hello with a spare port (host migration)
        CHECK(!sync::accept(host,WildNet::version(),AIVERSE_NUMERIC_FLOAT).empty());
        host.version="genesis-wild-5";   // before the day side as a locked planet's default place
        CHECK(!sync::accept(host,WildNet::version(),AIVERSE_NUMERIC_FLOAT).empty());
        host.version=WildNet::version();
        CHECK(sync::accept(host,WildNet::version(),AIVERSE_NUMERIC_FLOAT).empty());
        const Planet planet(host);
        lockedPlace(planet);
        session(planet,false);
        session(planet,true);
        std::cout<<"wildnet ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"wildnet: "<<e.what()<<"\n";
        return 1;
    }
}
