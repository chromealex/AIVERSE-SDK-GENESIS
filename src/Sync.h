#pragma once
// GENESIS multiplayer sync: deterministic lockstep over any transport.
//
// A GENESIS world is a pure function of (build, numeric mode, world arguments, seed) and the
// inputs applied to it tick by tick. So peers never send animals: they agree on a Ticket once,
// then exchange only their players' inputs, and every peer steps an identical copy of the world.
// This header is the protocol and the scheduler; the game owns the sockets.
//
//   Ticket     what makes two worlds the same: protocol, GENESIS version, numeric mode, the
//              `world` method arguments (planet and creatures) and the world seed. A joiner
//              checks the host's ticket against its own build (accept()) before it builds.
//   Input      one peer's input for one tick: player position and velocity quantised to
//              millimetres (so floats computed on different machines become equal integers),
//              stance flags and commands (feed, strike, scare, order).
//   Lockstep   the scheduler. submit() schedules the local input `delay` ticks ahead and
//              returns the message to broadcast; receive() takes peers' messages in any order
//              and any number of times; advance() steps the world once all peers' inputs for
//              the next tick are in, in peer order. Every `hashEvery` ticks it emits the world
//              digest; a peer's digest that differs from ours is a desync, reported with the
//              first diverging tick. A late joiner restores a snapshot (join()) or replays
//              the input log from tick 0 (replay(), resume()).
//   Sim        what Lockstep drives: apply(peer, Input), step(), digest(), and for snapshots
//              snapshot(), restore(Bytes). LivingSim adapts
//              living::World (Living.h): every peer is one player of the world (a spectator
//              sends active=false). Commands act near the peer's own player; companions belong
//              to the peer that tamed, adopted or bred them, and each peer rides its own.
//
// Wire format: little-endian integers, one byte message type, no padding; see encode().
//
// Model limitations, explicit on purpose:
// - Lockstep, not rollback: a tick waits for the slowest peer's input; the input delay hides
//   latency up to delay*33 ms. Rollback (below) predicts instead of waiting.
// - A snapshot holds the world and the inputs the sender has for later ticks; the joiner must
//   also get every input still in flight to the sender (join when the network is quiet, or
//   have peers resend). Snapshots are for the same build only, like the session itself.
// - Same results need the same build: protocol and version are in the ticket. Cross-platform
//   equality is checked in CI (tests/platform_checksums.py), not proven.
// - No authentication or cheating checks: any peer can send any input for its own slot.
#include "Build.h"
#include "Living.h"
#include "Quest.h"
#include "Realm.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>
#include <stdexcept>
#include <optional>
#include <string>
#include <vector>

namespace aiverse::genesis::sync {

inline constexpr std::uint32_t kProtocol=2;   // 2: realm actions in the input
// Most a message may be ahead of the next tick (over two minutes; a session runs a few ticks
// ahead). Without it a peer could fill the memory of the others with inputs for ticks to come.
inline constexpr std::int64_t kMaxAhead=4096;
inline constexpr std::size_t kMaxCommands=255;   // per input: the count travels as one byte
using Bytes=std::vector<std::uint8_t>;

namespace detail {
struct Writer {
    Bytes out;
    void u8(std::uint8_t v) { out.push_back(v); }
    void u32(std::uint32_t v) { for (int i=0;i<4;++i) out.push_back(std::uint8_t(v>>(8*i))); }
    void u64(std::uint64_t v) { for (int i=0;i<8;++i) out.push_back(std::uint8_t(v>>(8*i))); }
    void i32(std::int32_t v) { u32(std::uint32_t(v)); }
    void str(const std::string& s) { u32(std::uint32_t(s.size())); out.insert(out.end(),s.begin(),s.end()); }
};
struct Reader {
    const Bytes& in;
    std::size_t at=0;
    bool ok=true;
    bool need(std::size_t n) { if (at+n>in.size()) ok=false; return ok; }
    std::uint8_t u8() { if (!need(1)) return 0; return in[at++]; }
    std::uint32_t u32() { if (!need(4)) return 0; std::uint32_t v=0; for (int i=0;i<4;++i) v|=std::uint32_t(in[at++])<<(8*i); return v; }
    std::uint64_t u64() { if (!need(8)) return 0; std::uint64_t v=0; for (int i=0;i<8;++i) v|=std::uint64_t(in[at++])<<(8*i); return v; }
    std::int32_t i32() { return std::int32_t(u32()); }
    std::string str() { const auto n=u32(); if (!need(n)) return {}; std::string s(in.begin()+std::ptrdiff_t(at),in.begin()+std::ptrdiff_t(at+n)); at+=n; return s; }
};
inline std::uint64_t fnv(const Bytes& b) {
    std::uint64_t h=1469598103934665603ULL;
    for (auto c:b) { h^=c; h*=1099511628211ULL; }
    return h;
}
// Millimetres of a finite float, kept inside the land (Valid.h); a broken float is 0.
inline std::int32_t mm(float m) {
    if (!std::isfinite(m)) return 0;
    return std::int32_t(std::lround(std::clamp(double(m),-double(valid::kFarM),double(valid::kFarM))*1000.0));
}
} // namespace detail

// ---------------------------------------------------------------- ticket

struct Ticket {
    std::uint32_t protocol=kProtocol;
    std::string version=save::build();   // the host's build (Build.h): SDK version and hash of its sources
    std::uint32_t numeric=0;    // AIVERSE_NUMERIC_FLOAT of the host build: 0 Fixed, 1 float
    std::string world;          // arguments of the `world` method (JSON), byte for byte
    std::uint64_t seed=1;       // living world seed
    std::uint32_t peers=2;      // player slots

