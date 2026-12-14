// AIVERSE Studio plugin for GENESIS (ABI aiverse-studio-plugin-1).
// Studio registers the operations below as its own, so the Studio agent calls
// them through aiversemcp. The module carries the GENESIS runtime plugin and
// calls its `world` method in-process, exactly as a game would.
#include "engine/platform/Plugins.h"
#include "engine/platform/PluginJson.h"
#include <exception>
#include <memory>
#include <mutex>
#include <string>

#if defined(_WIN32)
#define GENESIS_STUDIO_EXPORT extern "C" __declspec(dllexport)
#else
#define GENESIS_STUDIO_EXPORT extern "C" __attribute__((visibility("default")))
#endif

using namespace aiverse;
using plugins::json::Value;
using Reply = void (*)(void*, int, const char*);

namespace {

// Planet keys accepted by `world`, with the range the narrow (habitable) model checks.
// Kept in one table so the schema and genesis_world_options agree.
struct Key { const char *name, *unit; long long min, max; const char* about; };
constexpr Key kPlanet[] = {
    {"gravityMilliG", "milli-g", 250, 3000, "Surface gravity; Earth 1000"},
    {"temperatureC", "degC", -10, 40, "Mean surface temperature; Earth 15"},
    {"oxygenPermille", "permille", 120, 300, "Dry O2 fraction; Earth 210"},
    {"pressurePa", "Pa", 65000, 150000, "Surface pressure; Earth 101325"},
    {"lightPermille", "permille", 400, 1600, "Usable starlight; Earth 1000"},
    {"oceanPermille", "permille", 0, 1000, "Ocean surface share; Earth 710"},
    {"rainMm", "mm/year", 0, 6000, "Rainfall; Earth 900"},
    {"redPermille", "permille", 0, 1000, "Red share of light; Earth 500"},
    {"radiationPermille", "permille", 0, 5000, "Surface radiation dose; Earth 1000"},
    {"magneticPermille", "permille", 0, 5000, "Magnetic shielding; Earth 1000"},
    {"locked", "0|1", 0, 1, "1: tidally locked rotation"},
    {"orbitMilliAU", "milli-AU", 600, 2000, "Orbit radius; Earth 1000"},
    {"eccentricityPermille", "permille", 0, 500, "Orbit eccentricity; Earth 17"},
    {"dayHours", "hours", 4, 240, "Day length; Earth 24"},
    {"tiltTenths", "0.1 deg", 0, 900, "Axial tilt; Earth 234"},
    {"carbonDioxidePpm", "ppm", 1, 10000, "Dry CO2 fraction; Earth 420"},
    {"waterVaporPpm", "ppm", 0, 40000, "Water vapour; Earth 10000"},
    {"argonPpm", "ppm", 0, 1000000, "Dry argon fraction; Earth 9340"},
    {"nitrogenPpm", "ppm", 0, 1000000, "Dry nitrogen fraction; default: the rest of the dry air"},
    {"membranePermille", "permille", 400, 1600, "Initial membrane trait scale; default 1000"},
    {"digestionPermille", "permille", 100, 1000, "Initial digestion efficiency; default 750"},
    {"transferPermille", "permille", 50, 800, "Trophic transfer efficiency; default 200"},
};
constexpr const char* kPresets[][2] = {
    {"earth", "Present-day Earth"},
    {"superEarth", "Earth with 2 g gravity"},
    {"ocean", "97% ocean, 1750 mm rain, humid air"},
    {"redStar", "Red dwarf light (80% light, 88% red, 1.7x radiation)"},
    {"locked", "Tidally locked, dry (330 mm rain), no tilt, 70% light"},
    {"alteredAir", "1000 ppm CO2, 17.5% O2, 113 kPa"},
};
constexpr const char* kStyles[][2] = {
    {"natural", "Plausible proportions and colours"},
    {"cute", "Rounder, softer, juvenile proportions"},
    {"majestic", "Larger, longer-limbed, imposing silhouettes"},
    {"alien", "Unusual colours and proportions"},
};
constexpr const char* kRoles[][3] = {
    {"producer", "tree", "Photosynthetic tree from the biosphere"},
    {"grazer", "deer", "Four-legged herbivore descended from the shared ancestor"},
    {"predator", "deer", "Four-legged carnivore: an artistic derivation of the grazer body"},
};
constexpr const char* kScary[] = {"low", "medium", "high"};

Value strings(std::initializer_list<const char*> list) {
    auto out = Value::array();
    for (auto s : list) out.push(Value::string(s));
    return out;
}
template <size_t N, size_t M> Value column(const char* const (&rows)[N][M]) {
    auto out = Value::array();
    for (const auto& row : rows) out.push(Value::string(row[0]));
    return out;
}
Value integer(long long min, long long max, std::string description = {}) {
    auto v = Value::object();
    v.set("type", Value::string("integer")).set("minimum", Value::number(min)).set("maximum", Value::number(max));
    if (!description.empty()) v.set("description", Value::string(std::move(description)));
    return v;
}
Value enumeration(Value values, std::string description) {
    auto v = Value::object();
    v.set("type", Value::string("string")).set("enum", std::move(values)).set("description", Value::string(std::move(description)));
    return v;
}

Value worldSchema() {
    auto properties = Value::object();
    properties.set("preset", enumeration(column(kPresets), "Base planet; individual planet keys override it. Default earth."));
    properties.set("generations", integer(0, 512, "Simulated generations; default 192. More generations: more evolved, slower."));
    properties.set("seed", integer(0, 4294967295LL,
        "Optional. Varies unpinned planet parameters slightly, species proportions and bake seeds. Same request + seed = same reply."));
    properties.set("style", enumeration(column(kStyles), "Artistic direction for body proportions and colours. Default natural."));
    properties.set("budgetMs", integer(10, 600000,
        "Optional time budget in ms for simulation plus baking (estimate). Drops extra species first, then caps generations; see design.budget."));
    for (const auto& k : kPlanet)
        properties.set(k.name, integer(k.min, k.max, std::string(k.about) + " (" + k.unit + ")"));
    auto creature = Value::object();
    auto fields = Value::object();
    auto roles = Value::array();
    for (const auto& r : kRoles) roles.push(Value::string(r[0]));
    fields.set("role", enumeration(std::move(roles), "producer = tree, grazer = herbivore, predator = carnivore"));
    fields.set("count", integer(1, 6, "Distinct species wanted for this role"));
    fields.set("legs", integer(0, 12, "Legs wanted; satisfied only when this planet's body plan for the role has that many (Earth 4, heavy worlds grow 6-legged grazers)"));
    fields.set("scary", enumeration(strings({"low", "medium", "high"}), "How threatening the animal should look"));
    auto size = [](const char* about) {
        auto v = Value::object();
        v.set("type", Value::string("integer")).set("minimum", Value::number(1)).set("description", Value::string(about));
        return v;
    };
    fields.set("minSizeMm", size("Smallest acceptable body size in millimetres"));
    fields.set("maxSizeMm", size("Largest acceptable body size in millimetres (1.5 m = 1500)"));
    creature.set("type", Value::string("object")).set("properties", std::move(fields))
            .set("required", strings({"role"})).set("additionalProperties", Value::boolean_(false));
    auto creatures = Value::object();
    creatures.set("type", Value::string("array")).set("maxItems", Value::number(8)).set("items", std::move(creature))
             .set("description", Value::string("Optional cast. At most 8 entries and 12 species in total. Omit for the default community."));
    properties.set("creatures", std::move(creatures));
    auto summary = Value::object();
    summary.set("type", Value::string("boolean"))
           .set("description", Value::string("true: drop every creature's large recipe field from the reply. Use it to read results; omit it to get recipes for baking."));
    properties.set("summary", std::move(summary));
    auto schema = Value::object();
    schema.set("type", Value::string("object")).set("properties", std::move(properties))
          .set("additionalProperties", Value::boolean_(false));
    return schema;
}

constexpr const char* kWorldDescription =
    "GENESIS: evolve a creature set for one planet and return it as JSON (experiment \"world\"). "
    "Bodies: the planet decides them. bodyPlans lists the cheapest plan of five niches (grazer, predator, flyer, crawler, "
    "swimmer) for these planet numbers: Earth gives deer-, wolf-, bird-, insect- and fish-like plans, other numbers "
    "give other plans (6-legged grazers at high gravity, scaled cold-blooded ones when hot...). Each animal creature "
    "carries its plan in form; baked recipes are still the deer baker's, so producer = tree, grazer and predator only. "
    "Request: preset (earth, superEarth, ocean, redStar, locked, alteredAir) plus optional integer planet keys, "
    "generations 0..512, seed, style (natural, cute, majestic, alien), budgetMs and creatures "
    "[{role, count 1..6, legs (as the planet grows them), scary low|medium|high, minSizeMm, maxSizeMm}] (max 8 entries, 12 species). "
    "Example for 'two non-scary 4-legged predators up to 1.5 m on Earth': "
    "{\"preset\":\"earth\",\"style\":\"natural\",\"creatures\":[{\"role\":\"predator\",\"count\":2,\"legs\":4,"
    "\"scary\":\"low\",\"maxSizeMm\":1500}],\"summary\":true}. "
    "Reply: status (living, plants-only, barren), planet, community, design {seed, style, budget, "
    "requests [{role, count, made, satisfied, unmet[]}], warnings[]} and creatures [{role, bodyPlan, species, name, "
    "variant, bakeSeed, status, generation, sizeMm, scaryPermille, traits, adjusted[], recipe}]. "
    "Always report unmet requests, warnings and adjusted fields to the user; never claim a request was met when "
    "satisfied is false. Pass summary:true to drop recipes (keeps context small); call again without it only when "
    "recipes are needed for baking GLBs. Same request = same reply. Ranges and presets: genesis_world_options.";

std::string opList() {
    auto list = Value::array();
    auto world = Value::object();
    world.set("name", Value::string("genesis_world")).set("description", Value::string(kWorldDescription))
         .set("schema", worldSchema());
    list.push(std::move(world));
    auto options = Value::object();
    auto empty = Value::object();
    empty.set("type", Value::string("object")).set("properties", Value::object())
         .set("additionalProperties", Value::boolean_(false));
    options.set("name", Value::string("genesis_world_options"))
           .set("description", Value::string(
               "GENESIS: list what genesis_world accepts: planet presets, styles, creature roles and body plans, scary "
               "levels, planet parameter ranges and request limits. Takes no parameters."))
           .set("schema", std::move(empty));
    list.push(std::move(options));
    return plugins::json::dump(list);
}

std::string worldOptions() {
    auto described = [](const auto& rows) {
        auto out = Value::array();
        for (const auto& row : rows) {
            auto item = Value::object();
            item.set("id", Value::string(row[0])).set("about", Value::string(row[1]));
            out.push(std::move(item));
        }
        return out;
    };
    auto roles = Value::array();
    for (const auto& r : kRoles) {
        auto item = Value::object();
        item.set("id", Value::string(r[0])).set("bodyPlan", Value::string(r[1])).set("about", Value::string(r[2]));
        roles.push(std::move(item));
    }
    auto planet = Value::object();
    for (const auto& k : kPlanet) {
        auto item = Value::object();
        item.set("min", Value::number(k.min)).set("max", Value::number(k.max))
            .set("unit", Value::string(k.unit)).set("about", Value::string(k.about));
        planet.set(k.name, std::move(item));
    }
    auto range = [](long long min, long long max) {
        auto v = Value::object();
        v.set("min", Value::number(min)).set("max", Value::number(max));
        return v;
    };
    auto generations = range(0, 512);
    generations.set("default", Value::number(192));
    auto legs = Value::array();
    for (int n : {2, 4, 6, 8}) legs.push(Value::number(n));
    auto creatures = Value::object();
    creatures.set("maxEntries", Value::number(8)).set("maxTotalCount", Value::number(12))
             .set("count", range(1, 6)).set("legs", std::move(legs));
    auto limits = Value::object();
    limits.set("generations", std::move(generations)).set("seed", range(0, 4294967295LL))
          .set("budgetMs", range(10, 600000)).set("creatures", std::move(creatures))
          .set("requestBytes", Value::number(4096));
    auto scary = Value::array();
    for (auto s : kScary) scary.push(Value::string(s));
    auto out = Value::object();
    out.set("presets", described(kPresets)).set("styles", described(kStyles)).set("roles", std::move(roles))
       .set("scary", std::move(scary)).set("planet", std::move(planet)).set("limits", std::move(limits));
    return plugins::json::dump(out);
}

// Calls the GENESIS runtime plugin in this module, as a game would.
plugins::Result callWorld(const std::string& args) {
    static std::once_flag configured;
    std::call_once(configured, [] { plugins::configureGame(R"({"plugins":{"genesis":{}}})"); });
    // Shared state: a late reply after the timeout must not write into a dead stack frame.
    auto state = std::make_shared<std::pair<bool, plugins::Result>>();
    plugins::call("genesis", "world", args, [state](const plugins::Result& r) { state->first = true; state->second = r; });
    for (int i = 0; i < 8 && !state->first; ++i) plugins::pump();
    if (state->first) return state->second;
    plugins::Result timeout;
    timeout.error = "GENESIS world did not answer";
    return timeout;
}

void world(const char* paramsJson, void* ctx, Reply reply) {
    Value params;
    std::string error;
    if (!plugins::json::parse(paramsJson && *paramsJson ? paramsJson : "{}", params, &error) || !params.isObject())
        return reply(ctx, 1, ("Expected a JSON object of world parameters" + (error.empty() ? "" : ": " + error)).c_str());
    bool summary = false;
    for (auto it = params.obj.begin(); it != params.obj.end();) {
        if (it->first != "summary") { ++it; continue; }
        if (it->second.type != Value::Type::Bool) return reply(ctx, 1, "Expected summary true or false");
        summary = it->second.b;
        it = params.obj.erase(it);
    }
    const auto result = callWorld(plugins::json::dump(params));
    if (!result.ok) return reply(ctx, 1, result.error.empty() ? "GENESIS world failed" : result.error.c_str());
    if (!summary) return reply(ctx, 0, result.data.c_str());
    Value data;
    if (!plugins::json::parse(result.data, data, &error) || !data.isObject())
        return reply(ctx, 1, ("GENESIS world returned invalid JSON: " + error).c_str());
    for (auto& [key, value] : data.obj) {
        if (key != "creatures" || !value.isArray()) continue;
        for (auto& creature : value.arr)
            for (auto it = creature.obj.begin(); it != creature.obj.end();)
                it = it->first == "recipe" ? creature.obj.erase(it) : it + 1;
    }
    reply(ctx, 0, plugins::json::dump(data).c_str());
}

std::mutex calls;  // the runtime bridge and its reply queue are shared by every call

}  // namespace

GENESIS_STUDIO_EXPORT void aiverseStudioPluginV1(const char* op, const char* /*projectDir*/, const char* paramsJson,
                                                 void* ctx, Reply reply) {
    try {
        const std::string name = op ? op : "";
        if (name.empty()) return reply(ctx, 0, opList().c_str());
        if (name == "genesis_world_options") return reply(ctx, 0, worldOptions().c_str());
        if (name == "genesis_world") {
            std::lock_guard<std::mutex> lock(calls);
            return world(paramsJson, ctx, reply);
        }
        reply(ctx, 1, ("Unknown GENESIS Studio operation: " + name).c_str());
    } catch (const std::exception& e) {
        reply(ctx, 1, e.what());
    } catch (...) {
        reply(ctx, 1, "GENESIS Studio operation failed");
    }
}
