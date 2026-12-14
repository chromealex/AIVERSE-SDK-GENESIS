// Two processes, one living world over a real socket (TCP on 127.0.0.1): the host sends the
// session ticket, both build the world from it alone and step it in lockstep (src/Sync.h) or
// under rollback, exchanging only quantised inputs and digests. A client that leaves can come
// back as a new process: the host sends it a snapshot of its world instead of the input log.
//
//   netplay host [--ticks N] [--rollback] [--port P]     prints "port P", waits for a client
//   netplay join PORT [--rollback] [--leave K]           --leave: drop out at tick K
//
// Each process prints "final TICK DIGEST" at the end; tests/netplay.py checks they agree.
// Headless on purpose: the window (genesis_wild) would take the same loop. Assumptions: two
// peers, one connection, loopback; the host is peer 0, the client peer 1; no reconnect for
// the host; rejoin only under lockstep.
#include "Planet.h"
#include "Api.h"
#include "Net.h"   // after the GENESIS headers: winsock pulls in windows.h macros
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <string>
#include <type_traits>

using namespace aiverse;
using namespace aiverse::genesis;
using namespace aiverse::genesis::netplay;

namespace {

enum Frame : std::uint8_t { kTicket='T', kStart='G', kSnapshot='S', kSync='M', kDone='D', kLeave='L' };

Bytes frame(Frame f,const Bytes& body) { Bytes b; b.reserve(body.size()+1); b.push_back(f); b.insert(b.end(),body.begin(),body.end()); return b; }
Bytes body(const Bytes& f) { return Bytes(f.begin()+1,f.end()); }

struct Options {
    bool host=false, rollback=false;
    int ticks=600, port=0, leave=-1;
};

sync::Ticket ticket(int ticks) {
    sync::Ticket t;
    t.version=std::string("netplay-")+api::sdkVersion;
    t.numeric=AIVERSE_NUMERIC_FLOAT;
    t.world=kWorld;
    t.seed=17;
    t.peers=2;
    (void)ticks;
    return t;
}

// The frames of a session, as one loop for both sides. Returns the final digest.
template<class Lock> std::uint64_t play(Link& link,Lock& lock,living::World& world,Script& script,const Options& o,
                                        Listener* rejoin,const sync::Ticket& t,std::vector<Bytes> early={}) {
    sync::LivingSim sim{world};
    bool doneSent=false, doneRecv=false, waiting=false;
    std::size_t sent=0;
    auto send=[&](Frame f,const Bytes& b) { link.send(frame(f,b)); sent+=b.size()+5; };
    const auto t0=std::chrono::steady_clock::now();
    while (true) {
        bool finished=false;
        if constexpr (std::is_same_v<Lock,sync::Rollback>) finished=lock.confirmed()>=o.ticks;
        else finished=lock.tick()>=o.ticks;
        if (finished && !doneSent) { send(kDone,{}); doneSent=true; }
        if (doneSent && doneRecv) break;
        if (o.leave>=0 && lock.tick()>=o.leave) {
            // Say so, stop sending, and wait for the host to close: nothing in flight is lost.
            send(kLeave,{});
            link.finishSending();
            while (link.open()) link.receive(5);
            std::printf("left %lld\n",(long long)lock.tick());
            std::fflush(stdout);
            std::exit(0);
        }
        auto frames=link.receive(waiting || finished ? 1 : 0);
        if (!early.empty()) { frames.insert(frames.begin(),early.begin(),early.end()); early.clear(); }
        for (const auto& f:frames) {
            if (f.empty()) continue;
            if (f[0]==kSync) { if (!lock.receive(body(f))) throw std::runtime_error("netplay: bad message from peer"); }
            else if (f[0]==kDone) doneRecv=true;
            else if (f[0]==kLeave) { link=Link(); break; }   // closes our end: the client may exit
        }
        if (!link.open()) {
            if (rejoin && !finished) {
                // The client left: wait for a new process, send it the ticket and our world.
                std::printf("client left at tick %lld, waiting\n",(long long)lock.tick());
                std::fflush(stdout);
                link=rejoin->accept();
                link.send(frame(kTicket,t.encode()));
                if constexpr (std::is_same_v<Lock,sync::Lockstep>) {
                    const auto snap=lock.snapshot(sim);
                    link.send(frame(kSnapshot,snap));
                    std::printf("rejoin: snapshot %zu bytes at tick %lld\n",snap.size(),(long long)lock.tick());
                    std::fflush(stdout);
                }
                continue;
            }
            if (doneSent && doneRecv) break;
            if (!doneRecv) throw std::runtime_error("netplay: peer closed the connection");
        }
        if (finished) {
            if constexpr (std::is_same_v<Lock,sync::Rollback>) for (auto& d:lock.settle(sim)) send(kSync,d);
            continue;
        }
        if constexpr (std::is_same_v<Lock,sync::Rollback>) {
            if (lock.tick()>=o.ticks) { for (auto& d:lock.settle(sim)) send(kSync,d); continue; }
            const auto out=lock.advance(sim);
            waiting=!out;
            if (!out) continue;
            for (auto& d:*out) send(kSync,d);
        } else {
            // After a join our earlier inputs may be used up: refill the delay window first.
            while (lock.owes()) send(kSync,lock.submit(script.next(world)));
            const auto d=lock.advance(sim);
            waiting=!d;
            if (!d) continue;
            if (!d->empty()) send(kSync,*d);
        }
        send(kSync,lock.submit(script.next(world)));
    }
    const double s=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
    if (lock.desync()) throw std::runtime_error("netplay: desync at tick "+std::to_string(lock.desync()->tick));
    std::printf("sent %zu bytes in %.2f s\n",sent,s);
    if constexpr (std::is_same_v<Lock,sync::Rollback>)
        std::printf("rollbacks %lld, ticks stepped again %lld\n",(long long)lock.rollbacks(),(long long)lock.resimulated());
    return world.digest();
}

int run(const Options& o,int argc,char** argv) {
    (void)argc; (void)argv;
    NetInit net;
    if (o.host) {
        Listener listener(o.port);
        std::printf("port %d\n",listener.port());
        std::fflush(stdout);
        const auto t=ticket(o.ticks);
        const Planet planet(t);
        auto world=planet.build(t);
        Link link=listener.accept();
        link.send(frame(kTicket,t.encode()));
        link.send(frame(kStart,{}));
        Script script; script.start(*world,0);
        std::uint64_t d=0;
        if (o.rollback) { sync::Rollback lock(2,0,1,15,8); d=play(link,lock,*world,script,o,nullptr,t); }
        else { sync::Lockstep lock(2,0); d=play(link,lock,*world,script,o,&listener,t); }
        std::printf("final %lld %016llx\n",(long long)world->tick(),(unsigned long long)d);
        return 0;
    }
    Link link=Link::connect("127.0.0.1",o.port);
    std::optional<sync::Ticket> t;
    std::optional<Bytes> snap;
    bool start=false;
    std::vector<Bytes> early;   // the host's first inputs can come in with the ticket
    while (!start && !snap && link.open()) {
        for (const auto& f:link.receive(50)) {
            if (f.empty()) continue;
            if (start || snap) early.push_back(f);
            else if (f[0]==kTicket) t=sync::Ticket::decode(body(f));
            else if (f[0]==kStart) start=true;
            else if (f[0]==kSnapshot) snap=body(f);
        }
    }
    if (!t) throw std::runtime_error("netplay: no ticket from the host");
    const auto why=sync::accept(*t,std::string("netplay-")+api::sdkVersion,AIVERSE_NUMERIC_FLOAT);
    if (!why.empty()) throw std::runtime_error("netplay: "+why);
    const Planet planet(*t);
    auto world=planet.build(*t);
    Script script; script.start(*world,1);
    std::uint64_t d=0;
    if (o.rollback) {
        sync::Rollback lock(2,1,1,15,8);
        d=play(link,lock,*world,script,o,nullptr,*t,early);
    } else {
        sync::Lockstep lock(2,1);
        if (snap) {
            sync::LivingSim sim{*world};
            if (!lock.join(sim,*snap)) throw std::runtime_error("netplay: snapshot does not restore");
            script.p=world->player(1);
            std::printf("joined at tick %lld from %zu bytes\n",(long long)lock.tick(),snap->size());
        }
        d=play(link,lock,*world,script,o,nullptr,*t,early);
    }
    std::printf("final %lld %016llx\n",(long long)world->tick(),(unsigned long long)d);
    return 0;
}

} // namespace

int main(int argc,char** argv) {
    try {
        Options o;
        int i=1;
        if (argc<2) throw std::runtime_error("usage: netplay host|join PORT [--ticks N] [--rollback] [--leave K] [--port P]");
        const std::string mode=argv[i++];
        o.host=mode=="host";
        if (!o.host) {
            if (mode!="join" || i>=argc) throw std::runtime_error("usage: netplay join PORT");
            o.port=std::atoi(argv[i++]);
        }
        for (;i<argc;++i) {
            const std::string a=argv[i];
            if (a=="--rollback") o.rollback=true;
            else if (a=="--ticks" && i+1<argc) o.ticks=std::atoi(argv[++i]);
            else if (a=="--leave" && i+1<argc) o.leave=std::atoi(argv[++i]);
            else if (a=="--port" && i+1<argc) o.port=std::atoi(argv[++i]);
            else throw std::runtime_error("netplay: unknown argument "+a);
        }
        return run(o,argc,argv);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"netplay: %s\n",e.what());
        return 1;
    }
}