    Bytes encode() const {
        detail::Writer w;
        w.u32(protocol); w.str(version); w.u32(numeric); w.str(world); w.u64(seed); w.u32(peers);
        return w.out;
    }
    static std::optional<Ticket> decode(const Bytes& b) {
        detail::Reader r{b};
        Ticket t;
        t.protocol=r.u32(); t.version=r.str(); t.numeric=r.u32(); t.world=r.str(); t.seed=r.u64(); t.peers=r.u32();
        if (!r.ok || r.at!=b.size()) return std::nullopt;
        return t;
    }
    std::uint64_t digest() const { return detail::fnv(encode()); }
};

// Why a joiner cannot reproduce the host's world, or empty when it can.
inline std::string accept(const Ticket& host,const std::string& version,std::uint32_t numeric) {
    if (host.protocol!=kProtocol) return "protocol "+std::to_string(host.protocol)+" != "+std::to_string(kProtocol);
    if (host.version!=version) return "GENESIS build "+host.version+" != "+version;
    if (host.numeric!=numeric) return "numeric mode "+std::to_string(host.numeric)+" != "+std::to_string(numeric);
    if (host.peers<1 || host.peers>64) return "peer count "+std::to_string(host.peers);
    return {};
}

// The same against this build of the SDK, for a ticket with the default version.
inline std::string accept(const Ticket& host,std::uint32_t numeric) { return accept(host,save::build(),numeric); }

// ---------------------------------------------------------------- input

struct Command {
    living::CommandKind kind=living::CommandKind::feed;
    living::Order order=living::Order::follow;
    std::int32_t reachMm=2500;
    std::int32_t massG=0;     // pack: load put on (negative: taken off)
};

// A realm action (Realm.h): set fire, plant, give a gift, at a point.
struct Act {
    realm::ActionKind kind=realm::ActionKind::burn;
    std::int32_t xMm=0, zMm=0, radiusMm=20000;
    bool operator==(const Act& o) const { return kind==o.kind && xMm==o.xMm && zMm==o.zMm && radiusMm==o.radiusMm; }
    static Act of(const realm::Action& a) { Act x; x.kind=a.kind; x.xMm=detail::mm(a.x); x.zMm=detail::mm(a.z); x.radiusMm=detail::mm(a.radiusM); return x; }
};

struct Input {
    std::int32_t xMm=0, yMm=0, zMm=0, vxMm=0, vzMm=0;   // position mm, velocity mm/s
    std::int32_t health=1000;
    bool crouch=false, active=true;
    std::vector<Command> commands;
    std::vector<Act> acts;                             // realm actions (RealmSim)

