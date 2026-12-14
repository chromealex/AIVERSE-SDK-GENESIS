#pragma once
// GENESIS living world, crowd step: every member of a warm herd near the player moves on its own.
//
// Warm herds (Living.h) are a point on a seeded path with members in formation slots. Inside
// Config::crowdM the members get a state of their own and this step moves them every tick:
//   graze      each member walks to its slot plus a seeded offset that changes every few seconds,
//              so a herd mills about instead of sliding as a rigid figure;
//   separation members keep the species' spacing from each other;
//   alarm      when something panics a nearby herd, this herd flees as a whole; every member first
//              stays where it stands and bolts after a delay that grows with its distance from the
//              threat, so the panic runs through the herd as a wave.
// The step is integers only (32-bit, no division of negative numbers, no overflow for the clamped
// ranges below) and reads the previous state only (Jacobi), so one thread per member on a GPU
// produces the same bits as this CPU reference: examples/scene/CrowdGpu.h is the GPU twin and
// genesis_crowd_gpu checks it bit for bit. It is the same in both numeric modes.
//
// Units: positions are offsets from the herd's path point in millimetres (|p| <= 200 m), velocities
// millimetres per second relative to the moving path point (|v| <= 30 m/s), one tick 34/1024 s.
#include <algorithm>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::living::crowd {

struct Member { std::int32_t sx=0, sz=0, herd=0, index=0; };   // formation slot (mm), herd row, member number
struct Herd {
    std::int32_t base=0, count=0, spacing=1000, cruise=1000;     // first member row, members, spacing mm, walk mm/s
    std::int32_t graze=500, seed=1, period=240, sprint=3000;     // graze radius mm, seed, ticks per graze target, mm/s
    std::int32_t alarmX=0, alarmZ=0, alarmTick=-1, pad=0;        // flee velocity of the path point (mm/s) and its start
};
struct State { std::int32_t px=0, pz=0, vx=0, vz=0; };

struct Batch {
    std::uint32_t tick=0;
    std::vector<Member> members;
    std::vector<Herd> herds;
    std::vector<State> state;   // one per member, the previous tick
};

constexpr std::int32_t kMaxOffset=200000, kMaxSpeed=30000, kSteerReach=20000;

namespace detail {
inline std::uint32_t hash(std::uint32_t x) {
    x*=0x9E3779B1u; x^=x>>16; x*=0x85EBCA6Bu; x^=x>>13; x*=0xC2B2AE35u; x^=x>>16; return x;
}
inline std::uint32_t isqrt(std::uint32_t n) {
    std::uint32_t r=0, b=1u<<30;
    while (b>n) b>>=2;
    while (b) {
        if (n>=r+b) { n-=r+b; r=(r>>1)+b; } else r>>=1;
        b>>=2;
    }
    return r;
}
// a / b for b > 0, truncating toward zero, through unsigned division only.
inline std::int32_t sdiv(std::int32_t a,std::int32_t b) {
    return a<0 ? -std::int32_t(std::uint32_t(-a)/std::uint32_t(b)) : std::int32_t(std::uint32_t(a)/std::uint32_t(b));
}
inline std::int32_t clampi(std::int32_t v,std::int32_t lo,std::int32_t hi) { return v<lo ? lo : v>hi ? hi : v; }
} // namespace detail

