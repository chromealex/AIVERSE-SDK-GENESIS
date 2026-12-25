#pragma once
// GENESIS ecosystem genome: eight heritable integer genes (0..255) that set an
// individual's costs, intake and risks in the ecosystem ledger, and the same
// genes rendered as a Morphospace body plan (`morphospace/1` trait vector).
//
// Every effect is integer and draws come from the ecosystem's SHA-256 keys,
// so a run is identical in both numeric modes. Fractional costs are charged
// as a whole joule with the matching probability ("units" are 1/256 J or
// 1/256 damage point), which keeps the exact energy ledger.
//
// The vector is the interface to the Morphospace plan (`morphospace.plan`,
// `morphospace.snapshot`) and to any mesher that consumes `morphospace/1`;
// nothing here depends on how the mesh is built.
#include "BodyPlan.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

namespace aiverse::genesis::ecosystem {
using I=std::int64_t;

enum Gene : int { size, armor, limbs, sensors, collector, fecundity, hue, pattern, geneCount };
using Genome=std::array<int,geneCount>;
inline constexpr const char* geneNames[geneCount]={
    "size","armor","limbs","sensors","collector","fecundity","hue","pattern"};

// Planet conditions the genome is selected against.
struct Planet {
    I gravity_mg=1000; // surface gravity, 1/1000 g (100..5000)
    I hazard=0;        // extra damage points per waking window (0..16): cold, UV, predators
    // Planned populations (off by default, so earlier runs stay byte-identical):
    // the species is the cheapest body plan of `niche` on this planet
    // (BodyPlan.h), founders start at that plan (genes near 128) and the
    // genome is under stabilising selection around it. The environment's
    // gravity is always gravity_mg.
    bool planned=false;
    bodyplan::Niche niche=bodyplan::Niche::grazer;
    bodyplan::Environment environment{};
    bodyplan::Environment env() const { auto e=environment; e.gravity_mg=gravity_mg; return e; }
    // The species' topology when it evolved on the planet (Evolution.h: the
    // niche's dominant line); otherwise the niche's cheapest plan.
    bool formed=false;
    bodyplan::Option form{};
    bodyplan::Plan plan() const {
        auto reference=bodyplan::design(niche,env());
        if (!formed) return reference;
        auto p=bodyplan::develop(niche,env(),form);
        p.options=std::move(reference.options);
        return p;
    }
};

inline bool valid(const Genome& g) {
    for (int x:g) if (x<0 || x>255) return false;
    return true;
}

// Integer phenotype: what the genes cost and buy in one window.
struct Traits {
    I packets=4;       // light packets the body can take per window (2..4)
    I net_J=8;         // joules kept from a 10 J packet (6..9), the rest is heat
    I upkeep_u=0;      // extra upkeep, 1/256 J per window
    I hazard_u=0;      // extra damage, 1/256 point per waking window
    I move=0;          // chance (of 256) to walk to the better lit patch
    I rank=0;          // allocation priority bucket, lower is served first
    I child_J=14, cost_J=20, threshold_J=45; // before the bias/share complexity
};

inline Traits traits(const Genome& g,const Planet& p) {
    Traits t;
    const I gravity=std::clamp<I>(p.gravity_mg,100,5000);
    t.packets=2+I(g[size])*3/256;
    t.net_J=6+I(g[collector])*4/256;
    // Bigger bodies and longer legs fight gravity; shells and eyes cost to keep.
    t.upkeep_u=I(g[size])*gravity/1500+I(g[armor])+I(g[limbs])*gravity/3000+I(g[sensors])+
               I(g[collector])/4;
    if (p.planned) {
        // The plan already pays the planet's prices at gene 128: what costs here
        // is leaving it, quadratically, for the body genes. Size still buys
        // packets and limbs still buy moves, so selection can shift the herd.
        t.upkeep_u=0;
        for (int k:{size,armor,limbs,sensors,collector}) {
            const I d=I(g[k])-128;
            t.upkeep_u+=d*d/64;
        }
        t.upkeep_u+=64;   // the plan's own upkeep
    }
    // Armour blocks up to 7/8 of the hazard, a wide collector catches more of it.
    t.hazard_u=p.hazard*(256-I(g[armor])*7/8)*(256+I(g[collector]))/256;
    t.move=g[limbs];
    // Big bodies and keen senses are served first in a crowd.
    t.rank=(510-I(g[sensors])-I(g[size]))/64;
    // Few large or many small offspring. Gene 96 is the Core 2.1 price.
    t.child_J=8+I(g[fecundity])*16/256;
    t.cost_J=t.child_J+6;
    t.threshold_J=t.cost_J+25;
    return t;
}

// Whole joules (or points) for `units`/256 with a hashed remainder draw.
inline I charge(I units,int draw) { return units/256+I(draw<units%256); }

// Child genes: each gene mutates with probability 48/256 by -16..+16.
// `bytes` are 32 hashed bytes unique to the birth.
template <class Byte>
inline Genome mutate(const Genome& g,const Byte& bytes) {
    Genome out=g;
    for (int k=0;k<geneCount;++k) {
        if (bytes(k)>=48) continue;
        const int delta=bytes(8+k)%33-16;
        out[k]=std::clamp(out[k]+delta,0,255);
    }
    return out;
}

// Founders are small and simple (genes 16..111), each line with its own
// hashed genome; costly organs have to be earned by selection.
template <class Byte>
inline Genome founder(const Byte& bytes) {
    Genome g{};
    for (int k=0;k<geneCount;++k) g[k]=16+bytes(k)*3/8;
    return g;
}
// Founders of a planned population start at their plan (genes 96..159).
template <class Byte>
inline Genome plannedFounder(const Byte& bytes) {
    Genome g{};
    for (int k=0;k<geneCount;++k) g[k]=96+bytes(k)/4;
    return g;
}

// ---- Morphospace body plan ------------------------------------------------
namespace plan {
// Fixed-point decimal text: value/1000 with three decimals.
inline std::string milli(I v) {
    char buf[32];
    const char* sign=v<0 ? "-" : "";
    const I a=v<0 ? -v : v;
    std::snprintf(buf,sizeof buf,"%s%lld.%03lld",sign,(long long)(a/1000),(long long)(a%1000));
    return buf;
}
inline I lerp(I lo,I hi,int gene) { return lo+(hi-lo)*gene/255; }
inline std::string rgb(int hue,int light) {
    hue&=255;
    // Integer hue wheel, linear RGB in thousandths.
    const I h=I(hue)*6, sector=h/256, f=h%256*1000/256;
    const I hi=lerp(350,850,light), lo=hi/4, up=lo+(hi-lo)*f/1000, dn=hi-(hi-lo)*f/1000;
    I r=hi,gr=lo,b=lo;
    switch (sector) {
        case 0: r=hi; gr=up; b=lo; break;
        case 1: r=dn; gr=hi; b=lo; break;
        case 2: r=lo; gr=hi; b=up; break;
        case 3: r=lo; gr=dn; b=hi; break;
        case 4: r=up; gr=lo; b=hi; break;
        default: r=hi; gr=lo; b=dn; break;
    }
    return "["+milli(r)+","+milli(gr)+","+milli(b)+"]";
}
inline const char* cover(const Genome& g) {
    if (g[armor]>=192) return "shell";
    if (g[armor]>=128) return "scales";
    if (g[collector]>=160) return "skin";
    if (g[sensors]>=160) return "fur";
    return "smooth";
}
// Leg pairs the genome can afford to grow: 0 (crawler) .. 3.
inline int legPairs(const Genome& g) { return g[limbs]*4/256; }
} // namespace plan

// The genome of a planned population varies its species' body plan.
inline bodyplan::Variation variation(const Genome& g) {
    return {g[size],g[armor],g[limbs],g[sensors],g[collector],g[hue],g[pattern]};
}

// The genome as a `morphospace/1` trait vector (canonical key order).
inline std::string vector(const Genome& g,const Planet& p) {
    using namespace plan;
    if (p.planned) return bodyplan::vector(p.plan(),variation(g));
    const I gravity=std::clamp<I>(p.gravity_mg,100,5000);
    const I length=lerp(250,1500,g[size]);                 // mm
    const I width=length*lerp(220,620,g[collector])/1000;
    const I depth=length*lerp(200,350,g[armor])/1000;
    const int legs=legPairs(g);
    std::string a="[";
    for (int k=0;k<legs;++k) {
        const I position=legs==1 ? 500 : 200+600*k/(legs-1);
        const I leg=length*lerp(200,700,g[limbs])/1000;
        // Heavier worlds grow thicker legs.
        const I thick=length*(60+50*std::min<I>(gravity,3000)/3000)/1000;
        if (k) a+=",";
        a+="{\"kind\":\"limb\",\"layout\":\"paired\",\"count\":1,\"position\":"+milli(position)+
           ",\"length\":"+milli(leg)+",\"width\":"+milli(thick)+",\"depth\":"+milli(thick*115/100)+
           ",\"segments\":3,\"yaw\":1.571,\"pitch\":-1.430,\"bend\":"+(k%2 ? "-0.500" : "0.500")+
           ",\"taper\":0.500,\"color\":"+rgb(g[hue],g[pattern]/2)+"}";
    }
    if (g[collector]>=128) {
        // Light-catching flaps grow with the collector gene.
        const I flap=width*lerp(300,1200,(g[collector]-128)*2)/1000;
        if (legs) a+=",";
        a+="{\"kind\":\"flap\",\"layout\":\"paired\",\"count\":1,\"position\":0.550,\"length\":"+
           milli(std::max<I>(flap,1))+",\"width\":"+milli(std::max<I>(flap*6/10,1))+
           ",\"depth\":0.010,\"segments\":2,\"yaw\":1.571,\"pitch\":0.100,\"bend\":0.000,"
           "\"taper\":0.600,\"color\":"+rgb(g[hue]+40,g[pattern])+"}";
    }
    a+="]";
    const int eyes=1+g[sensors]*3/256;
    return std::string("{\"version\":\"morphospace/1\",\"plant\":0,\"symmetry\":\"bilateral\",")+
        "\"segments\":12,\"length\":"+milli(length)+",\"width\":"+milli(width)+
        ",\"depth\":"+milli(depth)+",\"tilt\":0,\"bend\":0,\"taper\":"+milli(lerp(300,700,g[armor]))+
        ",\"head\":"+milli(lerp(150,300,g[sensors]))+",\"neck\":"+milli(lerp(50,250,g[sensors]))+
        ",\"tail\":"+milli(lerp(700,100,g[limbs]))+",\"cover\":\""+cover(g)+"\""+
        ",\"color\":"+rgb(g[hue],g[pattern])+",\"accent\":"+rgb(g[hue]+128,255-g[pattern])+
        ",\"sensors\":"+std::to_string(eyes)+",\"sensorSize\":"+milli(lerp(40,120,g[sensors]))+
        ",\"sensorPosition\":0.900,\"variation\":0.050,\"appendages\":"+a+"}";
}
} // namespace aiverse::genesis::ecosystem