    static Input of(const living::Player& p) {
        Input in;
        in.xMm=detail::mm(p.x); in.yMm=detail::mm(p.y); in.zMm=detail::mm(p.z);
        in.vxMm=detail::mm(p.vx); in.vzMm=detail::mm(p.vz);
        in.health=std::isfinite(p.health) ? std::int32_t(std::lround(std::clamp(p.health,-1.0e6f,1.0e6f))) : 0;
        in.crouch=p.crouch; in.active=p.active;
        return in;
    }
    living::Player player() const {
        living::Player p;
        p.x=float(xMm)*.001f; p.y=float(yMm)*.001f; p.z=float(zMm)*.001f;
        p.vx=float(vxMm)*.001f; p.vz=float(vzMm)*.001f;
        p.health=float(health); p.crouch=crouch; p.active=active;
        return p;
    }
    void write(detail::Writer& w) const {
        w.i32(xMm); w.i32(yMm); w.i32(zMm); w.i32(vxMm); w.i32(vzMm); w.i32(health);
        w.u8(std::uint8_t(crouch)|std::uint8_t(active)<<1);
        w.u8(std::uint8_t(commands.size()));
        for (const auto& c:commands) { w.u8(std::uint8_t(c.kind)); w.u8(std::uint8_t(c.order)); w.i32(c.reachMm); w.i32(c.massG); }
        w.u8(std::uint8_t(acts.size()));
        for (const auto& a:acts) { w.u8(std::uint8_t(a.kind)); w.i32(a.xMm); w.i32(a.zMm); w.i32(a.radiusMm); }
    }
    static Input read(detail::Reader& r) {
        Input in;
        in.xMm=r.i32(); in.yMm=r.i32(); in.zMm=r.i32(); in.vxMm=r.i32(); in.vzMm=r.i32(); in.health=r.i32();
        const auto f=r.u8(); in.crouch=f&1; in.active=(f>>1)&1;
        const int n=r.u8();
        for (int i=0;i<n && r.ok;++i) {
            Command c;
            c.kind=living::CommandKind(r.u8()); c.order=living::Order(r.u8()); c.reachMm=r.i32(); c.massG=r.i32();
            if (int(c.kind)>int(living::CommandKind::pack) || int(c.order)>2) r.ok=false;
            in.commands.push_back(c);
        }
        const int k=r.u8();
        for (int i=0;i<k && r.ok;++i) {
            Act a;
            a.kind=realm::ActionKind(r.u8()); a.xMm=r.i32(); a.zMm=r.i32(); a.radiusMm=r.i32();
            if (int(a.kind)>int(realm::ActionKind::gift)) r.ok=false;
            in.acts.push_back(a);
        }
        return in;
    }
    bool operator==(const Input& o) const {
        detail::Writer a, b; write(a); o.write(b); return a.out==b.out;
    }
};

// ---------------------------------------------------------------- messages

enum class Kind : std::uint8_t { input=1, digest=2 };

struct Message {
    Kind kind=Kind::input;
    std::uint32_t peer=0;
    std::int64_t tick=0;
    Input input;              // Kind::input: the peer's input for `tick`
    std::uint64_t digest=0;   // Kind::digest: world digest after `tick` steps
};

inline Bytes encode(const Message& m) {
    detail::Writer w;
    w.u8(std::uint8_t(m.kind)); w.u32(m.peer); w.u64(std::uint64_t(m.tick));
    if (m.kind==Kind::input) m.input.write(w); else w.u64(m.digest);
    return w.out;
}
inline std::optional<Message> decode(const Bytes& b) {
    detail::Reader r{b};
    Message m;
    const auto k=r.u8();
    if (k!=1 && k!=2) return std::nullopt;
    m.kind=Kind(k); m.peer=r.u32(); m.tick=std::int64_t(r.u64());
    if (m.kind==Kind::input) m.input=Input::read(r); else m.digest=r.u64();
    if (!r.ok || r.at!=b.size() || m.tick<0) return std::nullopt;
    return m;
}

namespace detail {
// Input messages for ticks >= from: a log that starts at tick `base`, then held inputs.
inline std::vector<Bytes> resend(std::int64_t from,std::int64_t base,
                                 const std::vector<std::map<std::uint32_t,Input>>& log,
                                 const std::map<std::int64_t,std::map<std::uint32_t,Input>>& held) {
    std::vector<Bytes> out;
    auto add=[&](std::int64_t t,const std::map<std::uint32_t,Input>& slot) {
        for (const auto& [p,in]:slot) { Message m; m.kind=Kind::input; m.peer=p; m.tick=t; m.input=in; out.push_back(encode(m)); }
    };
    for (auto t=std::max(from,base);t<base+std::int64_t(log.size());++t) add(t,log[std::size_t(t-base)]);
    for (const auto& [t,slot]:held) if (t>=from) add(t,slot);
    return out;
}
} // namespace detail

// ---------------------------------------------------------------- simulation adapters

// living::World under lockstep: peer i is player i of the world.
struct LivingSim {
    living::World& world;
    void apply(std::uint32_t peer,const Input& in) {
        if (int(peer)>=world.players()) world.setPlayers(int(peer)+1);
        auto p=world.player(int(peer));   // keeps what the input does not carry (rider mass, legs)
        const auto q=in.player();
        p.x=q.x; p.y=q.y; p.z=q.z; p.vx=q.vx; p.vz=q.vz; p.health=q.health; p.crouch=q.crouch; p.active=q.active;
        world.setPlayer(int(peer),p);
        for (const auto& c:in.commands) {
            living::Command lc;
            lc.kind=c.kind; lc.order=c.order; lc.reachM=float(c.reachMm)*.001f; lc.massKg=float(c.massG)*.001f; lc.player=int(peer);
            world.command(lc);
        }
    }
    void step() { world.step(); }
    std::uint64_t digest() const { return world.digest(); }
    Bytes snapshot() const { return world.snapshot(); }
    bool restore(const Bytes& b) { return world.restore(b); }
};

// realm::Realm (weather, fire, villages) under lockstep or rollback: the living world as in
// LivingSim, plus each peer's realm actions; the digest and snapshots cover the whole realm.
struct RealmSim {
    realm::Realm& realm;
    void apply(std::uint32_t peer,const Input& in) {
        LivingSim{realm.world()}.apply(peer,in);
        for (const auto& a:in.acts)
            realm.act({a.kind,int(peer),float(a.xMm)*.001f,float(a.zMm)*.001f,float(a.radiusMm)*.001f});
    }
    void step() { realm.step(); }
    std::uint64_t digest() const { return realm.digest(); }
    Bytes snapshot() const { return realm.snapshot(); }
    bool restore(const Bytes& b) { return realm.restore(b); }
};

// The realm with its quests (Quest.h): journal, village tasks and goals travel with the session.
struct QuestSim {
    realm::Realm& realm;
    quest::Quests& quests;
    void apply(std::uint32_t peer,const Input& in) { RealmSim{realm}.apply(peer,in); }
    void step() { quest::Play{realm,quests}.step(); }
    std::uint64_t digest() const { return quest::Play{realm,quests}.digest(); }
    Bytes snapshot() const { return quest::Play{realm,quests}.snapshot(); }
    bool restore(const Bytes& b) { return quest::Play{realm,quests}.restore(b); }
};

// ---------------------------------------------------------------- lockstep

struct Desync {
    std::int64_t tick=0;          // first tick whose digests differ
    std::uint32_t peer=0;         // the peer that disagrees with us
    std::uint64_t ours=0, theirs=0;
};

class Lockstep {
public:
    // peers: slots in the session, self: our slot, delay: input delay in ticks (>=1),
    // hashEvery: digest exchange period in ticks.
    Lockstep(std::uint32_t peers,std::uint32_t self,int delay=3,int hashEvery=15)
        : peers_(peers), self_(self), delay_(std::max(delay,1)), hashEvery_(std::max(hashEvery,1)) {
        // The first `delay` ticks have no input from anybody: everyone starts idle.
        for (std::int64_t t=0;t<delay_;++t) for (std::uint32_t p=0;p<peers_;++p) inputs_[t][p]=Input{};
        next_=delay_;
    }

