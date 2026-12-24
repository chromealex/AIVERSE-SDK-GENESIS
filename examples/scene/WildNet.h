#pragma once
// Several players in one genesis_wild world over TCP (src/Sync.h, examples/netplay/Net.h).
// Renderer-free: the window (WildScene.cpp) and the headless check (tests/WildNet.cpp) share it.
//
//   GENESIS_WILD_NET=host[:PORT[:PLAYERS]]   listen on 127.0.0.1 (PORT 0 or none: a free one,
//                                            printed), PLAYERS 2..8 (default 2)
//   GENESIS_WILD_NET=join:PORT[@ADDR]        connect to a host (ADDR default 127.0.0.1)
//   GENESIS_WILD_NET_ROLLBACK=1              (host) rollback instead of lockstep for the session
//
// Star topology: every client talks only to the host, the host relays each client's inputs and
// digests to all the others. The host sends the ticket (world request, seed, player slots) and
// the world settings (density, simulation tier, mode); clients build their world from them, not
// from their own command line or machine profile.
//
// Lockstep: a client joins from the host's snapshot (World::snapshot + pending inputs), the
// first time as well as after it dropped out; a player that leaves holds the others until a new
// process takes its slot. Rollback: the session starts once every slot is connected; a player
// that leaves holds the others once the prediction window is used up, and a new process takes
// the slot from the host's confirmed world (Rollback::snapshot: every input real, plus the real
// inputs the host holds for later ticks).
//
// Host migration: every client listens on a spare port of its own and tells the host (hello);
// the host sends everyone the roster of these ports. When the host leaves, the client with the
// lowest slot in the roster becomes the host on its spare port, the others reconnect to it
// (resume), and each side sends the other every input it holds from 64 ticks back, so an input
// the old host passed to only some of them reaches all. The old host's slot is then free like
// any other: the session waits there (lockstep) or at the end of the prediction window
// (rollback) until a new process takes it. Limits: one migration at a time (the successor must
// stay); loopback ports only; no authentication; the GPU crowd twin stays off (WildScene.cpp).
#include "Sync.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "Net.h"   // last: winsock pulls in windows.h macros

namespace aiverse::genesis::scene {

class WildNet {
public:
    enum class Role { off, host, join };
    using Bytes=sync::Bytes;
    static constexpr std::uint64_t kSeed=0x57494c44ULL;   // the window's world seed
    static constexpr int kMaxPlayers=8;
    // Earlier hosts regenerate different herds when a region streams in.
    // genesis-wild-5: clients say hello with a spare port (host migration).
    // genesis-wild-6: a locked planet's default place is its day side (atlaspick::placeLatitude).
    // The build of the SDK is part of it: windows of different days do not play together.
    static std::string version() { return "genesis-wild-6 "+save::build(); }
    // What every player's world is built from besides the ticket: density, simulation tier, slots,
    // mode, and the realm (weather, fire, villages: on/off, latitude in tenths of a degree, minds).
    struct Settings {
        std::int32_t densityPermille=1000; std::uint8_t simTier=2, players=2; bool rollback=false;
        bool realm=true; std::int32_t latitude=450; std::string minds="auto";
        Bytes encode() const {
            sync::detail::Writer w;
            w.u32(std::uint32_t(densityPermille)); w.u8(simTier); w.u8(players); w.u8(rollback ? 1 : 0);
            w.u8(realm ? 1 : 0); w.i32(latitude); w.str(minds);
            return w.out;
        }
        static std::optional<Settings> decode(const Bytes& b) {
            sync::detail::Reader r{b};
            Settings s;
            s.densityPermille=std::int32_t(r.u32()); s.simTier=r.u8(); s.players=r.u8(); s.rollback=r.u8()!=0;
            s.realm=r.u8()!=0; s.latitude=r.i32(); s.minds=r.str();
            if (!r.ok || r.at!=b.size() || s.players<2 || s.players>kMaxPlayers ||
                s.densityPermille<1 || s.densityPermille>100000 || s.minds.size()>64) return std::nullopt;
            return s;
        }
    };


