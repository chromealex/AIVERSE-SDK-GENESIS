#pragma once
// genesis_describe: a designer's words -> a `world` request, without a model.
//
// A small Russian and English phrase table: each rule names word stems and the
// request keys it sets ("холодная болотистая планета" -> temperatureC -5,
// rainMm 2500). Numbers with units are read too ("2.5 g", "-10 °C", "до 1,5 м",
// "сид 42"). Later rules win over earlier ones for the same key, explicit numbers
// win over words. The reply lists what was understood, so the designer (or the
// Studio agent, which refines the draft with genesis_world) sees what was not.
// Deterministic: the same text gives the same request.
#include "engine/platform/PluginJson.h"
#include <cctype>
#include <cstdint>
#include <regex>
#include <string>
#include <vector>

namespace aiverse::genesis::studio {
using plugins::json::Value;

namespace describe {
// Lower case for ASCII and Russian Cyrillic in UTF-8; ё -> е.
inline std::string lower(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const auto c = (unsigned char)s[i];
        if (c >= 'A' && c <= 'Z') { out.push_back(char(c + 32)); continue; }
        if (c == 0xD0 && i + 1 < s.size()) {
            const auto d = (unsigned char)s[i + 1];
            if (d == 0x81) { out += "\xD0\xB5"; ++i; continue; }                       // Ё -> е
            if (d >= 0x90 && d <= 0x9F) { out.push_back(char(0xD0)); out.push_back(char(d + 0x20)); ++i; continue; }  // А..П
            if (d >= 0xA0 && d <= 0xAF) { out.push_back(char(0xD1)); out.push_back(char(d - 0x20)); ++i; continue; }  // Р..Я
        }
        if (c == 0xD1 && i + 1 < s.size() && (unsigned char)s[i + 1] == 0x91) { out += "\xD0\xB5"; ++i; continue; }  // ё -> е
        out.push_back(char(c));
    }
    return out;
}

struct Set { const char* key; long long value; };
struct Rule { const char* about; std::vector<const char*> stems; std::vector<Set> sets; const char* preset = nullptr; const char* style = nullptr; };

// Order matters: later rules override earlier ones for the same key.
inline const std::vector<Rule>& rules() {
    static const std::vector<Rule> table = {
        {"heavy world", {"тяжел", "массивн", "суперземл", "heavy", "super-earth", "superearth", "high gravity", "высокая гравитац", "сильная гравитац"},
         {{"gravityMilliG", 2000}}},
        {"light world", {"легкая планет", "легкий мир", "слабая гравитац", "низкая гравитац", "low gravity", "light world", "weak gravity"},
         {{"gravityMilliG", 450}}},
        {"warm", {"теплая", "теплый", "теплой", "теплом", "тропи", "джунгл", " warm", "tropic", "jungle"}, {{"temperatureC", 27}, {"rainMm", 2000}}},
        {"cold", {"холод", "мороз", "ледян", "ледник", "снег", "тундр", "тайг", "зим", "cold", "frozen", "icy", " ice", "snow", "tundra", "taiga", "winter"},
         {{"temperatureC", -5}, {"rainMm", 500}}},
        {"hot", {"жарк", "горяч", "зной", "пекл", " hot", "scorch", "searing"}, {{"temperatureC", 35}}},
        {"desert", {"пустын", "дюн", "desert", "dune"}, {{"temperatureC", 35}, {"rainMm", 400}, {"oceanPermille", 300}}},
        {"dry", {"сух", "засушл", "dry", "arid"}, {{"rainMm", 400}, {"oceanPermille", 300}}},
        {"wet", {"болот", "топк", "влажн", "дождлив", "ливн", "swamp", "marsh", "bog", "humid", "rainy", "wet"}, {{"rainMm", 2500}}},
        {"ocean", {"океан", "море", "морск", "водный мир", "водная планет", "архипелаг", "остров", "ocean", " sea ", " seas ", "water world", "island", "archipelago"},
         {{"oceanPermille", 900}, {"rainMm", 1750}}},
        {"red dwarf", {"красный карлик", "красного карлик", "красная звезд", "красной звезд", "красное солнц", "red dwarf", "red star", "red sun"},
         {}, "redStar"},
        {"tidally locked", {"приливн", "вечный день", "вечная ночь", "одной стороной", "tidally", "locked", "eternal day"}, {}, "locked"},
        {"dim star", {"тускл", "сумрач", "полумрак", " dim ", "gloomy", "twilight"}, {{"lightPermille", 600}}},
        {"bright star", {"ярк", "ослепит", "bright", "blazing"}, {{"lightPermille", 1400}}},
        {"radiation", {"вспыш", "радиац", "облучен", "flare", "radiation", "irradiat"}, {{"radiationPermille", 4000}, {"magneticPermille", 600}}},
        {"no magnetic field", {"без магнитн", "no magnetic"}, {{"magneticPermille", 100}}},
        {"thick air", {"плотный воздух", "плотная атмосф", "плотной атмосф", "густ", "thick air", "dense air", "dense atmos", "thick atmos"},
         {{"pressurePa", 145000}}},
        {"thin air", {"разреж", "тонкая атмосф", "высокогор", "thin air", "thin atmos"}, {{"pressurePa", 70000}}},
        {"oxygen-rich", {"много кислород", "богат кислород", "oxygen-rich", "rich in oxygen", "high oxygen"}, {{"oxygenPermille", 280}}},
        {"oxygen-poor", {"мало кислород", "беден кислород", "low oxygen", "oxygen-poor"}, {{"oxygenPermille", 150}}},
        {"long days", {"длинные сутки", "долгие сутки", "длинный день", "долгий день", "long day", "slow rotation"}, {{"dayHours", 120}}},
        {"short days", {"короткие сутки", "быстро вращ", "короткий день", "short day", "fast rotation"}, {{"dayHours", 8}}},
        {"no seasons", {"без сезон", "без времен года", "no seasons"}, {{"tiltTenths", 0}}},
        {"strong seasons", {"резкие сезон", "суровые зим", "extreme seasons", "harsh seasons"}, {{"tiltTenths", 450}}},
        {"cute", {"милы", "милая", "милое", "милые", "милен", "кавай", "пушист", "cute", "adorable", "friendly-looking"}, {}, nullptr, "cute"},
        {"majestic", {"величеств", "грандиоз", "гигант", "огромн", "majestic", "giant", "huge", "grand"}, {}, nullptr, "majestic"},
        {"alien", {"чуж", "инопланет", "странн", "причудлив", "alien", "weird", "bizarre", "strange"}, {}, nullptr, "alien"},
    };
    return table;
}

inline bool has(const std::string& text, const char* stem) { return text.find(stem) != std::string::npos; }
inline bool any(const std::string& text, std::initializer_list<const char*> stems) {
    for (auto s : stems) if (has(text, s)) return true;
    return false;
}
inline long long clampKey(long long v, long long lo, long long hi) { return v < lo ? lo : v > hi ? hi : v; }
inline double number(std::string s) {
    for (auto& c : s) if (c == ',') c = '.';
    return std::stod(s);
}
} // namespace describe

