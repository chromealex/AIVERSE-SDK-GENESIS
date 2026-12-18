// Multiplayer lockstep checks (src/Sync.h) on the demo planet's living world, headless, both
// numeric modes: ticket and message wire format, three peers over a lossy-order network with
// latency stay identical to a reference world fed the same inputs, a peer that drifts by one
// millimetre is caught at the next digest exchange, a fresh process catches up by replay, and a
// peer that drops out rejoins from a snapshot of another peer's world, and the same session under
// rollback (prediction, stepping again on late inputs) ends in the same world.
// Writes the reference world's digest trace (argv[1]) for the cross-platform comparison.
#include "Sync.h"
#include "DetMath.h"
#include "Planet.h"
#include "engine/platform/Plugins.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <deque>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

using namespace aiverse;
using namespace aiverse::genesis;
using namespace aiverse::genesis::scene;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#test); } while(false)

using netplay::kWorld;
using netplay::Planet;
using netplay::Script;

namespace {
std::uint64_t splitmix(std::uint64_t& s) {
    std::uint64_t z=(s+=0x9e3779b97f4a7c15ULL);
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL; z=(z^(z>>27))*0x94d049bb133111ebULL; return z^(z>>31);
}

// One peer: its own copy of the world, a lockstep scheduler and (peer 0) the player's script.
struct Peer {
    std::unique_ptr<living::World> world;
    sync::Lockstep lock;
    Script script;
    float driftMm=0; std::int64_t driftFrom=-1;   // test hook: a peer whose input decoding drifts
    Peer(std::unique_ptr<living::World> w,std::uint32_t peers,std::uint32_t self) : world(std::move(w)), lock(peers,self) {
        script.start(*world,self);
    }
    struct Sim {
        Peer& peer;
        sync::LivingSim inner;
        void apply(std::uint32_t p,const sync::Input& in) {
            auto copy=in;
            if (peer.driftFrom>=0 && peer.world->tick()>=peer.driftFrom) copy.xMm+=std::int32_t(peer.driftMm);
            inner.apply(p,copy);
        }
        void step() { inner.step(); }
        std::uint64_t digest() const { return inner.digest(); }
        sync::Bytes snapshot() const { return inner.snapshot(); }
        bool restore(const sync::Bytes& b) { return inner.restore(b); }
    };
    sync::Input input() { return script.next(*world); }
};

// Messages in flight: delivered after a seeded latency of 0..5 frames, so they reorder.
struct Network {
    struct Packet { int at; std::uint32_t to; sync::Bytes bytes; };
    std::deque<Packet> flight;
    std::uint64_t rng=99;
    std::size_t sent=0, bytes=0;
    void broadcast(std::uint32_t from,std::uint32_t peers,const sync::Bytes& b,int now) {
        for (std::uint32_t to=0;to<peers;++to) if (to!=from) {
            flight.push_back({now+int(splitmix(rng)%6),to,b});
            ++sent; bytes+=b.size();
            if (splitmix(rng)%10==0) flight.push_back({now+int(splitmix(rng)%8),to,b});   // duplicate
        }
    }
    template<class F> void deliver(int now,F&& f) {
        for (std::size_t i=0;i<flight.size();) {
            if (flight[i].at<=now) { f(flight[i].to,flight[i].bytes); flight.erase(flight.begin()+std::ptrdiff_t(i)); }
            else ++i;
        }
    }
};

void wire(const sync::Ticket& t) {
    const auto back=sync::Ticket::decode(t.encode());
    CHECK(back && back->encode()==t.encode() && back->digest()==t.digest());
    auto cut=t.encode(); cut.pop_back();
    CHECK(!sync::Ticket::decode(cut));
    CHECK(sync::accept(t,t.version,t.numeric).empty());
    CHECK(!sync::accept(t,"0.0.0",t.numeric).empty());
    CHECK(!sync::accept(t,t.version,1-t.numeric).empty());
    sync::Message m; m.peer=2; m.tick=1234;
    m.input.xMm=-15; m.input.vzMm=1400; m.input.crouch=true;
    m.input.commands.push_back({living::CommandKind::pack,living::Order::guard,2500,-12000});
    const auto b=sync::encode(m);
    const auto d=sync::decode(b);
    CHECK(d && d->peer==2 && d->tick==1234 && d->input==m.input);
    for (std::size_t n=0;n<b.size();++n) CHECK(!sync::decode(sync::Bytes(b.begin(),b.begin()+std::ptrdiff_t(n))));
    auto bad=b; bad[0]=7;
    CHECK(!sync::decode(bad));
    // Quantisation: a float position becomes the same millimetres on every peer.
    living::Player p; p.x=12.3456f; p.z=-0.0004f; p.vx=1.25f;
    const auto q=sync::Input::of(p);
    CHECK(q.xMm==12346 && q.zMm==0 && q.vxMm==1250);
    std::printf("  wire: ticket %zu bytes, input message %zu bytes\n",t.encode().size(),b.size());
}

struct Run { std::vector<std::uint64_t> digests; std::optional<sync::Desync> desync[3]; std::size_t bytes=0; int frames=0;
             std::size_t snapshotBytes=0; double snapshotMs=0, restoreMs=0; };

// Three peers for `ticks` ticks; optionally peer 2 drifts by 1 mm from tick `driftFrom`, and
// peer 1 drops out at tick `rejoinAt`: once the network is quiet it comes back as a fresh
// process that restores peer 0's snapshot (no replay) and goes on from where its player stands.
Run session(const Planet& planet,const sync::Ticket& t,int ticks,std::int64_t driftFrom,
            living::World* reference,std::vector<std::map<std::uint32_t,sync::Input>>* log,int rejoinAt=-1) {
    std::vector<std::unique_ptr<Peer>> peers;
    for (std::uint32_t i=0;i<t.peers;++i) peers.push_back(std::make_unique<Peer>(planet.build(t),t.peers,i));
    if (driftFrom>=0) { peers[2]->driftMm=1; peers[2]->driftFrom=driftFrom; }
    Network net;
    Run run;
    int frame=0;
    while (true) {
        bool done=true;
        for (auto& p:peers) done=done && p->lock.tick()>=ticks;
        if (done) break;
        CHECK(frame<ticks*4);
        net.deliver(frame,[&](std::uint32_t to,const sync::Bytes& b) { CHECK(peers[to]->lock.receive(b)); });
        if (rejoinAt>=0) {
            bool paused=true;
            for (auto& p:peers) paused=paused && p->lock.tick()==rejoinAt;
            if (paused) {
                for (int k=0;k<10;++k) net.deliver(frame+k,[&](std::uint32_t to,const sync::Bytes& b) { CHECK(peers[to]->lock.receive(b)); });
                CHECK(net.flight.empty());
                Peer::Sim host{*peers[0],{*peers[0]->world}};
                const auto t0=std::chrono::steady_clock::now();
                const auto snap=peers[0]->lock.snapshot(host);
                const auto t1=std::chrono::steady_clock::now();
                auto fresh=std::make_unique<Peer>(planet.build(t),t.peers,1);
                Peer::Sim sim{*fresh,{*fresh->world}};
                CHECK(fresh->lock.join(sim,snap));
                const auto t2=std::chrono::steady_clock::now();
                CHECK(fresh->world->digest()==peers[1]->world->digest() && fresh->lock.tick()==rejoinAt);
                fresh->script.p=fresh->world->player(1);   // the player stands where the world has it
                auto cut=snap; cut.resize(cut.size()/2);
                {
                    auto spare=planet.build(t);
                    sync::LivingSim ss{*spare};
                    sync::Lockstep other(t.peers,1);
                    CHECK(!other.join(ss,cut));
                }
                peers[1]=std::move(fresh);
                run.snapshotBytes=snap.size();
                run.snapshotMs=std::chrono::duration<double,std::milli>(t1-t0).count();
                run.restoreMs=std::chrono::duration<double,std::milli>(t2-t1).count();
                rejoinAt=-1;
            }
        }
        for (std::uint32_t i=0;i<t.peers;++i) {
            auto& p=*peers[i];
            if (p.lock.tick()>=ticks || p.lock.tick()==rejoinAt) continue;
            Peer::Sim sim{p,{*p.world}};
            const auto digest=p.lock.advance(sim);
            if (!digest) continue;                       // waiting for a peer's input
            if (!digest->empty()) net.broadcast(i,t.peers,*digest,frame);
            net.broadcast(i,t.peers,p.lock.submit(p.input()),frame);
        }
        ++frame;
    }
    // Let the last digests arrive.
    for (int k=0;k<10;++k,++frame) net.deliver(frame,[&](std::uint32_t to,const sync::Bytes& b) { peers[to]->lock.receive(b); });
    for (int i=0;i<3;++i) run.desync[i]=peers[i]->lock.desync();
    run.bytes=net.bytes; run.frames=frame;
    for (auto& p:peers) run.digests.push_back(p->world->digest());
    if (reference) {
        // The reference world takes peer 0's stepped inputs directly, no network.
        sync::LivingSim sim{*reference};
        sync::Lockstep::replay(sim,peers[0]->lock.log());
        if (log) *log=peers[0]->lock.log();
        CHECK(reference->digest()==run.digests[0]);
    }
    return run;
}

struct RollbackRun { std::vector<std::uint64_t> digests; std::optional<sync::Desync> desync[3]; int frames=0;
                     std::int64_t rollbacks=0, resimulated=0; double frameMs=0;
                     std::int64_t rejoinTick=-1, hostAhead=0; std::size_t snapshotBytes=0; };

// The same three players under rollback (input delay 1, window 8) over the same network: no peer
// waits for late inputs; mispredicted ticks are stepped again. The confirmed log replays to the
// same world. With rejoinAt, peer 1 drops out when it reaches that tick; the others run on until
// their prediction window is full and the network is quiet, then a fresh process restores peer
// 0's confirmed world (taken while peer 0 is ahead on predictions) and the session finishes.
RollbackRun rollbackSession(const Planet& planet,const sync::Ticket& t,int ticks,living::World& reference,int rejoinAt=-1) {
    struct RPeer {
        std::unique_ptr<living::World> world;
        sync::Rollback lock;
        Script script;
        RPeer(std::unique_ptr<living::World> w,std::uint32_t peers,std::uint32_t self) : world(std::move(w)), lock(peers,self,1,15,8) { script.start(*world,self); }
    };
    std::vector<std::unique_ptr<RPeer>> peers;
    for (std::uint32_t i=0;i<t.peers;++i) peers.push_back(std::make_unique<RPeer>(planet.build(t),t.peers,i));
    Network net;
    RollbackRun run;
    int frame=0;
    const auto t0=std::chrono::steady_clock::now();
    bool gone=false;
    auto receive=[&](std::uint32_t to,const sync::Bytes& b) { if (!(gone && to==1)) CHECK(peers[to]->lock.receive(b)); };
    while (true) {
        bool done=!gone;
        for (auto& p:peers) done=done && p->lock.confirmed()>=ticks;
        if (done) break;
        CHECK(frame<ticks*3);
        net.deliver(frame,receive);
        if (rejoinAt>=0 && !gone && peers[1]->lock.tick()>=rejoinAt) gone=true;
        if (gone && net.flight.empty()) {
            auto& host=*peers[0];
            sync::LivingSim hs{*host.world};
            const auto before=host.world->digest();
            const auto snap=host.lock.snapshot(hs);
            CHECK(host.world->digest()==before);   // the predicted world is put back
            for (auto& d:host.lock.takeDigests()) net.broadcast(0,t.peers,d,frame);
            run.hostAhead=host.lock.tick()-host.lock.confirmed();
            auto fresh=std::make_unique<RPeer>(planet.build(t),t.peers,1);
            sync::LivingSim fs{*fresh->world};
            CHECK(fresh->lock.join(fs,snap));
            CHECK(fresh->lock.tick()==host.lock.confirmed() && fresh->lock.base()==fresh->lock.tick());
            auto cut=snap; cut.pop_back();
            auto spare=planet.build(t);
            sync::LivingSim ss{*spare};
            sync::Rollback other(t.peers,1,1,15,8);
            CHECK(!other.join(ss,cut));
            run.rejoinTick=fresh->lock.tick(); run.snapshotBytes=snap.size();
            fresh->script.start(*fresh->world,1);
            fresh->script.p=fresh->world->player(1);   // the player stands where the world has it
            peers[1]=std::move(fresh);
            gone=false; rejoinAt=-1;
        }
        for (std::uint32_t i=0;i<t.peers;++i) {
            if (gone && i==1) continue;
            auto& p=*peers[i];
            sync::LivingSim sim{*p.world};
            if (p.lock.tick()>=ticks) { for (auto& d:p.lock.settle(sim)) net.broadcast(i,t.peers,d,frame); continue; }
            while (p.lock.owes()) net.broadcast(i,t.peers,p.lock.submit(p.script.next(*p.world)),frame);   // after a rejoin
            const auto out=p.lock.advance(sim);
            if (!out) continue;
            for (auto& d:*out) net.broadcast(i,t.peers,d,frame);
            net.broadcast(i,t.peers,p.lock.submit(p.script.next(*p.world)),frame);
        }
        ++frame;
    }
    run.frameMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count()/frame/t.peers;
    for (int k=0;k<10;++k,++frame) net.deliver(frame,[&](std::uint32_t to,const sync::Bytes& b) { peers[to]->lock.receive(b); });
    for (int i=0;i<3;++i) run.desync[i]=peers[i]->lock.desync();
    for (auto& p:peers) { run.digests.push_back(p->world->digest()); run.rollbacks+=p->lock.rollbacks(); run.resimulated+=p->lock.resimulated(); }
    run.frames=frame;
    CHECK(int(peers[0]->lock.log().size())==ticks);
    CHECK(peers[1]->lock.base()+std::int64_t(peers[1]->lock.log().size())==peers[1]->lock.confirmed());
    sync::LivingSim sim{reference};
    sync::Lockstep::replay(sim,peers[0]->lock.log());
    return run;
}
} // namespace

