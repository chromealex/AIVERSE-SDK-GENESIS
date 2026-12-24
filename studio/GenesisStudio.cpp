// AIVERSE Studio plugin for GENESIS (ABI aiverse-studio-plugin-1).
// Studio registers the operations below as its own, so the Studio agent calls
// them through aiversemcp. The module carries the GENESIS runtime plugin and
// calls its `world` method in-process, exactly as a game would.
#include "engine/platform/Plugins.h"
#include "engine/platform/PluginJson.h"
#include "Catalog.h"
#include "Describe.h"
#include "FormMesh.h"
#include "Jobs.h"
#include "ExoplanetCatalog.h"
#include "ExoplanetReply.h"
#include "Populate.h"
#include <atomic>
#include <cmath>
#include <cstdio>
#include <functional>
#include <regex>
#include <exception>
#include <filesystem>
#include <fstream>
#include <list>
#include <algorithm>
#include <iterator>
#include <map>
#include <vector>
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
namespace studio = genesis::studio;
namespace morph = genesis::morph;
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
Value boolean(std::string description) {
    auto v = Value::object();
    v.set("type", Value::string("boolean")).set("description", Value::string(std::move(description)));
    return v;
}
Value enumeration(Value values, std::string description) {
    auto v = Value::object();
    v.set("type", Value::string("string")).set("enum", std::move(values)).set("description", Value::string(std::move(description)));
    return v;
}

Value catalogueIds() {
    auto ids = Value::array();
    for (const auto& e : genesis::exoplanet::entries) ids.push(Value::string(e.id));
    return ids;
}