    std::int64_t tick() const { return tick_; }
    std::uint32_t self() const { return self_; }
    int delay() const { return delay_; }
    // Our input is missing for a tick within the delay window: submit() before advance().
    // Only after join() or resume(), when the inputs we had sent before are already used.
    bool owes() const { return next_<tick_+delay_; }

    // Our input for the next free tick (now + delay); returns the message to send to all peers.
    Bytes submit(Input in) {
        const std::int64_t t=next_++;
        Message m; m.kind=Kind::input; m.peer=self_; m.tick=t; m.input=std::move(in);
        if (m.input.commands.size()>kMaxCommands) m.input.commands.resize(kMaxCommands);   // ours too, or our world would differ
        if (m.input.acts.size()>kMaxCommands) m.input.acts.resize(kMaxCommands);
        inputs_[t][self_]=m.input;
        return encode(m);
    }
    // A peer's message, in any order, possibly repeated. False: malformed or a peer that
    // contradicts itself (two different inputs for one tick).
    bool receive(const Bytes& b) {
        const auto m=decode(b);
        if (!m || m->peer>=peers_ || m->tick>tick_+kMaxAhead) return false;
        if (m->kind==Kind::digest && m->tick%hashEvery_!=0) return false;
        if (m->kind==Kind::input) {
            if (m->tick<tick_) {   // already stepped: only a repeat of what we used is fine
                if (m->tick<base_) return true;   // before our snapshot: nothing to compare with
                const auto& used=log_[std::size_t(m->tick-base_)];
                const auto it=used.find(m->peer);
                return it!=used.end() && it->second==m->input;
            }
            auto& slot=inputs_[m->tick];
            const auto it=slot.find(m->peer);
            if (it!=slot.end()) return it->second==m->input;
            slot.emplace(m->peer,m->input);
        } else {
            remote_[m->tick][m->peer]=m->digest;
            check(m->tick);
        }
        return true;
    }

    // All peers' inputs for the next tick have arrived.
    bool ready() const {
        const auto it=inputs_.find(tick_);
        return it!=inputs_.end() && it->second.size()==peers_;
    }

    // Step the simulation one tick if ready(). Returns the digest message to broadcast on
    // hash ticks (empty otherwise or when not ready).
    template<class Sim> std::optional<Bytes> advance(Sim& sim) {
        if (!ready()) return std::nullopt;
        auto node=inputs_.extract(tick_);
        for (const auto& [p,in]:node.mapped()) sim.apply(p,in);
        log_.push_back(std::move(node.mapped()));
        sim.step();
        ++tick_;
        if (tick_%hashEvery_!=0) return Bytes{};
        const auto d=sim.digest();
        local_[tick_]=d;
        check(tick_);
        Message m; m.kind=Kind::digest; m.peer=self_; m.tick=tick_; m.digest=d;
        return encode(m);
    }

