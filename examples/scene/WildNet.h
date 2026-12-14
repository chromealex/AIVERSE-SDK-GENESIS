#pragma once
// Two players in one genesis_wild world over TCP (src/Sync.h lockstep, examples/netplay/Net.h).
//
//   GENESIS_WILD_NET=host[:PORT]        listen on 127.0.0.1 (PORT 0 or none: a free one, printed)
//   GENESIS_WILD_NET=join:PORT[@ADDR]   connect to a host (ADDR default 127.0.0.1)
//
// The host sends the session ticket (world request, seed) and the world settings (density,
// simulation tier); the client builds its world from them, not from its own command line or
// machine profile, so both worlds start identical. Each frame the local player and its commands
// go out as quantised inputs; the world steps only when both players' inputs for the tick are in.
// The other player is drawn where the shared world has it. Limits: two players, the GPU crowd
// twin is off (its results are only checked on one machine), no rejoin in the window (the
// headless demo examples/netplay has it), a lost connection freezes the shared world.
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
    struct Settings { std::int32_t densityPermille=1000; std::uint8_t simTier=2; };

    static constexpr std::uint64_t kSeed=0x57494c44ULL;   // the window's world seed

    // From GENESIS_WILD_NET; off when unset.
    void configure() {
        const char* e=std::getenv("GENESIS_WILD_NET");
        if (!e || !*e) return;
        const std::string v=e;
        if (v.rfind("host",0)==0) {
            role_=Role::host;
            const auto c=v.find(':');
            port_=c==std::string::npos ? 0 : std::atoi(v.c_str()+c+1);
        } else if (v.rfind("join:",0)==0) {
            role_=Role::join;
            std::string rest=v.substr(5);
            const auto at=rest.find('@');
            if (at!=std::string::npos) { address_=rest.substr(at+1); rest=rest.substr(0,at); }
            port_=std::atoi(rest.c_str());
        } else std::fprintf(stderr,"GENESIS_WILD_NET=%s: expected host[:PORT] or join:PORT[@ADDR]\n",e);
    }
    Role role() const { return role_; }
    bool on() const { return role_!=Role::off; }
    std::uint32_t self() const { return role_==Role::join ? 1 : 0; }
    std::uint32_t other() const { return 1-self(); }
    bool connected() const { return link_.open() && started_; }
    const std::optional<sync::Desync>& desync() const { return lock_ ? lock_->desync() : none_; }
    std::int64_t tick() const { return lock_ ? lock_->tick() : 0; }
    std::size_t sentBytes() const { return sent_; }

    // Host: start listening (prints the port). Client: connect and wait up to `waitS` for the
    // host's ticket and settings; returns them (the world request replaces the local one).
    bool openHost(const std::string& request,const Settings& s) {
        try { listener_=std::make_unique<netplay::Listener>(port_); }
        catch (const std::exception& ex) { std::fprintf(stderr,"net: %s\n",ex.what()); role_=Role::off; return false; }
        ticket_.version=version(); ticket_.numeric=AIVERSE_NUMERIC_FLOAT; ticket_.world=request; ticket_.seed=kSeed; ticket_.peers=2;
        settings_=s;
        std::printf("net: hosting on 127.0.0.1:%d, waiting for the second player\n",listener_->port());
        std::fflush(stdout);
        return true;
    }
    std::optional<std::pair<std::string,Settings>> join(double waitS=60) {
        try { link_=netplay::Link::connect(address_,port_); }
        catch (const std::exception& ex) { std::fprintf(stderr,"net: %s (%s:%d)\n",ex.what(),address_.c_str(),port_); role_=Role::off; return std::nullopt; }
        std::optional<sync::Ticket> t;
        std::optional<Settings> s;
        for (int ms=0;ms<int(waitS*1000) && link_.open() && !(t && s);ms+=20) {
            for (auto& f:link_.receive(20)) {
                if (f.empty()) continue;
                if (t && s) { early_.push_back(std::move(f)); continue; }
                if (f[0]==kTicket) t=sync::Ticket::decode(body(f));
                else if (f[0]==kSettings && f.size()==6) {
                    Settings v;
                    v.densityPermille=std::int32_t(std::uint32_t(f[1])|std::uint32_t(f[2])<<8|std::uint32_t(f[3])<<16|std::uint32_t(f[4])<<24);
                    v.simTier=f[5];
                    s=v;
                } else early_.push_back(std::move(f));
            }
        }
        if (!t || !s) { std::fprintf(stderr,"net: no ticket from the host\n"); role_=Role::off; return std::nullopt; }
        const auto why=sync::accept(*t,version(),AIVERSE_NUMERIC_FLOAT);
        if (!why.empty() || t->seed!=kSeed || t->peers!=2) { std::fprintf(stderr,"net: %s\n",why.empty() ? "unexpected ticket" : why.c_str()); role_=Role::off; return std::nullopt; }
        ticket_=*t; settings_=*s;
        std::printf("net: joined the host's world as player 2\n");
        std::fflush(stdout);
        return std::make_pair(t->world,*s);
    }

    // The world is built and warmed up the same way on both sides: start the lockstep.
    void begin() {
        lock_=std::make_unique<sync::Lockstep>(2,self());
        if (role_==Role::join) { started_=true; send(kReady,{}); }
    }

    // Every frame: accept the client (host), take messages. Commands for the next input.
    void pump() {
        if (!lock_) return;
        if (role_==Role::host && !link_.open() && listener_) {
            if (auto l=listener_->tryAccept(0)) {
                link_=std::move(*l);
                link_.send(frame(kTicket,ticket_.encode()));
                Bytes s{kSettings};
                for (int i=0;i<4;++i) s.push_back(std::uint8_t(std::uint32_t(settings_.densityPermille)>>(8*i)));
                s.push_back(settings_.simTier);
                link_.send(s);
                std::printf("net: second player connected\n");
                std::fflush(stdout);
            }
        }
        if (!link_.open()) {
            if (started_ && !lost_) { lost_=true; std::printf("net: connection lost at tick %lld, the shared world stops\n",(long long)lock_->tick()); std::fflush(stdout); }
            return;
        }
        auto frames=link_.receive(0);
        if (!early_.empty()) { frames.insert(frames.begin(),early_.begin(),early_.end()); early_.clear(); }
        for (const auto& f:frames) {
            if (f.empty()) continue;
            if (f[0]==kReady) started_=true;
            else if (f[0]==kSync && !lock_->receive(body(f))) std::fprintf(stderr,"net: bad message from the other player\n");
        }
    }
    void command(const living::Command& c) {
        sync::Command q;
        q.kind=c.kind; q.order=c.order; q.reachMm=std::int32_t(c.reachM*1000.f+.5f); q.massG=std::int32_t(c.massKg*1000.f);
        commands_.push_back(q);
    }
    // Step the shared world once, if both players' inputs for the tick are in; then send ours
    // for tick + delay. False: waiting for the other player.
    bool step(living::World& world,const living::Player& local) {
        if (!lock_ || !connected()) return false;
        sync::LivingSim sim{world};
        const auto d=lock_->advance(sim);
        if (!d) return false;
        if (!d->empty()) send(kSync,*d);
        auto in=sync::Input::of(local);
        in.commands=std::move(commands_);
        commands_.clear();
        send(kSync,lock_->submit(std::move(in)));
        return true;
    }

private:
    enum Frame : std::uint8_t { kTicket='T', kSettings='W', kReady='R', kSync='M' };
    using Bytes=sync::Bytes;
    static std::string version() { return "genesis-wild-1"; }
    static Bytes frame(Frame f,const Bytes& b) { Bytes o{f}; o.insert(o.end(),b.begin(),b.end()); return o; }
    static Bytes body(const Bytes& f) { return Bytes(f.begin()+1,f.end()); }
    void send(Frame f,const Bytes& b) { link_.send(frame(f,b)); sent_+=b.size()+5; }

    Role role_=Role::off;
    int port_=0;
    std::string address_="127.0.0.1";
    std::unique_ptr<netplay::Listener> listener_;
    netplay::Link link_;
    std::unique_ptr<sync::Lockstep> lock_;
    sync::Ticket ticket_;
    Settings settings_;
    std::vector<Bytes> early_;
    std::vector<sync::Command> commands_;
    std::optional<sync::Desync> none_;
    bool started_=false, lost_=false;
    std::size_t sent_=0;
};

} // namespace aiverse::genesis::scene
