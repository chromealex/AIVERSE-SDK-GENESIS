#pragma once
// Atlas of a planet's life (method `atlas`, docs/atlas.md): every species the planet's models
// give, on one tree of life, each with its body plan, its morphospace/1 vector for the mesher
// and the reasons for each of its traits, traced back to the planet's numbers and the papers
// behind the scalings.
//
// The atlas adds no new biology. It joins what the other models already decide:
//   * `exoplanet` (ExoplanetReply.h): the planet's derived conditions, how far life gets
//     (stage none / subsurface / microbial / plants / animals), the habitats and the `why`
//     of each conclusion with its sources;
//   * `biomes` + `history` (Biome.h, History.h): every biome's plants, and its animals as the
//     dominant lines of evolution inside each biome, with the tree of life;
//   * `bodyplan` / `plantplan` costs (BodyPlan.h, PlantPlan.h): why each trait won, as the
//     price of the body that was kept against the cheapest body that differs in that trait.
// Animals appear only at the `animals` stage and land plants only where the exoplanet model
// lets them grow (ozone or a star weak in UV-B): the history model itself runs on any planet.
// When the planet is outside the biome model's range (thick CO2 air, a close-in orbit) the
// atlas falls back to planet-wide plans (`mode: "planet"`): one climate, cheapest plants,
// evolved animals of Evolution.h.
//
// Integers only after the exoplanet reply (which is itself byte-identical across numeric
// modes), so the atlas is too (test atlas_parity).
#include "AtlasId.h"
#include "Biome.h"
#include "BodyPlan.h"
#include "Evolution.h"
#include "History.h"
#include "PlantPlan.h"
#include "engine/platform/PluginJson.h"
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace aiverse::genesis::atlas {
using I=std::int64_t;
using Value=plugins::json::Value;
using bodyplan::Niche;

struct Settings {
    history::Settings history;
    int extinct=24;            // extinct niche holders kept on the tree (most epochs held first), 0..256
    bool plans=true;           // full plan + vector of every species
    std::vector<std::string> resolve;   // saved species ids to find in this atlas (AtlasId.h), up to 64
    bool odds=false;           // the odds of life beside the verdict (ExoplanetOdds.h); real planets only, adds 5-10 s
    bool minds=false;          // a node for thinking species (ExoplanetMinds.h); real planets only, adds 2-7 s
    bool biosphere=false;      // odds of each stage of life on the tree (ExoplanetBiosphere.h); real planets only, adds 2-7 s
};

// What the atlas starts from, prepared by the plugin (Plugin.cpp atlasReply).
struct Input {
    bodyplan::Environment env;     // the planet as `world` keys
    bool biomes=false;             // `planet` is valid for the biome model
    biome::Planet planet;
    Value exoplanet;               // the exoplanet reply, or null for a planet given by `world` keys
    std::string name="planet";
};

// ---- sources ---------------------------------------------------------------------------
struct Source { const char* key; const char* cite; const char* link; };
inline constexpr Source sources[]{
    {"scaling","Schmidt-Nielsen 1984, Scaling: Why is Animal Size so Important? (Cambridge University Press): square-cube load, surface over volume","https://doi.org/10.1017/CBO9781139167826"},
    {"posture","Biewener 1989, Science 245, 45: body support, limb posture and bone stress scale with weight","https://doi.org/10.1126/science.2740914"},
    {"island","Burness, Diamond & Flannery 2001, PNAS 98, 14518: the largest body of a fauna grows with land area and food","https://pmc.ncbi.nlm.nih.gov/articles/PMC64714/"},
    {"tracheae","Harrison, Kaiser & VandenBrooks 2010, Proc. R. Soc. B 277, 1937: insect size follows atmospheric O2","https://pmc.ncbi.nlm.nih.gov/articles/PMC2880098/"},
    {"bergmann","Meiri & Dayan 2003, J. Biogeography 30, 331: Bergmann's rule, bigger warm-blooded bodies in the cold","https://doi.org/10.1046/j.1365-2699.2003.00837.x"},
    {"fieldmetabolism","Nagy 2005, J. Exp. Biol. 208, 1621: field metabolic rates of mammals, birds and reptiles against body size","https://journals.biologists.com/jeb/article/208/9/1621/9364/Field-metabolic-rate-and-body-size"},
    {"metabolism","Gillooly et al. 2001, Science 293, 2248: metabolic rate from body size and temperature","https://doi.org/10.1126/science.1061967"},
    {"flight","Pennycuick 2008, Modelling the Flying Bird (Academic Press): flight power with gravity, air density and size",""},
    {"pigments","Kiang et al. 2007, Astrobiology 7, 252: pigments of photosynthesis under other stars","https://doi.org/10.1089/ast.2006.0108"},
    {"pigmentrules","Kiang et al. 2007, Astrobiology 7, 222: antenna at the photon peak, reaction centre at the long end, accessory pigments at the short end","https://doi.org/10.1089/ast.2006.0105"},
    {"pigmentpeak","Lehmer et al. 2021, Front. Astron. Space Sci. 8, 689441: optimal peak absorbance from F to late M stars","https://doi.org/10.3389/fspas.2021.689441"},
    {"antenna","Arp et al. 2020, Science 368, 1490: light-harvesting antennae absorb on the steep slopes of the light they get","https://doi.org/10.1126/science.aba6630"},
    {"ozone","Segura et al. 2003, Astrobiology 3, 689: ozone of Earth-like planets around F, G and K stars and at low O2","https://doi.org/10.1089/153110703322736024"},
    {"water","Pope & Fry 1997, Applied Optics 36, 8710: absorption of pure water 380-700 nm (Kou et al. 1993 beyond)","https://doi.org/10.1364/AO.36.008710"},
    {"bodyplan","GENESIS body-plan cost model (src/BodyPlan.h, docs/bodyplan.md): Earth numbers give deer, wolf, bird, beetle and fish",""},
    {"plantplan","GENESIS plant cost model (src/PlantPlan.h, docs/plantplan.md): Earth numbers give broadleaf tree, bush, grass and kelp",""},
    {"history","GENESIS planet history (src/History.h, docs/history.md): mutation, selection on body cost, dispersal and catastrophes inside every biome",""},
};

inline std::string fixed(I permille,int decimals=2) {   // 1130 -> "1.13"
    const bool neg=permille<0;
    I v=neg ? -permille : permille;
    std::string s;
    if (decimals==2) { v=(v+5)/10; s=std::to_string(v/100)+"."+(v%100<10 ? "0" : "")+std::to_string(v%100); }
    else { v=(v+50)/100; s=std::to_string(v/10)+"."+std::to_string(v%10); }
    return (neg ? "-" : "")+s;
}
inline std::string mass(I mg) {
    if (mg>=1000000000) return fixed(mg/1000,1)+" t";
    if (mg>=1000000) return fixed(mg/1000,1)+" kg";
    if (mg>=1000) return fixed(mg,1)+" g";
    return std::to_string(mg)+" mg";
}
inline std::string length(I mm) {
    if (mm>=1000) return fixed(mm,2)+" m";
    if (mm>=10) return fixed(mm*100,1)+" cm";
    return std::to_string(mm)+" mm";
}

// One driver of a trait: a planet quantity with its value and its Earth value.
inline Value driver(const char* key,const std::string& value,const std::string& earth) {
    auto d=Value::object();
    d.set("key",Value::string(key)).set("value",Value::string(value)).set("earth",Value::string(earth));
    return d;
}
inline Value strings(std::initializer_list<const char*> list) {
    auto a=Value::array();
    for (const char* s : list) a.push(Value::string(s));
    return a;
}
inline Value reason(const char* trait,const std::string& value,const std::string& because,Value drivers,Value src) {
    auto r=Value::object();
    r.set("trait",Value::string(trait)).set("value",Value::string(value)).set("because",Value::string(because))
     .set("drivers",std::move(drivers)).set("sources",std::move(src));
    return r;
}

// ---- animals ---------------------------------------------------------------------------
inline std::string trait(const bodyplan::Option& o,int k) {
    switch (k) {
        case 0: return bodyplan::name(o.form);
        case 1: return bodyplan::name(o.skeleton);
        case 2: return bodyplan::name(o.thermo);
        case 3: return bodyplan::name(o.cover);
        case 4: return std::to_string(o.legPairs*2)+" legs";
        default: return std::to_string(o.wingPairs*2)+" wings";
    }
}
inline constexpr const char* traitName[6]{"form","skeleton","blood","cover","legs","wings"};

inline Value animalReasons(const bodyplan::Plan& p,const bodyplan::Option& form,const bodyplan::Environment& e,
                           const std::string& place) {
    using namespace bodyplan;
    const auto c=setting(p.niche,e);
    const auto& f=c.f;
    auto out=Value::array();
    const std::string T=std::to_string(f.temperature)+" C";
    // Size: the niche's mass on this planet (BodyPlan.h mass()).
    {
        const I G=f.gravity;
        std::string because;
        auto d=Value::array();
        d.push(driver("gravity",fixed(G)+" g","1.00 g"));
        auto src=strings({"bodyplan","scaling"});
        switch (p.niche) {
            case Niche::grazer: case Niche::predator: {
                const I food=sqrtP(std::min<I>(f.productivity,3000)), bones=divp(1000,pow15(G));
                const I land=sqrtP(std::clamp<I>(f.land,10,1500)), air=sqrtP(std::clamp<I>(f.oxygen,50,3000));
                because=std::string(p.niche==Niche::grazer ? "Earth's grazer is 70 kg" : "Earth's hunter is 31.5 kg (0.45 of the grazer)")+
                    "; here x"+fixed(food)+" for the food plants make (sqrt of productivity, like the land area), x"+fixed(bones)+
                    " for bones under gravity (g^-1.5, square-cube), x"+fixed(land)+" for the land area (sqrt) and x"+fixed(air)+
                    " for the oxygen of aerobic power (sqrt of the O2 partial pressure).";
                d.push(driver("productivity",fixed(f.productivity),"1.00")).push(driver("land",fixed(f.land),"1.00"))
                 .push(driver("oxygen",fixed(f.oxygen),"1.00"));
                src.push(Value::string("posture")).push(Value::string("island"));
                if (p.massMg>c.massMg) {
                    because+=" Cold blood needs far less food, so the same food grows a body x"+fixed(p.massMg*1000/std::max<I>(c.massMg,1))+" heavier.";
                    src.push(Value::string("fieldmetabolism"));
                }
                break;
            }
            case Niche::flyer: {
                because="Earth's flyer is 400 g; flight carries more in denser air (x"+fixed(pow15(std::min<I>(f.density,5000)))+
                    ", density^1.5) and less under gravity (x"+fixed(divp(1000,mul(mul(G,G),G)))+", g^-3); O2 x"+
                    fixed(std::clamp<I>(f.oxygen,50,3000))+", wind x"+fixed(divp(1000,pow15(f.wind)))+".";
                d.push(driver("air density",fixed(f.density),"1.00")).push(driver("oxygen",fixed(f.oxygen),"1.00"))
                 .push(driver("wind",fixed(f.wind),"1.00"));
                src.push(Value::string("flight"));
                break;
            }
            case Niche::crawler: {
                const I o=std::clamp<I>(f.oxygen,50,2500);
                because="Earth's crawler is 80 mg; tracheae set its length by the O2 partial pressure, so mass goes as pO2^3 (x"+
                    fixed(mul(mul(o,o),o))+"), and x"+fixed(divp(1000,G))+" for gravity.";
                d.push(driver("oxygen",fixed(f.oxygen),"1.00"));
                src.push(Value::string("tracheae"));
                break;
            }
            case Niche::swimmer: {
                because="Earth's swimmer is 2 kg; x"+fixed(std::min<I>(f.productivity,3000))+" for productivity, x"+
                    fixed(f.ocean*1000/710)+" for the ocean's share of the planet, x"+fixed(sqrtP(std::clamp<I>(f.oxygen,50,3000)))+
                    " for oxygen; water carries the weight, so gravity does not enter.";
                d.push(driver("productivity",fixed(f.productivity),"1.00")).push(driver("ocean",fixed(f.ocean*1000/710),"1.00"))
                 .push(driver("oxygen",fixed(f.oxygen),"1.00"));
                break;
            }
        }
        out.push(reason("size",mass(p.massMg)+", "+length(p.lengthMm)+" long",
                        "Body mass of the niche here "+mass(c.massMg)+". "+because,std::move(d),std::move(src)));
    }
    // Discrete traits: the kept body against the cheapest body that differs in each trait.
    const auto opts=options(c);
    const I kept=cost(c,form);
    if (!opts.empty() && opts.front().cost<kept) {
        auto d=Value::array();
        d.push(driver("cost of this body",std::to_string(kept),"")).push(driver("cheapest body",std::to_string(opts.front().cost),""));
        out.push(reason("history",evolution::topology(form),
            "Not the cheapest body here: "+evolution::topology(opts.front())+" would cost "+std::to_string(kept-opts.front().cost)+
            " less. Evolution keeps a working body until a cheaper rival arrives and wins, so this line holds the niche "
            "by history (who got there first), not by design.",std::move(d),strings({"history"})));
    }
    for (int k=0;k<6;++k) {
        const std::string mine=trait(form,k);
        const bodyplan::Option* alt=nullptr;
        for (const auto& o : opts) if (trait(o,k)!=mine) { alt=&o; break; }
        std::string because;
        auto d=Value::array();
        auto src=strings({"bodyplan"});
        switch (k) {
            case 0: because=p.niche==Niche::swimmer ? "Fins, a soft body or a bell: water carries every swimmer, so the form is a matter of how it breathes and sees." :
                                                      "Legs, a crawling body or gliding membranes, priced by load, heat and flight.";
                    break;
            case 1: because="Skeleton price: load = length x gravity; an exoskeleton also suffocates past 150 mm x the O2 pressure (tracheae).";
                    d.push(driver("gravity",fixed(f.gravity)+" g","1.00 g")).push(driver("oxygen",fixed(f.oxygen),"1.00"))
                     .push(driver("body length",length(c.lengthMm),""));
                    src.push(Value::string("tracheae"));
                    break;
            case 2: because="Warm blood costs food (60 / sqrt of productivity) and leaks heat as (37 C - T) / body length; cold blood is sluggish below 34 C.";
                    d.push(driver("temperature",T,"15 C")).push(driver("productivity",fixed(f.productivity),"1.00"))
                     .push(driver("body length",length(c.lengthMm),""));
                    src.push(Value::string("metabolism")).push(Value::string("bergmann"));
                    break;
            case 3: because="Cover trades insulation (fur, feathers) against overheating above 28 C, blocking the radiation that passes the magnetic field (scales, shell, plates), its weight under gravity, and bare skin drying out.";
                    d.push(driver("temperature",T,"15 C")).push(driver("radiation dose",fixed(f.dose),"1.00"))
                     .push(driver("gravity",fixed(f.gravity)+" g","1.00 g"));
                    break;
            case 4: because="Every leg pair has an overhead; the load (length x gravity) is shared between the pairs; two legs need balance a small or simple brain lacks.";
                    d.push(driver("gravity",fixed(f.gravity)+" g","1.00 g")).push(driver("body length",length(c.lengthMm),""));
                    src.push(Value::string("posture"));
                    break;
            default: because="Wings cost 250 x the flight index (gravity^1.5 / sqrt(air density) x wind x sqrt(size); Earth's crow 1.00); flight fails past 4.";
                    d.push(driver("flight index",fixed(c.flightPermille),"1.00")).push(driver("gravity",fixed(f.gravity)+" g","1.00 g"))
                     .push(driver("air density",fixed(f.density),"1.00"));
                    src.push(Value::string("flight"));
                    break;
        }
        std::string value=mine;
        if (alt) because+=" Here the best body with "+trait(*alt,k)+" instead costs "+std::to_string(alt->cost-kept)+
                          (alt->cost>=kept ? " more." : " less (kept by history).");
        else because+=" No body without it works in this niche here.";
        if (k==0 && !alt) continue;
        if (k==5 && form.wingPairs==0 && p.niche!=Niche::flyer && p.niche!=Niche::crawler) continue;
        out.push(reason(traitName[k],value,because,std::move(d),std::move(src)));
    }
    // Eyes and colour.
    {
        auto d=Value::array();
        d.push(driver("light at the eye",fixed(f.sight),"1.00"));
        out.push(reason("eyes",fixed(p.eyePermille)+" x Earth's eye of the niche",
            "Eye size follows the light that reaches the eye as light^-0.5; a red star's light is partly lost to eyes like ours.",
            std::move(d),strings({"bodyplan"})));
    }
    {
        auto d=Value::array();
        d.push(driver("red share of starlight",fixed(e.red_permille),"0.50")).push(driver("radiation dose",fixed(f.dose),"1.00"));
        out.push(reason("colour","rgb "+fixed(p.color[0])+" "+fixed(p.color[1])+" "+fixed(p.color[2]),
            "Camouflage against the local foliage, whose pigment follows the star's light; darker where the radiation dose is high.",
            std::move(d),strings({"pigments","bodyplan"})));
    }
    auto where=Value::array();
    where.push(driver("lives in",place,""));
    out.push(reason("place",place,"The climate of the biome sets the prices above: "+T+", "+std::to_string(e.rain_mm)+" mm of rain a year, light "+
                    fixed(e.light_permille)+" x Earth's.",std::move(where),strings({"bodyplan"})));
    return out;
}

// ---- plants ----------------------------------------------------------------------------
inline Value plantReasons(const plantplan::Plan& p,const bodyplan::Environment& e,const std::string& place) {
    const auto f=plantplan::factors(e);
    auto out=Value::array();
    {
        auto d=Value::array();
        d.push(driver("gravity",fixed(f.gravity)+" g","1.00 g")).push(driver("wind load",fixed(f.wind),"1.00"))
         .push(driver("productivity",fixed(f.productivity),"1.00"));
        out.push(reason("height",length(p.heightMm),
            "A stem holds its own weight and the wind: taller under weak gravity and in still, thin air, shorter under heavy gravity, strong wind or little light.",
            std::move(d),strings({"plantplan","scaling"})));
    }
    {
        std::string because="The leaf, stem and habit with the lowest cost here: water loss (aridity), cold, wind, light and the radiation dose decide it.";
        if (p.options.size()>1) because+=" Next best: "+std::string(plantplan::name(p.options[1].habit))+" "+plantplan::name(p.options[1].stem)+" "+
                                         plantplan::name(p.options[1].leaf)+", "+std::to_string(p.options[1].cost-p.options[0].cost)+" more.";
        auto d=Value::array();
        d.push(driver("aridity",fixed(f.aridity),"1.00")).push(driver("temperature",std::to_string(f.temperature)+" C","15 C"))
         .push(driver("growing season",fixed(f.season),"1.00")).push(driver("radiation to block",std::to_string(f.need),"0"));
        out.push(reason("form",std::string(plantplan::name(p.habit))+" "+plantplan::name(p.stem)+" "+plantplan::name(p.leaf),because,
                        std::move(d),strings({"plantplan"})));
    }
    {
        const auto& g=p.pigments;
        const bool water=p.layer==plantplan::Layer::aquatic;
        auto d=Value::array();
        d.push(driver("star",std::to_string(std::llround(pigment::starKelvin(e.red_permille)))+" K","5772 K"))
         .push(driver("photon peak at the leaf",std::to_string(g.peakNm)+" nm",water ? "540 nm" : "685 nm"))
         .push(driver("reaction centre",std::to_string(g.coreNm)+" nm",water ? "645 nm" : "700 nm"))
         .push(driver("red edge",std::to_string(g.redEdgeNm)+" nm",water ? "665 nm" : "720 nm"))
         .push(driver("photosynthesis edge",std::to_string(f.edge)+" nm","750 nm"))
         .push(driver("ozone",std::to_string(g.ozoneDu)+" DU","300 DU"))
         .push(driver("water vapour",fixed(g.vapourMm*100,1)+" cm","2.0 cm"))
         .push(driver("usable photons",fixed(g.usablePermille),"1.00"));
        std::string because=std::string("Pigments sit where the light at the ")+(water ? "frond (through the sea above it)" : "leaf (through this air)")+
            " is: the antenna absorbs at its photon peak, the reaction centre at the long end of the usable light, accessory pigments at the short end."+
            " What they leave is the leaf's colour: "+pigment::words(p.leafColor)+".";
        if (g.broadPermille>500) because+=" Usable photons are scarce ("+fixed(g.usablePermille)+" of Earth's), so the antenna spreads over all the light and the leaf darkens.";
        if (f.edge>760) because+=" Photosynthesis here reaches "+std::to_string(f.edge)+" nm, so the main pigment sits in the near infrared and visible light is partly reflected.";
        because+=" In autumn the accessory pigment stays ("+pigment::words(p.autumnColor)+"), after cold nights a screening pigment adds "+pigment::words(p.chillColor)+".";
        out.push(reason("colour","rgb "+fixed(p.leafColor[0])+" "+fixed(p.leafColor[1])+" "+fixed(p.leafColor[2]),because,
            std::move(d),strings({"pigments","pigmentrules","pigmentpeak","antenna","ozone","water","plantplan"})));
    }
    auto where=Value::array();
    where.push(driver("grows in",place,""));
    out.push(reason("place",place,"Grows where its layer is viable: "+std::to_string(e.temperature_C)+" C, "+std::to_string(e.rain_mm)+" mm of rain.",
                    std::move(where),strings({"plantplan"})));
    return out;
}

// ---- the atlas -------------------------------------------------------------------------
struct Species {
    std::string id, kingdom, group;   // group: niche or layer
    std::vector<int> biomes;
    std::string place;
    Value value;
    std::string formKey;
    I weight=0;                       // representative choice: abundance or area
    std::string vector;
    std::vector<std::string> idParts;    // scheme-2 id parts after the kingdom (AtlasId.h)
    std::vector<std::string> formParts;  // mesh form id parts
    std::string legacy;                  // scheme-1 id: a<line>, p<n>, m<n>
    I homeLat=0, homeArea=0;             // home biome, orders species that share an id
};

inline std::string place(const biome::Biome& b) {
    return std::string(biome::name(b.kind))+" ("+b.zone+(b.hemisphere>0 ? ", north" : b.hemisphere<0 ? ", south" : "")+")";
}

// Mass class: steps of x1.6.
inline int massBin(I mg) { int k=0; for (I m=1;m<mg && k<80;m=m*8/5+1) ++k; return k; }

inline std::string stageOf(const Value& exo) {
    if (exo.type==Value::Type::Null) return "animals";
    const auto& v=exo["verdict"]["stage"];
    return v.type==Value::Type::String ? v.s : "none";
}
inline bool layerAllowed(const Value& exo,const char* layer) {
    if (exo.type==Value::Type::Null) return true;
    const auto& plants=exo["life"]["plants"];
    if (!plants.isArray()) return false;
    for (const auto& p : plants.arr)
        if (p["layer"].s==layer) return p["viable"].type==Value::Type::Bool && p["viable"].b;
    return false;
}

inline Value build(const Input& in,const Settings& s) {
    const std::string stage=stageOf(in.exoplanet);
    const bool plantsOn=stage=="plants" || stage=="animals";
    const bool animalsOn=stage=="animals";
    // Life is a fact on today's Earth only; elsewhere the atlas shows what could live there if life began.
    const auto& claim=in.exoplanet["verdict"]["claim"];
    const bool observed=claim.type==Value::Type::String && claim.s=="observed";
    std::vector<Species> species;
    auto tree=Value::array();
    auto node=[&](const std::string& id,const std::string& parent,const std::string& kind,const std::string& label,Value extra) {
        auto n=Value::object();
        n.set("id",Value::string(id)).set("parent",parent.empty() ? Value() : Value::string(parent))
         .set("kind",Value::string(kind)).set("label",Value::string(label));
        for (const auto& [k,v] : extra.obj) n.set(k,v);
        tree.push(std::move(n));
    };
    auto biomesOut=Value::array();
    // Climate of every biome (or the planet).
    std::vector<biome::Biome> biomes;
    biome::Atlas atl;
    history::History hist;
    if (in.biomes) {
        atl=biome::atlas(in.planet);
        if (animalsOn) hist=history::run(in.planet,atl,s.history);
        for (const auto& b : atl.biomes) {
            auto v=Value::object();
            v.set("id",Value::number(I(b.id))).set("kind",Value::string(biome::name(b.kind))).set("zone",Value::string(b.zone))
             .set("hemisphere",Value::number(I(b.hemisphere))).set("latMeanTenths",Value::number(b.latMeanTenths))
             .set("areaPpm",Value::number(b.areaPpm))
             .set("meanTenthsC",Value::number(b.meanMilliC/100))
             .set("coldestTenthsC",Value::number(*std::min_element(b.tempMilliC.begin(),b.tempMilliC.end())/100)).set("rainMm",Value::number(b.rainYearMm))
             .set("nppGm2",Value::number(b.nppGm2)).set("marine",Value::boolean_(biome::marine(b.kind)));
            biomesOut.push(std::move(v));
        }
    }
    const std::string root="life";
    if (stage=="none") {
        node("planet","","root",in.name+": conditions allow no life",Value::object());
    } else {
        node(root,"","root",observed ? "first life" : "first life, if it began",Value::object());
        // Microbes: one per habitat the exoplanet model finds (or the surface).
        auto ex=Value::object();
        const auto& mic=in.exoplanet["life"]["microbes"];
        const auto& habitats=in.exoplanet["biochemistry"]["habitats"];
        int k=0;
        auto microbe=[&](const std::string& where,const std::string& text,const Value& because) {
            Species sp;
            sp.id="m"+std::to_string(k++);
            sp.kingdom="microbe";
            sp.group=where;
            sp.place=where;
            sp.idParts={where};
            auto v=Value::object();
            v.set("description",Value::string(text));
            auto r=Value::array();
            auto d=Value::array();
            d.push(driver("habitat",where,""));
            r.push(reason("habitat",where,because.type==Value::Type::String ? because.s : std::string("Liquid water and an energy source."),std::move(d),
                          strings({})));
            v.set("reasons",std::move(r));
            sp.value=std::move(v);
            species.push_back(std::move(sp));
        };
        if (habitats.isArray() && !habitats.arr.empty()) {
            for (const auto& h : habitats.arr) {
                std::string text=h["where"].s+" microbes in "+h["solvent"].s;
                if (h["energy"].type==Value::Type::String) text+=", living on "+h["energy"].s;
                if (h["speculative"].type==Value::Type::Bool && h["speculative"].b) text+=" (speculative: no known life uses this)";
                microbe(h["where"].s,text,h["because"]);
            }
        } else {
            std::string text="microbial mats";
            if (mic.isObject()) text=mic["look"].s+" "+mic["where"].s+", energy: "+mic["energy"].s;
            microbe("surface",text,Value::string("Earth-like conditions: water, light and rock."));
        }
        if (mic.isObject() && !species.empty()) species.front().value.set("look",mic["look"]);
        node("microbes",root,"clade","microbes",Value::object());
        for (const auto& sp : species) {
            auto e=Value::object();
            e.set("species",Value::string(sp.id));
            node(sp.id,"microbes","species",sp.value["description"].s,std::move(e));
        }
    }
    // Plants: one species per (layer, habit, stem, leaf), over the biomes where it grows.
    if (plantsOn) {
        std::map<std::string,std::size_t> plantIndex;
        auto addPlant=[&](const plantplan::Plan& p,const bodyplan::Environment& e,int biomeId,const std::string& where,I weight) {
            if (!p.viable || !layerAllowed(in.exoplanet,plantplan::name(p.layer))) return;
            const std::string key=std::string(plantplan::name(p.layer))+"/"+plantplan::name(p.habit)+"/"+plantplan::name(p.stem)+"/"+plantplan::name(p.leaf);
            auto it=plantIndex.find(key);
            if (it==plantIndex.end()) {
                Species sp;
                sp.id="p"+std::to_string(plantIndex.size());
                sp.kingdom="plant";
                sp.group=plantplan::name(p.layer);
                sp.formKey=key;
                sp.idParts={plantplan::name(p.layer),plantplan::name(p.habit),plantplan::name(p.stem),plantplan::name(p.leaf)};
                sp.formParts=sp.idParts;
                it=plantIndex.emplace(key,species.size()).first;
                species.push_back(std::move(sp));
            }
            auto& sp=species[it->second];
            if (biomeId>=0) sp.biomes.push_back(biomeId);
            if (sp.value.type==Value::Type::Null || weight>sp.weight) {
                sp.weight=weight;
                sp.place=where;
                auto v=plugins::json::parseOr(plantplan::json(p));
                v.set("reasons",plantReasons(p,e,where));
                if (s.plans) sp.vector=plantplan::vector(p);
                sp.value=std::move(v);
            }
        };
        if (in.biomes) {
            for (const auto& b : atl.biomes)
                for (const auto& p : b.plants) addPlant(p,history::environment(in.planet,b),b.id,place(b),b.areaPpm);
        } else {
            for (const auto& p : plantplan::flora(in.env)) addPlant(p,in.env,-1,"the whole planet",1);
        }
        if (!plantIndex.empty()) {
            node("plants",root,"clade","photosynthesis",Value::object());
            std::set<std::string> layers;
            for (const auto& sp : species) if (sp.kingdom=="plant") layers.insert(sp.group);
            // Water first: land plants came from water plants.
            const char* order[]{"aquatic","ground","shrub","canopy"};
            std::string parent="plants";
            for (const char* l : order) {
                if (!layers.count(l)) continue;
                const std::string id=std::string("layer-")+l;
                node(id,parent,"clade",std::string(l)+" plants",Value::object());
                for (const auto& sp : species) if (sp.kingdom=="plant" && sp.group==l) {
                    auto e=Value::object();
                    e.set("species",Value::string(sp.id));
                    node(sp.id,id,"species",sp.value["description"].s,std::move(e));
                }
                if (std::string(l)=="aquatic") parent=id;   // land layers branch off the water plants
            }
        }
    }
    // Animals: dominant line of every biome niche (History.h), or planet-wide evolved plans.
    if (animalsOn) {
        if (in.biomes) {
            std::map<int,std::size_t> byLine;
            for (const auto& b : atl.biomes) {
                if (std::size_t(b.id)>=hist.species.size() || !hist.arena[std::size_t(b.id)]) continue;
                const auto e=history::environment(in.planet,b);
                for (auto n : bodyplan::niches) {
                    const int id=hist.species[std::size_t(b.id)][std::size_t(n)];
                    if (id<0) continue;
                    const auto& l=hist.lines[std::size_t(id)];
                    auto it=byLine.find(id);
                    if (it!=byLine.end()) { species[it->second].biomes.push_back(b.id); continue; }
                    const auto plan=bodyplan::develop(n,e,l.form);
                    Species sp;
                    sp.id="a"+std::to_string(id);
                    sp.kingdom="animal";
                    sp.group=bodyplan::name(n);
                    sp.biomes.push_back(b.id);
                    sp.place=place(b);
                    sp.weight=l.abundance;
                    auto v=plugins::json::parseOr(bodyplan::json(plan));
                    v.set("line",Value::number(I(id))).set("topology",Value::string(evolution::topology(l.form)))
                     .set("born",Value::number(I(l.born))).set("since",Value::number(I(l.heldFrom))).set("abundance",Value::number(l.abundance))
                     .set("reasons",animalReasons(plan,l.form,e,sp.place));
                    v.set("options",Value::array());
                    if (s.plans) sp.vector=bodyplan::vector(plan);
                    sp.formKey=std::string(bodyplan::name(n))+"/"+evolution::topology(l.form)+"/"+std::to_string(massBin(plan.massMg));
                    sp.idParts={bodyplan::name(n),evolution::topology(l.form)};   // + home biome, after all biomes are seen
                    sp.formParts={bodyplan::name(n),evolution::topology(l.form),std::to_string(massBin(plan.massMg))};
                    sp.value=std::move(v);
                    byLine.emplace(id,species.size());
                    species.push_back(std::move(sp));
                }
            }
            // Tree: ancestors of the living species and of the longest-reigning extinct holders,
            // compressed to branch points, innovations and leaves.
            const std::size_t N=hist.lines.size();
            std::vector<char> keep(N,0), leaf(N,0);
            for (const auto& [id,_] : byLine) { leaf[std::size_t(id)]=1; }
            std::vector<int> gone;
            for (const auto& l : hist.lines) if (!l.alive() && l.heldEpochs>0) gone.push_back(l.id);
            std::stable_sort(gone.begin(),gone.end(),[&](int a,int b){ return hist.lines[std::size_t(a)].heldEpochs>hist.lines[std::size_t(b)].heldEpochs; });
            if (int(gone.size())>s.extinct) gone.resize(std::size_t(s.extinct));
            std::sort(gone.begin(),gone.end());
            for (int id : gone) leaf[std::size_t(id)]=1;
            for (std::size_t k=0;k<N;++k) if (leaf[k])
                for (int a=int(k);a>=0 && !keep[std::size_t(a)];a=hist.lines[std::size_t(a)].parent) keep[std::size_t(a)]=1;
            std::vector<int> kids(N,0);
            for (std::size_t k=0;k<N;++k) if (keep[k] && hist.lines[k].parent>=0) ++kids[std::size_t(hist.lines[k].parent)];
            std::vector<char> shown(N,0);
            for (std::size_t k=0;k<N;++k) {
                if (!keep[k]) continue;
                const auto& l=hist.lines[k];
                const bool change=l.parent<0 || evolution::topology(hist.lines[std::size_t(l.parent)].form)!=evolution::topology(l.form) ||
                                  hist.lines[std::size_t(l.parent)].niche!=l.niche;
                shown[k]=leaf[k] || kids[k]>=2 || change;
            }
            auto shownParent=[&](int id) {
                for (int a=hist.lines[std::size_t(id)].parent;a>=0;a=hist.lines[std::size_t(a)].parent) if (shown[std::size_t(a)]) return a;
                return -1;
            };
            for (std::size_t k=0;k<N;++k) {
                if (!shown[k]) continue;
                const auto& l=hist.lines[k];
                const int up=shownParent(int(k));
                std::string innovation;
                if (up>=0) {
                    const auto& u=hist.lines[std::size_t(up)];
                    for (int t=0;t<6;++t) if (trait(u.form,t)!=trait(l.form,t)) innovation+=std::string(innovation.empty() ? "" : ", ")+trait(l.form,t);
                    if (u.niche!=l.niche) innovation+=std::string(innovation.empty() ? "" : ", ")+"to "+bodyplan::name(l.niche);
                    if (u.biome!=l.biome) innovation+=std::string(innovation.empty() ? "" : ", ")+"into "+biome::name(atl.biomes[std::size_t(l.biome)].kind);
                }
                auto e=Value::object();
                e.set("line",Value::number(I(l.id))).set("niche",Value::string(bodyplan::name(l.niche)))
                 .set("topology",Value::string(evolution::topology(l.form))).set("biome",Value::number(I(l.biome)))
                 .set("born",Value::number(I(l.born))).set("died",Value::number(I(l.died)))
                 .set("cause",Value::string(history::name(l.cause))).set("heldEpochs",Value::number(I(l.heldEpochs)))
                 .set("innovation",Value::string(innovation));
                if (l.event>=0) e.set("event",Value::number(I(l.event)));
                const auto alive=byLine.find(l.id);
                std::string kind=l.alive() && alive!=byLine.end() ? "species" : !l.alive() && leaf[k] ? "extinct" : "clade";
                std::string label=std::string(bodyplan::name(l.niche))+" "+evolution::topology(l.form);
                if (alive!=byLine.end()) e.set("species",Value::string(species[alive->second].id));
                const std::string id=kind=="species" ? species[alive->second].id : "l"+std::to_string(l.id);
                // A living species that also founded others: a clade node plus the species as its leaf.
                if (kind=="species" && kids[k]>0) {
                    auto c=e;
                    c.set("species",Value());
                    node("l"+std::to_string(l.id),up>=0 ? "l"+std::to_string(up) : root,"clade",label,std::move(c));
                    e.set("innovation",Value::string(""));
                    node(id,"l"+std::to_string(l.id),kind,label,std::move(e));
                } else node(id,up>=0 ? "l"+std::to_string(up) : root,kind,label,std::move(e));
            }
        } else {
            const auto h=evolution::run(in.env,{s.history.seed,1024});
            const auto plans=evolution::fauna(in.env,h);
            node("animals",root,"clade","animals",Value::object());
            for (const auto& plan : plans) {
                const int id=h.species[std::size_t(plan.niche)];
                if (!plan.viable || id<0) continue;
                const auto& l=h.lines[std::size_t(id)];
                Species sp;
                sp.id="a"+std::to_string(id);
                sp.kingdom="animal";
                sp.group=bodyplan::name(plan.niche);
                sp.place="the whole planet";
                sp.weight=l.abundance;
                auto v=plugins::json::parseOr(bodyplan::json(plan));
                v.set("line",Value::number(I(id))).set("topology",Value::string(evolution::topology(l.form)))
                 .set("born",Value::number(I(l.born))).set("abundance",Value::number(l.abundance))
                 .set("reasons",animalReasons(plan,l.form,in.env,sp.place)).set("options",Value::array());
                if (s.plans) sp.vector=bodyplan::vector(plan);
                sp.formKey=std::string(bodyplan::name(plan.niche))+"/"+evolution::topology(l.form);
                sp.idParts={bodyplan::name(plan.niche),evolution::topology(l.form),"planet"};
                sp.formParts={bodyplan::name(plan.niche),evolution::topology(l.form)};
                sp.value=std::move(v);
                auto e=Value::object();
                e.set("species",Value::string(sp.id)).set("niche",Value::string(sp.group)).set("topology",Value::string(evolution::topology(l.form)));
                node(sp.id,"animals","species",sp.group+" "+evolution::topology(l.form),std::move(e));
                species.push_back(std::move(sp));
            }
        }
    }
    // Stable ids (scheme 2, AtlasId.h): from what the species is, not from its line number or
    // position. Animals of the biome model add their home biome: the largest one their line holds.
    for (auto& sp : species) {
        if (sp.kingdom!="animal" || sp.idParts.size()!=2) continue;
        const biome::Biome* home=nullptr;
        for (int b : sp.biomes) {
            const auto& x=atl.biomes[std::size_t(b)];
            if (!home || x.areaPpm>home->areaPpm || (x.areaPpm==home->areaPpm && x.id<home->id)) home=&x;
        }
        if (!home) { sp.idParts.push_back("planet"); continue; }
        sp.idParts.push_back(atlasid::biomeToken(biome::name(home->kind),home->zone,home->hemisphere));
        sp.homeLat=home->latMeanTenths;
        sp.homeArea=home->areaPpm;
    }
    {
        std::map<std::string,std::vector<std::size_t>> byId;
        for (std::size_t k=0;k<species.size();++k) {
            auto& sp=species[k];
            sp.legacy=sp.id;
            const char letter=sp.kingdom=="animal" ? 'a' : sp.kingdom=="plant" ? 'p' : 'm';
            byId[atlasid::join(letter,sp.idParts)].push_back(k);
        }
        for (auto& [base,members] : byId) {
            std::stable_sort(members.begin(),members.end(),[&](std::size_t a,std::size_t b) {
                if (species[a].homeLat!=species[b].homeLat) return species[a].homeLat<species[b].homeLat;
                return species[a].homeArea>species[b].homeArea;
            });
            for (std::size_t i=0;i<members.size();++i) species[members[i]].id=i ? base+"~"+std::to_string(i+1) : base;
        }
        std::map<std::string,std::string> rename;
        for (const auto& sp : species) rename[sp.legacy]=sp.id;
        for (auto& n : tree.arr) for (auto& m : n.obj) {
            if ((m.first!="id" && m.first!="parent" && m.first!="species") || m.second.type!=Value::Type::String) continue;
            const auto it=rename.find(m.second.s);
            if (it!=rename.end()) m.second.s=it->second;
        }
    }
    // Forms: species that share a niche, topology and size class share one mesh.
    std::map<std::string,std::vector<std::size_t>> forms;
    for (std::size_t k=0;k<species.size();++k) if (!species[k].formKey.empty()) forms[species[k].formKey].push_back(k);
    auto formsOut=Value::array();
    std::map<std::size_t,std::string> formOf;
    int fk=0;
    std::set<std::string> usedForms;
    for (const auto& [key,members] : forms) {
        std::size_t rep=members.front();
        for (auto m : members) if (species[m].weight>species[rep].weight) rep=m;
        const std::string legacy="f"+std::to_string(fk++);
        std::string id=atlasid::form(species[rep].formParts);
        for (int dup=2;usedForms.count(id);++dup) id=atlasid::form(species[rep].formParts)+"~"+std::to_string(dup);
        usedForms.insert(id);
        auto f=Value::object();
        auto list=Value::array();
        for (auto m : members) { list.push(Value::string(species[m].id)); formOf[m]=id; }
        f.set("id",Value::string(id)).set("kingdom",Value::string(species[rep].kingdom)).set("key",Value::string(key))
         .set("representative",Value::string(species[rep].id)).set("species",std::move(list)).set("legacyId",Value::string(legacy));
        if (s.plans && !species[rep].vector.empty()) f.set("vector",plugins::json::parseOr(species[rep].vector));
        formsOut.push(std::move(f));
    }
    auto speciesOut=Value::array();
    for (std::size_t k=0;k<species.size();++k) {
        auto& sp=species[k];
        auto v=Value::object();
        v.set("id",Value::string(sp.id)).set("legacyId",Value::string(sp.legacy)).set("kingdom",Value::string(sp.kingdom))
         .set("group",Value::string(sp.group)).set("place",Value::string(sp.place));
        auto b=Value::array();
        for (int id : sp.biomes) b.push(Value::number(I(id)));
        v.set("biomes",std::move(b));
        for (const auto& [key,x] : sp.value.obj) v.set(key,x);
        if (formOf.count(k)) v.set("mesh",Value::string(formOf[k]));
        if (s.plans && !sp.vector.empty()) v.set("vector",plugins::json::parseOr(sp.vector));
        speciesOut.push(std::move(v));
    }
    auto src=Value::array();
    for (const auto& x : sources) {
        auto v=Value::object();
        v.set("key",Value::string(x.key)).set("cite",Value::string(x.cite)).set("link",Value::string(x.link));
        src.push(std::move(v));
    }
    auto out=Value::object();
    out.set("schema",Value::number(I(1))).set("experiment",Value::string("atlas")).set("name",Value::string(in.name))
       .set("stage",Value::string(stage)).set("claim",Value::string(observed ? "observed" : "conditions")).set("mode",Value::string(in.biomes ? "biomes" : "planet"))
       .set("idScheme",Value::number(I(atlasid::kScheme)));
    auto env=Value::object();
    const auto& e=in.env;
    env.set("gravityMilliG",Value::number(e.gravity_mg)).set("pressurePa",Value::number(e.pressure_Pa))
       .set("oxygenPermille",Value::number(e.oxygen_permille)).set("temperatureC",Value::number(e.temperature_C))
       .set("lightPermille",Value::number(e.light_permille)).set("redPermille",Value::number(e.red_permille))
       .set("radiationPermille",Value::number(e.radiation_permille)).set("magneticPermille",Value::number(e.magnetic_permille))
       .set("oceanPermille",Value::number(e.ocean_permille)).set("rainMm",Value::number(e.rain_mm))
       .set("locked",Value::boolean_(e.locked!=0)).set("carbonDioxidePpm",Value::number(e.carbon_ppm))
       .set("molarMg",Value::number(e.molar_mg)).set("dayHours",Value::number(e.day_hours)).set("swingC",Value::number(e.swing_C));
    out.set("environment",std::move(env));
    if (in.exoplanet.isObject()) {
        auto x=Value::object();
        for (const char* k : {"name","verdict","biochemistry","why","notes","derived","references","levers","future","uncertainty","odds"})
            if (const auto* v=in.exoplanet.find(k)) x.set(k,*v);
        out.set("exoplanet",std::move(x));
    }
    if (animalsOn && in.biomes) {
        auto h=Value::object();
        h.set("seed",Value::number(I(hist.settings.seed))).set("epochs",Value::number(I(hist.settings.epochs)))
         .set("lines",Value::number(I(hist.lines.size()))).set("extinctions",Value::number(I(hist.extinctions)))
         .set("takeovers",Value::number(I(hist.takeovers)));
        auto ev=Value::array();
        for (const auto& ep : hist.episodes) {
            auto v=Value::object();
            v.set("type",Value::string(history::name(ep.event.kind))).set("epoch",Value::number(I(ep.event.epoch)))
             .set("extinctions",Value::number(I(ep.extinctions))).set("lostHolders",Value::number(I(ep.lostHolders)));
            ev.push(std::move(v));
        }
        h.set("events",std::move(ev));
        out.set("history",std::move(h));
    }
    // Minds: one node on the tree with their odds, habitat and technology ceiling,
    // or why there are none (the exoplanet reply's `minds` block, ExoplanetMinds.h).
    if (const auto* m=in.exoplanet.isObject() ? in.exoplanet.find("minds") : nullptr; m && m->isObject()) {
        bool animals=false;
        for (const auto& n : tree.arr) if (const auto* id=n.find("id"); id && id->type==Value::Type::String && id->s=="animals") animals=true;
        const std::string parent=animals ? "animals" : stage=="none" ? "planet" : root;
        const auto& mm=*m;
        const std::string habitat=mm["habitat"].type==Value::Type::String ? mm["habitat"].s : "none";
        const std::string ceiling=mm["ceiling"].type==Value::Type::String ? mm["ceiling"].s : "none";
        auto extra=Value::object();
        extra.set("minds",mm).set("state",Value::string(ceiling=="none" ? "absent" : "possible"));
        auto because=Value::array();
        if (mm["habitatWhy"].type==Value::Type::String) because.push(mm["habitatWhy"]);
        if (mm["stoppedBy"].type==Value::Type::String) because.push(mm["stoppedBy"]);
        extra.set("because",std::move(because));
        node("minds",parent,"minds",ceiling=="none" ? "minds: none" : "minds ("+habitat+", up to "+ceiling+")",std::move(extra));
        out.set("minds",mm);
    }
    // Biosphere: the odds of each stage under both readings of Earth's record (the exoplanet
    // reply's `biosphere` block, ExoplanetBiosphere.h), on the tree node of that stage.
    if (const auto* b=in.exoplanet.isObject() ? in.exoplanet.find("biosphere") : nullptr; b && b->isObject()) {
        const std::pair<const char*,const char*> stepNode[]{{"life","life"},{"oxygenic","plants"},{"animals","animals"},{"intelligence","minds"}};
        for (auto& n : tree.arr) {
            const auto* id=n.find("id");
            if (!id || id->type!=Value::Type::String) continue;
            auto odds=Value::object();
            for (const auto& [step,nodeId] : stepNode) {
                if (id->s!=nodeId) continue;
                for (const auto& h : (*b)["hypotheses"].arr)
                    for (const auto& st : h["steps"].arr)
                        if (st["step"].type==Value::Type::String && st["step"].s==step) {
                            auto o=Value::object();
                            for (const char* k : {"byAge","ever","medianGyr","lowGyr","highGyr"})
                                if (const auto* v=st.find(k)) o.set(k,*v);
                            odds.set(h["name"].s,std::move(o));
                        }
                odds.set("step",Value::string(step));
            }
            if (!odds.obj.empty()) n.set("odds",std::move(odds));
        }
        out.set("biosphere",*b);
    }
    out.set("biomes",std::move(biomesOut)).set("tree",std::move(tree)).set("species",std::move(speciesOut))
       .set("forms",std::move(formsOut)).set("sources",std::move(src));
    if (!s.resolve.empty()) {
        std::vector<std::string> ids, legacyIds;
        for (const auto& sp : species) { ids.push_back(sp.id); legacyIds.push_back(sp.legacy); }
        auto res=Value::array();
        for (const auto& want : s.resolve) {
            const auto r=atlasid::resolve(want,ids,legacyIds);
            auto v=Value::object();
            v.set("id",Value::string(want)).set("species",r.index>=0 ? Value::string(ids[std::size_t(r.index)]) : Value())
             .set("match",Value::string(atlasid::name(r.match)));
            res.push(std::move(v));
        }
        out.set("resolved",std::move(res));
    }
    return out;
}
} // namespace aiverse::genesis::atlas