    const std::optional<Desync>& desync() const { return desync_; }
    // Inputs of every stepped tick from base(), peer by peer: a late joiner replays them
    // (replay(), from tick 0 only).
    const std::vector<std::map<std::uint32_t,Input>>& log() const { return log_; }
    std::int64_t base() const { return base_; }

    // Late join without replay: our world at the current tick, its digest and the inputs we
    // hold for later ticks. Take it between advance() calls.
    template<class Sim> Bytes snapshot(const Sim& sim) const {
        detail::Writer w;
        w.u32(kSnapshotMagic); w.u32(kProtocol); w.u64(std::uint64_t(tick_)); w.u64(sim.digest());
        const Bytes world=sim.snapshot();
        w.u64(world.size()); w.out.insert(w.out.end(),world.begin(),world.end());
        w.u32(std::uint32_t(inputs_.size()));
        for (const auto& [t,slot]:inputs_) {
            w.u64(std::uint64_t(t)); w.u32(std::uint32_t(slot.size()));
            for (const auto& [p,in]:slot) { w.u32(p); in.write(w); }
        }
        return w.out;
    }
    // Restore a snapshot into a world built from the same ticket and continue in lockstep from
    // its tick (then submit() while owes()). False on malformed bytes or a world that restores to a
    // different digest; the world is then as it was before.
    template<class Sim> bool join(Sim& sim,const Bytes& b) {
        detail::Reader r{b};
        if (r.u32()!=kSnapshotMagic || r.u32()!=kProtocol) return false;
        const auto t=std::int64_t(r.u64());
        const auto digest=r.u64();
        const auto n=r.u64();
        if (!r.ok || t<0 || t>valid::kTicks || n>b.size()-r.at) return false;
        const Bytes world(b.begin()+std::ptrdiff_t(r.at),b.begin()+std::ptrdiff_t(r.at+n));
        r.at+=std::size_t(n);
        std::map<std::int64_t,std::map<std::uint32_t,Input>> pending;
        const auto ticks=r.u32();
        for (std::uint32_t i=0;i<ticks && r.ok;++i) {
            const auto tt=std::int64_t(r.u64());
            const auto k=r.u32();
            if (k>peers_ || tt<t || tt>t+kMaxAhead) return false;
            auto& slot=pending[tt];
            for (std::uint32_t j=0;j<k && r.ok;++j) { const auto p=r.u32(); auto in=Input::read(r); if (p>=peers_) return false; slot[p]=std::move(in); }
        }
        if (!r.ok || r.at!=b.size()) return false;
        const Bytes before=sim.snapshot();
        if (!sim.restore(world) || sim.digest()!=digest) { sim.restore(before); return false; }
        log_.clear(); base_=t; tick_=t;
        inputs_=std::move(pending);
        local_.clear(); remote_.clear(); desync_.reset();
        next_=tick_;
        for (const auto& [tt,slot]:inputs_) if (slot.count(self_)) next_=std::max(next_,tt+1);
        return true;
    }

    // Catch a fresh simulation up to the session by replaying a log from tick 0.
    template<class Sim> static void replay(Sim& sim,const std::vector<std::map<std::uint32_t,Input>>& log) {
        for (const auto& tick:log) { for (const auto& [p,in]:tick) sim.apply(p,in); sim.step(); }
    }

    // A late joiner: take over a log (replay() it first), then continue in lockstep.
    void resume(const std::vector<std::map<std::uint32_t,Input>>& log,
                const std::map<std::int64_t,std::map<std::uint32_t,Input>>& pending) {
        log_=log; base_=0; tick_=std::int64_t(log.size());
        inputs_.clear();
        for (const auto& [t,slot]:pending) if (t>=tick_) inputs_[t]=slot;
        next_=tick_;
        for (const auto& [t,slot]:inputs_) if (slot.count(self_)) next_=std::max(next_,t+1);
    }
    // Inputs received but not stepped yet (what a joiner also needs besides the log).
    const std::map<std::int64_t,std::map<std::uint32_t,Input>>& pending() const { return inputs_; }
    // Every input we hold from tick `from` (stepped ones from the log, then pending), as the
    // messages that carried them. After a relay is replaced (host migration), peers swap these
    // so that an input the old relay passed to only some of them reaches all; receive() takes
    // the repeats.
    std::vector<Bytes> resend(std::int64_t from) const { return detail::resend(from,base_,log_,inputs_); }

private:
    void check(std::int64_t t) {
        if (desync_ && desync_->tick<=t) return;
        const auto l=local_.find(t);
        const auto r=remote_.find(t);
        if (l==local_.end() || r==remote_.end()) return;
        for (const auto& [p,d]:r->second)
            if (d!=l->second) { desync_=Desync{t,p,l->second,d}; return; }
        if (r->second.size()+1>=peers_) { local_.erase(l); remote_.erase(r); }   // everyone agreed
    }

