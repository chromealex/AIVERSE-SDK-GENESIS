#pragma once
// genesis_populate: turn one `world` reply into a population plan for a square
// map area: how many animals of each niche and how many plants of each layer
// live there, in which groups and where. A designer heuristic over the
// simulated planet, not a second simulation:
//
//   animals  density from body mass by Damuth's rule, D = k M^-3/4 per km^2,
//            k per niche (grazer 1000, predator 60, flyer 300, crawler 50,
//            swimmer 500 per km^2 of water); grazers, flyers and crawlers scale
//            with the community's producers, predators with its predators;
//            no animals unless the world status is living
//   plants   cover share of the layer times land (aquatic: water) area over
//            the crown footprint
//   layout   water is a band along +X: half the ocean share (10..45%), 90% on a
//            water world (ocean 90% and more), none on a dry planet; land
//            niches and plants spawn on land, swimmers and aquatic plants in the
//            water; groups (herds, packs, flocks, swarms, schools, groves) are
//            placed by a seeded hash
//   budget   `maxAgents` / `maxPlants` cap what the scene spawns; `count` keeps
//            the estimate, `spawn` is what to place: one whole group per present
//            row first (a scene needs a herd to show a herd, even where the
//            estimate is smaller), the rest of the budget by sqrt(count), never
//            more than the estimate beyond that first group
//
// Integers throughout except M^3/4 (std::pow, rounded to whole animals per km^2).
// The Studio module is built in one numeric mode, so the reply is reproducible.
#include "engine/platform/PluginJson.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::studio {
using plugins::json::Value;

inline std::uint64_t populationHash(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15ull;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
    return x ^ (x >> 31);
}

struct PopulateOptions {
    long long areaM = 500;      // side of the square area, metres
    long long maxAgents = 400;  // animals the scene spawns at most
    long long maxPlants = 2000; // plants the scene spawns at most
    std::uint64_t seed = 0;
};

namespace detail {
// k M^-3/4 with M in kg (plans give mg), as individuals per km^2.
inline long long damuth(long long kPerKm2, long long massMg) {
    const double kg = std::max<long long>(massMg, 1) / 1e6;
    const double d = double(kPerKm2) / std::pow(kg, 0.75);
    return (long long)std::min(1e12, std::floor(d + 0.5));
}
inline long long groupSize(const std::string& niche, const Value& plan, bool predatorsPresent) {
    const bool cold = plan["thermo"].str() == "ectotherm";
    if (niche == "grazer") return predatorsPresent ? 12 : 8;  // herds grow under predation
    if (niche == "predator") return cold ? 1 : 3;            // packs when warm, lone ambushers when cold
    if (niche == "flyer") return 6;
    if (niche == "crawler") return 20;
    if (niche == "swimmer") return 12;
    return 1;
}
}  // namespace detail

