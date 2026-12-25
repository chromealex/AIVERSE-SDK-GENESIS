#pragma once
// The body plans against Earth data their costs were not set from
// (docs/body-validation.md holds the protocol, written before the first run).
//
//   size     islands (Burness, Diamond & Flannery 2001), climate (Rodriguez et
//            al. 2008), oxygen (Clapham & Karr 2012; Harrison et al. 2010),
//            centrifuges (Minois 2006)
//   speed    the maximum-speed curves of Hirt et al. (2017)
//   shape    bone and wing scaling (Christiansen 1999; birds); trunk against mass
//   climate  the cheapest plan in five climates that all hold Earth's animals
//
// A row marked `known` is a recorded disagreement, asserted as such, so a change
// to it shows up in review. tests/BodyValidation.cpp asserts the rows.
#include "Behavior.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace aiverse::genesis::bodyplan::validation {

struct Row {
    std::string group, item;
    double model=0, reference=0, lo=0, hi=0;
    const char* source="";
    bool known=false;          // a documented disagreement: pass means "still disagrees"
    bool calibration=false;    // the model was given this number: no evidence
    std::string note;          // what the model gives instead; `item` stays a stable name
    bool pass() const { return known ? !(model>=lo && model<=hi) : model>=lo && model<=hi; }
};

struct Climate { const char* name; I temperature_C, rain_mm, swing_C, light_permille; };
inline constexpr Climate temperateForest{"temperate forest",10,1000,12,870};
inline constexpr Climate tundra{"tundra",-10,250,17,600};
inline constexpr std::array<Climate,5> climates{{
    {"rainforest",26,2500,1,1200}, {"savanna",25,900,4,1200}, {"desert",24,100,10,1150},
    {"boreal forest",-2,500,18,700}, tundra}};

inline Environment earth(const Climate& c,Niche n=Niche::grazer) {
    Environment e;
    e.temperature_C=n==Niche::swimmer ? std::max<I>(c.temperature_C,-1) : c.temperature_C;
    e.rain_mm=c.rain_mm; e.swing_C=c.swing_C; e.light_permille=c.light_permille;
    return e;
}

// Hirt et al. (2017), Supplementary Table 4: top speed in m/s of a body of this mass.
inline double recordSpeed(Niche n,I massMg) {
    struct Fit { double a,b,h,i; };
    const Fit k=n==Niche::flyer ? Fit{142.8,.24,2.4,-.72} : n==Niche::swimmer ? Fit{11.2,.36,19.5,-.56} : Fit{25.5,.26,22,-.6};
    const double kg=double(massMg)*1e-6;
    return k.a*std::pow(kg,k.b)*(1-std::exp(-k.h*std::pow(kg,k.i)))/3.6;
}

// Earth's plan of the niche, regardless of cover.
inline bool likeEarth(const Plan& p) {
    if (!p.viable) return false;
    const bool warm=p.thermo==Thermo::endotherm, bones=p.skeleton==Skeleton::endo;
    switch (p.niche) {
        case Niche::grazer: case Niche::predator: return p.form==Form::legged && bones && warm && p.legPairs==2;
        case Niche::flyer: return p.form==Form::legged && bones && warm && p.wingPairs==1;
        case Niche::crawler: return p.form==Form::legged && p.skeleton==Skeleton::exo && p.legPairs==3;
        case Niche::swimmer: return p.form==Form::legged && bones && !warm;
    }
    return false;
}