    std::uint32_t peers_, self_;
    int delay_, hashEvery_;
    static constexpr std::uint32_t kSnapshotMagic=0x504e5347;   // "GSNP"
    std::int64_t tick_=0, next_=0, base_=0;
    std::map<std::int64_t,std::map<std::uint32_t,Input>> inputs_;
    std::map<std::int64_t,std::uint64_t> local_;
    std::map<std::int64_t,std::map<std::uint32_t,std::uint64_t>> remote_;
    std::vector<std::map<std::uint32_t,Input>> log_;
    std::optional<Desync> desync_;
};

// ---------------------------------------------------------------- rollback

// Rollback instead of waiting: a tick whose remote inputs have not arrived is stepped with a
// prediction (the peer's last input, moved on by its velocity, without commands). When the real
// input arrives and differs, the world is restored from the snapshot before that tick and
// stepped again up to now. A world snapshot is kept for every unconfirmed tick, so a tick costs
// one snapshot more than lockstep (about 1 ms on Earth). Digests are exchanged for confirmed
// ticks only (all inputs real), so desync detection is the same as in Lockstep. The Sim also
// needs snapshot() and restore(). Events of predicted ticks can be stepped again or undone.
class Rollback {
public:
    // window: how many ticks the world may run ahead of the last confirmed one before it waits.
    // tickS: tick length, for moving a predicted player on by its velocity.
    Rollback(std::uint32_t peers,std::uint32_t self,int delay=1,int hashEvery=15,int window=8,float tickS=1.f/30)
        : peers_(peers), self_(self), delay_(std::max(delay,1)), hashEvery_(std::max(hashEvery,1)),
          window_(std::max(window,1)), tickS_(tickS) {
        for (std::int64_t t=0;t<delay_;++t) for (std::uint32_t p=0;p<peers_;++p) inputs_[t][p]=Input{};
        next_=delay_;
    }

    std::int64_t tick() const { return tick_; }
    // First tick not yet stepped with every peer's real input.
    std::int64_t confirmed() const { return confirmed_; }
    std::uint32_t self() const { return self_; }
    // Our input is missing for a tick within the delay window: submit() before advance().
    // Only after join(), when the inputs the dropped process had sent are used up.
    bool owes() const { return next_<tick_+delay_; }

    Bytes submit(Input in) {
        const std::int64_t t=next_++;
        Message m; m.kind=Kind::input; m.peer=self_; m.tick=t; m.input=std::move(in);
        if (m.input.commands.size()>kMaxCommands) m.input.commands.resize(kMaxCommands);   // ours too, or our world would differ
        if (m.input.acts.size()>kMaxCommands) m.input.acts.resize(kMaxCommands);
        inputs_[t][self_]=m.input;
        return encode(m);
    }
    bool receive(const Bytes& b) {
        const auto m=decode(b);
        if (!m || m->peer>=peers_ || m->tick>tick_+kMaxAhead) return false;
        if (m->kind==Kind::digest && m->tick%hashEvery_!=0) return false;
        if (m->kind==Kind::digest) { remote_[m->tick][m->peer]=m->digest; check(m->tick); return true; }
        if (m->tick<confirmed_) {
            if (m->tick<base_) return true;   // before our snapshot: nothing to compare with
            const auto& used=log_[std::size_t(m->tick-base_)];
            const auto it=used.find(m->peer);
            return it!=used.end() && it->second==m->input;
        }
        auto& slot=inputs_[m->tick];
        const auto it=slot.find(m->peer);
        if (it!=slot.end()) return it->second==m->input;
        slot.emplace(m->peer,m->input);
        // Stepped already on a prediction: step again from that tick if it was wrong.
        if (m->tick<tick_) {
            const auto& guess=used_[std::size_t(m->tick-confirmed_)];
            const auto g=guess.find(m->peer);
            if (g==guess.end() || !(g->second==m->input)) dirty_=std::min(dirty_,m->tick);
        }
        return true;
    }