inline Value populate(const Value& world, const PopulateOptions& o) {
    const auto& community = world["community"];
    const auto& planet = world["planet"];
    const std::string status = world["status"].str();
    const long long ocean = std::clamp<long long>(planet["oceanPermille"].i64(), 0, 1000);
    // Water band of the area: a coast map. Half the planet's ocean share (10..45%), or 90% on
    // a water world (ocean share 90% and more), none on a dry planet.
    const long long water = ocean == 0 ? 0 : ocean >= 900 ? 900 : std::clamp<long long>(ocean / 2, 100, 450);
    const long long side = o.areaM;
    const long long areaM2 = side * side;
    const long long landM2 = areaM2 * (1000 - water) / 1000;
    const long long waterM2 = areaM2 - landM2;
    const long long shore = side / 2 - side * water / 1000;  // x of the shoreline, origin at the centre
    const long long producers = community["producersMilli"].i64();
    const long long predators = community["predatorsMilli"].i64();
    const bool animals = status == "living";

    struct Row { Value v; long long count = 0, group = 1; bool aquatic = false; std::string kind; };
    std::vector<Row> fauna, flora;
    for (const auto& plan : world["bodyPlans"].arr) {
        const std::string niche = plan["niche"].str();
        Row r;
        r.kind = niche;
        r.aquatic = niche == "swimmer";
        long long k = niche == "grazer" ? 1000 : niche == "predator" ? 60 : niche == "flyer" ? 300
                    : niche == "crawler" ? 50 : 500;
        long long scale = niche == "predator" ? predators : niche == "swimmer" ? 1000 : producers;
        const bool present = animals && plan["viable"].b && (niche != "predator" || predators > 0) &&
                             (!r.aquatic || waterM2 > 0);
        if (present) {
            const long long perKm2 = detail::damuth(k, plan["massMg"].i64()) * std::clamp<long long>(scale, 0, 1000) / 1000;
            const long long m2 = r.aquatic ? waterM2 : landM2;
            r.count = std::max<long long>(1, perKm2 * m2 / 1000000);
        }
        r.group = detail::groupSize(niche, plan, predators > 0);
        r.v = Value::object();
        r.v.set("niche", Value::string(niche)).set("description", plan["description"])
           .set("massMg", plan["massMg"]).set("lengthMm", plan["lengthMm"]).set("present", Value::boolean_(present));
        fauna.push_back(std::move(r));
    }
    for (const auto& plan : world["plantPlans"].arr) {
        const std::string layer = plan["layer"].str();
        Row r;
        r.kind = layer;
        r.aquatic = layer == "aquatic";
        const bool present = plan["viable"].b && (!r.aquatic || waterM2 > 0);
        if (present) {
            const long long crown = std::max<long long>(plan["crownMm"].i64(), 50);  // mm
            const long long footprint = std::max<long long>(1, crown * crown / 1000);  // mm^2 / 1000
            const long long m2 = r.aquatic ? waterM2 : landM2;
            // cover * area / crown^2, with area in m^2 = 1e6 mm^2.
            r.count = std::max<long long>(1, plan["coverPermille"].i64() * m2 / footprint);
        }
        r.group = layer == "canopy" ? 9 : layer == "shrub" ? 6 : layer == "ground" ? 30 : 15;
        r.v = Value::object();
        r.v.set("layer", Value::string(layer)).set("description", plan["description"])
           .set("heightMm", plan["heightMm"]).set("present", Value::boolean_(present));
        flora.push_back(std::move(r));
    }

    // Share a spawn budget: one whole group per present row, the rest by sqrt(count).
    auto share = [](std::vector<Row>& rows, long long budget) {
        std::vector<long long> spawn(rows.size(), 0);
        long long left = budget;
        double weights = 0;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            if (!rows[i].count) continue;
            spawn[i] = std::min(rows[i].group, left);
            left -= spawn[i];
            weights += std::sqrt(double(rows[i].count));
        }
        const long long rest = left;
        for (std::size_t i = 0; i < rows.size() && weights > 0; ++i) {
            if (!rows[i].count) continue;
            const long long extra = (long long)std::floor(double(rest) * std::sqrt(double(rows[i].count)) / weights);
            spawn[i] += std::clamp<long long>(rows[i].count - spawn[i], 0, extra);
        }
        return spawn;
    };

    long long salt = 0;
    auto place = [&](Row& r, long long spawn, const char* tag) {
        auto groups = Value::array();
        long long left = spawn;
        const long long band = r.aquatic ? side / 2 - shore : shore + side / 2;
        const long long margin = std::min(side / 20, band / 4);
        const long long x0 = r.aquatic ? shore + margin : -side / 2 + margin;
        const long long x1 = r.aquatic ? side / 2 - margin : shore - margin;
        while (left > 0 && x1 > x0) {
            const long long n = std::min(left, r.group);
            const auto h = populationHash(o.seed ^ populationHash(std::uint64_t(++salt) * 0x51ed27u));
            const long long x = x0 + (long long)(h % std::uint64_t(x1 - x0));
            const long long edge = side / 20;
            const long long z = -side / 2 + edge + (long long)((h >> 32) % std::uint64_t(std::max<long long>(1, side - 2 * edge)));
            // Radius: room for the group at about two body lengths (or crowns) apart, at least 2 m.
            auto g = Value::object();
            auto at = Value::array();
            at.push(Value::number(x)).push(Value::number(z));
            g.set("count", Value::number(n)).set("centerM", std::move(at))
             .set("radiusM", Value::number(std::max<long long>(2, (long long)std::ceil(std::sqrt(double(n))) * 2)));
            groups.push(std::move(g));
            left -= n;
        }
        r.v.set("count", Value::number(r.count)).set("spawn", Value::number(spawn - std::max<long long>(left, 0)))
           .set("groupSize", Value::number(r.group)).set("groups", std::move(groups));
        (void)tag;
    };
    auto faunaSpawn = share(fauna, o.maxAgents);
    auto floraSpawn = share(flora, o.maxPlants);
    auto animalsOut = Value::array();
    auto plantsOut = Value::array();
    long long agents = 0, plants = 0;
    for (std::size_t i = 0; i < fauna.size(); ++i) {
        place(fauna[i], faunaSpawn[i], "fauna");
        agents += fauna[i].v["spawn"].i64();
        animalsOut.push(std::move(fauna[i].v));
    }
    for (std::size_t i = 0; i < flora.size(); ++i) {
        place(flora[i], floraSpawn[i], "flora");
        plants += flora[i].v["spawn"].i64();
        plantsOut.push(std::move(flora[i].v));
    }
    auto area = Value::object();
    area.set("sideM", Value::number(side)).set("waterPermille", Value::number(water))
        .set("shoreXM", Value::number(shore)).set("landM2", Value::number(landM2)).set("waterM2", Value::number(waterM2));
    auto out = Value::object();
    out.set("schema", Value::string("genesis.population/1")).set("status", Value::string(status))
       .set("seed", Value::number((long long)o.seed)).set("area", std::move(area))
       .set("animals", std::move(animalsOut)).set("plants", std::move(plantsOut))
       .set("spawn", Value::object().set("agents", Value::number(agents)).set("plants", Value::number(plants)));
    return out;
}

}  // namespace aiverse::genesis::studio