Value worldSchema(bool population = false) {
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
    properties.set("planet", enumeration(catalogueIds(),
        "A real planet from the exoplanet catalogue: its derived surface conditions stand for the planet keys (keys given win)"));
    auto exo = Value::object();
    exo.set("type", Value::string("object"))
       .set("description", Value::string("An exoplanet request (genesis_exoplanet keys): its derived conditions stand for the planet keys"));
    properties.set("exoplanet", std::move(exo));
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
    // History controls (docs/evolution.md): timeline frames, rewind point, interventions.
    properties.set("timeline", integer(0, 256, "Optional: evolution timeline frames in evolution.timeline (who held each niche when)"));
    properties.set("atEpoch", integer(0, 1024,
        "Optional rewind: bodyPlans and creature forms as of this epoch of the same 1024-epoch history"));
    auto act = Value::object();
    auto actFields = Value::object();
    actFields.set("epoch", integer(1, 1024, "Epoch the act happens at, before that epoch's mutations"));
    actFields.set("act", enumeration(strings({"pin", "mutate", "move"}),
        "pin: the niche's species can no longer be outcompeted or die out; mutate: it throws a mutant with change; "
        "move: half its population moves to niche to"));
    auto nicheNames = strings({"grazer", "predator", "flyer", "crawler", "swimmer"});
    actFields.set("niche", enumeration(nicheNames, "Niche whose dominant species is acted on"));
    actFields.set("to", enumeration(strings({"grazer", "predator", "flyer", "crawler", "swimmer"}), "move: target niche"));
    actFields.set("change", enumeration(strings({"legs+", "legs-", "wings", "thermo", "skeleton", "cover"}),
        "mutate: add or drop a leg pair, toggle wings, toggle warm blood, switch skeleton, or a new cover"));
    actFields.set("cover", enumeration(strings({"fur", "feathers", "scales", "skin", "chitin", "shell", "plates"}),
        "mutate with change cover: the new cover"));
    act.set("type", Value::string("object")).set("properties", std::move(actFields))
       .set("required", strings({"act", "niche"})).set("additionalProperties", Value::boolean_(false));
    auto acts = Value::object();
    acts.set("type", Value::string("array")).set("maxItems", Value::number(32)).set("items", std::move(act))
        .set("description", Value::string("Optional designer interventions in the evolution; results in evolution.events"));
    properties.set("interventions", std::move(acts));
    if (population) {
        properties.set("areaM", integer(50, 10000, "Side of the square map area in metres; default 500"));
        properties.set("maxAgents", integer(1, 5000, "Animals the scene spawns at most; default 400"));
        properties.set("maxPlants", integer(0, 20000, "Plants the scene spawns at most; default 2000"));
        auto save = Value::object();
        save.set("type", Value::string("boolean"))
            .set("description", Value::string("Write genesis/<name>.population.json into the open project (default true)"));
        properties.set("save", std::move(save));
        auto name = Value::object();
        name.set("type", Value::string("string")).set("pattern", Value::string("^[a-z0-9][a-z0-9-]{0,47}$"))
            .set("description", Value::string("File name stem for save; default world"));
        properties.set("name", std::move(name));
    } else {
        auto summary = Value::object();
        summary.set("type", Value::string("boolean"))
               .set("description", Value::string("true: drop every creature's large recipe field from the reply. Use it to read results; omit it to get recipes for baking."));
        properties.set("summary", std::move(summary));
    }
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
    "satisfied is false. History: timeline (frames), atEpoch (rewind the body plans) and interventions "
    "[{epoch, act pin|mutate|move, niche, to, change legs+|legs-|wings|thermo|skeleton|cover, cover}] steer the "
    "evolution; report evolution.events results (applied, lethal, no-species, later) and, for a made line, outcome "
    "{fate leads|alive|extinct, costDelta, died}: use a late mutate to test whether one edited trait survives. Pass summary:true to drop recipes (keeps context small); call again without it only when "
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

    auto mesh = Value::object();
    auto meshProps = Value::object();
    auto vector = Value::object();
    vector.set("type", Value::string("object"))
          .set("description", Value::string("A morphospace/1 vector: bodyPlans[i].vector or creatures[i].form.vector of a genesis_world reply"));
    meshProps.set("vector", std::move(vector));
    meshProps.set("seed", integer(0, 4294967295LL, "Plan seed; default 7"));
    meshProps.set("wait", integer(0, 120000, "Block up to this many ms for the mesh; default 0 (answer pending at once)"));
    auto meshSchema = Value::object();
    meshSchema.set("type", Value::string("object")).set("properties", std::move(meshProps))
              .set("required", strings({"vector"})).set("additionalProperties", Value::boolean_(false));
    mesh.set("name", Value::string("genesis_form_mesh"))
        .set("description", Value::string(
            "GENESIS: draft 3D mesh of one animal body plan (C++ SDF mesher, coarse, 2-9 s, on a background worker). "
            "The first call queues the job and answers {status:pending}; call again with the same vector to get "
            "{status:ready, positions (int, divide by scale), faces, faceParts, parts[{id, role, colorPermille}]}. "
            "Results are cached by vector and seed. Plants have no mesh here. For previews only; GLBs come from the bakers."))
        .set("schema", std::move(meshSchema));
    list.push(std::move(mesh));

    auto populate = Value::object();
    populate.set("name", Value::string("genesis_populate"))
            .set("description", Value::string(
                "GENESIS: populate a square map area with the planet's life. Takes the genesis_world request (same keys, "
                "no summary) plus areaM, maxAgents, maxPlants, save, name. Runs the world and returns genesis.population/1: "
                "animals per niche (grazer, predator, flyer, crawler, swimmer) and plants per layer (canopy, shrub, ground, "
                "aquatic) with estimated count, spawn (what to place within the budgets), groupSize and groups "
                "[{count, centerM [x,z], radiusM}] (water is a band along +X; shoreXM), and world: the summary reply. "
                "Densities are a designer heuristic (Damuth's rule on plan mass, cover over crown), not a simulation. "
                "With save (default) writes genesis/<name>.population.json in the project."))
            .set("schema", worldSchema(true));
    list.push(std::move(populate));

    auto catalog = Value::object();
    auto catProps = Value::object();
    catProps.set("action", enumeration(strings({"list", "save", "load", "delete", "lock"}),
        "list: curated planets and the worlds saved in this project; save: store request under name; "
        "load: a saved world's request; delete: remove a saved world; lock: freeze the requested species for offline baking"));
    auto catName = Value::object();
    catName.set("type", Value::string("string")).set("pattern", Value::string("^[a-z0-9][a-z0-9-]{0,47}$"))
           .set("description", Value::string("Saved world or new recipe set name (save, load, delete, lock)"));
    catProps.set("name", std::move(catName));
    auto catRequest = Value::object();
    catRequest.set("type", Value::string("object"))
              .set("description", Value::string("save or lock: the genesis_world request to store (same keys as genesis_world, no summary)"));
    catProps.set("request", std::move(catRequest));
    auto note = Value::object();
    note.set("type", Value::string("string")).set("maxLength", Value::number(500))
        .set("description", Value::string("save: free text, e.g. the designer's description of the world"));
    catProps.set("note", std::move(note));
    auto catSchema = Value::object();
    catSchema.set("type", Value::string("object")).set("properties", std::move(catProps))
             .set("required", strings({"action"})).set("additionalProperties", Value::boolean_(false));
    catalog.set("name", Value::string("genesis_catalog"))
           .set("description", Value::string(
               "GENESIS: planet catalog. list returns curated planets {id, title, about, request, code} and the worlds "
               "saved in this project (genesis/worlds/<name>.world.json) {name, note, code, status, request, plans}. save "
               "runs the world, stores request, note, world code and a summary of what grew; the Planet window shows "
               "saved worlds and can open them. load returns a saved request; pass it to genesis_world. "
               "lock writes all satisfied species recipes under genesis/species/<name> for world.py --locked. Use a new name."))
           .set("schema", std::move(catSchema));
    list.push(std::move(catalog));

    auto share = Value::object();
    auto shareProps = Value::object();
    auto shareRequest = Value::object();
    shareRequest.set("type", Value::string("object")).set("description", Value::string("A genesis_world request to turn into a code"));
    shareProps.set("request", std::move(shareRequest));
    auto shareCode = Value::object();
    shareCode.set("type", Value::string("string")).set("maxLength", Value::number(2000))
             .set("description", Value::string("A world code (G1-...) to turn back into a request"));
    shareProps.set("code", std::move(shareCode));
    auto shareSchema = Value::object();
    shareSchema.set("type", Value::string("object")).set("properties", std::move(shareProps))
               .set("additionalProperties", Value::boolean_(false));
    share.set("name", Value::string("genesis_share"))
         .set("description", Value::string(
             "GENESIS: world codes for sharing. {request} -> {code} (short text like G1-8M2Q-4T0V-JZ with a checksum: "
             "planet keys, preset, style, generations, seed, creatures, history controls); {code} -> {request}. The same "
             "code grows the same world in any project (same GENESIS version)."))
         .set("schema", std::move(shareSchema));
    list.push(std::move(share));

    auto describe = Value::object();
    auto descProps = Value::object();
    auto text = Value::object();
    text.set("type", Value::string("string")).set("maxLength", Value::number(4000))
        .set("description", Value::string("The designer's description of the world, Russian or English"));
    descProps.set("text", std::move(text));
    descProps.set("seed", integer(0, 4294967295LL, "Optional seed for the request"));
    auto descSchema = Value::object();
    descSchema.set("type", Value::string("object")).set("properties", std::move(descProps))
              .set("required", strings({"text"})).set("additionalProperties", Value::boolean_(false));
    describe.set("name", Value::string("genesis_describe"))
            .set("description", Value::string(
                "GENESIS: keyword draft of a genesis_world request from a description (Russian or English): climate, water, "
                "star, air, gravity, day length, seasons, style, creature roles, threat and size, numbers with units "
                "(\"2.5 g\", \"-5 °C\", \"до 1,5 м\", \"сид 42\"). Returns {request, understood[{phrase, sets}]}. Only a starting "
                "point: words it does not know are ignored. Refine with genesis_world (summary:true) and "
                "genesis_world_options, then save with genesis_catalog so the designer can open it."))
            .set("schema", std::move(descSchema));
    list.push(std::move(describe));
    auto exoplanet = Value::object();
    auto exoProps = Value::object();
    exoProps.set("planet", enumeration(catalogueIds(), "Start from a catalogue planet; other keys override its values, null forgets one"));
    for (const char* k : {"starTemperatureK", "starLuminositySun", "starRadiusSun", "starMassSun", "ageGyr", "atAgeGyr", "semiMajorAU",
                          "periodDays", "eccentricity", "massEarth", "minimumMassEarth", "radiusEarth", "rotationHours", "tiltDeg",
                          "pressurePa", "carbonDioxidePpm", "oxygenPpm", "temperatureC", "bondAlbedo", "surfaceAlbedo", "oceanPermille",
                          "magneticPermille", "waterOceans", "volatilesPermille", "photosynthesisEdgeNm", "waterVapourPpm", "acidClouds"}) {
        auto n = Value::object();
        auto types = Value::array();
        types.push(Value::string("number")).push(Value::string("null"));
        n.set("type", std::move(types));
        exoProps.set(k, std::move(n));
    }
    exoProps.set("atmosphere", enumeration(strings({"derived", "retained"}), "retained: assume an Earth-like air and ocean were kept (a what-if)"));
    for (const char* k : {"locked", "youngWaterLoss", "inventoryNow", "levers", "evolve", "biomes", "future", "summary", "background", "catalogue"}) {
        auto b = Value::object();
        b.set("type", Value::string("boolean"));
        exoProps.set(k, std::move(b));
    }
    auto timeline = Value::object();
    timeline.set("description", Value::string("true or a list of up to 24 ages in Gyr: the planet at each age"));
    exoProps.set("timeline", std::move(timeline));
    auto spread = Value::object();
    spread.set("description", Value::string("true or 16..4096 samples: spread of every number from the catalogue errors (when this GENESIS has it)"));
    exoProps.set("uncertainty", std::move(spread));
    exoProps.set("wait", integer(0, 120000, "background: block up to this many ms; default 0"));
    auto saveAs = Value::object();
    saveAs.set("type", Value::string("string")).set("pattern", Value::string("^[a-z0-9][a-z0-9-]{0,47}$"))
          .set("description", Value::string("Write the request to genesis/exoplanet/<saveAs>.json in the project instead of running it (for the live scene: GENESIS_SCENE_EXOPLANET=<file>)"));
    exoProps.set("saveAs", std::move(saveAs));
    auto exoSchema = Value::object();
    exoSchema.set("type", Value::string("object")).set("properties", std::move(exoProps));
    exoplanet.set("name", Value::string("genesis_exoplanet"))
             .set("description", Value::string(
                 "GENESIS: a real or imagined planet from astronomy (star, orbit, mass, radius, age) -> air, climate, verdict "
                 "(surface, climate, liquidWater; stage none/subsurface/microbial/plants/animals = how far the CONDITIONS allow life, "
                 "not that life is there: claim is observed on today's Earth only, else conditions; means says it in words), zone "
                 "(habitable zone edges), why (each conclusion with its "
                 "numbers and papers), biochemistry and habitats, life (microbes, plant and animal plans) and request (world keys). "
                 "{catalogue:true} lists the measured planets. Options: levers (what would change the verdict, ~1-6 s), timeline "
                 "(the planet at each age), uncertainty (spread from catalogue errors, seconds), odds:true (~10 s: per level life/"
                 "photosynthesis/animals the share of samples where the conditions hold and the chance only as a range given them, "
                 "plus the assumption behind it; never quote one overall life percent). Slow ones: pass background:true "
                 "and call again with the same request until status is ready (reply inside). summary:true drops citations. "
                 "Pass the reply's request, or {exoplanet:<request>}, to genesis_world and genesis_populate."))
             .set("schema", std::move(exoSchema));
    list.push(std::move(exoplanet));

    auto atlas = Value::object();
    auto atlasSchema = Value::object();
    auto atlasProps = Value::object();
    atlasProps.set("wait", integer(0, 120000, "Block up to this many ms; default 0"));
    atlasSchema.set("type", Value::string("object")).set("properties", std::move(atlasProps));
    atlas.set("name", Value::string("genesis_atlas"))
         .set("description", Value::string(
             "GENESIS: the atlas of a planet's life (method atlas): tree of species, each species with its biomes and the "
             "reasons for its traits, forms with morphospace vectors (draft 3D via genesis_form_mesh). Takes the same planet "
             "keys as genesis_world ({planet:id} or {exoplanet:{...}}) plus seed/epochs. Runs on a background worker: the "
             "first call answers {status:pending}; repeat until {status:ready, reply} or failed."))
         .set("schema", std::move(atlasSchema));
    list.push(std::move(atlas));

    auto wildlife = Value::object(), wildlifeSchema = Value::object(), wildlifeProps = Value::object();
    wildlifeProps.set("number", integer(1, 999, "One kind of the list (kinds[].number): its draft mesh, or its .glb with save"));
    wildlifeProps.set("texture", integer(128, 2048, "Side of the saved pictures; default 512"));
    wildlifeProps.set("people", integer(0, 1, "1: with the people of the woods"));
    wildlifeProps.set("sea", integer(0, 1, "0: without animals of the sea"));
    wildlifeProps.set("save", boolean("Write the .glb of `number` to genesis/animals in the open project"));
    wildlifeProps.set("wait", integer(0, 120000, "Block up to this many ms; default 0"));
    wildlifeSchema.set("type", Value::string("object")).set("properties", std::move(wildlifeProps));
    wildlife.set("name", Value::string("genesis_wildlife"))
            .set("description", Value::string(
                "GENESIS: the generated animals of a planet, up to thirty kinds from its numbers: herds, giants, hunters, beasts like "
                "the dinosaurs, flyers, sea animals. Takes the planet keys of genesis_world and a seed. Without `number` the reply lists "
                "the kinds; with it, one draft 3D mesh; with `save` too, a painted, skinned .glb with clips goes into the project. Runs on a "
                "background worker: {status:pending}, then {status:ready, reply}."))
            .set("schema", std::move(wildlifeSchema));
    list.push(std::move(wildlife));

    auto plants = Value::object(), plantsSchema = Value::object(), plantsProps = Value::object();
    plantsProps.set("number", integer(1, 999, "One kind of the list (kinds[].number): its draft mesh, or its .glb with save"));
    plantsProps.set("texture", integer(128, 2048, "Side of the saved picture of leaves; default 512"));
    plantsProps.set("variant", integer(0, 7, "Another plant of the same kind"));
    plantsProps.set("save", boolean("Write the .glb of `number` to genesis/plants in the open project"));
    plantsProps.set("wait", integer(0, 120000, "Block up to this many ms; default 0"));
    plantsSchema.set("type", Value::string("object")).set("properties", std::move(plantsProps));
    plants.set("name", Value::string("genesis_wildflora"))
          .set("description", Value::string(
              "GENESIS: the generated plants of a planet from its numbers: trees, shrubs, herbs and plants of the shore, up to sixteen kinds. "
              "Used like genesis_wildlife: the planet keys of genesis_world and a seed list the kinds, `number` adds one draft 3D mesh, "
              "`save` writes its painted .glb into the project. Runs on a background worker: {status:pending}, then {status:ready, reply}."))
          .set("schema", std::move(plantsSchema));
    list.push(std::move(plants));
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
plugins::Result callRuntime(const std::string& args, const char* method = "world");

// Replies by exact request text, most recent first. `world` is deterministic, so a
// hit is the same reply; the panel moves sliders back and forth and pays once.
class WorldCache {
public:
    static constexpr std::size_t size = 32;
    plugins::Result get(const std::string& args) {
        auto it = map_.find(args);
        if (it != map_.end()) {
            order_.splice(order_.begin(), order_, it->second.second);
            ++hits_;
            return it->second.first;
        }
        auto r = callRuntime(args);
        ++misses_;
        if (!r.ok) return r;
        order_.push_front(args);
        map_[args] = {r, order_.begin()};
        while (map_.size() > size) { map_.erase(order_.back()); order_.pop_back(); }
        return r;
    }
    // Lookup without computing (ok false on a miss) and storing a reply computed elsewhere.
    plugins::Result find(const std::string& args) {
        auto it = map_.find(args);
        if (it == map_.end()) return {};
        order_.splice(order_.begin(), order_, it->second.second);
        ++hits_;
        return it->second.first;
    }
    void store(const std::string& args, const std::string& data) {
        if (map_.count(args)) return;
        plugins::Result r;
        r.ok = true;
        r.data = data;
        ++misses_;
        order_.push_front(args);
        map_[args] = {r, order_.begin()};
        while (map_.size() > size) { map_.erase(order_.back()); order_.pop_back(); }
    }
    long long hits() const { return hits_; }
    long long misses() const { return misses_; }
private:
    std::list<std::string> order_;
    std::map<std::string, std::pair<plugins::Result, std::list<std::string>::iterator>> map_;
    long long hits_ = 0, misses_ = 0;
};
WorldCache worldCache;
plugins::Result callWorld(const std::string& args) { return worldCache.get(args); }

plugins::Result callRuntime(const std::string& args, const char* method) {
    static std::once_flag configured;
    std::call_once(configured, [] { plugins::configureGame(R"({"plugins":{"genesis":{}}})"); });
    // Shared state: a late reply after the timeout must not write into a dead stack frame.
    auto state = std::make_shared<std::pair<bool, plugins::Result>>();
    plugins::call("genesis", method, args, [state](const plugins::Result& r) { state->first = true; state->second = r; });
    for (int i = 0; i < 8 && !state->first; ++i) plugins::pump();
    if (state->first) return state->second;
    plugins::Result timeout;
    timeout.error = std::string("GENESIS ") + method + " did not answer";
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
studio::FormMeshes& formMeshes() {
    static studio::FormMeshes meshes;
    return meshes;
}

long long field(const Value& v, const char* key, long long lo, long long hi, long long fallback) {
    const auto* x = v.find(key);
    if (!x) return fallback;
    if (x->type != Value::Type::Number || x->s.find_first_not_of("-0123456789") != std::string::npos)
        throw std::invalid_argument(std::string("Expected integer ") + key);
    const long long n = std::stoll(x->s);
    if (n < lo || n > hi) throw std::invalid_argument(std::string("Out of range: ") + key);
    return n;
}

void formMesh(const char* paramsJson, void* ctx, Reply reply) {
    Value params;
    if (!plugins::json::parse(paramsJson && *paramsJson ? paramsJson : "{}", params) || !params.isObject())
        return reply(ctx, 1, "Expected a JSON object {vector, seed, wait}");
    for (const auto& [key, value] : params.obj)
        if (key != "vector" && key != "seed" && key != "wait") return reply(ctx, 1, ("Unknown parameter: " + key).c_str());
    const auto* vector = params.find("vector");
    if (!vector || !vector->isObject()) return reply(ctx, 1, "Expected vector: a morphospace/1 object");
    studio::FormJob job;
    job.vector = plugins::json::dump(*vector);
    job.seed = std::uint32_t(field(params, "seed", 0, 4294967295LL, 7));
    const int wait = int(field(params, "wait", 0, 120000, 0));
    morph::parseTraits(job.vector);  // reject a bad vector now, not on the worker
    std::uint64_t h = 1469598103934665603ull;  // FNV-1a of the canonical vector text
    for (unsigned char c : job.vector) h = (h ^ c) * 1099511628211ull;
    char hex[17];
    std::snprintf(hex, sizeof hex, "%016llx", (unsigned long long)h);
    job.key = std::to_string(job.seed) + "-" + std::to_string(job.depth) + "-" + hex;
    const auto answer = formMeshes().request(job, wait);
    reply(ctx, 0, answer.c_str());
}

void populate(const char* projectDir, const char* paramsJson, void* ctx, Reply reply) {
    Value params;
    std::string error;
    if (!plugins::json::parse(paramsJson && *paramsJson ? paramsJson : "{}", params, &error) || !params.isObject())
        return reply(ctx, 1, ("Expected a JSON object of world parameters" + (error.empty() ? "" : ": " + error)).c_str());
    studio::PopulateOptions o;
    o.areaM = field(params, "areaM", 50, 10000, 500);
    o.maxAgents = field(params, "maxAgents", 1, 5000, 400);
    o.maxPlants = field(params, "maxPlants", 0, 20000, 2000);
    o.seed = std::uint64_t(field(params, "seed", 0, 4294967295LL, 0));
    bool save = true;
    std::string name = "world";
    if (const auto* s = params.find("save")) {
        if (s->type != Value::Type::Bool) return reply(ctx, 1, "Expected save true or false");
        save = s->b;
    }
    if (const auto* n = params.find("name")) {
        name = n->str();
        bool ok = !name.empty() && name.size() <= 48 && name[0] != '-';
        for (char c : name) ok = ok && ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-');
        if (!ok) return reply(ctx, 1, "Expected name of a-z, 0-9 and -, up to 48 characters");
    }
    for (auto it = params.obj.begin(); it != params.obj.end();) {
        const auto& k = it->first;
        it = k == "areaM" || k == "maxAgents" || k == "maxPlants" || k == "save" || k == "name" ? params.obj.erase(it) : it + 1;
    }
    const auto request = plugins::json::dump(params);
    const auto result = callWorld(request);
    if (!result.ok) return reply(ctx, 1, result.error.empty() ? "GENESIS world failed" : result.error.c_str());
    Value world;
    if (!plugins::json::parse(result.data, world, &error) || !world.isObject())
        return reply(ctx, 1, ("GENESIS world returned invalid JSON: " + error).c_str());
    for (auto& [key, value] : world.obj)
        if (key == "creatures" && value.isArray())
            for (auto& creature : value.arr)
                for (auto it = creature.obj.begin(); it != creature.obj.end();)
                    it = it->first == "recipe" ? creature.obj.erase(it) : it + 1;
    auto out = studio::populate(world, o);
    out.set("request", params).set("world", world);
    if (save) {
        const std::string dir = projectDir ? projectDir : "";
        if (dir.empty()) return reply(ctx, 1, "Open a project to save the population (or pass save:false)");
        namespace fs = std::filesystem;
        const fs::path folder = fs::path(dir) / "genesis";
        std::error_code ec;
        fs::create_directories(folder, ec);
        const fs::path file = folder / (name + ".population.json");
        std::ofstream f(file, std::ios::binary);
        if (!f || !(f << plugins::json::dump(out) << '\n'))
            return reply(ctx, 1, ("Cannot write genesis/" + name + ".population.json").c_str());
        out.set("saved", Value::string("genesis/" + name + ".population.json"));
    }
    reply(ctx, 0, plugins::json::dump(out).c_str());
}

// Keys of a saved or shared request: world keys only (no Studio options).
Value worldRequest(const Value& request) {
    if (!request.isObject()) throw std::invalid_argument("Expected request: a genesis_world request object");
    auto out = Value::object();
    for (const auto& [key, value] : request.obj) {
        bool skip = false;
        for (auto k : studio::code::skipped) skip = skip || key == k;
        if (!skip) out.set(key, value);
    }
    return out;
}

std::string stringField(const Value& params, const char* key) {
    const auto* v = params.find(key);
    if (!v) return {};
    if (v->type != Value::Type::String) throw std::invalid_argument(std::string("Expected ") + key + " string");
    return v->str();
}

void describeOp(const char* paramsJson, void* ctx, Reply reply) {
    Value params;
    if (!plugins::json::parse(paramsJson && *paramsJson ? paramsJson : "{}", params) || !params.isObject())
        return reply(ctx, 1, "Expected {text, seed}");
    for (const auto& [key, value] : params.obj)
        if (key != "text" && key != "seed") return reply(ctx, 1, ("Unknown parameter: " + key).c_str());
    const auto text = stringField(params, "text");
    if (text.empty()) return reply(ctx, 1, "Expected text: the description of the world");
    const long long seed = params.find("seed") ? field(params, "seed", 0, 4294967295LL, 0) : -1;
    auto out = studio::describeWorld(text, seed);
    // The draft must be a valid request: run it once (cached for the panel's next call).
    std::lock_guard<std::mutex> lock(calls);
    const auto result = callWorld(plugins::json::dump(out["request"]));
    if (!result.ok) return reply(ctx, 1, ("Draft request failed: " + result.error).c_str());
    Value world;
    if (plugins::json::parse(result.data, world) && world.isObject()) {
        out.set("status", world["status"]);
        out.set("code", Value::string(studio::code::encode(out["request"])));
    }
    reply(ctx, 0, plugins::json::dump(out).c_str());
}

void shareOp(const char* paramsJson, void* ctx, Reply reply) {
    Value params;
    if (!plugins::json::parse(paramsJson && *paramsJson ? paramsJson : "{}", params) || !params.isObject())
        return reply(ctx, 1, "Expected {request} or {code}");
    const auto* request = params.find("request");
    const auto* code = params.find("code");
    if (!!request == !!code) return reply(ctx, 1, "Pass either request or code");
    for (const auto& [key, value] : params.obj)
        if (key != "request" && key != "code") return reply(ctx, 1, ("Unknown parameter: " + key).c_str());
    auto out = Value::object();
    if (request) {
        const auto clean = worldRequest(*request);
        const auto text = studio::code::encode(clean);
        out.set("code", Value::string(text)).set("request", studio::code::decode(text));
    } else {
        const auto decoded = studio::code::decode(stringField(params, "code"));
        out.set("code", Value::string(studio::code::encode(decoded))).set("request", decoded);
    }
    reply(ctx, 0, plugins::json::dump(out).c_str());
}

// What grew: status and one line per niche and layer, for the catalog list.
Value worldSummary(const Value& world) {
    auto plans = Value::array();
    for (const auto& p : world["bodyPlans"].arr) {
        auto x = Value::object();
        x.set("niche", p["niche"]).set("viable", p["viable"]).set("description", p["description"])
         .set("legPairs", p["legPairs"]).set("lengthMm", p["lengthMm"]);
        plans.push(std::move(x));
    }
    auto plants = Value::array();
    for (const auto& p : world["plantPlans"].arr) {
        auto x = Value::object();
        x.set("layer", p["layer"]).set("viable", p["viable"]).set("description", p["description"]);
        plants.push(std::move(x));
    }
    auto out = Value::object();
    out.set("status", world["status"]).set("planet", world["planet"]).set("community", world["community"])
       .set("plans", std::move(plans)).set("plants", std::move(plants));
    return out;
}

// A saved world is a brief for regeneration. A lock contains the actual
// recipes, so changing a preset or opening a new world cannot replace them.
Value lockSpecies(const std::filesystem::path& project, const std::string& name,
                  const Value& request, const Value& world) {
    namespace fs = std::filesystem;
    const auto& cast = world["creatures"].arr;
    if (cast.empty()) throw std::invalid_argument("No species to lock");
    for (const auto& r : world["design"]["requests"].arr)
        if (!r["satisfied"].boolean()) throw std::invalid_argument("Resolve unmet species constraints before locking");
    auto ids = Value::array();
    for (const auto& c : cast) {
        if (!c["recipe"].isObject() || (c["method"].str() != "fauna" && c["method"].str() != "biosphere"))
            throw std::invalid_argument("This species has no offline recipe");
        ids.push(c["species"]);
    }
    const auto payload = plugins::json::dump(Value::object().set("request", request).set("world", world));
    const auto digest = morph::hex(data::sha256(payload.data(), payload.size()));
    auto record = Value::object();
    record.set("schema", Value::string("genesis.species-lock/1"))
          .set("sha256", Value::string(digest)).set("payload", Value::string(payload));
    // Reserve a fresh directory atomically. Never replace an earlier lock or
    // follow a link from a project into a different output tree.
    std::error_code ec;
    auto folder = project;
    if (!fs::is_directory(folder, ec)) throw std::invalid_argument("Open an existing project to lock species");
    for (const auto* part : {"genesis", "species"}) {
        folder /= part;
        fs::create_directory(folder, ec);
        if (ec || fs::is_symlink(folder, ec) || !fs::is_directory(folder, ec))
            throw std::invalid_argument("Cannot create the project species directory");
    }
    folder /= name;
    if (!fs::create_directory(folder, ec))
        throw std::invalid_argument("Cannot create recipe set. Choose a new name in a writable project");
    const auto file = folder / "recipes.json";
    std::ofstream out(file, std::ios::binary);
    out << plugins::json::dump(record) << '\n';
    out.close();
    if (!out) {
        fs::remove(file, ec);
        fs::remove(folder, ec);
        throw std::invalid_argument("Cannot write recipe set");
    }
    auto result = Value::object();
    result.set("saved", Value::string("genesis/species/" + name + "/recipes.json"))
          .set("sha256", Value::string(digest)).set("species", std::move(ids));
    return result;
}

void catalogOp(const char* projectDir, const char* paramsJson, void* ctx, Reply reply) {
    namespace fs = std::filesystem;
    Value params;
    if (!plugins::json::parse(paramsJson && *paramsJson ? paramsJson : "{}", params) || !params.isObject())
        return reply(ctx, 1, "Expected {action, name, request, note}");
    for (const auto& [key, value] : params.obj)
        if (key != "action" && key != "name" && key != "request" && key != "note")
            return reply(ctx, 1, ("Unknown parameter: " + key).c_str());
    const auto action = stringField(params, "action");
    const auto name = stringField(params, "name");
    const std::string project = projectDir ? projectDir : "";
    const fs::path folder = fs::path(project) / "genesis" / "worlds";
    auto fileOf = [&](const std::string& n) { return folder / (n + ".world.json"); };
    auto needName = [&]() {
        if (!studio::validName(name)) throw std::invalid_argument("Expected name of a-z, 0-9 and -, up to 48 characters");
        if (project.empty()) throw std::invalid_argument("Open a project to keep saved worlds");
    };
    auto readFile = [](const fs::path& file) {
        std::ifstream f(file, std::ios::binary);
        std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        Value v;
        if (!f.good() && !f.eof()) throw std::invalid_argument("Cannot read " + file.filename().string());
        if (!plugins::json::parse(text, v) || !v.isObject()) throw std::invalid_argument("Not a saved world: " + file.filename().string());
        return v;
    };
    if (action == "list") {
        auto builtin = Value::array();
        for (const auto& p : studio::catalogPlanets) {
            Value request;
            plugins::json::parse(p.request, request);
            auto x = Value::object();
            x.set("id", Value::string(p.id)).set("title", Value::string(p.title)).set("titleRu", Value::string(p.titleRu))
             .set("about", Value::string(p.about)).set("aboutRu", Value::string(p.aboutRu))
             .set("request", request).set("code", Value::string(studio::code::encode(request)));
            builtin.push(std::move(x));
        }
        auto saved = Value::array();
        std::error_code ec;
        if (!project.empty() && fs::is_directory(folder, ec)) {
            std::vector<fs::path> files;
            for (const auto& e : fs::directory_iterator(folder, ec)) {
                const auto n = e.path().filename().string();
                if (n.size() > 11 && n.compare(n.size() - 11, 11, ".world.json") == 0) files.push_back(e.path());
            }
            std::sort(files.begin(), files.end());
            for (const auto& file : files) {
                try {
                    auto v = readFile(file);
                    auto x = Value::object();
                    for (auto key : {"name", "note", "code", "request", "summary"})
                        if (const auto* f = v.find(key)) x.set(key, *f);
                    saved.push(std::move(x));
                } catch (const std::exception&) {}  // a broken file is skipped, not fatal
            }
        }
        auto out = Value::object();
        out.set("builtin", std::move(builtin)).set("saved", std::move(saved))
           .set("projectOpen", Value::boolean_(!project.empty()));
        return reply(ctx, 0, plugins::json::dump(out).c_str());
    }
    if (action == "save" || action == "lock") {
        needName();
        const auto* request = params.find("request");
        if (!request) return reply(ctx, 1, "save or lock needs request");
        // Stored canonical (the code's own request), so a load and a code give the same text.
        const auto code = studio::code::encode(worldRequest(*request));
        const auto clean = studio::code::decode(code);
        Value world;
        {
            std::lock_guard<std::mutex> lock(calls);
            const auto result = callWorld(plugins::json::dump(clean));
            if (!result.ok) return reply(ctx, 1, result.error.empty() ? "GENESIS world failed" : result.error.c_str());
            if (!plugins::json::parse(result.data, world) || !world.isObject()) return reply(ctx, 1, "GENESIS world returned invalid JSON");
        }
        if (action == "lock")
            return reply(ctx, 0, plugins::json::dump(lockSpecies(project, name, clean, world)).c_str());
        auto out = Value::object();
        out.set("schema", Value::string("genesis.saved-world/1")).set("name", Value::string(name))
           .set("note", Value::string(stringField(params, "note"))).set("code", Value::string(code))
           .set("request", clean).set("summary", worldSummary(world));
        std::error_code ec;
        fs::create_directories(folder, ec);
        std::ofstream f(fileOf(name), std::ios::binary);
        if (!f || !(f << plugins::json::dump(out) << '\n'))
            return reply(ctx, 1, ("Cannot write genesis/worlds/" + name + ".world.json").c_str());
        out.set("saved", Value::string("genesis/worlds/" + name + ".world.json"));
        return reply(ctx, 0, plugins::json::dump(out).c_str());
    }
    if (action == "load" || action == "delete") {
        needName();
        const auto file = fileOf(name);
        std::error_code ec;
        if (!fs::exists(file, ec)) return reply(ctx, 1, ("No saved world " + name).c_str());
        if (action == "load") return reply(ctx, 0, plugins::json::dump(readFile(file)).c_str());
        fs::remove(file, ec);
        if (ec) return reply(ctx, 1, ("Cannot delete " + name + ": " + ec.message()).c_str());
        auto out = Value::object();
        out.set("deleted", Value::string("genesis/worlds/" + name + ".world.json"));
        return reply(ctx, 0, plugins::json::dump(out).c_str());
    }
    reply(ctx, 1, "Expected action list, save, load, delete or lock");
}


// ---- real planets: genesis_exoplanet, genesis_atlas ---------------------------------------------
namespace exo = genesis::exoplanet;

// Catalogue values as request keys (the measured numbers the panel's sliders start from).
Value catalogueList() {
    const std::pair<const char*, double exo::Input::*> keys[] = {
        {"starTemperatureK", &exo::Input::teffK}, {"starLuminositySun", &exo::Input::luminositySun},
        {"starRadiusSun", &exo::Input::radiusSun}, {"starMassSun", &exo::Input::massSun}, {"ageGyr", &exo::Input::ageGyr},
        {"semiMajorAU", &exo::Input::semiMajorAU}, {"periodDays", &exo::Input::periodDays}, {"eccentricity", &exo::Input::eccentricity},
        {"massEarth", &exo::Input::massEarth}, {"minimumMassEarth", &exo::Input::minimumMassEarth}, {"radiusEarth", &exo::Input::radiusEarth},
        {"rotationHours", &exo::Input::rotationHours}, {"tiltDeg", &exo::Input::tiltDeg},
        {"pressurePa", &exo::Input::pressurePa}, {"carbonDioxidePpm", &exo::Input::carbonDioxidePpm}, {"oxygenPpm", &exo::Input::oxygenPpm},
        {"temperatureC", &exo::Input::temperatureC}, {"bondAlbedo", &exo::Input::bondAlbedo}, {"oceanPermille", &exo::Input::oceanPermille},
        {"magneticPermille", &exo::Input::magneticPermille}, {"waterVapourPpm", &exo::Input::waterVapourPpm}, {"acidClouds", &exo::Input::acidClouds}};
    auto list = Value::array();
    for (const auto& e : exo::entries) {
        const exo::Input in = e.make();
        auto measured = Value::object();
        for (const auto& [key, member] : keys) {
            const double v = in.*member;
            if (std::isfinite(v)) measured.set(key, Value::number(exo::number(v)));
        }
        auto item = Value::object();
        item.set("id", Value::string(e.id)).set("name", Value::string(e.name)).set("reference", Value::string(e.reference))
            .set("measured", std::move(measured));
        list.push(std::move(item));
    }
    auto out = Value::object();
    out.set("planets", std::move(list));
    return out;
}

// Exoplanet replies by request text; derive() is pure, so it runs on any thread.
WorldCache exoplanetCache;
std::mutex exoplanetMutex;
studio::Jobs& jobs() {
    static studio::Jobs j;
    return j;
}

// Studio keys of genesis_exoplanet / genesis_atlas, taken off before the runtime sees the request.
struct StudioKeys { bool summary = false, background = false, catalogue = false; long long wait = 0; std::string saveAs; };
StudioKeys takeStudioKeys(Value& params) {
    StudioKeys k;
    for (auto it = params.obj.begin(); it != params.obj.end();) {
        const auto& key = it->first;
        const auto& v = it->second;
        if (key == "summary" || key == "background" || key == "catalogue") {
            if (v.type != Value::Type::Bool) throw std::invalid_argument("Expected " + key + " true or false");
            (key == "summary" ? k.summary : key == "background" ? k.background : k.catalogue) = v.b;
        } else if (key == "wait") {
            k.wait = field(params, "wait", 0, 120000, 0);
        } else if (key == "saveAs") {
            if (v.type != Value::Type::String) throw std::invalid_argument("Expected saveAs as a name");
            k.saveAs = v.str();
            static const std::regex ok("^[a-z0-9][a-z0-9-]{0,47}$");
            if (!std::regex_match(k.saveAs, ok)) throw std::invalid_argument("Expected saveAs: a-z, 0-9 and -, up to 48");
        } else { ++it; continue; }
        it = params.obj.erase(it);
    }
    return k;
}

// summary: drop the long citations (how, links, references) an agent rarely needs.
std::string summarize(const std::string& reply) {
    Value data;
    if (!plugins::json::parse(reply, data) || !data.isObject()) return reply;
    std::function<void(Value&)> strip = [&](Value& v) {
        if (v.isObject()) {
            for (auto it = v.obj.begin(); it != v.obj.end();)
                if (it->first == "how" || it->first == "link" || it->first == "links" || it->first == "sources") it = v.obj.erase(it);
                else { strip(it->second); ++it; }
        } else if (v.isArray()) for (auto& x : v.arr) strip(x);
    };
    for (auto it = data.obj.begin(); it != data.obj.end();)
        it = it->first == "references" ? data.obj.erase(it) : it + 1;
    strip(data);
    return plugins::json::dump(data);
}

void exoplanetOp(const char* projectDir, const char* paramsJson, void* ctx, Reply reply) {
    Value params;
    std::string error;
    if (!plugins::json::parse(paramsJson && *paramsJson ? paramsJson : "{}", params, &error) || !params.isObject())
        return reply(ctx, 1, ("Expected a JSON object: an exoplanet request" + (error.empty() ? "" : ": " + error)).c_str());
    const auto keys = takeStudioKeys(params);
    if (keys.catalogue) return reply(ctx, 0, plugins::json::dump(catalogueList()).c_str());
    const std::string args = plugins::json::dump(params);
    if (!keys.saveAs.empty()) {
        namespace fs = std::filesystem;
        const std::string project = projectDir ? projectDir : "";
        if (project.empty()) return reply(ctx, 1, "Open a project to save a planet");
        exo::reply::Options o;
        exo::reply::parse(args, o);                // fail on a bad request before writing it
        const fs::path folder = fs::path(project) / "genesis" / "exoplanet";
        std::error_code ec;
        fs::create_directories(folder, ec);
        std::ofstream f(folder / (keys.saveAs + ".json"), std::ios::binary);
        if (!f || !(f << args << '\n')) return reply(ctx, 1, ("Cannot write genesis/exoplanet/" + keys.saveAs + ".json").c_str());
        auto out = Value::object();
        out.set("saved", Value::string("genesis/exoplanet/" + keys.saveAs + ".json")).set("request", params);
        return reply(ctx, 0, plugins::json::dump(out).c_str());
    }
    auto build = [args, summary = keys.summary] {
        const std::string r = exo::reply::reply(args);
        return summary ? summarize(r) : r;
    };
    if (keys.background) {
        const std::string key = std::string("exoplanet") + (keys.summary ? "/summary " : " ") + args;
        return reply(ctx, 0, jobs().request(key, build, int(keys.wait)).c_str());
    }
    std::string out;
    {
        std::lock_guard<std::mutex> lock(exoplanetMutex);
        auto r = exoplanetCache.find(args);
        if (r.ok) out = r.data;
    }
    if (out.empty()) {
        out = exo::reply::reply(args);   // throws with the request's error
        std::lock_guard<std::mutex> lock(exoplanetMutex);
        exoplanetCache.store(args, out);
    }
    reply(ctx, 0, (keys.summary ? summarize(out) : out).c_str());
}

// The planet atlas (method `atlas`): slow, so always on the worker. Runs through the
// runtime bridge like `world`, under the same lock.
void atlasOp(const char* paramsJson, void* ctx, Reply reply) {
    Value params;
    std::string error;
    if (!plugins::json::parse(paramsJson && *paramsJson ? paramsJson : "{}", params, &error) || !params.isObject())
        return reply(ctx, 1, ("Expected a JSON object: an atlas request" + (error.empty() ? "" : ": " + error)).c_str());
    const auto keys = takeStudioKeys(params);
    const std::string args = plugins::json::dump(params);
    auto build = [args] {
        plugins::Result r;
        {
            std::lock_guard<std::mutex> lock(calls);
            r = callRuntime(args, "atlas");
        }
        if (!r.ok) throw std::runtime_error(r.error.empty() ? "GENESIS atlas failed" : r.error);
        return r.data;
    };
    reply(ctx, 0, jobs().request("atlas " + args, build, int(keys.wait)).c_str());
}

std::string fromBase64(const std::string& text) {
    std::string out;
    out.reserve(text.size() / 4 * 3);
    std::uint32_t hold = 0;
    int bits = 0;
    for (char c : text) {
        const int v = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
        if (v < 0) break;
        hold = hold << 6 | std::uint32_t(v);
        if ((bits += 6) >= 8) out.push_back(char(hold >> (bits -= 8) & 255));
    }
    return out;
}

// Generated animals and plants (methods `wildlife`, `wildflora`): the list, a draft of one, or its .glb into the project.
// A body takes up to a second: on the worker.
void wildOp(const char* method, const char* projectDir, const char* paramsJson, void* ctx, Reply reply) {
    Value params;
    std::string error;
    if (!plugins::json::parse(paramsJson && *paramsJson ? paramsJson : "{}", params, &error) || !params.isObject())
        return reply(ctx, 1, ("Expected a JSON object: a planet request" + (error.empty() ? "" : ": " + error)).c_str());
    bool save = false;
    for (auto it = params.obj.begin(); it != params.obj.end();) {
        if (it->first == "save") {
            if (it->second.type != Value::Type::Bool) return reply(ctx, 1, "Expected save true or false");
            save = it->second.b;
        } else if (it->first == "number") {
            it->first = "body";
            ++it;
            continue;
        } else {
            ++it;
            continue;
        }
        it = params.obj.erase(it);
    }
    const auto keys = takeStudioKeys(params);
    const bool one = params.find("body") != nullptr;
    const std::string project = projectDir ? projectDir : "";
    if (save && !one) return reply(ctx, 1, "Expected number: which kind to save");
    if (save && project.empty()) return reply(ctx, 1, "Open a project to save a kind");
    if (one && !save) params.set("draft", Value::number(1));
    const std::string args = plugins::json::dump(params);
    const std::string name = method;
    auto build = [args, save, project, name] {
        plugins::Result r;
        {
            std::lock_guard<std::mutex> lock(calls);
            r = callRuntime(args, name.c_str());
        }
        if (!r.ok) throw std::runtime_error(r.error.empty() ? "GENESIS " + name + " failed" : r.error);
        if (!save) return r.data;
        Value data;
        if (!plugins::json::parse(r.data, data)) throw std::runtime_error("GENESIS " + name + " returned invalid JSON");
        const auto& body = data["body"];
        const auto number = body["number"].i64();
        const bool plants = name == "wildflora";
        const std::string folder = plants ? "plants" : "animals";
        std::string place;
        for (const auto& k : data["kinds"].arr) if (k["number"].i64() == number) place = k[plants ? "layer" : "niche"].str();
        namespace fs = std::filesystem;
        const std::string file = "genesis/" + folder + "/" + data["preset"].str() + "-" + data["seed"].s + "-" + std::to_string(number) + "-" + place + ".glb";
        std::error_code ec;
        fs::create_directories(fs::path(project) / "genesis" / folder, ec);
        std::ofstream f(fs::path(project) / file, std::ios::binary);
        const auto bytes = fromBase64(body["glb"].str());
        if (!f || !f.write(bytes.data(), std::streamsize(bytes.size()))) throw std::runtime_error("Cannot write " + file);
        auto out = Value::object();
        out.set("saved", Value::string(file)).set("faces", body["faces"]);
        if (!plants) out.set("clips", body["clips"]);
        return plugins::json::dump(out);
    };
    // A saved file may have been deleted since: saving is never answered from the cache.
    static std::atomic<unsigned> saves{0};
    static std::map<std::string, unsigned> running;
    static std::mutex guard;
    std::string key = name + " " + args;
    if (save) {
        std::lock_guard<std::mutex> lock(guard);
        auto [it, fresh] = running.try_emplace(name + project + args, 0u);
        if (fresh) it->second = ++saves;
        key = name + " save " + std::to_string(it->second) + " " + args;
        const std::string out = jobs().request(key, build, int(keys.wait));
        if (plugins::json::parseOr(out)["status"].str() != "pending") running.erase(it);
        return reply(ctx, 0, out.c_str());
    }
    reply(ctx, 0, jobs().request(key, build, int(keys.wait)).c_str());
}
}  // namespace

GENESIS_STUDIO_EXPORT void aiverseStudioPluginV1(const char* op, const char* projectDir, const char* paramsJson,
                                                 void* ctx, Reply reply) {
    try {
        const std::string name = op ? op : "";
        if (name.empty()) return reply(ctx, 0, opList().c_str());
        if (name == "genesis_world_options") return reply(ctx, 0, worldOptions().c_str());
        if (name == "genesis_world") {
            std::lock_guard<std::mutex> lock(calls);
            return world(paramsJson, ctx, reply);
        }
        if (name == "genesis_populate") {
            std::lock_guard<std::mutex> lock(calls);
            return populate(projectDir, paramsJson, ctx, reply);
        }
        if (name == "genesis_form_mesh") return formMesh(paramsJson, ctx, reply);
        if (name == "genesis_share") return shareOp(paramsJson, ctx, reply);
        if (name == "genesis_describe") return describeOp(paramsJson, ctx, reply);
        if (name == "genesis_catalog") return catalogOp(projectDir, paramsJson, ctx, reply);
        if (name == "genesis_exoplanet") return exoplanetOp(projectDir, paramsJson, ctx, reply);
        if (name == "genesis_atlas") return atlasOp(paramsJson, ctx, reply);
        if (name == "genesis_wildlife") return wildOp("wildlife", projectDir, paramsJson, ctx, reply);
        if (name == "genesis_wildflora") return wildOp("wildflora", projectDir, paramsJson, ctx, reply);
        reply(ctx, 1, ("Unknown GENESIS Studio operation: " + name).c_str());
    } catch (const std::exception& e) {
        reply(ctx, 1, e.what());
    } catch (...) {
        reply(ctx, 1, "GENESIS Studio operation failed");
    }
}
