// The genesis_wild session layer (examples/scene/WildNet.h) without a window: a host and two
// clients in one process over real loopback sockets. Lockstep: three players, the third drops out
// at tick 300 and a new process takes its slot from the host's snapshot; all worlds agree at the
// end. Rollback: three players, a fourth is turned away, the settled worlds agree.
#include "Planet.h"
#include "WildNet.h"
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
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#test); } while(false)

namespace {

struct Player {
    WildNet net;
    std::unique_ptr<living::World> world;
    Script script;
    bool spare=false;   // the turned-away fourth player
};

sync::Ticket ticket() {
    sync::Ticket t; t.world=netplay::kWorld; t.seed=WildNet::kSeed; return t;
}

std::unique_ptr<living::World> warm(const Planet& planet,int steps) {
    auto w=planet.build(ticket());
    for (int i=0;i<steps;++i) w->step();
    return w;
}

// Connect a client to the host and run its handshake while the host keeps pumping.
std::unique_ptr<Player> join(const Planet& planet,Player& host,int port,int warmSteps) {
    auto p=std::make_unique<Player>();
    const std::string spec="join:"+std::to_string(port);
    p->net.configure(spec.c_str());
    CHECK(p->net.connect());
    std::optional<std::string> world;
    for (int k=0;k<20000 && p->net.on() && !world;++k) { host.net.pump(*host.world); world=p->net.handshake(1); }
    if (!world) return p;
    CHECK(*world==netplay::kWorld);
    p->world=warm(planet,warmSteps);   // a different warm-up on purpose: the snapshot replaces it
    CHECK(p->net.begin(*p->world));
    p->script.start(*p->world,std::uint32_t(p->net.self()));
    return p;
}

void stepAll(std::vector<Player*>& all,std::int64_t until,int& frames) {
    for (bool done=false;!done;++frames) {
        CHECK(frames<200000);
        done=true;
        for (auto* p:all) {
            p->net.pump(*p->world);
            if (p->net.tick()>=until) continue;
            done=false;
            const auto in=p->script.next(*p->world);
            for (const auto& c:in.commands) { living::Command lc; lc.kind=c.kind; lc.order=c.order; lc.reachM=float(c.reachMm)*.001f; p->net.command(lc); }
            p->net.step(*p->world,in.player());
        }
    }
}

std::uint64_t session(const Planet& planet,bool rollback) {
    Player host;
    host.net.configure("host:0:3");
    WildNet::Settings s; s.densityPermille=1000; s.simTier=1; s.rollback=rollback;
    CHECK(host.net.openHost(netplay::kWorld,s));
    CHECK(host.net.players()==3 && host.net.rollback()==rollback);
    host.world=warm(planet,30);
    CHECK(host.net.begin(*host.world));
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
        for (int k=0;k<20000 && !(wa && wb);++k) { host.net.pump(*host.world); if (!wa) wa=pa->net.handshake(1); if (!wb) wb=pb->net.handshake(1); }
        CHECK(wa && wb);
        for (auto* p:{pa.get(),pb.get()}) { p->world=warm(planet,30); CHECK(p->net.begin(*p->world)); p->script.start(*p->world,std::uint32_t(p->net.self())); }
        a=std::move(pa); b=std::move(pb);
        // A fourth player is turned away.
        auto extra=std::make_unique<Player>();
        extra->net.configure(spec.c_str());
        CHECK(extra->net.connect());
        for (int k=0;k<200 && extra->net.on();++k) { host.net.pump(*host.world); extra->net.handshake(1); }
        CHECK(!extra->net.on());
    } else {
        a=join(planet,host,port,10);
        b=join(planet,host,port,50);
        CHECK(a->world && b->world);
    }
    CHECK(a->net.self()==1 && b->net.self()==2);
    std::vector<Player*> all{&host,a.get(),b.get()};
    int frames=0;
    if (!rollback) {
        stepAll(all,300,frames);
        // Player 3 drops out; a new process takes the slot from the host's snapshot.
        b.reset();
        for (int k=0;k<50;++k) host.net.pump(*host.world);
        b=join(planet,host,port,70);
        CHECK(b->world && b->net.self()==2);
        all={&host,a.get(),b.get()};
    }
    stepAll(all,600,frames);
    if (rollback) {
        for (int k=0;k<20000;++k) {
            bool done=true;
            for (auto* p:all) { p->net.pump(*p->world); p->net.settle(*p->world); done=done && p->net.confirmed()>=600; }
            if (done) break;
        }
        for (auto* p:all) CHECK(p->net.confirmed()>=600);
    }
    for (int k=0;k<200;++k) for (auto* p:all) p->net.pump(*p->world);   // last digests
    for (auto* p:all) CHECK(!p->net.desync());
    const auto d=host.world->digest();
    CHECK(a->world->digest()==d && b->world->digest()==d);
    CHECK(host.world->players()==3);
    std::printf("  %s: 3 players over loopback, %d frames, host sent %zu bytes, rollbacks %lld/%lld/%lld, digest %016llx\n",
        rollback ? "rollback" : "lockstep (player 3 rejoined at tick 300)",frames,host.net.sentBytes(),
        (long long)host.net.rollbacks(),(long long)a->net.rollbacks(),(long long)b->net.rollbacks(),(unsigned long long)d);
    return d;
}
} // namespace

int main() {
    try {
        netplay::NetInit init;
        const Planet planet(ticket());
        session(planet,false);
        session(planet,true);
        std::cout<<"wildnet ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"wildnet: "<<e.what()<<"\n";
        return 1;
    }
}
