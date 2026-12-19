#pragma once
// JSON bridge for the `ecosystem` plugin method. Runs one ecosystem entity
// for the requested windows and returns a summary plus a sampled series.
#include "Ecosystem.h"
#include "FoodWeb.h"
#include "Evolution.h"
#include "Symbiosis.h"
#include "engine/platform/PluginJson.h"
#include <charconv>

namespace aiverse::genesis::ecosystem::bridge {
using V=plugins::json::Value;
inline V val(I x) { return V::number(x); }
inline V bit(bool x) { return V::boolean_(x); }

struct Request {
    Config config;
    I every=64;        // sample the series every N windows (0: no series)
    bool individuals=false; // add the closing population
    // Planned populations: the species is the niche's dominant line after the
    // planet's radiation (Evolution.h), or with evolve false its cheapest plan.
    bool evolve=true;
    I evolutionSeed=0;
    int line=-1;
    std::vector<int> ancestry;
    // Ties from the planet's own biomes (`ties`: true, planned niche): the niche's parasites and,
    // with `pollinators`: false, the production lost without pollinators (Symbiosis.h).
    bool ties=false, pollinators=true;
    int tieBiome=-1;
    I tieParasites=0;
    // Hunters on this population (`hunters`: their capacity, FoodWeb.h). A planned population's
    // hunters are the planet's predator niche.
    I hunters=0;
    WebConfig web;
    int hunterLine=-1;
    // One biome of the planet (`biome`: its id in the `biomes` reply, planned niche).
    I biome=-1;
    const char* biomeKind="";
    I biomeNpp=0, biomeDensityMilli=0, biomeRichest=0;
    // Lean-season migration from the atlas (`migrate`: true, with `biome`).
    bool migrate=false;
    int migrationTo=-1, migrationLeave=-1, migrationBack=-1;
    I migrationKm=0, migrationDays=0;
    bool journey=true;   // `journey`: false makes the road free
    bool upkeepPosed=false;   // `upkeepPermille` given: no niche metabolism
};

// Field metabolism per body mass of a planned population's plan against the planet's grazer
// (Biome.h, Nagy 1987/2005 scaling: small and warm bodies burn more per gram, ectotherms a
// twelfth), clamped to 250..4000 permille. Unplanned populations keep the base upkeep.
inline I metabolicPermille(const Planet& p) {
    if (!p.planned) return 1000;
    const auto body=p.plan();
    const auto ref=bodyplan::design(bodyplan::Niche::grazer,p.env());
    auto perGram=[](const bodyplan::Plan& q) {
        const I m=std::max<I>(q.massMg,1);
        return biome::detail::fieldKJ(m,q.thermo==bodyplan::Thermo::endotherm)*1000000/m;
    };
    const I a=perGram(body), b=std::max<I>(perGram(ref),1);
    return std::clamp<I>(a*1000/b,250,4000);
}

// The hunters' population: the prey's settings without light, fed only by the hunt.
inline Config hunterConfig(const Config& prey,I capacity) {
    Config h=prey;
    h.seed=prey.seed+"/hunters";
    h.capacity=capacity;
    h.fed=true;
    h.renewable=false;
    h.solar_J=0;
    h.peak_J=std::min(prey.peak_J,packet_J*maxPackets*capacity);
    h.parasitePermille=0;
    h.pollinationPermille=1000;
    if (h.planet.planned) { h.planet.niche=bodyplan::Niche::predator; h.planet.formed=false; }
    return h;
}

// The biome where the population lives: the posed `biome`, else the largest one where its
// niche is present.
inline int home(const Request& r,const biome::Atlas& at) {
    if (r.biome>=0) return r.biome;
    const auto n=r.config.planet.niche;
    int best=-1;
    for (std::size_t i=0;i<at.biomes.size();++i)
        if (at.biomes[i].animals[std::size_t(n)].present && (best<0 || at.biomes[i].areaPpm>at.biomes[std::size_t(best)].areaPpm)) best=int(i);
    ensure(best>=0,"ecosystem: the niche lives in no biome of this planet");
    return best;
}

// The population in one biome: its months set the light, its production against the
// niche's richest biome scales the peak.
inline void settle(Request& r,const biome::Atlas& at) {
    auto& c=r.config;
    const auto n=std::size_t(c.planet.niche);
    ensure(r.biome<I(at.biomes.size()),"ecosystem: no such biome on this planet");
    const auto& b=at.biomes[std::size_t(r.biome)];
    ensure(b.animals[n].present,"ecosystem: the niche does not live in this biome");
    I top=0, richest=0;
    for (I g:b.growth) top=std::max(top,g);
    for (const auto& o:at.biomes) if (o.animals[n].present) richest=std::max(richest,o.nppGm2);
    ensure(top>0 && b.nppGm2>0,"ecosystem: nothing grows in this biome");
    c.light=Light::biome;
    for (std::size_t m=0;m<12;++m) c.year[m]=b.growth[m]*80/top;
    // Migrants spend their lean months in the atlas's destination biome: there the light is
    // that biome's growth, in proportion to its production against home's.
    if (r.migrate) {
        const biome::Migration* go=nullptr;
        for (const auto& m:at.migrations) if (m.niche==c.planet.niche && m.from==r.biome) { go=&m; break; }
        ensure(go!=nullptr,"ecosystem: the niche does not migrate from this biome");
        const auto& to=at.biomes[std::size_t(go->to)];
        for (int k=go->leave;k!=go->back;k=(k+1)%12)
            c.year[std::size_t(k)]=std::min<I>(maxLevel,to.growth[std::size_t(k)]*80/top*to.nppGm2/b.nppGm2);
        r.migrationTo=go->to;
        r.migrationLeave=go->leave;
        r.migrationBack=go->back;
        r.migrationKm=go->distanceKm;
        // The journeys there and back start with the first window of the leave and back months
        // and take the atlas's travel days, in windows of the 256-window year.
        if (r.journey) {
            c.roads={(I(go->leave)*256+11)/12,(I(go->back)*256+11)/12};
            c.road=std::min<I>(128,(go->travelDays*256+at.climate.yearDays-1)/at.climate.yearDays);
        }
        r.migrationDays=go->travelDays;
    }
    // Fewer bodies on poorer ground, each with the same share of the food.
    c.capacity=std::max<I>(2,c.capacity*b.nppGm2/richest);
    c.peak_J=std::max(packet_J,c.peak_J*b.nppGm2/richest/packet_J*packet_J);
    r.biomeKind=biome::name(b.kind);
    r.biomeNpp=b.nppGm2;
    r.biomeDensityMilli=b.animals[n].densityMilli;
    r.biomeRichest=richest;
}

inline void tie(Request& r,const biome::Atlas& at) {
    auto& c=r.config;
    const auto n=c.planet.niche;
    const int best=home(r,at);
    const auto rel=symbiosis::relations(at,at.biomes[std::size_t(best)]);
    // Several parasites: carried by 1 - prod(1 - p); their costs add up on a carrier, weighted by prevalence.
    I clean=1000, cost=0, prev=0;
    for (const auto& q:rel.parasites) if (q.host==n) {
        clean=clean*(1000-q.prevalencePermille)/1000;
        cost+=q.energyCostPermille*q.prevalencePermille;
        prev+=q.prevalencePermille;
        ++r.tieParasites;
    }
    r.tieBiome=best;
    c.parasitePermille=1000-clean;
    c.parasiteCostPermille=prev>0 ? std::min<I>(1000,cost/prev) : 0;
    if (!r.pollinators) c.pollinationPermille=symbiosis::withoutPollinators(rel);
}

inline I integer(const V& v) {
    I n=0;
    const auto end=v.s.data()+v.s.size();
    const auto [last,error]=std::from_chars(v.s.data(),end,n);
    ensure(v.type==V::Type::Number && error==std::errc{} && last==end,"ecosystem: expected an integer");
    return n;
}
inline bool flag(const V& v) {
    ensure(v.type==V::Type::Bool,"ecosystem: expected true or false");
    return v.b;
}
inline const char* name(Light l) {
    switch (l) {
        case Light::flat: return "flat";
        case Light::pulse: return "pulse";
        case Light::season: return "season";
        case Light::combined: return "combined";
        case Light::biome: return "biome";
    }
    return "pulse";
}

// True when no planet parameter beyond gravity and hazard was given.
inline bool plannedDefaults(const bodyplan::Environment& e) {
    const bodyplan::Environment d{};
    return e.temperature_C==d.temperature_C && e.pressure_Pa==d.pressure_Pa &&
        e.oxygen_permille==d.oxygen_permille && e.light_permille==d.light_permille &&
        e.red_permille==d.red_permille && e.radiation_permille==d.radiation_permille &&
        e.magnetic_permille==d.magnetic_permille && e.ocean_permille==d.ocean_permille &&
        e.rain_mm==d.rain_mm && e.carbon_ppm==d.carbon_ppm && e.locked==d.locked && e.edge_nm==d.edge_nm;
}

inline Request parse(const std::string& args) {
    V obj;
    ensure(args.size()<=1024 && plugins::json::parse(args,obj) && obj.isObject(),
           "ecosystem: expected a JSON object up to 1024 bytes");
    Request r;
    auto& c=r.config;
    c.enabled.genome=true;    // the method evolves bodies by default
    c.enabled.mortality=true;
    for (const auto& [key,v]:obj.obj) {
        ensure(obj.find(key)==&v,"ecosystem: duplicate parameter");
        if (key=="seed") { ensure(v.type==V::Type::String,"ecosystem: seed is a string"); c.seed=v.s; }
        else if (key=="capacity") c.capacity=integer(v);
        else if (key=="windows") c.windows=integer(v);
        else if (key=="solar_J") c.solar_J=integer(v);
        else if (key=="peak_J") c.peak_J=integer(v);
        else if (key=="renewable") c.renewable=flag(v);
        else if (key=="light") {
            ensure(v.type==V::Type::String,"ecosystem: light is a string");
            if (v.s=="flat") c.light=Light::flat;
            else if (v.s=="pulse") c.light=Light::pulse;
            else if (v.s=="season") c.light=Light::season;
            else if (v.s=="combined") c.light=Light::combined;
            else throw std::invalid_argument("ecosystem: light is flat, pulse, season or combined");
        }
        else if (key=="metabolism") c.enabled.metabolism=flag(v);
        else if (key=="mutation") c.enabled.mutation=flag(v);
        else if (key=="competition") c.enabled.competition=flag(v);
        else if (key=="reproduction") c.enabled.reproduction=flag(v);
        else if (key=="lifecycle") c.enabled.lifecycle=flag(v);
        else if (key=="genome") c.enabled.genome=flag(v);
        else if (key=="mortality") c.enabled.mortality=flag(v);
        else if (key=="gravity_mg") c.planet.gravity_mg=integer(v);
        else if (key=="hazard") c.planet.hazard=integer(v);
        else if (key=="niche") {
            ensure(v.type==V::Type::String,"ecosystem: niche is a string");
            c.planet.planned=true;
            c.planet.niche=bodyplan::niche(v.s);
        }
        else if (key=="temperatureC") c.planet.environment.temperature_C=integer(v);
        else if (key=="pressurePa") c.planet.environment.pressure_Pa=integer(v);
        else if (key=="oxygenPermille") c.planet.environment.oxygen_permille=integer(v);
        else if (key=="lightPermille") c.planet.environment.light_permille=integer(v);
        else if (key=="redPermille") c.planet.environment.red_permille=integer(v);
        else if (key=="radiationPermille") c.planet.environment.radiation_permille=integer(v);
        else if (key=="magneticPermille") c.planet.environment.magnetic_permille=integer(v);
        else if (key=="oceanPermille") c.planet.environment.ocean_permille=integer(v);
        else if (key=="rainMm") c.planet.environment.rain_mm=integer(v);
        else if (key=="carbonDioxidePpm") c.planet.environment.carbon_ppm=integer(v);
        else if (key=="locked") c.planet.environment.locked=integer(v);
        else if (key=="photosynthesisEdgeNm") c.planet.environment.edge_nm=integer(v);
        else if (key=="every") r.every=integer(v);
        else if (key=="individuals") r.individuals=flag(v);
        else if (key=="parasitePermille") c.parasitePermille=integer(v);
        else if (key=="parasiteCostPermille") c.parasiteCostPermille=integer(v);
        else if (key=="pollinationPermille") c.pollinationPermille=integer(v);
        else if (key=="ties") r.ties=flag(v);
        else if (key=="pollinators") r.pollinators=flag(v);
        else if (key=="hunters") r.hunters=integer(v);
        else if (key=="biome") r.biome=integer(v);
        else if (key=="migrate") r.migrate=flag(v);
        else if (key=="journey") r.journey=flag(v);
        else if (key=="upkeepPermille") { c.upkeepPermille=integer(v); r.upkeepPosed=true; }
        else if (key=="attackPermille") r.web.attackPermille=integer(v);
        else if (key=="refugePermille") r.web.refugePermille=integer(v);
        else if (key=="assimilationPermille") r.web.assimilationPermille=integer(v);
        else if (key=="evolve") r.evolve=flag(v);
        else if (key=="evolutionSeed") r.evolutionSeed=integer(v);
        else throw std::invalid_argument("ecosystem: unknown parameter "+key);
    }
    validate(c);
    ensure(c.planet.planned || plannedDefaults(c.planet.environment),
           "ecosystem: planet parameters need a niche");
    ensure(c.windows<=65536,"ecosystem: at most 65536 windows per call");
    ensure(r.every>=0 && (r.every==0 || c.windows/r.every<=4096),"ecosystem: at most 4096 samples");
    ensure(r.evolutionSeed>=0 && r.evolutionSeed<=4294967295LL,"ecosystem: evolutionSeed 0..4294967295");
    ensure(!r.ties || c.planet.planned,"ecosystem: ties need a niche");
    ensure(r.pollinators || r.ties,"ecosystem: pollinators false needs ties true");
    ensure(r.biome==-1 || (r.biome>=0 && c.planet.planned),"ecosystem: biome needs a niche");
    ensure(!r.migrate || r.biome>=0,"ecosystem: migrate needs a biome");
    ensure(r.journey || r.migrate,"ecosystem: journey false needs migrate true");
    if (r.ties || r.biome>=0) {
        const auto at=biome::atlas(biome::Planet{c.planet.env()});
        if (r.biome>=0) {
            ensure(!obj.find("light"),"ecosystem: a biome sets its own light");
            settle(r,at);
            ensure(!r.hunters || at.biomes[std::size_t(r.biome)].animals[std::size_t(bodyplan::Niche::predator)].present,
                   "ecosystem: no predators live in this biome");
        }
        if (r.ties) tie(r,at);
        validate(c);
    }
    ensure(r.hunters>=0 && r.hunters<=c.capacity,"ecosystem: hunters 0..capacity");
    const WebConfig defaults;
    ensure(r.hunters>0 || (r.web.attackPermille==defaults.attackPermille && r.web.refugePermille==defaults.refugePermille &&
                           r.web.assimilationPermille==defaults.assimilationPermille),"ecosystem: food web rates need hunters");
    if (r.hunters) r.web.hunters=hunterConfig(c,r.hunters);
    if (c.planet.planned && r.evolve) {
        const auto h=evolution::run(c.planet.env(),{std::uint64_t(r.evolutionSeed)});
        r.line=h.species[std::size_t(c.planet.niche)];
        if (r.line>=0) {
            c.planet.formed=true;
            c.planet.form=h.lines[std::size_t(r.line)].form;
            r.ancestry=evolution::ancestry(h,r.line);
        }
        if (r.hunters) {
            auto& hp=r.web.hunters.planet;
            r.hunterLine=h.species[std::size_t(hp.niche)];
            if (r.hunterLine>=0) { hp.formed=true; hp.form=h.lines[std::size_t(r.hunterLine)].form; }
        }
    }
    // Each niche's own metabolism (after evolution: the evolved body).
    if (!r.upkeepPosed) c.upkeepPermille=metabolicPermille(c.planet);
    if (r.hunters) {
        r.web.hunters.upkeepPermille=metabolicPermille(r.web.hunters.planet);
        // A planned population is hunted only if the planet's predators can take its bodies.
        ensure(!c.planet.planned || biome::canEat(r.web.hunters.planet.plan(),c.planet.plan()),
               "ecosystem: the planet's predators cannot take this niche");
        // ...and only where both live: the posed biome, else some biome of the planet.
        if (c.planet.planned && r.biome<0) {
            const auto at=biome::atlas(biome::Planet{c.planet.env()});
            bool shared=false;
            for (const auto& b:at.biomes)
                shared|=b.animals[std::size_t(c.planet.niche)].present && b.animals[std::size_t(bodyplan::Niche::predator)].present;
            ensure(shared,"ecosystem: the planet's predators live nowhere this niche does");
        }
        r.web.prey=c;
        validate(r.web.hunters);
    }
    return r;
}

inline V genes(const Genome& g) {
    V a=V::object();
    for (int k=0;k<geneCount;++k) a.set(geneNames[k],val(g[k]));
    return a;
}
// Integer mean genome of the given individuals (all when founder < 0).
inline Genome mean(const State& s,I founder=-1) {
    std::array<I,geneCount> sum{};
    I n=0;
    for (const auto& x:s.nodes) {
        if (founder>=0 && x.founder!=founder) continue;
        for (int k=0;k<geneCount;++k) sum[k]+=x.genes[k];
        ++n;
    }
    Genome g{};
    for (int k=0;k<geneCount;++k) g[k]=n ? int((sum[k]+n/2)/n) : 0;
    return g;
}
// A body plan for Morphospace: trait vector plus its uint32 seed.
inline V form(const State& s,const Genome& g,I id,I count) {
    const auto h=key(s,id,"form");
    std::uint32_t seed=0;
    for (int k=0;k<4;++k) seed=seed*256+std::uint32_t(byteAt(h,k));
    V vec;
    ensure(plugins::json::parse(vector(g,s.config.planet),vec),"ecosystem: form vector");
    return V::object().set("count",val(count)).set("genes",genes(g))
        .set("seed",V::number(std::to_string(seed))).set("vector",std::move(vec));
}

inline V sample(const State& s) {
    I energy=0,bias=0,share=0,tag=0,sleeping=0;
    std::array<I,2> line{},patch{};
    for (std::size_t j=0;j<s.nodes.size();++j) {
        const auto& n=s.nodes[j];
        energy+=n.energy_J;
        bias+=n.bits.bias;
        share+=n.bits.share;
        tag+=n.bits.tag;
        sleeping+=n.sleep;
        ++line[n.founder];
        ++patch[s.life[j].patch];
    }
    return V::object().set("window",val(s.index)).set("alive",val(I(s.nodes.size())))
        .set("energy_J",val(energy)).set("births",val(s.births)).set("deaths",val(s.deaths))
        .set("sleeping",val(sleeping))
        .set("lineage",V::array().push(val(line[0])).push(val(line[1])))
        .set("patch",V::array().push(val(patch[0])).push(val(patch[1])))
        .set("bits",V::object().set("bias",val(bias)).set("share",val(share)).set("tag",val(tag)));
}

inline V run(const Request& r) {
    World w;
    const auto e=w.create();
    // With hunters the ECS entity holds the whole food web, prey and hunters together.
    if (r.hunters) w.add<Web>(e,open(r.web));
    else w.add<State>(e,opening(r.config));
    auto prey=[&]() -> const State& { return r.hunters ? w.get<Web>(e).prey : w.get<State>(e); };
    V series=V::array();
    I lastBirth=0,extinct=0,huntersExtinct=0;
    for (I i=0;i<r.config.windows;++i) {
        const auto t=r.hunters ? step(w.get<Web>(e)) : commit(w,e);
        const auto& s=prey();
        if (!t.births.empty()) lastBirth=s.index;
        if (s.nodes.empty() && !extinct) extinct=s.index;
        if (r.hunters && w.get<Web>(e).hunters.nodes.empty() && !huntersExtinct) huntersExtinct=s.index;
        if (r.every && s.index%r.every==0) {
            series.push(sample(s));
            if (r.config.enabled.genome) series.arr.back().set("genes",genes(mean(s)));
            if (r.hunters) series.arr.back().set("hunters",val(I(w.get<Web>(e).hunters.nodes.size())));
        }
    }
    const auto& s=prey();
    const auto& c=s.config;
    V config=V::object().set("seed",V::string(c.seed)).set("capacity",val(c.capacity))
        .set("windows",val(c.windows)).set("solar_J",val(c.solar_J)).set("peak_J",val(c.peak_J))
        .set("renewable",bit(c.renewable)).set("light",V::string(name(c.light)))
        .set("metabolism",bit(c.enabled.metabolism)).set("mutation",bit(c.enabled.mutation))
        .set("competition",bit(c.enabled.competition)).set("reproduction",bit(c.enabled.reproduction))
        .set("lifecycle",bit(c.enabled.lifecycle)).set("genome",bit(c.enabled.genome))
        .set("mortality",bit(c.enabled.mortality)).set("gravity_mg",val(c.planet.gravity_mg))
        .set("hazard",val(c.planet.hazard));
    if (c.planet.planned) config.set("niche",V::string(bodyplan::name(c.planet.niche)));
    if (c.upkeepPermille!=1000) config.set("upkeepPermille",val(c.upkeepPermille));
    if (c.parasitePermille>0 || c.parasiteCostPermille>0 || c.pollinationPermille<1000)
        config.set("parasitePermille",val(c.parasitePermille)).set("parasiteCostPermille",val(c.parasiteCostPermille))
              .set("pollinationPermille",val(c.pollinationPermille));
    if (r.biome>=0) {
        V year=V::array();
        for (I m:c.year) year.push(val(m));
        V home=V::object().set("id",val(r.biome)).set("kind",V::string(r.biomeKind)).set("nppGm2",val(r.biomeNpp))
            .set("richestNppGm2",val(r.biomeRichest)).set("densityMilli",val(r.biomeDensityMilli)).set("year",std::move(year));
        if (r.migrate)
            home.set("migration",V::object().set("to",val(r.migrationTo)).set("leave",val(r.migrationLeave))
                .set("back",val(r.migrationBack)).set("distanceKm",val(r.migrationKm))
                .set("travelDays",val(r.migrationDays)).set("roadWindows",val(c.road)));
        config.set("biome",std::move(home));
    }
    if (r.ties) config.set("ties",V::object().set("biome",val(r.tieBiome)).set("parasites",val(r.tieParasites)).set("pollinators",bit(r.pollinators)));
    V out=V::object().set("schema",V::string("genesis.ecosystem/2")).set("config",std::move(config))
        .set("windows",val(s.index)).set("alive",val(I(s.nodes.size())))
        .set("births",val(s.births)).set("deaths",val(s.deaths)).set("maxDepth",val(s.maxDepth))
        .set("coexist",val(s.coexist)).set("lastBirth",val(lastBirth)).set("extinct",val(extinct))
        .set("solarRemaining_J",val(s.solar_J)).set("supplied_J",val(s.supplied_J))
        .set("heat_J",val(s.heat_J)).set("spill_J",val(s.spill_J))
        .set("energyResidual_J",val(total(s)-s.supplied_J-100))
        .set("final",sample(s)).set("series",std::move(series));
    if (r.hunters) {
        const auto& fw=w.get<Web>(e);
        const auto& h=fw.hunters;
        out.set("web",V::object().set("attackPermille",val(r.web.attackPermille)).set("refugePermille",val(r.web.refugePermille))
            .set("assimilationPermille",val(r.web.assimilationPermille)).set("hunts",val(fw.hunts)).set("kills",val(fw.kills))
            .set("eaten_J",val(s.eaten_J)).set("fed_J",val(h.fed_J)).set("digestion_J",val(fw.digestion_J))
            .set("balanced",bit(balanced(fw)))
            .set("hunters",V::object().set("capacity",val(h.config.capacity)).set("alive",val(I(h.nodes.size())))
                .set("births",val(h.births)).set("deaths",val(h.deaths)).set("extinct",val(huntersExtinct))
                .set("pantry_J",val(h.solar_J)).set("heat_J",val(h.heat_J))
                .set("energyResidual_J",val(total(h)-h.supplied_J-100))
                .set("line",val(r.hunterLine)).set("upkeepPermille",val(h.config.upkeepPermille))));
    }
    if (c.planet.planned) {
        // The species plan this population varies (genes 128 reproduce it).
        V plan;
        ensure(plugins::json::parse(bodyplan::json(c.planet.plan()),plan),
               "ecosystem: plan");
        out.set("plan",std::move(plan));
        V ancestry=V::array();
        for (int k:r.ancestry) ancestry.push(val(k));
        out.set("evolution",V::object().set("evolved",bit(c.planet.formed)).set("seed",val(r.evolutionSeed))
                              .set("line",val(r.line)).set("ancestry",std::move(ancestry)));
    }
    if (c.enabled.genome && !s.nodes.empty()) {
        // Body plans for the mesher: the whole population and each surviving line.
        V lines=V::array();
        for (I f=0;f<2;++f) {
            I n=0;
            for (const auto& x:s.nodes) n+=x.founder==f;
            if (n) lines.push(form(s,mean(s,f),-1-f,n).set("founder",val(f)));
        }
        out.set("form",form(s,mean(s),-3,I(s.nodes.size()))).set("lines",std::move(lines));
    }
    if (r.individuals) {
        V a=V::array();
        for (std::size_t j=0;j<s.nodes.size();++j) {
            const auto& n=s.nodes[j];
            const auto& l=s.life[j];
            a.push(V::object().set("id",val(n.id)).set("parent",val(n.parent))
                .set("founder",val(n.founder)).set("depth",val(n.depth)).set("born",val(n.born))
                .set("energy_J",val(n.energy_J)).set("sleep",bit(n.sleep))
                .set("age",val(l.age)).set("damage",val(l.damage)).set("patch",val(l.patch))
                .set("bits",V::object().set("bias",val(n.bits.bias)).set("share",val(n.bits.share))
                    .set("tag",val(n.bits.tag))));
            if (c.enabled.genome) a.arr.back().set("form",form(s,n.genes,n.id,1));
        }
        out.set("individuals",std::move(a));
    }
    return out;
}

inline std::string reply(const std::string& args) { return plugins::json::dump(run(parse(args))); }
} // namespace aiverse::genesis::ecosystem::bridge