    // From GENESIS_WILD_NET (or the given text); off when empty.
    void configure(const char* text=std::getenv("GENESIS_WILD_NET")) {
        if (!text || !*text) return;
        const std::string v=text;
        if (v.rfind("host",0)==0) {
            role_=Role::host;
            int port=0, players=2;
            if (v.size()>4 && v[4]==':') std::sscanf(v.c_str()+5,"%d:%d",&port,&players);
            port_=port;
            settings_.players=std::uint8_t(std::clamp(players,2,kMaxPlayers));
        } else if (v.rfind("join:",0)==0) {
            role_=Role::join;
            self_=-1;   // until the host gives us a slot (0 too: the slot of a host that left)
            std::string rest=v.substr(5);
            const auto at=rest.find('@');
            if (at!=std::string::npos) { address_=rest.substr(at+1); rest=rest.substr(0,at); }
            port_=std::atoi(rest.c_str());
        } else std::fprintf(stderr,"GENESIS_WILD_NET=%s: expected host[:PORT[:PLAYERS]] or join:PORT[@ADDR]\n",text);
    }
    Role role() const { return role_; }
    bool on() const { return role_!=Role::off; }
    int self() const { return self_; }
    int players() const { return settings_.players; }
    bool rollback() const { return settings_.rollback; }
    int port() const { return listener_ ? listener_->port() : port_; }
    const Settings& settings() const { return settings_; }
    std::int64_t tick() const { return lock_ ? lock_->tick() : roll_ ? roll_->tick() : 0; }
    std::size_t sentBytes() const { return sent_; }
    std::int64_t rollbacks() const { return roll_ ? roll_->rollbacks() : 0; }
    const std::optional<sync::Desync>& desync() const { return lock_ ? lock_->desync() : roll_ ? roll_->desync() : none_; }
    // Connected clients (host) or whether the host is there (client).
    int connected() const {
        if (role_==Role::join) return link_.open() ? 1 : 0;
        int n=0;
        for (const auto& l:clients_) n+=l.open();
        return n;
    }
    bool running() const { return (lock_ || roll_) && (role_==Role::host ? started_ : link_.open() && started_); }

    // Host: listen and remember what to send.
    bool openHost(const std::string& request,Settings s) {
        try { listener_=std::make_unique<netplay::Listener>(port_); }
        catch (const std::exception& ex) { std::fprintf(stderr,"net: %s\n",ex.what()); role_=Role::off; return false; }
        s.players=settings_.players;
        if (const char* r=std::getenv("GENESIS_WILD_NET_ROLLBACK"); r && *r=='1') s.rollback=true;   // or set by the caller
        settings_=s;
        ticket_.version=version(); ticket_.numeric=AIVERSE_NUMERIC_FLOAT; ticket_.world=request; ticket_.seed=kSeed; ticket_.peers=s.players;
        clients_.resize(std::size_t(s.players));
        ports_.assign(clients_.size(),0);
        std::printf("net: hosting %d players (%s) on 127.0.0.1:%d\n",int(s.players),s.rollback ? "rollback" : "lockstep",listener_->port());
        std::fflush(stdout);
        return true;
    }
    // Client: connect; then call handshake() until it returns the host's world request.
    bool connect() {
        try {
            link_=netplay::Link::connect(address_,port_);
            spare_=std::make_unique<netplay::Listener>(0);   // where the others come if we take over
            sendTo(link_,port16(kHello,spare_->port()));
            return true;
        }
        catch (const std::exception& ex) { std::fprintf(stderr,"net: %s (%s:%d)\n",ex.what(),address_.c_str(),port_); role_=Role::off; return false; }
    }
    std::optional<std::string> handshake(int waitMs=0) {
        if (role_!=Role::join) return std::nullopt;
        for (auto& f:link_.receive(waitMs)) {
            if (f.empty()) continue;
            if (ready_) { early_.push_back(std::move(f)); continue; }
            switch (f[0]) {
            case kTicket: ticketIn_=sync::Ticket::decode(body(f)); break;
            case kSettings:
                if (auto v=Settings::decode(body(f))) { settings_=*v; gotSettings_=true; }
                break;
            case kSlot: if (f.size()==2) self_=f[1]; break;
            case kSnapshot: snapshot_=body(f); ready_=true; break;
            case kStart: ready_=true; started_=true; break;
            case kRoster: roster(f); break;
            default: early_.push_back(std::move(f)); break;
            }
        }
        if (!link_.open() && !ready_) { std::fprintf(stderr,"net: the host closed the connection (session full?)\n"); role_=Role::off; return std::nullopt; }
        if (!ready_ || !ticketIn_ || !gotSettings_ || self_<0) return std::nullopt;
        if (self_>=settings_.players) { std::fprintf(stderr,"net: the host gave a slot that does not exist\n"); role_=Role::off; return std::nullopt; }
        const auto why=sync::accept(*ticketIn_,version(),AIVERSE_NUMERIC_FLOAT);
        if (!why.empty() || ticketIn_->seed!=kSeed || int(ticketIn_->peers)!=settings_.players) {
            std::fprintf(stderr,"net: %s\n",why.empty() ? "unexpected ticket" : why.c_str());
            role_=Role::off;
            return std::nullopt;
        }
        ticket_=*ticketIn_;
        std::printf("net: joined as player %d of %d (%s)\n",self_+1,int(settings_.players),settings_.rollback ? "rollback" : "lockstep");
        std::fflush(stdout);
        return ticket_.world;
    }