inline std::vector<Row> rows() {
    std::vector<Row> out;
    const auto add=[&](const char* group,std::string item,double model,double ref,double lo,double hi,const char* source,bool known=false,bool calibration=false) {
        out.push_back({group,std::move(item),model,ref,lo,hi,source,known,calibration,{}});
    };
    const auto ratio=[](I a,I b) { return double(a)/double(b); };
    const Environment base;
    const auto grown=[](Niche n,const Environment& e,Thermo t) {
        // The same walker in warm and in cold blood, each in a cover of its own.
        return develop(n,e,{Skeleton::endo,t,t==Thermo::endotherm ? Cover::fur : Cover::scales,2,0,0,Form::legged});
    };
    const auto warm=grown(Niche::grazer,base,Thermo::endotherm), warmHunter=grown(Niche::predator,base,Thermo::endotherm);

    const char* burness="Burness, Diamond & Flannery 2001";
    add("size","grazer mass, cold-blooded / warm-blooded",ratio(grown(Niche::grazer,base,Thermo::ectotherm).massMg,warm.massMg),16,8,32,burness,true);
    add("size","predator mass, cold-blooded / warm-blooded",ratio(grown(Niche::predator,base,Thermo::ectotherm).massMg,warmHunter.massMg),5,2.5,10,burness);
    add("size","warm-blooded grazer / predator mass",ratio(warm.massMg,warmHunter.massMg),14,7,28,burness,true);
    add("size","grazer mass, tundra / temperate forest",
        ratio(design(Niche::grazer,earth(tundra)).massMg,design(Niche::grazer,earth(temperateForest)).massMg),1.5,1,5,"Rodriguez et al. 2008, sign",true);
    Environment island=base; island.ocean_permille=990;
    const auto exponent=[](I a1,I m1,I a0,I m0) { return std::log(double(a1)/double(a0))/std::log(double(m1)/double(m0)); };
    const auto isle=grown(Niche::grazer,island,Thermo::endotherm);
    add("size","mass against land area, exponent",exponent(isle.massMg,factors(island).land,warm.massMg,factors(base).land),.52,.45,.55,burness,false,true);
    const auto insect=[&](I oxygen) { auto e=base; e.oxygen_permille=oxygen; return design(Niche::crawler,e).lengthMm; };
    add("size","insect length, 35 % / 21 % O2",ratio(insect(350),insect(210)),1.5,1,2,"Clapham & Karr 2012, sign");
    add("size","insect length, 12 % / 21 % O2",ratio(insect(120),insect(210)),.8,.5,1,"Harrison et al. 2010, sign",true);
    auto heavy=base; heavy.gravity_mg=2000;
    add("size","grazer mass, 2 g / 1 g",ratio(grown(Niche::grazer,heavy,Thermo::endotherm).massMg,warm.massMg),.9,0,1,"Minois 2006, sign");

    // Records are set by warm muscles, so cold-blooded bodies run at 30 C.
    auto day=base; day.temperature_C=30;
    for (auto n:niches) {
        const auto p=design(n,base);
        const auto b=behavior::derive(p,p.thermo==Thermo::ectotherm ? day : base);
        add("speed",std::string(name(n))+" top speed / record curve",double(b.sprintMmS)*1e-3/recordSpeed(n,p.massMg),1,.5,2,"Hirt et al. 2017",n!=Niche::flyer);
    }

    add("shape","leg length against mass, exponent",exponent(isle.legMm,isle.massMg,warm.legMm,warm.massMg),.29,.24,.34,"Christiansen 1999");
    add("shape","leg width against mass, exponent",exponent(isle.legWidthMm,isle.massMg,warm.legWidthMm,warm.massMg),.375,.325,.425,"Christiansen 1999");
    auto thin=base; thin.oxygen_permille=105;
    const Option bird{Skeleton::endo,Thermo::endotherm,Cover::feathers,1,1,0,Form::legged};
    const auto small=develop(Niche::flyer,thin,bird), crow=develop(Niche::flyer,base,bird);
    add("shape","wing length against mass, exponent",exponent(small.wingMm,small.massMg,crow.wingMm,crow.massMg),.37,.32,.42,"bird wingspans, 0.35-0.39");

    // The trunk of a walker, an elliptic cylinder, must fit into its own mass.
    for (auto n:{Niche::grazer,Niche::predator}) {
        const auto p=design(n,base);
        add("shape",std::string(name(n))+" trunk, litres per kg of body",.7854*double(p.lengthMm)*double(p.widthMm)*double(p.depthMm)/double(p.massMg),.7,.5,.9,"flesh has the density of water",false,true);
    }

    for (auto n:niches) {
        int same=0;
        std::string odd;
        for (const auto& c:climates) {
            const auto p=design(n,earth(c,n));
            if (likeEarth(p)) ++same; else odd+=(odd.empty() ? "; not " : ", ")+std::string(c.name)+" ("+describe(p)+")";
        }
        add("climate",std::string(name(n))+": climates of five with Earth's plan",same,5,5,5,"present-day faunas",n==Niche::crawler);
        out.back().note=odd;
    }
    return out;
}

inline std::string markdown(const std::vector<Row>& rows) {
    std::string s="| group | check | model | reference | band | result | source |\n|---|---|---|---|---|---|---|\n";
    char buf[96];
    for (const auto& r:rows) {
        std::snprintf(buf,sizeof buf," | %.4g | %.4g | %.4g..%.4g | ",r.model,r.reference,r.lo,r.hi);
        s+="| "+r.group+" | "+r.item+r.note+buf+(!r.pass() ? "**FAIL**" : r.known ? "known miss" : r.calibration ? "calibration" : "pass")+" | "+r.source+" |\n";
    }
    return s;
}
} // namespace aiverse::genesis::bodyplan::validation
