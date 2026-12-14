#pragma once
// Planet catalog and world codes for the GENESIS Studio plugin.
//
//   world codes   a `world` request packed into a short text such as
//                 G1-8M2Q-4T0V-JZ: tagged varints (planet keys, preset, style,
//                 generations, seed, history controls, creatures and
//                 interventions), a 16-bit checksum, Crockford base32. Decoding
//                 gives the same request back (keys in canonical order), so the
//                 same code grows the same world anywhere. Tables below are
//                 append-only: a code made today must decode forever.
//   catalog       curated planets that ship with the plugin, plus worlds the
//                 designer saved into the project as genesis/worlds/<name>.world.json
//                 (genesis.saved-world/1: name, note, request, code and a
//                 summary of what grew there).
#include "engine/platform/PluginJson.h"
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::genesis::studio {
using plugins::json::Value;

namespace code {
// Planet keys by code tag 0x10+index. Append only.
inline constexpr const char* planetKeys[] = {
    "gravityMilliG", "temperatureC", "oxygenPermille", "pressurePa", "lightPermille", "oceanPermille",
    "rainMm", "redPermille", "radiationPermille", "magneticPermille", "locked", "orbitMilliAU",
    "eccentricityPermille", "dayHours", "tiltTenths", "carbonDioxidePpm", "waterVaporPpm", "argonPpm",
    "nitrogenPpm", "membranePermille", "digestionPermille", "transferPermille"};
inline constexpr const char* presets[] = {"earth", "superEarth", "ocean", "redStar", "locked", "alteredAir"};
inline constexpr const char* styles[] = {"natural", "cute", "majestic", "alien"};
inline constexpr const char* roles[] = {"producer", "grazer", "predator"};
inline constexpr const char* scary[] = {"low", "medium", "high"};
inline constexpr const char* acts[] = {"pin", "mutate", "move"};
inline constexpr const char* niches[] = {"grazer", "predator", "flyer", "crawler", "swimmer"};
inline constexpr const char* changes[] = {"legs+", "legs-", "wings", "thermo", "skeleton", "cover"};
inline constexpr const char* covers[] = {"fur", "feathers", "scales", "skin", "chitin", "shell", "plates"};
// Request keys that are not part of the world (Studio and populate options): not coded.
inline constexpr const char* skipped[] = {"summary", "save", "name", "areaM", "maxAgents", "maxPlants"};

enum Tag : std::uint8_t {
    Preset = 1, Style = 2, Generations = 3, Seed = 4, Timeline = 5, AtEpoch = 6, Budget = 7,
    Creature = 0x40, Act = 0x41, Planet = 0x10,  // Planet..Planet+31
};
inline constexpr char alphabet[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
inline constexpr const char* prefix = "G1-";

template <std::size_t N> int index(const char* const (&table)[N], const std::string& s, const char* what) {
    for (std::size_t i = 0; i < N; ++i) if (s == table[i]) return int(i);
    throw std::invalid_argument(std::string("Cannot code ") + what + " " + s);
}
template <std::size_t N> const char* at(const char* const (&table)[N], std::uint64_t i, const char* what) {
    if (i >= N) throw std::invalid_argument(std::string("Bad world code: ") + what);
    return table[i];
}
inline long long integer(const Value& v, const char* key) {
    if (v.type != Value::Type::Number || v.s.empty() || v.s.find_first_not_of("-0123456789") != std::string::npos)
        throw std::invalid_argument(std::string("Expected integer ") + key);
    return std::stoll(v.s);
}
inline void put(std::string& out, std::uint64_t v) {
    do { std::uint8_t b = v & 0x7f; v >>= 7; out.push_back(char(b | (v ? 0x80 : 0))); } while (v);
}
inline void putSigned(std::string& out, long long v) { put(out, v < 0 ? (std::uint64_t(-(v + 1)) << 1) | 1 : std::uint64_t(v) << 1); }
inline void putUnsigned(std::string& out, long long v, const char* key) {
    if (v < 0) throw std::invalid_argument(std::string("Expected non-negative ") + key);
    put(out, std::uint64_t(v));
}
inline std::uint16_t checksum(const std::string& bytes) {
    std::uint32_t h = 2166136261u;
    for (unsigned char c : bytes) h = (h ^ c) * 16777619u;
    return std::uint16_t(h ^ (h >> 16));
}

// Request (JSON object) -> code text.
inline std::string encode(const Value& request) {
    if (!request.isObject()) throw std::invalid_argument("Expected a world request object");
    std::string bytes;
    bytes.push_back(1);  // format version
    // Canonical order: fixed tags first, then planet keys in table order, then lists.
    auto get = [&](const char* key) { return request.find(key); };
    if (auto v = get("preset")) { bytes.push_back(char(Preset)); bytes.push_back(char(index(presets, v->str(), "preset"))); }
    if (auto v = get("style")) { bytes.push_back(char(Style)); bytes.push_back(char(index(styles, v->str(), "style"))); }
    if (auto v = get("generations")) { bytes.push_back(char(Generations)); putUnsigned(bytes, integer(*v, "generations"), "generations"); }
    if (auto v = get("seed")) { bytes.push_back(char(Seed)); putUnsigned(bytes, integer(*v, "seed"), "seed"); }
    if (auto v = get("timeline")) { bytes.push_back(char(Timeline)); putUnsigned(bytes, integer(*v, "timeline"), "timeline"); }
    if (auto v = get("atEpoch")) { bytes.push_back(char(AtEpoch)); putUnsigned(bytes, integer(*v, "atEpoch"), "atEpoch"); }
    if (auto v = get("budgetMs")) { bytes.push_back(char(Budget)); putUnsigned(bytes, integer(*v, "budgetMs"), "budgetMs"); }
    for (std::size_t k = 0; k < std::size(planetKeys); ++k)
        if (auto v = get(planetKeys[k])) { bytes.push_back(char(Planet + k)); putSigned(bytes, integer(*v, planetKeys[k])); }
    if (auto list = get("creatures")) {
        if (!list->isArray()) throw std::invalid_argument("Expected creatures array");
        for (const auto& c : list->arr) {
            if (!c.isObject()) throw std::invalid_argument("Expected creature objects");
            for (const auto& [k, _] : c.obj)
                if (k != "role" && k != "count" && k != "legs" && k != "scary" && k != "minSizeMm" && k != "maxSizeMm")
                    throw std::invalid_argument("Cannot code creature parameter " + k);
            bytes.push_back(char(Creature));
            const auto* role = c.find("role");
            bytes.push_back(char(index(roles, role ? role->str() : "", "role")));
            auto num = [&](const char* key) { const auto* x = c.find(key); return x ? integer(*x, key) + 1 : 0; };
            put(bytes, std::uint64_t(num("count")));
            put(bytes, std::uint64_t(num("legs")));
            const auto* s = c.find("scary");
            bytes.push_back(char(s ? index(scary, s->str(), "scary") + 1 : 0));
            put(bytes, std::uint64_t(num("minSizeMm")));
            put(bytes, std::uint64_t(num("maxSizeMm")));
        }
    }
    if (auto list = get("interventions")) {
        if (!list->isArray()) throw std::invalid_argument("Expected interventions array");
        for (const auto& a : list->arr) {
            if (!a.isObject()) throw std::invalid_argument("Expected intervention objects");
            bytes.push_back(char(Act));
            const auto* epoch = a.find("epoch");
            putUnsigned(bytes, epoch ? integer(*epoch, "epoch") : 1, "epoch");
            const auto* act = a.find("act");
            const auto* niche = a.find("niche");
            const int ai = index(acts, act ? act->str() : "", "act"), ni = index(niches, niche ? niche->str() : "", "niche");
            bytes.push_back(char(ai * 8 + ni));
            if (ai == 1) {
                const auto* ch = a.find("change");
                const int ci = index(changes, ch ? ch->str() : "", "change");
                const auto* cv = a.find("cover");
                bytes.push_back(char(ci * 8 + (cv ? index(covers, cv->str(), "cover") + 1 : 0)));
            } else if (ai == 2) {
                const auto* to = a.find("to");
                bytes.push_back(char(index(niches, to ? to->str() : "", "niche")));
            }
        }
    }
    for (const auto& [key, _] : request.obj) {
        bool known = key == "preset" || key == "style" || key == "generations" || key == "seed" || key == "timeline" ||
                     key == "atEpoch" || key == "budgetMs" || key == "creatures" || key == "interventions";
        for (auto k : planetKeys) known = known || key == k;
        for (auto k : skipped) known = known || key == k;
        if (!known) throw std::invalid_argument("Cannot code request key " + key);
    }
    const auto sum = checksum(bytes);
    bytes.push_back(char(sum >> 8));
    bytes.push_back(char(sum & 0xff));
    // Base32, 5 bits at a time, grouped by four.
    std::string text = prefix;
    std::uint32_t buffer = 0;
    int bits = 0, written = 0;
    auto emit = [&](int v) {
        if (written && written % 4 == 0) text.push_back('-');
        text.push_back(alphabet[v]);
        ++written;
    };
    for (unsigned char c : bytes) {
        buffer = (buffer << 8) | c;
        bits += 8;
        while (bits >= 5) { emit((buffer >> (bits - 5)) & 31); bits -= 5; }
    }
    if (bits) emit((buffer << (5 - bits)) & 31);
    return text;
}

// Code text -> request (JSON object). Lower case, spaces, O for 0 and I/L for 1 are accepted.
inline Value decode(const std::string& text) {
    std::string body = text;
    std::string clean;
    for (char c : body) {
        if (c == '-' || c == ' ' || c == '\t' || c == '\n') continue;
        clean.push_back(char(c >= 'a' && c <= 'z' ? c - 32 : c));
    }
    if (clean.rfind("G1", 0) != 0) throw std::invalid_argument("A world code starts with G1-");
    clean = clean.substr(2);
    std::string bytes;
    std::uint32_t buffer = 0;
    int bits = 0;
    for (char c : clean) {
        if (c == 'O') c = '0';
        if (c == 'I' || c == 'L') c = '1';
        int v = -1;
        for (int i = 0; i < 32; ++i) if (alphabet[i] == c) v = i;
        if (v < 0) throw std::invalid_argument(std::string("Bad world code character ") + c);
        buffer = (buffer << 5) | std::uint32_t(v);
        bits += 5;
        if (bits >= 8) { bytes.push_back(char((buffer >> (bits - 8)) & 0xff)); bits -= 8; }
    }
    if (bytes.size() < 3) throw std::invalid_argument("World code too short");
    const std::uint16_t sum = std::uint16_t((std::uint8_t(bytes[bytes.size() - 2]) << 8) | std::uint8_t(bytes.back()));
    bytes.resize(bytes.size() - 2);
    if (checksum(bytes) != sum) throw std::invalid_argument("World code checksum does not match: a character is wrong or missing");
    if (bytes[0] != 1) throw std::invalid_argument("World code from a newer GENESIS");
    std::size_t pos = 1;
    auto byte = [&]() -> std::uint8_t {
        if (pos >= bytes.size()) throw std::invalid_argument("World code ends early");
        return std::uint8_t(bytes[pos++]);
    };
    auto get = [&]() {
        std::uint64_t v = 0;
        for (int shift = 0; shift < 64; shift += 7) {
            const auto b = byte();
            v |= std::uint64_t(b & 0x7f) << shift;
            if (!(b & 0x80)) return v;
        }
        throw std::invalid_argument("Bad world code number");
    };
    auto out = Value::object();
    auto creatures = Value::array(), interventions = Value::array();
    while (pos < bytes.size()) {
        const auto tag = byte();
        if (tag == Preset) out.set("preset", Value::string(at(presets, byte(), "preset")));
        else if (tag == Style) out.set("style", Value::string(at(styles, byte(), "style")));
        else if (tag == Generations) out.set("generations", Value::number(std::int64_t(get())));
        else if (tag == Seed) out.set("seed", Value::number(std::int64_t(get())));
        else if (tag == Timeline) out.set("timeline", Value::number(std::int64_t(get())));
        else if (tag == AtEpoch) out.set("atEpoch", Value::number(std::int64_t(get())));
        else if (tag == Budget) out.set("budgetMs", Value::number(std::int64_t(get())));
        else if (tag >= Planet && tag < Planet + 32) {
            const auto z = get();
            const long long v = (z & 1) ? -(long long)(z >> 1) - 1 : (long long)(z >> 1);
            out.set(at(planetKeys, tag - Planet, "planet key"), Value::number(std::int64_t(v)));
        } else if (tag == Creature) {
            auto c = Value::object();
            c.set("role", Value::string(at(roles, byte(), "role")));
            auto opt = [&](const char* key) { const auto v = get(); if (v) c.set(key, Value::number(std::int64_t(v - 1))); };
            opt("count");
            opt("legs");
            if (const auto s = byte()) c.set("scary", Value::string(at(scary, s - 1u, "scary")));
            opt("minSizeMm");
            opt("maxSizeMm");
            creatures.push(std::move(c));
        } else if (tag == Act) {
            auto a = Value::object();
            a.set("epoch", Value::number(std::int64_t(get())));
            const auto packed = byte();
            const unsigned ai = packed / 8;
            a.set("act", Value::string(at(acts, ai, "act"))).set("niche", Value::string(at(niches, packed % 8u, "niche")));
            if (ai == 1) {
                const auto c = byte();
                a.set("change", Value::string(at(changes, c / 8u, "change")));
                if (c % 8) a.set("cover", Value::string(at(covers, c % 8u - 1, "cover")));
            } else if (ai == 2) a.set("to", Value::string(at(niches, byte(), "niche")));
            interventions.push(std::move(a));
        } else throw std::invalid_argument("World code from a newer GENESIS (unknown field)");
    }
    if (!creatures.arr.empty()) out.set("creatures", std::move(creatures));
    if (!interventions.arr.empty()) out.set("interventions", std::move(interventions));
    return out;
}
} // namespace code

// Curated planets that ship with the plugin. Requests use only `world` keys.
struct CatalogPlanet { const char *id, *title, *titleRu, *about, *aboutRu, *request; };
inline constexpr CatalogPlanet catalogPlanets[] = {
    {"earth", "Earth", "Земля", "Present-day Earth: deer, wolf, bird, insect, fish", "Современная Земля: олень, волк, птица, насекомое, рыба",
     R"({"preset":"earth"})"},
    {"heavy", "Heavy world", "Тяжёлый мир", "2 g: low six-legged grazers, short flyers", "2 g: низкие шестиногие травоядные, короткие летуны",
     R"({"preset":"superEarth"})"},
    {"ocean", "Ocean world", "Мир-океан", "97% ocean and warm rain: a sea planet", "97 % океана и тёплые дожди: морская планета",
     R"({"preset":"ocean"})"},
    {"red-dwarf", "Red dwarf", "Красный карлик", "Dim red light, dark leaves, more radiation", "Тусклый красный свет, тёмная листва, больше радиации",
     R"({"preset":"redStar"})"},
    {"locked", "Tidally locked", "Приливный захват", "One face to the star: life on the best day-side ring", "Одна сторона к звезде: жизнь на лучшем кольце дневной стороны",
     R"({"preset":"locked"})"},
    {"light", "Light world", "Лёгкий мир", "0.4 g: tall, long-legged bodies", "0,4 g: высокие длинноногие тела",
     R"({"preset":"earth","gravityMilliG":400})"},
    {"cold", "Cold taiga", "Холодная тайга", "-5 C, dry: fur and fat", "-5 °C, сухо: мех и жир",
     R"({"preset":"earth","temperatureC":-5,"rainMm":500})"},
    {"desert", "Hot desert", "Жаркая пустыня", "35 C, 400 mm rain: scaled, cold-blooded life", "35 °C, 400 мм осадков: чешуйчатая холоднокровная жизнь",
     R"({"preset":"earth","temperatureC":35,"rainMm":400,"oceanPermille":300})"},
    {"flare", "Flare star", "Вспышечная звезда", "5x radiation: armour wins; history decides which clade", "5× радиации: побеждает броня, какой клад — решает история",
     R"({"preset":"earth","radiationPermille":5000})"},
    {"thick-air", "Thick air", "Плотный воздух", "1.5 bar and rich oxygen: big flyers", "1,5 бар и много кислорода: крупные летуны",
     R"({"preset":"earth","pressurePa":150000,"oxygenPermille":280})"},
};

inline bool validName(const std::string& name) {
    bool ok = !name.empty() && name.size() <= 48 && name[0] != '-';
    for (char c : name) ok = ok && ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-');
    return ok;
}
} // namespace aiverse::genesis::studio