    // The world is built: start the session. A client restores the host's snapshot into it.
    // Returns false when the snapshot does not restore (the session is then off). Sim:
    // sync::LivingSim, or sync::RealmSim when the realm runs.
    template<class Sim> bool begin(Sim& sim) {
        if (settings_.rollback) roll_=std::make_unique<sync::Rollback>(std::uint32_t(settings_.players),std::uint32_t(self_),1,15,8);
        else lock_=std::make_unique<sync::Lockstep>(std::uint32_t(settings_.players),std::uint32_t(self_));
        if (role_==Role::host) { started_=!settings_.rollback; return true; }
        if (snapshot_.empty()) return true;
        if (lock_ ? !lock_->join(sim,snapshot_) : !roll_->join(sim,snapshot_)) { std::fprintf(stderr,"net: the host's snapshot does not restore\n"); role_=Role::off; return false; }
        std::printf("net: world restored at tick %lld from %zu bytes\n",(long long)tick(),snapshot_.size());
        std::fflush(stdout);
        snapshot_.clear();
        started_=true;
        return true;
    }

    // Every frame: the host takes new clients (sending them the world) and relays messages.
    template<class Sim> void pump(Sim& sim) {
        if (!lock_ && !roll_) return;
        if (role_==Role::host) { accept(sim); relay(); return; }
        auto frames=link_.receive(0);
        if (!early_.empty()) { frames.insert(frames.begin(),early_.begin(),early_.end()); early_.clear(); }
        for (const auto& f:frames) {
            if (f.empty()) continue;
            if (f[0]==kStart) started_=true;
            else if (f[0]==kSync) take(body(f),-1);
            else if (f[0]==kRoster) roster(f);
        }
        if (!link_.open() && !lost_) migrate();
    }
    // Host migrations this process went through (as the new host or as a client that followed).
    int migrations() const { return migrations_; }
    void command(const living::Command& c) {
        sync::Command q;
        q.kind=c.kind; q.order=c.order; q.reachMm=std::int32_t(c.reachM*1000.f+.5f); q.massG=std::int32_t(c.massKg*1000.f);
        commands_.push_back(q);
    }
    void act(const realm::Action& a) { acts_.push_back(sync::Act::of(a)); }
    // Step the shared world once if it can (lockstep: every player's input for the tick is in;
    // rollback: within the prediction window), then send our input. False: waiting.
    template<class Sim> bool step(Sim& sim,const living::Player& local) {
        if (!running()) return false;
        auto input=[&] {
            auto in=sync::Input::of(local);
            in.commands=std::move(commands_); commands_.clear();
            in.acts=std::move(acts_); acts_.clear();
            return in;
        };
        if (lock_) {
            while (lock_->owes()) broadcast(lock_->submit(input()));   // after a join: refill the delay window
            const auto d=lock_->advance(sim);
            if (!d) return false;
            if (!d->empty()) broadcast(*d);
            broadcast(lock_->submit(input()));
            return true;
        }
        while (roll_->owes()) broadcast(roll_->submit(input()));   // after a rejoin: refill the delay window
        const auto out=roll_->advance(sim);
        if (!out) return false;
        for (const auto& d:*out) broadcast(d);
        broadcast(roll_->submit(input()));
        return true;
    }

    // Rollback: step again where predictions were wrong and confirm what can be, without a new
    // tick (a finished session settles to the confirmed world). First tick not yet confirmed.
    template<class Sim> void settle(Sim& sim) {
        if (!roll_) return;
        for (const auto& d:roll_->settle(sim)) broadcast(d);
    }
    std::int64_t confirmed() const { return roll_ ? roll_->confirmed() : tick(); }

private:
    enum Frame : std::uint8_t { kTicket='T', kSettings='W', kSlot='I', kSnapshot='S', kStart='G', kSync='M',
                                kHello='H', kResume='R', kRoster='P' };
    static constexpr std::int64_t kResendTicks=64;   // well beyond the delay and prediction windows
    static Bytes frame(Frame f,const Bytes& b) { Bytes o{f}; o.insert(o.end(),b.begin(),b.end()); return o; }
    static Bytes body(const Bytes& f) { return Bytes(f.begin()+1,f.end()); }