    // Step one tick (unless `window` ticks ahead of the confirmed one), after first stepping
    // again from the earliest mispredicted tick. Returns the digest messages of newly confirmed
    // hash ticks, to broadcast (empty when there are none); nullopt when it had to wait.
    template<class Sim> std::optional<std::vector<Bytes>> advance(Sim& sim) {
        auto out=settle(sim);
        if (tick_-confirmed_>=window_) return std::nullopt;
        stepOnce(sim,tick_);
        confirm(out);
        return out;
    }
    // Step again from the earliest mispredicted tick and confirm what can be, without a new
    // tick (to finish a session, or while waiting). Returns digest messages as advance() does.
    template<class Sim> std::vector<Bytes> settle(Sim& sim) {
        if (dirty_<tick_) {
            const auto from=dirty_, to=tick_;
            if (!sim.restore(snaps_[std::size_t(from-confirmed_)])) throw std::runtime_error("sync: rollback restore failed");
            for (auto t=from;t<to;++t) stepOnce(sim,t);
            ++rollbacks_; resimulated_+=to-from;
        }
        dirty_=std::numeric_limits<std::int64_t>::max();
        std::vector<Bytes> out;
        confirm(out);
        return out;
    }

    const std::optional<Desync>& desync() const { return desync_; }
    // Confirmed inputs of ticks base()..confirmed()-1 (Lockstep::replay takes them from tick 0).
    const std::vector<std::map<std::uint32_t,Input>>& log() const { return log_; }
    std::int64_t base() const { return base_; }