int main(int argc,char** argv) {
    try {
        sync::Ticket t;
        t.version="sync-check"; t.numeric=AIVERSE_NUMERIC_FLOAT; t.world=kWorld; t.seed=17; t.peers=3;
        wire(t);
        const Planet planet(*sync::Ticket::decode(t.encode()));   // a joiner builds from bytes alone
        const int ticks=1800;
        auto reference=planet.build(t);
        std::vector<std::map<std::uint32_t,sync::Input>> log;
        const auto ok=session(planet,t,ticks,-1,reference.get(),&log);
        CHECK(ok.digests[0]==ok.digests[1] && ok.digests[1]==ok.digests[2]);
        CHECK(ok.digests[0]==reference->digest());
        for (int i=0;i<3;++i) CHECK(!ok.desync[i]);
        const auto st=reference->stats();
        std::printf("  3 peers, %d ticks in %d frames, %zu bytes sent (%.0f B/s per peer), digest %016llx\n",
            ticks,ok.frames,ok.bytes,double(ok.bytes)/3/(ticks*living::World::kDt),(unsigned long long)ok.digests[0]);
        std::printf("  world: %lld animals, %lld agents, %lld tamed, %lld kills\n",(long long)st.animals,(long long)st.agents,
            (long long)st.tamed,(long long)st.kills);
        CHECK(st.agents>0 && st.animals>100);
        int fed=0, fled=0, rest=0;
        for (auto& e:reference->takeEvents()) (e.kind==living::EventKind::fed ? fed : e.kind==living::EventKind::fled ? fled : rest)++;
        std::printf("  events: %d fed, %d fled, %d other\n",fed,fled,rest);
        CHECK(fled+rest>0);   // animals reacted to the players
        CHECK(reference->players()==3 && !reference->player(2).active);
        CHECK(dmath::hypot(reference->player(1).x-reference->player(0).x,reference->player(1).z-reference->player(0).z)>50);
        // The session actually did something: the player moved and fed or struck animals.
        CHECK(reference->player().x!=0 || reference->player().z!=0);
        // A fresh process catches up from the input log alone.
        auto late=planet.build(t);
        sync::LivingSim lateSim{*late};
        sync::Lockstep::replay(lateSim,log);
        CHECK(late->digest()==reference->digest() && late->tick()==ticks);
        // Peer 1 drops out at tick 900 and rejoins from peer 0's snapshot: the session ends the
        // same as a reference world fed peer 0's inputs.
        {
            auto ref=planet.build(t);
            const auto rj=session(planet,t,ticks,-1,ref.get(),nullptr,900);
            CHECK(rj.digests[0]==rj.digests[1] && rj.digests[1]==rj.digests[2] && rj.digests[0]==ref->digest());
            for (int i=0;i<3;++i) CHECK(!rj.desync[i]);
            CHECK(rj.snapshotBytes>0);
            std::printf("  rejoin at tick 900 from a %zu-byte snapshot (taken in %.1f ms, restored in %.1f ms), digest %016llx\n",
                rj.snapshotBytes,rj.snapshotMs,rj.restoreMs,(unsigned long long)rj.digests[0]);
        }
        // Rollback: same players, input delay 1 instead of 3, nobody waits.
        {
            auto ref=planet.build(t);
            const auto rb=rollbackSession(planet,t,ticks,*ref);
            CHECK(rb.digests[0]==rb.digests[1] && rb.digests[1]==rb.digests[2] && rb.digests[0]==ref->digest());
            for (int i=0;i<3;++i) CHECK(!rb.desync[i]);
            CHECK(rb.rollbacks>0 && rb.frames<ticks+40);
            std::printf("  rollback: %d ticks in %d frames (lockstep %d), %lld rollbacks, %lld ticks stepped again, %.2f ms per peer frame\n",
                ticks,rb.frames,ok.frames,(long long)rb.rollbacks,(long long)rb.resimulated,rb.frameMs);
        }
        // Rollback with a rejoin: peer 1 drops out at tick 900 and a fresh process restores peer
        // 0's confirmed world while peer 0 runs ahead on predictions.
        {
            auto ref=planet.build(t);
            const auto rb=rollbackSession(planet,t,ticks,*ref,900);
            CHECK(rb.digests[0]==rb.digests[1] && rb.digests[1]==rb.digests[2] && rb.digests[0]==ref->digest());
            for (int i=0;i<3;++i) CHECK(!rb.desync[i]);
            CHECK(rb.rejoinTick>=890 && rb.rejoinTick<=910 && rb.hostAhead>0 && rb.snapshotBytes>0);
            std::printf("  rollback rejoin at confirmed tick %lld (host %lld ticks ahead) from a %zu-byte snapshot, digest %016llx\n",
                (long long)rb.rejoinTick,(long long)rb.hostAhead,rb.snapshotBytes,(unsigned long long)rb.digests[0]);
        }
        // Snapshot round trip: a restored world writes the same bytes and steps the same.
        {
            auto a=planet.build(t), b=planet.build(t);
            sync::LivingSim sa{*a};
            sync::Lockstep::replay(sa,std::vector<std::map<std::uint32_t,sync::Input>>(log.begin(),log.begin()+1200));
            const auto bytes=a->snapshot();
            CHECK(b->restore(bytes) && b->snapshot()==bytes && b->digest()==a->digest());
            sync::LivingSim sb{*b};
            for (std::size_t k=1200;k<log.size();++k) {
                for (const auto& [p,in]:log[k]) { sa.apply(p,in); sb.apply(p,in); }
                sa.step(); sb.step();
                CHECK(a->digest()==b->digest());
            }
            CHECK(a->digest()==reference->digest());
        }
        // A different seed is a different world.
        auto other=sync::Ticket::decode(t.encode()); other->seed=18;
        auto o=planet.build(*other);
        CHECK(o->digest()!=planet.build(t)->digest());
        // A peer that drifts by one millimetre from tick 700 is caught at the next exchange (705).
        const auto bad=session(planet,t,900,700,nullptr,nullptr);
        CHECK(bad.desync[0] && bad.desync[1] && bad.desync[2]);
        CHECK(bad.desync[0]->tick==705 && bad.desync[0]->peer==2);
        CHECK(bad.desync[2]->tick==705);
        std::printf("  drift of 1 mm at tick 700 detected at tick %lld by every peer\n",(long long)bad.desync[0]->tick);
        // Digest trace of the reference session for the cross-platform comparison.
        if (argc>1) {
            auto w=planet.build(t);
            sync::LivingSim sim{*w};
            std::ofstream out(argv[1]);
            for (std::size_t k=0;k<log.size();++k) {
                for (const auto& [p,in]:log[k]) sim.apply(p,in);
                sim.step();
                if ((k+1)%30==0) { char line[64]; std::snprintf(line,sizeof line,"%zu %016llx\n",k+1,(unsigned long long)w->digest()); out<<line; }
            }
        }
        std::cout<<"sync ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"sync: "<<e.what()<<"\n";
        return 1;
    }
}