    void sendTo(netplay::Link& l,const Bytes& framed) { if (l.open()) { l.send(framed); sent_+=framed.size()+4; } }
    // Our own message: to the host, or (host) to every client.
    void broadcast(const Bytes& message) {
        const auto f=frame(kSync,message);
        if (role_==Role::join) sendTo(link_,f);
        else for (auto& l:clients_) sendTo(l,f);
    }
    static Bytes port16(Frame f,int port) { return Bytes{f,std::uint8_t(port&0xff),std::uint8_t((port>>8)&0xff)}; }
    static int port16(const Bytes& f,std::size_t at) { return f.size()>=at+2 ? int(f[at])|int(f[at+1])<<8 : 0; }

    // Every input we hold from kResendTicks back, framed for the link.
    std::vector<Bytes> held() const {
        const auto from=lock_ ? lock_->tick()-kResendTicks : roll_->confirmed()-kResendTicks;
        auto msgs=lock_ ? lock_->resend(from) : roll_->resend(from);
        for (auto& m:msgs) m=frame(kSync,m);
        return msgs;
    }
    // Client: the host's roster of spare ports, by slot (0: none).
    void roster(const Bytes& f) {
        if (f.size()<2) return;
        ports_.assign(std::size_t(f[1]),0);
        for (std::size_t s=0;s<ports_.size();++s) ports_[s]=port16(f,2+2*s);
    }
    // Host: tell every client who takes over if we leave.
    void sendRoster() {
        Bytes f{kRoster,std::uint8_t(clients_.size())};
        for (std::size_t s=0;s<clients_.size();++s) {
            const int p=clients_[s].open() ? ports_[s] : 0;
            f.push_back(std::uint8_t(p&0xff)); f.push_back(std::uint8_t((p>>8)&0xff));
        }
        for (auto& c:clients_) sendTo(c,f);
    }
    // Client: the host is gone. The lowest slot in the roster takes over; the rest reconnect.
    void migrate() {
        int next=-1;
        for (int s=0;s<int(ports_.size()) && next<0;++s) if (ports_[std::size_t(s)]>0) next=s;
        if (next<0 || !started_ || (!lock_ && !roll_)) {
            lost_=true;
            std::printf("net: the host left at tick %lld, the shared world stops\n",(long long)tick());
            std::fflush(stdout);
            return;
        }
        ++migrations_;
        const int port=ports_[std::size_t(next)];
        if (next==self_) {
            role_=Role::host;
            listener_=std::move(spare_);
            clients_.clear(); clients_.resize(std::size_t(settings_.players));
            ports_.assign(clients_.size(),0);
            ticket_=*ticketIn_;
            std::printf("net: the host left at tick %lld, player %d hosts on 127.0.0.1:%d\n",(long long)tick(),self_+1,port);
            std::fflush(stdout);
            return;
        }
        try { link_=netplay::Link::connect(address_,port); }
        catch (const std::exception& ex) {
            lost_=true;
            std::fprintf(stderr,"net: the host left and player %d cannot be reached (%s)\n",next+1,ex.what());
            return;
        }
        Bytes hello=port16(kResume,spare_ ? spare_->port() : 0);
        hello.insert(hello.begin()+1,std::uint8_t(self_));
        sendTo(link_,hello);
        for (const auto& m:held()) sendTo(link_,m);
        ports_.clear();
        std::printf("net: the host left at tick %lld, player %d follows player %d\n",(long long)tick(),self_+1,next+1);
        std::fflush(stdout);
    }

    void take(const Bytes& message,int from) {
        const bool ok=lock_ ? lock_->receive(message) : roll_->receive(message);
        if (!ok) std::fprintf(stderr,"net: bad message%s\n",from>0 ? " from a client" : "");
    }