// One member, one tick. The GPU kernel (CrowdGpu.h) is this function line for line.
inline State stepMember(const Batch& b,std::uint32_t i) {
    using namespace detail;
    const Member m=b.members[i];
    Herd h=b.herds[std::size_t(m.herd)];
    h.cruise=clampi(h.cruise,0,kMaxSpeed); h.sprint=clampi(h.sprint,0,kMaxSpeed); h.graze=clampi(h.graze,0,8000);
    const State s=b.state[i];
    // Graze target: slot plus a seeded offset, new every `period` ticks (members out of phase).
    const std::uint32_t seed=std::uint32_t(h.seed)^std::uint32_t(m.index)*0x27d4eb2du;
    const std::uint32_t period=std::uint32_t(std::max(h.period,1));
    const std::uint32_t epoch=(b.tick+hash(seed)%period)/period;
    const std::uint32_t g=hash(seed^(epoch*0x165667b1u));
    const std::int32_t gx=((std::int32_t(g&1023u)-512)*h.graze)>>9;
    const std::int32_t gz=((std::int32_t((g>>10)&1023u)-512)*h.graze)>>9;
    const std::int32_t tx=clampi(m.sx+gx-s.px,-kSteerReach,kSteerReach), tz=clampi(m.sz+gz-s.pz,-kSteerReach,kSteerReach);
    const std::int32_t d=std::int32_t(isqrt(std::uint32_t(tx*tx)+std::uint32_t(tz*tz)));
    std::int32_t cap=h.cruise;
    std::int32_t want=std::min(h.cruise/2,d);   // grazing walk, slowing down on arrival
    bool still=false;
    if (h.alarmTick>=0 && (h.alarmX|h.alarmZ)!=0) {
        // Members nearer the threat (behind the flee direction) bolt first.
        const std::int32_t ax=clampi(h.alarmX,-kMaxSpeed,kMaxSpeed), az=clampi(h.alarmZ,-kMaxSpeed,kMaxSpeed);
        const std::int32_t al=std::max<std::int32_t>(std::int32_t(isqrt(std::uint32_t(ax*ax)+std::uint32_t(az*az))),1);
        const std::int32_t ux=sdiv(ax*1000,al), uz=sdiv(az*1000,al);
        const std::int32_t px=clampi(s.px,-40000,40000), pz=clampi(s.pz,-40000,40000);
        const std::int32_t proj=sdiv(px*ux+pz*uz,1000);
        const std::int32_t delay=clampi(proj+30000,0,60000)/300;
        cap=h.sprint;
        if (std::int32_t(b.tick)-h.alarmTick<delay) still=true;
        else want=std::min(h.sprint,d*2);
    }
    std::int32_t dx=0, dz=0;
    if (still) { dx=-clampi(h.alarmX,-kMaxSpeed,kMaxSpeed); dz=-clampi(h.alarmZ,-kMaxSpeed,kMaxSpeed); }
    else if (d>200) { dx=sdiv(tx*want,d); dz=sdiv(tz*want,d); }
    // Separation from the herd's other members (previous positions).
    const std::int32_t sp=clampi(h.spacing,100,6000);
    for (std::int32_t j=h.base;j<h.base+h.count;++j) {
        if (std::uint32_t(j)==i) continue;
        const State o=b.state[std::size_t(j)];
        const std::int32_t ex=s.px-o.px, ez=s.pz-o.pz;
        if (ex>=sp || ex<=-sp || ez>=sp || ez<=-sp) continue;
        const std::uint32_t e2=std::uint32_t(ex*ex)+std::uint32_t(ez*ez);
        if (e2>=std::uint32_t(sp*sp)) continue;
        const std::int32_t push=sdiv((sp-std::int32_t(isqrt(e2)))*std::min(h.cruise,kMaxSpeed/2),sp);
        if (e2==0) { dx+=std::uint32_t(j)<i ? push : -push; continue; }
        const std::int32_t e=std::max<std::int32_t>(std::int32_t(isqrt(e2)),1);
        dx+=sdiv(ex*push,e); dz+=sdiv(ez*push,e);
    }
    dx=clampi(dx,-kMaxSpeed,kMaxSpeed); dz=clampi(dz,-kMaxSpeed,kMaxSpeed);
    // Steer: a quarter of the way to the wanted velocity per tick, then the speed cap.
    State n;
    n.vx=clampi(s.vx+((dx-s.vx)>>2),-kMaxSpeed,kMaxSpeed);
    n.vz=clampi(s.vz+((dz-s.vz)>>2),-kMaxSpeed,kMaxSpeed);
    cap=clampi(cap,1,kMaxSpeed);
    const std::uint32_t v2=std::uint32_t(n.vx*n.vx)+std::uint32_t(n.vz*n.vz);
    if (v2>std::uint32_t(cap*cap)) {
        const std::int32_t vl=std::max<std::int32_t>(std::int32_t(isqrt(v2)),1);
        n.vx=sdiv(n.vx*cap,vl); n.vz=sdiv(n.vz*cap,vl);
    }
    n.px=clampi(s.px+((n.vx*34+512)>>10),-kMaxOffset,kMaxOffset);
    n.pz=clampi(s.pz+((n.vz*34+512)>>10),-kMaxOffset,kMaxOffset);
    return n;
}

// CPU reference: every member of the batch, one tick.
inline void step(const Batch& b,std::vector<State>& out) {
    out.resize(b.members.size());
    for (std::uint32_t i=0;i<b.members.size();++i) out[i]=stepMember(b,i);
}

inline std::uint64_t hashOf(const std::vector<State>& s) {
    std::uint64_t h=1469598103934665603ULL;
    for (const auto& x:s) for (std::int32_t v:{x.px,x.pz,x.vx,x.vz}) { h^=std::uint32_t(v); h*=1099511628211ULL; }
    return h;
}

} // namespace aiverse::genesis::living::crowd