// {text, seed?} -> {request, understood[{phrase, sets}], creatures, note}
inline Value describeWorld(const std::string& raw, long long seed = -1) {
    using namespace describe;
    if (raw.size() > 4000) throw std::invalid_argument("Expected text up to 4000 bytes");
    // Punctuation is a word break, except a decimal point or comma between digits.
    std::string text = " " + lower(raw) + " ";
    for (std::size_t i = 1; i + 1 < text.size(); ++i) {
        const char c = text[i];
        const bool digits = std::isdigit((unsigned char)text[i - 1]) && std::isdigit((unsigned char)text[i + 1]);
        if ((c == ',' || c == '.') && digits) continue;
        if (c == ',' || c == '.' || c == '!' || c == '?' || c == ';' || c == ':' || c == '(' || c == ')' || c == '"' || c == '\n') text[i] = ' ';
    }
    auto request = Value::object();
    auto understood = Value::array();
    std::vector<std::pair<std::string, long long>> keys;
    auto setKey = [&](const std::string& key, long long v) {
        for (auto& [k, x] : keys) if (k == key) { x = v; return; }
        keys.push_back({key, v});
    };
    auto note = [&](const std::string& phrase, Value sets) {
        auto u = Value::object();
        u.set("phrase", Value::string(phrase)).set("sets", std::move(sets));
        understood.push(std::move(u));
    };
    std::string preset = "earth", style = "natural";
    for (const auto& r : rules()) {
        const char* hit = nullptr;
        for (auto s : r.stems) if (has(text, s)) { hit = s; break; }
        if (!hit) continue;
        auto sets = Value::object();
        if (r.preset) { preset = r.preset; sets.set("preset", Value::string(r.preset)); }
        if (r.style) { style = r.style; sets.set("style", Value::string(r.style)); }
        for (const auto& s : r.sets) { setKey(s.key, s.value); sets.set(s.key, Value::number(s.value)); }
        note(std::string(r.about) + " (" + hit + ")", std::move(sets));
    }
    // Numbers with units win over words.
    std::smatch m;
    auto numbers = [&](const char* pattern, auto apply) {
        const std::regex re(pattern);
        for (auto it = std::sregex_iterator(text.begin(), text.end(), re); it != std::sregex_iterator(); ++it) apply(*it);
    };
    numbers(R"((\d+(?:[.,]\d+)?)\s*(?:g|же)(?=\s))", [&](const std::smatch& x) {
        const auto v = clampKey((long long)(number(x[1]) * 1000 + 0.5), 250, 3000);
        setKey("gravityMilliG", v);
        auto s = Value::object(); s.set("gravityMilliG", Value::number(v)); note(x[0], std::move(s));
    });
    numbers(R"((-?\d+)\s*(?:°\s*c?|градус|\bc\b))", [&](const std::smatch& x) {
        const auto v = clampKey(std::stoll(x[1]), -10, 40);
        setKey("temperatureC", v);
        auto s = Value::object(); s.set("temperatureC", Value::number(v)); note(x[0], std::move(s));
    });
    numbers(R"((\d+)\s*%\s*(?:океан|воды|ocean|water))", [&](const std::smatch& x) {
        const auto v = clampKey(std::stoll(x[1]) * 10, 0, 1000);
        setKey("oceanPermille", v);
        auto s = Value::object(); s.set("oceanPermille", Value::number(v)); note(x[0], std::move(s));
    });
    numbers(R"((\d+)\s*(?:мм|mm)\s*(?:осадк|дожд|rain))", [&](const std::smatch& x) {
        const auto v = clampKey(std::stoll(x[1]), 0, 6000);
        setKey("rainMm", v);
        auto s = Value::object(); s.set("rainMm", Value::number(v)); note(x[0], std::move(s));
    });
    numbers(R"((\d+)\s*(?:ч(?=\s)|час|hours?(?=\s))\s*(?:сут|день|day)?)", [&](const std::smatch& x) {
        if (!any(text, {"сут", "день", "day"})) return;
        const auto v = clampKey(std::stoll(x[1]), 4, 240);
        setKey("dayHours", v);
        auto s = Value::object(); s.set("dayHours", Value::number(v)); note(x[0], std::move(s));
    });
    if (std::regex_search(text, m, std::regex(R"((?:сид|seed)\s*:?\s*(\d{1,10}))")))
        seed = std::stoll(m[1]) > 4294967295LL ? 4294967295LL : std::stoll(m[1]);

    // Creatures: roles, threat and size.
    auto creatures = Value::array();
    const bool predator = any(text, {"хищн", "охотн", "predator", "hunter", "carnivor"});
    const bool grazer = any(text, {"травояд", "стадо", "стада", "стадами", "пасущ", "herbivor", "grazer", "herd"});
    const bool forest = any(text, {"лес", "дерев", "рощ", "forest", "tree", "grove", "wood"});
    long long maxSize = 0, minSize = 0;
    if (std::regex_search(text, m, std::regex(R"((?:до|не больше|up to|under|at most)\s*(\d+(?:[.,]\d+)?)\s*(м(?=\s)|m(?=\s)|метр|metre|meter|см|cm))"))) {
        const bool cm = m[2].str() == "см" || m[2].str() == "cm";
        maxSize = (long long)(number(m[1]) * (cm ? 10 : 1000) + 0.5);
    }
    if (std::regex_search(text, m, std::regex(R"((?:от|больше|крупнее|from|over|at least)\s*(\d+(?:[.,]\d+)?)\s*(м(?=\s)|m(?=\s)|метр|metre|meter|см|cm))"))) {
        const bool cm = m[2].str() == "см" || m[2].str() == "cm";
        minSize = (long long)(number(m[1]) * (cm ? 10 : 1000) + 0.5);
    }
    std::string scary;
    if (any(text, {"не страшн", "нестрашн", "безобидн", "не опасн", "not scary", "harmless", "friendly", "gentle"})) scary = "low";
    else if (any(text, {"страшн", "жутк", "опасн", "свиреп", "scary", "terrifying", "fearsome", "dangerous", "menacing"})) scary = "high";
    int count = 1;
    if (any(text, {" два ", " две ", "пара ", " 2 ", "two "})) count = 2;
    if (any(text, {" три ", " 3 ", "three "})) count = 3;
    if (predator || grazer || forest || scary.size() || maxSize || minSize) {
        auto add = [&](const char* role, bool sized) {
            auto c = Value::object();
            c.set("role", Value::string(role));
            if (sized) {
                if (count > 1) c.set("count", Value::number(count));
                if (!scary.empty()) c.set("scary", Value::string(scary));
                if (maxSize) c.set("maxSizeMm", Value::number(maxSize));
                if (minSize && (!maxSize || minSize <= maxSize)) c.set("minSizeMm", Value::number(minSize));
            }
            creatures.push(std::move(c));
        };
        add("producer", false);
        // Threat and size go to the animal the text is about: the predator if it names one.
        add("grazer", !predator);
        if (predator) add("predator", true);
        auto s = Value::object();
        s.set("creatures", creatures);
        note("creatures", std::move(s));
    }

    request.set("preset", Value::string(preset));
    if (style != "natural") request.set("style", Value::string(style));
    if (seed >= 0) request.set("seed", Value::number(seed));
    for (const auto& [k, v] : keys) request.set(k, Value::number(v));
    if (!creatures.arr.empty()) request.set("creatures", std::move(creatures));
    auto out = Value::object();
    out.set("request", std::move(request)).set("understood", std::move(understood))
       .set("note", Value::string(
           "A keyword draft: words it did not recognise are ignored. Check understood, run genesis_world with the request "
           "(summary:true) and adjust keys until the reply matches the description."));
    return out;
}
} // namespace aiverse::genesis::studio