    // Host: new connections wait here for their first frame (hello: a new player; resume: a
    // client of the host that left).
    template<class Sim> void accept(Sim& sim) {
        if (!listener_) return;
        while (auto l=listener_->tryAccept(0)) pending_.push_back(std::move(*l));
        for (std::size_t i=0;i<pending_.size();) {
            auto frames=pending_[i].receive(0);
            if (frames.empty()) { if (pending_[i].open()) ++i; else pending_.erase(pending_.begin()+std::ptrdiff_t(i)); continue; }
            auto l=std::move(pending_[i]);
            pending_.erase(pending_.begin()+std::ptrdiff_t(i));
            const auto& first=frames.front();
            if (!first.empty() && first[0]==kResume && first.size()==4) resume(std::move(l),first,frames);
            else if (!first.empty() && first[0]==kHello) admit(sim,std::move(l),port16(first,1));
        }
    }
    void resume(netplay::Link l,const Bytes& first,const std::vector<Bytes>& frames) {
        const int slot=first[1];
        if (slot>=int(clients_.size()) || slot==self_ || clients_[std::size_t(slot)].open()) return;
        auto& c=clients_[std::size_t(slot)];
        c=std::move(l);
        ports_[std::size_t(slot)]=port16(first,2);
        for (std::size_t k=1;k<frames.size();++k) fromClient(slot,frames[k]);
        for (const auto& m:held()) sendTo(c,m);   // after its own: what it may have missed
        std::printf("net: player %d is back through the new host at tick %lld\n",slot+1,(long long)tick());
        std::fflush(stdout);
        sendRoster();
    }
    template<class Sim> void admit(Sim& sim,netplay::Link l,int sparePort) {
        int slot=-1;
        for (int s=0;s<int(clients_.size()) && slot<0;++s) if (s!=self_ && !clients_[std::size_t(s)].open()) slot=s;
        if (slot<0) {
            std::printf("net: a player was turned away (session full)\n");
            std::fflush(stdout);
            return;   // the link closes here
        }
        auto& c=clients_[std::size_t(slot)];
        c=std::move(l);
        ports_[std::size_t(slot)]=sparePort;
        sendTo(c,frame(kTicket,ticket_.encode()));
        sendTo(c,frame(kSettings,settings_.encode()));
        sendTo(c,Bytes{kSlot,std::uint8_t(slot)});
        if (lock_) {
            // Lockstep: the world as it is now and the inputs we hold, the first time as well.
            const auto snap=lock_->snapshot(sim);
            sendTo(c,frame(kSnapshot,snap));
            std::printf("net: player %d joined at tick %lld (%zu-byte snapshot)\n",slot+1,(long long)lock_->tick(),snap.size());
        } else if (started_) {
            // Rollback, a running session: the confirmed world and the real inputs we hold.
            // Settling for it may confirm ticks: their digests go to every client.
            const auto snap=roll_->snapshot(sim);
            sendTo(c,frame(kSnapshot,snap));
            for (const auto& d:roll_->takeDigests()) broadcast(d);
            std::printf("net: player %d rejoined at confirmed tick %lld (%zu-byte snapshot, host at tick %lld)\n",
                slot+1,(long long)roll_->confirmed(),snap.size(),(long long)roll_->tick());
        } else std::printf("net: player %d connected\n",slot+1);
        std::fflush(stdout);
        sendRoster();
        if (roll_ && !started_ && connected()==int(clients_.size())-1) {
            for (auto& o:clients_) sendTo(o,Bytes{kStart});
            started_=true;
            std::printf("net: all %d players are in, the session starts\n",int(clients_.size()));
            std::fflush(stdout);
        }
    }
    // Host: each client's messages are ours and every other client's.
    void relay() {
        for (int s=0;s<int(clients_.size());++s) {
            auto& c=clients_[std::size_t(s)];
            if (!c.open()) continue;
            for (const auto& f:c.receive(0)) fromClient(s,f);
            if (!c.open()) {
                std::printf("net: player %d left at tick %lld, waiting for a new player in that slot\n",s+1,(long long)tick());
                std::fflush(stdout);
                sendRoster();
            }
        }
    }
    void fromClient(int s,const Bytes& f) {
        if (f.empty() || f[0]!=kSync) return;
        take(body(f),s);
        for (int o=0;o<int(clients_.size());++o) if (o!=s) sendTo(clients_[std::size_t(o)],f);
    }

    Role role_=Role::off;
    int port_=0, self_=0;
    std::string address_="127.0.0.1";
    std::unique_ptr<netplay::Listener> listener_;
    std::unique_ptr<netplay::Listener> spare_;   // client: where the others come if we take over
    std::vector<netplay::Link> pending_;          // host: connected, first frame not read yet
    std::vector<int> ports_;                      // spare port by slot (host: its clients'; client: the roster)
    int migrations_=0;
    std::vector<netplay::Link> clients_;   // host: by slot (0 is the host itself)
    netplay::Link link_;                    // client: to the host
    std::unique_ptr<sync::Lockstep> lock_;
    std::unique_ptr<sync::Rollback> roll_;
    sync::Ticket ticket_;
    std::optional<sync::Ticket> ticketIn_;
    Settings settings_;
    Bytes snapshot_;
    std::vector<Bytes> early_;
    std::vector<sync::Command> commands_;
    std::vector<sync::Act> acts_;
    std::optional<sync::Desync> none_;
    bool started_=false, lost_=false, ready_=false, gotSettings_=false;
    std::size_t sent_=0;
};

} // namespace aiverse::genesis::scene