    // Rejoin: the confirmed world (every input real), its digest and the real inputs we hold
    // for later ticks. The current, possibly predicted world is put back afterwards. Take it
    // between advance() calls; a peer that drops out comes back with join().
    template<class Sim> Bytes snapshot(Sim& sim) {
        for (const auto& d:settle(sim)) pendingDigests_.push_back(d);
        Bytes world;
        std::uint64_t digest=0;
        if (tick_>confirmed_) {
            const Bytes now=sim.snapshot();
            world=snaps_.front();
            if (!sim.restore(world)) throw std::runtime_error("sync: rollback restore failed");
            digest=sim.digest();
            if (!sim.restore(now)) throw std::runtime_error("sync: rollback restore failed");
        } else { world=sim.snapshot(); digest=sim.digest(); }
        detail::Writer w;
        w.u32(kSnapshotMagic); w.u32(kProtocol); w.u64(std::uint64_t(confirmed_)); w.u64(digest);
        w.u64(world.size()); w.out.insert(w.out.end(),world.begin(),world.end());
        w.u32(std::uint32_t(inputs_.size()));
        for (const auto& [t,slot]:inputs_) {
            w.u64(std::uint64_t(t)); w.u32(std::uint32_t(slot.size()));
            for (const auto& [p,in]:slot) { w.u32(p); in.write(w); }
        }
        return w.out;
    }
    // Every real input we hold from tick `from` (confirmed ones from the log, then later ones),
    // as messages: see Lockstep::resend.
    std::vector<Bytes> resend(std::int64_t from) const { return detail::resend(from,base_,log_,inputs_); }
    // Digest messages confirmed while taking a snapshot, to broadcast.
    std::vector<Bytes> takeDigests() { auto out=std::move(pendingDigests_); pendingDigests_.clear(); return out; }
    // Restore a snapshot into a world built from the same ticket and continue from its tick
    // (then submit() inputs as usual). False on malformed bytes or a different digest; the world
    // is then as it was before.
    template<class Sim> bool join(Sim& sim,const Bytes& b) {
        detail::Reader r{b};
        if (r.u32()!=kSnapshotMagic || r.u32()!=kProtocol) return false;
        const auto t=std::int64_t(r.u64());
        const auto digest=r.u64();
        const auto n=r.u64();
        if (!r.ok || t<0 || t>valid::kTicks || n>b.size()-r.at) return false;
        const Bytes world(b.begin()+std::ptrdiff_t(r.at),b.begin()+std::ptrdiff_t(r.at+n));
        r.at+=std::size_t(n);
        std::map<std::int64_t,std::map<std::uint32_t,Input>> pending;
        const auto ticks=r.u32();
        for (std::uint32_t i=0;i<ticks && r.ok;++i) {
            const auto tt=std::int64_t(r.u64());
            const auto k=r.u32();
            if (k>peers_ || tt<t || tt>t+kMaxAhead) return false;
            auto& slot=pending[tt];
            for (std::uint32_t j=0;j<k && r.ok;++j) { const auto p=r.u32(); auto in=Input::read(r); if (p>=peers_) return false; slot[p]=std::move(in); }
        }
        if (!r.ok || r.at!=b.size()) return false;
        const Bytes before=sim.snapshot();
        if (!sim.restore(world) || sim.digest()!=digest) { sim.restore(before); return false; }
        base_=confirmed_=tick_=t;
        dirty_=std::numeric_limits<std::int64_t>::max();
        inputs_=std::move(pending);
        log_.clear(); snaps_.clear(); used_.clear();
        digests_.clear(); local_.clear(); remote_.clear(); desync_.reset();
        next_=tick_;
        for (const auto& [tt,slot]:inputs_) if (slot.count(self_)) next_=std::max(next_,tt+1);
        return true;
    }
    std::int64_t rollbacks() const { return rollbacks_; }
    std::int64_t resimulated() const { return resimulated_; }
    std::int64_t predicted() const { return predicted_; }

private:
    // The input used for tick t: real if it is in, else the peer's last known one moved on.
    Input inputFor(std::uint32_t p,std::int64_t t,bool& real) const {
        const auto it=inputs_.find(t);
        if (it!=inputs_.end()) { const auto q=it->second.find(p); if (q!=it->second.end()) { real=true; return q->second; } }
        real=false;
        // The latest earlier tick with this peer's real input (pending, else the confirmed log).
        for (auto r=std::make_reverse_iterator(inputs_.lower_bound(t));r!=inputs_.rend();++r) {
            const auto q=r->second.find(p);
            if (q!=r->second.end()) return predict(q->second,t-r->first);
        }
        for (auto k=log_.size();k-->0;) {
            const auto q=log_[k].find(p);
            if (q!=log_[k].end()) return predict(q->second,t-(base_+std::int64_t(k)));
        }
        return Input{};
    }
    Input predict(Input in,std::int64_t ahead) const {
        in.commands.clear(); in.acts.clear();
        const double s=double(ahead)*double(tickS_);
        constexpr double far=double(valid::kFarM)*1000.0;
        in.xMm=std::int32_t(std::lround(std::clamp(double(in.xMm)+double(std::lround(double(in.vxMm)*s)),-far,far)));
        in.zMm=std::int32_t(std::lround(std::clamp(double(in.zMm)+double(std::lround(double(in.vzMm)*s)),-far,far)));
        return in;
    }
    template<class Sim> void stepOnce(Sim& sim,std::int64_t t) {
        const auto k=std::size_t(t-confirmed_);
        if (snaps_.size()<=k) { snaps_.resize(k+1); used_.resize(k+1); }
        snaps_[k]=sim.snapshot();
        auto& used=used_[k];
        used.clear();
        for (std::uint32_t p=0;p<peers_;++p) {
            bool real=false;
            used[p]=inputFor(p,t,real);
            if (!real) ++predicted_;
        }
        for (const auto& [p,in]:used) sim.apply(p,in);
        sim.step();
        tick_=t+1;
        if (tick_%hashEvery_==0) digests_[tick_]=sim.digest();
    }
    // Move the confirmed tick past every stepped tick whose inputs are all real by now (a real
    // input that matched the guess needs no new step).
    void confirm(std::vector<Bytes>& out) {
        while (confirmed_<tick_) {
            const auto it=inputs_.find(confirmed_);
            if (it==inputs_.end() || it->second.size()<peers_) break;
            log_.push_back(std::move(it->second));
            inputs_.erase(it);
            snaps_.erase(snaps_.begin()); used_.erase(used_.begin());
            ++confirmed_;
            const auto d=digests_.find(confirmed_);
            if (d!=digests_.end()) {
                Message m; m.kind=Kind::digest; m.peer=self_; m.tick=confirmed_; m.digest=d->second;
                local_[confirmed_]=d->second;
                digests_.erase(d);
                check(confirmed_);
                out.push_back(encode(m));
            }
        }
    }
    void check(std::int64_t t) {
        if (desync_ && desync_->tick<=t) return;
        const auto l=local_.find(t);
        const auto r=remote_.find(t);
        if (l==local_.end() || r==remote_.end()) return;
        for (const auto& [p,d]:r->second)
            if (d!=l->second) { desync_=Desync{t,p,l->second,d}; return; }
        if (r->second.size()+1>=peers_) { local_.erase(l); remote_.erase(r); }
    }

    std::uint32_t peers_, self_;
    int delay_, hashEvery_, window_;
    float tickS_;
    static constexpr std::uint32_t kSnapshotMagic=0x52534e47;   // "GNSR"
    std::int64_t tick_=0, next_=0, confirmed_=0, base_=0;
    std::vector<Bytes> pendingDigests_;
    std::int64_t dirty_=std::numeric_limits<std::int64_t>::max();
    std::int64_t rollbacks_=0, resimulated_=0, predicted_=0;
    std::map<std::int64_t,std::map<std::uint32_t,Input>> inputs_;   // real inputs of ticks >= confirmed
    std::vector<Bytes> snaps_;                                       // world before tick confirmed+k
    std::vector<std::map<std::uint32_t,Input>> used_;                // inputs stepped at tick confirmed+k
    std::map<std::int64_t,std::uint64_t> digests_, local_;
    std::map<std::int64_t,std::map<std::uint32_t,std::uint64_t>> remote_;
    std::vector<std::map<std::uint32_t,Input>> log_;
    std::optional<Desync> desync_;
};

} // namespace aiverse::genesis::sync
